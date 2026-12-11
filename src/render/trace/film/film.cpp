#include "render/trace/film/film.h"
#include "platform/threads/threads.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

uint32_t render::trace_worker ( void* argument ) {

	trace_rows ( *static_cast < trace_job* > ( argument ) );

	return 0;

}

void render::trace_rows ( trace_job& job ) {

	const trace_settings& settings = *job.settings;
	trace_buffers& buffers = *job.buffers;
	int32_t samples = base::max ( settings.samples, 1 );
	int32_t low_x = static_cast < int32_t > ( base::clamp ( settings.region.low [ 0 ], 0.0f, 1.0f ) * static_cast < float > ( settings.width ) );
	int32_t high_x = static_cast < int32_t > ( base::clamp ( settings.region.high [ 0 ], 0.0f, 1.0f ) * static_cast < float > ( settings.width ) + 0.999f );
	int32_t low_y = static_cast < int32_t > ( base::clamp ( settings.region.low [ 1 ], 0.0f, 1.0f ) * static_cast < float > ( settings.height ) );
	int32_t high_y = static_cast < int32_t > ( base::clamp ( settings.region.high [ 1 ], 0.0f, 1.0f ) * static_cast < float > ( settings.height ) + 0.999f );

	for ( ;; ) {

		if ( settings.stop && *settings.stop )
			break;

		long y = __atomic_fetch_add ( &job.next_row, 1, __ATOMIC_RELAXED );

		if ( y >= settings.height )
			break;

		if ( settings.rows_done )
			__atomic_fetch_add ( settings.rows_done, 1, __ATOMIC_RELAXED );

		for ( int32_t x = 0; x < settings.width; x++ ) {

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( settings.width ) + static_cast < size_t > ( x );

			if ( x < low_x || x >= high_x || y < low_y || y >= high_y ) {

				for ( int32_t k = 0; k < 3; k++ ) {

					buffers.color [ at * 3 + static_cast < size_t > ( k ) ] = settings.background [ k ];
					buffers.albedo [ at * 3 + static_cast < size_t > ( k ) ] = settings.background [ k ];
					buffers.normal [ at * 3 + static_cast < size_t > ( k ) ] = 0.0f;

				}

				buffers.depth [ at ] = 0.0f;
				buffers.ids [ at ] = -1;
				buffers.alpha [ at ] = settings.transparent ? 0.0f : 1.0f;

				for ( int32_t k = 0; k < 3; k++ )
					buffers.facets [ at * 3 + static_cast < size_t > ( k ) ] = 0.0f;

				continue;

			}

			base::random random;
			uint64_t key = settings.seed * 0x9E3779B97F4A7C15ull + static_cast < uint64_t > ( y ) * 0x100000001B3ull + static_cast < uint64_t > ( x ) * 0xC2B2AE3D27D4EB4Full;

			random.seed ( key ^ ( key >> 29 ) );

			float color [ 3 ] = { };
			float albedo [ 3 ] = { };
			float normal [ 3 ] = { };
			float depth = 0.0f;
			int32_t first_id = -1;
			float coverage = 0.0f;
			float first_facet [ 3 ] = { };
			double sum = 0.0;
			double squares = 0.0;
			int32_t taken = 0;

			for ( int32_t s = 0; s < samples; s++ ) {

				trace_ray ray;
				trace_sample_out sample;
				float jx = ( static_cast < float > ( s % 4 ) + random.unit ( ) ) * 0.25f;
				float jy = ( static_cast < float > ( ( s / 4 ) % 4 ) + random.unit ( ) ) * 0.25f;

				camera_ray ( *job.camera, settings, static_cast < float > ( x ) + jx, static_cast < float > ( y ) + jy, random, ray );
				trace_path ( *job.scene, settings, ray, random, sample );

				for ( int32_t k = 0; k < 3; k++ ) {

					color [ k ] += math::finite ( sample.radiance [ k ] ) ? sample.radiance [ k ] : 0.0f;
					albedo [ k ] += sample.albedo [ k ];
					normal [ k ] += sample.normal [ k ];

				}

				depth += sample.depth;
				coverage += sample.alpha;

				if ( s == 0 ) {

					first_id = sample.material;

					for ( int32_t k = 0; k < 3; k++ )
						first_facet [ k ] = sample.facet [ k ];

				}

				taken++;

				double light = static_cast < double > ( sample.radiance [ 0 ] * 0.2126f + sample.radiance [ 1 ] * 0.7152f + sample.radiance [ 2 ] * 0.0722f );

				if ( math::finite ( static_cast < float > ( light ) ) ) {

					sum += light;
					squares += light * light;

				}

				if ( settings.adaptive > 0.0f && taken >= settings.adaptive_least && taken % 8 == 0 ) {

					double mean = sum / taken;
					double variance = base::max ( squares / taken - mean * mean, 0.0 );
					double error = math::sqrt ( static_cast < float > ( variance / taken ) );

					if ( error / base::max ( mean, 0.002 ) < static_cast < double > ( settings.adaptive ) )
						break;

				}

			}

			float share = 1.0f / static_cast < float > ( base::max ( taken, 1 ) );

			for ( int32_t k = 0; k < 3; k++ ) {

				color [ k ] *= share;
				albedo [ k ] *= share;
				normal [ k ] *= share;

			}

			depth *= share;

			for ( int32_t k = 0; k < 3; k++ ) {

				buffers.color [ at * 3 + static_cast < size_t > ( k ) ] = math::finite ( color [ k ] ) ? color [ k ] : 0.0f;
				buffers.albedo [ at * 3 + static_cast < size_t > ( k ) ] = albedo [ k ];
				buffers.normal [ at * 3 + static_cast < size_t > ( k ) ] = normal [ k ];

			}

			buffers.depth [ at ] = depth;
			buffers.ids [ at ] = first_id;
			buffers.alpha [ at ] = coverage * share;

			for ( int32_t k = 0; k < 3; k++ )
				buffers.facets [ at * 3 + static_cast < size_t > ( k ) ] = first_facet [ k ];

		}

	}

}

