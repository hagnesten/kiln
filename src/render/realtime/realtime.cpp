#include "render/realtime/realtime.h"
#include "render/trace/light_paths/light_paths.h"
#include "platform/threads/threads.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

uint32_t render::realtime_worker ( void* argument ) {

	realtime_rows ( *static_cast < realtime_job* > ( argument ) );

	return 0;

}

bool render::realtime_project ( const trace_camera& camera, const trace_settings& settings, const float* point, float& x, float& y, float& distance ) {

	math::vec3 eye ( camera.eye [ 0 ], camera.eye [ 1 ], camera.eye [ 2 ] );
	math::vec3 aim ( camera.target [ 0 ], camera.target [ 1 ], camera.target [ 2 ] );
	math::vec3 forward = math::normalize ( aim - eye );
	math::vec3 right = math::normalize ( math::cross ( forward, math::vec3 ( camera.up [ 0 ], camera.up [ 1 ], camera.up [ 2 ] ) ) );
	math::vec3 up = math::cross ( right, forward );
	math::vec3 toward ( point [ 0 ] - eye.x, point [ 1 ] - eye.y, point [ 2 ] - eye.z );
	float depth = math::dot ( toward, forward );
	float sine = 0.0f;
	float cosine = 1.0f;

	if ( depth <= 1e-4f )
		return false;

	math::sin_cos ( camera.field * 0.5f, sine, cosine );

	float half = sine / base::max ( cosine, 1e-4f );
	float aspect = static_cast < float > ( settings.width ) / static_cast < float > ( base::max ( settings.height, 1 ) );
	float px = math::dot ( toward, right ) / depth;
	float py = math::dot ( toward, up ) / depth;

	x = ( px / ( half * aspect ) + 1.0f ) * 0.5f * static_cast < float > ( settings.width );
	y = ( 1.0f - py / half ) * 0.5f * static_cast < float > ( settings.height );
	distance = math::sqrt ( math::dot ( toward, toward ) );

	return x >= 0.0f && y >= 0.0f && x < static_cast < float > ( settings.width ) && y < static_cast < float > ( settings.height );

}

void render::realtime_probe_light ( const realtime_probes& probes, const float* point, const float* normal, float* out ) {

	float cell [ 3 ];
	int32_t base_at [ 3 ];
	float blend [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		float span = base::max ( probes.high [ k ] - probes.low [ k ], 1e-4f );

		cell [ k ] = base::clamp ( ( point [ k ] - probes.low [ k ] ) / span, 0.0f, 1.0f ) * static_cast < float > ( probes.size [ k ] - 1 );
		base_at [ k ] = base::clamp ( static_cast < int32_t > ( cell [ k ] ), 0, base::max ( probes.size [ k ] - 2, 0 ) );
		blend [ k ] = base::clamp ( cell [ k ] - static_cast < float > ( base_at [ k ] ), 0.0f, 1.0f );
		out [ k ] = 0.0f;

	}

	for ( int32_t corner = 0; corner < 8; corner++ ) {

		int32_t at [ 3 ];
		float weight = 1.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t step = ( corner >> k ) & 1;

			at [ k ] = base::min ( base_at [ k ] + step, probes.size [ k ] - 1 );
			weight *= step ? blend [ k ] : 1.0f - blend [ k ];

		}

		if ( weight <= 0.0f )
			continue;

		const float* c = probes.light.data ( ) + static_cast < size_t > ( ( at [ 2 ] * probes.size [ 1 ] + at [ 1 ] ) * probes.size [ 0 ] + at [ 0 ] ) * 12;

		for ( int32_t k = 0; k < 3; k++ ) {

			float value = 0.282095f * c [ k ] + 0.325735f * ( c [ 3 + k ] * normal [ 1 ] + c [ 6 + k ] * normal [ 2 ] + c [ 9 + k ] * normal [ 0 ] );

			out [ k ] += base::max ( value, 0.0f ) * weight;

		}

	}

}

void render::realtime_bake_probes ( const trace_scene& scene, const trace_settings& settings, const realtime_settings& look, uint64_t key, realtime_probes& probes ) {

	float low [ 3 ];
	float high [ 3 ];
	int32_t grid = base::clamp ( look.probe_grid, 2, realtime_probe_limit );
	int32_t rays = base::clamp ( look.probe_rays, 8, 512 );
	base::random random;

	trace_bounds ( scene, low, high );
	random.seed ( 0x51ED270B1F2Dull );

	for ( int32_t k = 0; k < 3; k++ ) {

		float pad = base::max ( ( high [ k ] - low [ k ] ) * 0.08f, 1.0f );

		probes.low [ k ] = low [ k ] - pad;
		probes.high [ k ] = high [ k ] + pad;
		probes.size [ k ] = grid;

	}

	probes.light.fill ( static_cast < size_t > ( grid ) * static_cast < size_t > ( grid ) * static_cast < size_t > ( grid ) * 12, 0.0f );
	probes.key = key;

	for ( int32_t z = 0; z < grid; z++ )
		for ( int32_t y = 0; y < grid; y++ )
			for ( int32_t x = 0; x < grid; x++ ) {

				float* c = probes.light.data ( ) + static_cast < size_t > ( ( z * grid + y ) * grid + x ) * 12;
				const int32_t at [ 3 ] = { x, y, z };
				trace_ray ray;

				for ( int32_t k = 0; k < 3; k++ )
					ray.origin [ k ] = probes.low [ k ] + ( probes.high [ k ] - probes.low [ k ] ) * static_cast < float > ( at [ k ] ) / static_cast < float > ( grid - 1 );

				for ( int32_t r = 0; r < rays; r++ ) {

					float height = 1.0f - 2.0f * ( static_cast < float > ( r ) + random.unit ( ) ) / static_cast < float > ( rays );
					float ring = math::sqrt ( base::max ( 1.0f - height * height, 0.0f ) );
					float sine = 0.0f;
					float cosine = 1.0f;
					float seen [ 3 ] = { };
					trace_surface surface;

					math::sin_cos ( 6.28318531f * random.unit ( ), sine, cosine );
					ray.direction [ 0 ] = ring * cosine;
					ray.direction [ 1 ] = ring * sine;
					ray.direction [ 2 ] = height;
					ray.limit = trace_far;
					prepare_ray ( ray );

					if ( surface_at ( scene, settings, ray, surface ) ) {

						float back [ 3 ] = { -ray.direction [ 0 ], -ray.direction [ 1 ], -ray.direction [ 2 ] };
						float lit [ 3 ];
						float sky [ 3 ];

						direct_light ( scene, surface, back, random, lit );
						environment ( settings, surface.normal, sky );

						for ( int32_t k = 0; k < 3; k++ )
							seen [ k ] = surface.emission [ k ] + lit [ k ] + surface.albedo [ k ] * sky [ k ] * 0.5f;

					} else
						environment ( settings, ray.direction, seen );

					for ( int32_t k = 0; k < 3; k++ ) {

						float value = math::finite ( seen [ k ] ) ? base::min ( seen [ k ], 50.0f ) : 0.0f;

						c [ k ] += value * 0.282095f;
						c [ 3 + k ] += value * 0.488603f * ray.direction [ 1 ];
						c [ 6 + k ] += value * 0.488603f * ray.direction [ 2 ];
						c [ 9 + k ] += value * 0.488603f * ray.direction [ 0 ];

					}

				}

				for ( int32_t i = 0; i < 12; i++ )
					c [ i ] *= 12.5663706f / static_cast < float > ( rays );

			}

}