bool render::trace_image ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, trace_buffers& buffers ) {

	if ( settings.width < 1 || settings.height < 1 )
		return false;

	size_t pixels = static_cast < size_t > ( settings.width ) * static_cast < size_t > ( settings.height );

	buffers.width = settings.width;
	buffers.height = settings.height;
	buffers.color.resize ( pixels * 3 );
	buffers.albedo.resize ( pixels * 3 );
	buffers.normal.resize ( pixels * 3 );
	buffers.depth.resize ( pixels );
	buffers.ids.resize ( pixels );
	buffers.facets.resize ( pixels * 3 );
	buffers.alpha.resize ( pixels );

	trace_job job;

	job.scene = &scene;
	job.settings = &settings;
	job.camera = &camera;
	job.buffers = &buffers;

	int32_t count = settings.threads > 0 ? settings.threads : platform::processors ( );

	count = base::clamp ( count, 1, trace_thread_limit );

	void* handles [ trace_thread_limit ] = { };
	int32_t started = 0;

	for ( int32_t i = 1; i < count; i++ ) {

		void* handle = platform::start_thread ( trace_worker, &job );

		if ( handle )
			handles [ started++ ] = handle;

	}

	trace_rows ( job );
	platform::join_threads ( handles, started );

	if ( settings.stop && *settings.stop )
		return false;

	if ( settings.denoise )
		denoise_trace ( buffers );

	return true;

}