void render::realtime_rows ( realtime_job& job ) {

	const trace_settings& settings = *job.settings;
	const trace_scene& scene = *job.scene;
	const realtime_settings& look = *job.look;
	trace_buffers& buffers = *job.buffers;
	realtime_frame& frame = *job.frame;
	int32_t width = settings.width;
	int32_t height = settings.height;

	for ( ;; ) {

		if ( settings.stop && *settings.stop )
			break;

		long y = __atomic_fetch_add ( &job.next_row, 1, __ATOMIC_RELAXED );

		if ( y >= height )
			break;

		if ( settings.rows_done && job.pass == 0 )
			__atomic_fetch_add ( settings.rows_done, 1, __ATOMIC_RELAXED );

		for ( int32_t x = 0; x < width; x++ ) {

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x );
			base::random random;
			uint64_t key = settings.seed * 0x9E3779B97F4A7C15ull + static_cast < uint64_t > ( y ) * 0x100000001B3ull + static_cast < uint64_t > ( x ) * 0xC2B2AE3D27D4EB4Full + static_cast < uint64_t > ( job.pass ) * 0x7F4A7C15ull;

			random.seed ( key ^ ( key >> 29 ) );

			if ( job.pass == 0 ) {

				trace_ray ray;
				trace_surface surface;

				camera_ray ( *job.camera, settings, static_cast < float > ( x ) + random.unit ( ), static_cast < float > ( y ) + random.unit ( ), random, ray );

				if ( !surface_at ( scene, settings, ray, surface ) ) {

					float sky [ 3 ] = { settings.background [ 0 ], settings.background [ 1 ], settings.background [ 2 ] };

					if ( settings.sky_shown )
						environment ( settings, ray.direction, sky );

					for ( int32_t k = 0; k < 3; k++ ) {

						buffers.color [ at * 3 + static_cast < size_t > ( k ) ] = sky [ k ];
						buffers.albedo [ at * 3 + static_cast < size_t > ( k ) ] = sky [ k ];
						buffers.normal [ at * 3 + static_cast < size_t > ( k ) ] = 0.0f;
						buffers.facets [ at * 3 + static_cast < size_t > ( k ) ] = 0.0f;

					}

					buffers.depth [ at ] = 0.0f;
					buffers.ids [ at ] = -1;
					buffers.alpha [ at ] = settings.transparent ? 0.0f : 1.0f;
					frame.hit [ at ] = 0;

					continue;

				}

				float wo [ 3 ] = { -ray.direction [ 0 ], -ray.direction [ 1 ], -ray.direction [ 2 ] };
				float direct [ 3 ] = { };
				float ambient [ 3 ];
				float span [ 3 ] = { surface.point [ 0 ] - ray.origin [ 0 ], surface.point [ 1 ] - ray.origin [ 1 ], surface.point [ 2 ] - ray.origin [ 2 ] };
				int32_t samples = look.shadows ? base::clamp ( look.shadow_samples, 1, 16 ) : 1;

				for ( int32_t s = 0; s < samples; s++ )
					for ( const trace_light& light : scene.lights ) {

						float wi [ 3 ];
						float distance = 0.0f;
						float incoming [ 3 ];
						float value [ 3 ];
						float pdf = 0.0f;

						if ( !light_reaches ( scene, light, surface.material ) || !light_sample ( light, surface.point, random, wi, distance, incoming ) )
							continue;

						evaluate_bsdf ( surface, wo, wi, value, pdf );

						if ( value [ 0 ] + value [ 1 ] + value [ 2 ] <= 0.0f )
							continue;

						if ( look.shadows ) {

							trace_ray shadow;

							for ( int32_t k = 0; k < 3; k++ ) {

								shadow.origin [ k ] = surface.point [ k ] + surface.geometric [ k ] * trace_offset;
								shadow.direction [ k ] = wi [ k ];

							}

							shadow.limit = distance - trace_offset * 2.0f;
							prepare_ray ( shadow );

							if ( trace_any ( scene, shadow ) )
								continue;

						}

						for ( int32_t k = 0; k < 3; k++ )
							direct [ k ] += incoming [ k ] * value [ k ] / static_cast < float > ( samples );

					}

				if ( look.probes && !job.probes->light.empty ( ) )
					realtime_probe_light ( *job.probes, surface.point, surface.normal, ambient );
				else
					environment ( settings, surface.normal, ambient );

				for ( int32_t k = 0; k < 3; k++ ) {

					size_t slot = at * 3 + static_cast < size_t > ( k );
					float lit = direct [ k ] + surface.emission [ k ];

					frame.point [ slot ] = surface.point [ k ];
					frame.direct [ slot ] = math::finite ( lit ) ? base::min ( lit, trace_firefly ) : 0.0f;
					frame.ambient [ slot ] = ambient [ k ] * surface.albedo [ k ] * ( 1.0f - surface.metallic );
					buffers.albedo [ slot ] = surface.albedo [ k ];
					buffers.normal [ slot ] = surface.normal [ k ];
					buffers.facets [ slot ] = surface.geometric [ k ];

				}

				frame.surface [ at * 2 ] = surface.roughness;
				frame.surface [ at * 2 + 1 ] = surface.metallic;
				frame.hit [ at ] = 1;
				buffers.depth [ at ] = math::sqrt ( span [ 0 ] * span [ 0 ] + span [ 1 ] * span [ 1 ] + span [ 2 ] * span [ 2 ] );
				buffers.ids [ at ] = surface.material;
				buffers.alpha [ at ] = 1.0f;

				continue;

			}

			if ( !frame.hit [ at ] )
				continue;

			const float* point = frame.point.data ( ) + at * 3;
			const float* normal = buffers.normal.data ( ) + at * 3;
			const float* albedo = buffers.albedo.data ( ) + at * 3;
			float roughness = frame.surface [ at * 2 ];
			float metallic = frame.surface [ at * 2 + 1 ];
			float eye_way [ 3 ] = { job.camera->eye [ 0 ] - point [ 0 ], job.camera->eye [ 1 ] - point [ 1 ], job.camera->eye [ 2 ] - point [ 2 ] };
			float away = math::sqrt ( eye_way [ 0 ] * eye_way [ 0 ] + eye_way [ 1 ] * eye_way [ 1 ] + eye_way [ 2 ] * eye_way [ 2 ] );
			float open = 1.0f;

			for ( float& each : eye_way )
				each /= base::max ( away, 1e-6f );

			if ( look.occlusion ) {

				float radius = look.occlusion_radius > 0.0f ? look.occlusion_radius : job.reach * 0.05f;
				float tangent [ 3 ];
				float bitangent [ 3 ];
				int32_t blocked = 0;

				bsdf_frame ( normal, tangent, bitangent );

				for ( int32_t tap = 0; tap < realtime_occlusion_taps; tap++ ) {

					float u = random.unit ( );
					float ring = math::sqrt ( u );
					float lift = math::sqrt ( base::max ( 1.0f - u, 0.0f ) );
					float sine = 0.0f;
					float cosine = 1.0f;
					float length = radius * ( 0.15f + 0.85f * random.unit ( ) );
					float probe [ 3 ];
					float sx = 0.0f;
					float sy = 0.0f;
					float distance = 0.0f;

					math::sin_cos ( 6.28318531f * random.unit ( ), sine, cosine );

					for ( int32_t k = 0; k < 3; k++ )
						probe [ k ] = point [ k ] + normal [ k ] * radius * 0.04f + ( tangent [ k ] * ring * cosine + bitangent [ k ] * ring * sine + normal [ k ] * lift ) * length;

					if ( !realtime_project ( *job.camera, settings, probe, sx, sy, distance ) )
						continue;

					size_t seen = static_cast < size_t > ( sy ) * static_cast < size_t > ( width ) + static_cast < size_t > ( sx );

					if ( frame.hit [ seen ] && buffers.depth [ seen ] < distance - radius * 0.03f && distance - buffers.depth [ seen ] < radius * 1.5f )
						blocked++;

				}

				open = 1.0f - base::clamp ( look.occlusion_strength, 0.0f, 2.0f ) * static_cast < float > ( blocked ) / static_cast < float > ( realtime_occlusion_taps );
				open = base::clamp ( open, 0.0f, 1.0f );

			}

			float facing = base::clamp ( normal [ 0 ] * eye_way [ 0 ] + normal [ 1 ] * eye_way [ 1 ] + normal [ 2 ] * eye_way [ 2 ], 0.0f, 1.0f );
			float edge = math::pow ( 1.0f - facing, 5.0f );
			float gloss = ( 1.0f - roughness ) * ( 1.0f - roughness );
			float mirror [ 3 ] = { };
			float weight [ 3 ];
			float most = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				float base_shine = 0.04f + ( albedo [ k ] - 0.04f ) * metallic;

				weight [ k ] = ( base_shine + ( 1.0f - base_shine ) * edge ) * gloss;
				most = base::max ( most, weight [ k ] );

			}

			if ( look.reflections && most > 0.02f ) {

				float bounce [ 3 ];
				float step = job.reach * 0.012f;
				float along = step * ( 0.35f + random.unit ( ) );
				bool found = false;
				bool sharp = roughness <= realtime_reflection_roughness;

				for ( int32_t k = 0; k < 3; k++ )
					bounce [ k ] = 2.0f * facing * normal [ k ] - eye_way [ k ];

				for ( int32_t i = 0; sharp && i < realtime_reflection_steps && !found; i++ ) {

					float probe [ 3 ];
					float sx = 0.0f;
					float sy = 0.0f;
					float distance = 0.0f;

					for ( int32_t k = 0; k < 3; k++ )
						probe [ k ] = point [ k ] + normal [ k ] * step * 0.5f + bounce [ k ] * along;

					if ( !realtime_project ( *job.camera, settings, probe, sx, sy, distance ) )
						break;

					size_t seen = static_cast < size_t > ( sy ) * static_cast < size_t > ( width ) + static_cast < size_t > ( sx );

					if ( frame.hit [ seen ] && seen != at && buffers.depth [ seen ] < distance && distance - buffers.depth [ seen ] < step * 2.5f + along * 0.08f ) {

						for ( int32_t k = 0; k < 3; k++ )
							mirror [ k ] = frame.direct [ seen * 3 + static_cast < size_t > ( k ) ] + frame.ambient [ seen * 3 + static_cast < size_t > ( k ) ];

						found = true;

					}

					along += step;
					step *= 1.18f;

				}

				if ( !found ) {

					environment ( settings, bounce, mirror );

					for ( float& each : mirror )
						each *= open;

				}

			}

			for ( int32_t k = 0; k < 3; k++ ) {

				size_t slot = at * 3 + static_cast < size_t > ( k );
				float value = frame.direct [ slot ] + frame.ambient [ slot ] * open + mirror [ k ] * weight [ k ];

				buffers.color [ slot ] = math::finite ( value ) ? value : 0.0f;

			}

		}

	}

}

void render::realtime_run ( realtime_job& job, int32_t pass ) {

	int32_t count = job.settings->threads > 0 ? job.settings->threads : platform::processors ( );
	void* handles [ trace_thread_limit ] = { };
	int32_t started = 0;

	count = base::clamp ( count, 1, trace_thread_limit );
	job.pass = pass;
	job.next_row = 0;

	for ( int32_t i = 1; i < count; i++ ) {

		void* handle = platform::start_thread ( realtime_worker, &job );

		if ( handle )
			handles [ started++ ] = handle;

	}

	realtime_rows ( job );
	platform::join_threads ( handles, started );

}

void render::realtime_bloom ( trace_buffers& buffers, const realtime_settings& look ) {

	base::list < float > levels [ realtime_bloom_levels ];
	int32_t widths [ realtime_bloom_levels ];
	int32_t heights [ realtime_bloom_levels ];
	int32_t width = buffers.width;
	int32_t height = buffers.height;
	int32_t made = 0;

	for ( int32_t level = 0; level < realtime_bloom_levels; level++ ) {

		int32_t from_w = level == 0 ? width : widths [ level - 1 ];
		int32_t from_h = level == 0 ? height : heights [ level - 1 ];
		const float* from = level == 0 ? buffers.color.data ( ) : levels [ level - 1 ].data ( );

		if ( from_w < 4 || from_h < 4 )
			break;

		widths [ level ] = from_w / 2;
		heights [ level ] = from_h / 2;
		levels [ level ].fill ( static_cast < size_t > ( widths [ level ] ) * static_cast < size_t > ( heights [ level ] ) * 3, 0.0f );

		for ( int32_t y = 0; y < heights [ level ]; y++ )
			for ( int32_t x = 0; x < widths [ level ]; x++ )
				for ( int32_t k = 0; k < 3; k++ ) {

					float sum = 0.0f;

					for ( int32_t tap = 0; tap < 4; tap++ ) {

						float value = from [ ( static_cast < size_t > ( y * 2 + tap / 2 ) * static_cast < size_t > ( from_w ) + static_cast < size_t > ( x * 2 + tap % 2 ) ) * 3 + static_cast < size_t > ( k ) ];

						sum += level == 0 ? base::max ( base::min ( value, 40.0f ) - look.bloom_threshold, 0.0f ) : value;

					}

					levels [ level ] [ ( static_cast < size_t > ( y ) * static_cast < size_t > ( widths [ level ] ) + static_cast < size_t > ( x ) ) * 3 + static_cast < size_t > ( k ) ] = sum * 0.25f;

				}

		base::list < float > held = levels [ level ];

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			const base::list < float >& source = pass == 0 ? levels [ level ] : held;
			base::list < float >& target = pass == 0 ? held : levels [ level ];

			for ( int32_t y = 0; y < heights [ level ]; y++ )
				for ( int32_t x = 0; x < widths [ level ]; x++ )
					for ( int32_t k = 0; k < 3; k++ ) {

						int32_t before = pass == 0 ? base::max ( x - 1, 0 ) : base::max ( y - 1, 0 );
						int32_t after = pass == 0 ? base::min ( x + 1, widths [ level ] - 1 ) : base::min ( y + 1, heights [ level ] - 1 );
						size_t a = pass == 0 ? static_cast < size_t > ( y ) * static_cast < size_t > ( widths [ level ] ) + static_cast < size_t > ( before ) : static_cast < size_t > ( before ) * static_cast < size_t > ( widths [ level ] ) + static_cast < size_t > ( x );
						size_t b = static_cast < size_t > ( y ) * static_cast < size_t > ( widths [ level ] ) + static_cast < size_t > ( x );
						size_t c = pass == 0 ? static_cast < size_t > ( y ) * static_cast < size_t > ( widths [ level ] ) + static_cast < size_t > ( after ) : static_cast < size_t > ( after ) * static_cast < size_t > ( widths [ level ] ) + static_cast < size_t > ( x );

						target [ b * 3 + static_cast < size_t > ( k ) ] = source [ a * 3 + static_cast < size_t > ( k ) ] * 0.25f + source [ b * 3 + static_cast < size_t > ( k ) ] * 0.5f + source [ c * 3 + static_cast < size_t > ( k ) ] * 0.25f;

					}

		}

		made = level + 1;

	}

	if ( made == 0 )
		return;

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ )
			for ( int32_t level = 0; level < made; level++ ) {

				float fx = ( static_cast < float > ( x ) + 0.5f ) * static_cast < float > ( widths [ level ] ) / static_cast < float > ( width ) - 0.5f;
				float fy = ( static_cast < float > ( y ) + 0.5f ) * static_cast < float > ( heights [ level ] ) / static_cast < float > ( height ) - 0.5f;
				int32_t x0 = base::clamp ( static_cast < int32_t > ( math::floor ( fx ) ), 0, widths [ level ] - 1 );
				int32_t y0 = base::clamp ( static_cast < int32_t > ( math::floor ( fy ) ), 0, heights [ level ] - 1 );
				int32_t x1 = base::min ( x0 + 1, widths [ level ] - 1 );
				int32_t y1 = base::min ( y0 + 1, heights [ level ] - 1 );
				float tx = base::clamp ( fx - static_cast < float > ( x0 ), 0.0f, 1.0f );
				float ty = base::clamp ( fy - static_cast < float > ( y0 ), 0.0f, 1.0f );
				const float* data = levels [ level ].data ( );
				size_t row0 = static_cast < size_t > ( y0 ) * static_cast < size_t > ( widths [ level ] );
				size_t row1 = static_cast < size_t > ( y1 ) * static_cast < size_t > ( widths [ level ] );

				for ( int32_t k = 0; k < 3; k++ ) {

					float top = data [ ( row0 + static_cast < size_t > ( x0 ) ) * 3 + static_cast < size_t > ( k ) ] * ( 1.0f - tx ) + data [ ( row0 + static_cast < size_t > ( x1 ) ) * 3 + static_cast < size_t > ( k ) ] * tx;
					float bottom = data [ ( row1 + static_cast < size_t > ( x0 ) ) * 3 + static_cast < size_t > ( k ) ] * ( 1.0f - tx ) + data [ ( row1 + static_cast < size_t > ( x1 ) ) * 3 + static_cast < size_t > ( k ) ] * tx;

					buffers.color [ ( static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 3 + static_cast < size_t > ( k ) ] += ( top * ( 1.0f - ty ) + bottom * ty ) * look.bloom_strength / static_cast < float > ( made );

				}

			}

}