void render::denoise_trace ( trace_buffers& buffers ) {

	int32_t width = buffers.width;
	int32_t height = buffers.height;
	size_t pixels = static_cast < size_t > ( width ) * static_cast < size_t > ( height );
	base::list < float > light;
	base::list < float > next;
	const float kernel [ 3 ] = { 3.0f / 8.0f, 1.0f / 4.0f, 1.0f / 16.0f };

	light.resize ( pixels * 3 );
	next.resize ( pixels * 3 );

	for ( size_t i = 0; i < pixels * 3; i++ )
		light [ i ] = buffers.color [ i ] / ( buffers.albedo [ i ] + 0.02f );

	for ( int32_t pass = 0; pass < trace_denoise_passes; pass++ ) {

		int32_t step = 1 << pass;
		float light_sigma = 0.35f / static_cast < float > ( 1 << ( pass > 2 ? 2 : pass ) );

		for ( int32_t y = 0; y < height; y++ ) {

			for ( int32_t x = 0; x < width; x++ ) {

				size_t center = static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x );
				const float* n0 = buffers.normal.data ( ) + center * 3;
				const float* a0 = buffers.albedo.data ( ) + center * 3;
				const float* l0 = light.data ( ) + center * 3;
				float d0 = buffers.depth [ center ];
				float lum0 = lobe_luminance ( l0 );
				float sum [ 3 ] = { };
				float total = 0.0f;

				for ( int32_t dy = -2; dy <= 2; dy++ ) {

					int32_t sy = y + dy * step;

					if ( sy < 0 || sy >= height )
						continue;

					for ( int32_t dx = -2; dx <= 2; dx++ ) {

						int32_t sx = x + dx * step;

						if ( sx < 0 || sx >= width )
							continue;

						size_t other = static_cast < size_t > ( sy ) * static_cast < size_t > ( width ) + static_cast < size_t > ( sx );
						const float* n1 = buffers.normal.data ( ) + other * 3;
						const float* a1 = buffers.albedo.data ( ) + other * 3;
						const float* l1 = light.data ( ) + other * 3;
						float facing = base::max ( n0 [ 0 ] * n1 [ 0 ] + n0 [ 1 ] * n1 [ 1 ] + n0 [ 2 ] * n1 [ 2 ], 0.0f );
						float normal_weight = math::pow ( facing, 32.0f );
						float albedo_gap = math::abs ( a0 [ 0 ] - a1 [ 0 ] ) + math::abs ( a0 [ 1 ] - a1 [ 1 ] ) + math::abs ( a0 [ 2 ] - a1 [ 2 ] );
						float depth_gap = math::abs ( d0 - buffers.depth [ other ] ) / ( 0.01f * d0 * static_cast < float > ( step ) + 1e-3f );
						float light_gap = pass == 0 ? math::abs ( lum0 - lobe_luminance ( l1 ) ) / ( light_sigma * ( lum0 + 0.05f ) + 0.5f ) : 0.0f;
						float weight = kernel [ dx < 0 ? -dx : dx ] * kernel [ dy < 0 ? -dy : dy ] * normal_weight * math::exp ( -albedo_gap * 20.0f - depth_gap - light_gap );

						if ( dx == 0 && dy == 0 )
							weight = kernel [ 0 ] * kernel [ 0 ];

						for ( int32_t k = 0; k < 3; k++ )
							sum [ k ] += l1 [ k ] * weight;

						total += weight;

					}

				}

				for ( int32_t k = 0; k < 3; k++ )
					next [ center * 3 + static_cast < size_t > ( k ) ] = total > 0.0f ? sum [ k ] / total : l0 [ k ];

			}

		}

		light.swap ( next );

	}

	for ( size_t i = 0; i < pixels * 3; i++ )
		buffers.color [ i ] = light [ i ] * ( buffers.albedo [ i ] + 0.02f );

}

float render::aces_curve ( float value ) {

	value = base::max ( value, 0.0f );

	return math::saturate ( ( value * ( 2.51f * value + 0.03f ) ) / ( value * ( 2.43f * value + 0.59f ) + 0.14f ) );

}

void render::tonemap_trace ( const trace_buffers& buffers, float exposure, base::list < uint8_t >& bgra ) {

	size_t pixels = static_cast < size_t > ( buffers.width ) * static_cast < size_t > ( buffers.height );
	base::random noise;
	float half_w = static_cast < float > ( buffers.width ) * 0.5f;
	float half_h = static_cast < float > ( buffers.height ) * 0.5f;
	float corner = half_w * half_w + half_h * half_h;

	noise.seed ( 0x5EED );
	bgra.resize ( pixels * 4 );

	for ( size_t i = 0; i < pixels; i++ ) {

		float dx = static_cast < float > ( static_cast < int32_t > ( i % static_cast < size_t > ( buffers.width ) ) ) - half_w;
		float dy = static_cast < float > ( static_cast < int32_t > ( i / static_cast < size_t > ( buffers.width ) ) ) - half_h;
		float vignette = 1.0f - trace_vignette * ( dx * dx + dy * dy ) / corner;
		float dither = ( noise.unit ( ) + noise.unit ( ) - 1.0f ) / 255.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float mapped = linear_to_srgb ( aces_curve ( buffers.color [ i * 3 + static_cast < size_t > ( k ) ] * exposure * vignette ) ) + dither;

			bgra [ i * 4 + static_cast < size_t > ( 2 - k ) ] = static_cast < uint8_t > ( base::clamp ( math::round_int ( mapped * 255.0f ), 0, 255 ) );

		}

		bgra [ i * 4 + 3 ] = 255;

	}

}

bool render::render_trace ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, base::list < uint8_t >& bgra ) {

	trace_buffers buffers;

	if ( !trace_image ( scene, settings, camera, buffers ) )
		return false;

	tonemap_trace ( buffers, settings.exposure, bgra );

	return true;

}