bool render::realtime_image ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, const realtime_settings& look, realtime_probes& probes, uint64_t scene_key, trace_buffers& buffers ) {

	if ( settings.width < 1 || settings.height < 1 )
		return false;

	size_t pixels = static_cast < size_t > ( settings.width ) * static_cast < size_t > ( settings.height );
	realtime_frame frame;
	realtime_job job;
	float low [ 3 ];
	float high [ 3 ];

	buffers.width = settings.width;
	buffers.height = settings.height;
	buffers.color.resize ( pixels * 3 );
	buffers.albedo.resize ( pixels * 3 );
	buffers.normal.resize ( pixels * 3 );
	buffers.depth.resize ( pixels );
	buffers.ids.resize ( pixels );
	buffers.facets.resize ( pixels * 3 );
	buffers.alpha.resize ( pixels );
	frame.point.resize ( pixels * 3 );
	frame.direct.resize ( pixels * 3 );
	frame.ambient.resize ( pixels * 3 );
	frame.surface.resize ( pixels * 2 );
	frame.hit.resize ( pixels );

	if ( look.probes && ( probes.key != scene_key || probes.light.empty ( ) ) )
		realtime_bake_probes ( scene, settings, look, scene_key, probes );

	trace_bounds ( scene, low, high );
	job.scene = &scene;
	job.settings = &settings;
	job.camera = &camera;
	job.look = &look;
	job.probes = &probes;
	job.buffers = &buffers;
	job.frame = &frame;
	job.reach = base::max ( math::sqrt ( ( high [ 0 ] - low [ 0 ] ) * ( high [ 0 ] - low [ 0 ] ) + ( high [ 1 ] - low [ 1 ] ) * ( high [ 1 ] - low [ 1 ] ) + ( high [ 2 ] - low [ 2 ] ) * ( high [ 2 ] - low [ 2 ] ) ), 1.0f );
	realtime_run ( job, 0 );

	if ( settings.stop && *settings.stop )
		return false;

	realtime_run ( job, 1 );

	if ( settings.stop && *settings.stop )
		return false;

	if ( look.bloom )
		realtime_bloom ( buffers, look );

	return true;

}