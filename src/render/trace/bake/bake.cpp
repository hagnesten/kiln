#include "render/trace/bake/bake.h"
#include "render/trace/bvh/bvh.h"
#include "platform/parallel/parallel.h"
#include "base/random/random.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void render::bake_rasterize ( const bake_low& low, int32_t size, base::list < bake_texel >& out ) {

	out.clear ( );
	out.resize ( static_cast < size_t > ( size ) * static_cast < size_t > ( size ) );

	for ( bake_texel& texel : out )
		texel = bake_texel ( );

	for ( int32_t t = 0; t + 2 < low.index_count; t += 3 ) {

		const float* a = low.uvs + static_cast < size_t > ( low.indices [ t ] ) * 2;
		const float* b = low.uvs + static_cast < size_t > ( low.indices [ t + 1 ] ) * 2;
		const float* c = low.uvs + static_cast < size_t > ( low.indices [ t + 2 ] ) * 2;
		float ax = a [ 0 ] * static_cast < float > ( size );
		float ay = a [ 1 ] * static_cast < float > ( size );
		float bx = b [ 0 ] * static_cast < float > ( size );
		float by = b [ 1 ] * static_cast < float > ( size );
		float cx = c [ 0 ] * static_cast < float > ( size );
		float cy = c [ 1 ] * static_cast < float > ( size );
		float area = ( bx - ax ) * ( cy - ay ) - ( cx - ax ) * ( by - ay );

		if ( math::abs ( area ) < 1e-12f )
			continue;

		int32_t x0 = base::clamp ( static_cast < int32_t > ( math::floor ( base::min ( ax, base::min ( bx, cx ) ) ) ), 0, size - 1 );
		int32_t x1 = base::clamp ( static_cast < int32_t > ( math::ceil ( base::max ( ax, base::max ( bx, cx ) ) ) ), 0, size - 1 );
		int32_t y0 = base::clamp ( static_cast < int32_t > ( math::floor ( base::min ( ay, base::min ( by, cy ) ) ) ), 0, size - 1 );
		int32_t y1 = base::clamp ( static_cast < int32_t > ( math::ceil ( base::max ( ay, base::max ( by, cy ) ) ) ), 0, size - 1 );

		for ( int32_t y = y0; y <= y1; y++ )
			for ( int32_t x = x0; x <= x1; x++ ) {

				float px = static_cast < float > ( x ) + 0.5f;
				float py = static_cast < float > ( y ) + 0.5f;
				float w1 = ( ( px - ax ) * ( cy - ay ) - ( cx - ax ) * ( py - ay ) ) / area;
				float w2 = ( ( bx - ax ) * ( py - ay ) - ( px - ax ) * ( by - ay ) ) / area;
				float w0 = 1.0f - w1 - w2;
				const float edge = -1e-5f;

				if ( w0 < edge || w1 < edge || w2 < edge )
					continue;

				bake_texel& texel = out [ static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x ) ];

				texel.triangle = t / 3;
				texel.b1 = w1;
				texel.b2 = w2;

			}

	}

}

void render::bake_frame ( const bake_low& low, int32_t triangle, float b1, float b2, float* point, float* normal, float* tangent, float* bitangent ) {

	uint32_t corner [ 3 ] = { low.indices [ triangle * 3 ], low.indices [ triangle * 3 + 1 ], low.indices [ triangle * 3 + 2 ] };
	float w [ 3 ] = { 1.0f - b1 - b2, b1, b2 };
	const float* p [ 3 ];
	const float* uv [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		p [ k ] = low.positions + static_cast < size_t > ( corner [ k ] ) * 3;
		uv [ k ] = low.uvs + static_cast < size_t > ( corner [ k ] ) * 2;

	}

	float face [ 3 ];
	float e1 [ 3 ];
	float e2 [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		point [ k ] = p [ 0 ] [ k ] * w [ 0 ] + p [ 1 ] [ k ] * w [ 1 ] + p [ 2 ] [ k ] * w [ 2 ];
		e1 [ k ] = p [ 1 ] [ k ] - p [ 0 ] [ k ];
		e2 [ k ] = p [ 2 ] [ k ] - p [ 0 ] [ k ];

	}

	face [ 0 ] = e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ];
	face [ 1 ] = e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ];
	face [ 2 ] = e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ];

	for ( int32_t k = 0; k < 3; k++ )
		normal [ k ] = low.normals ? low.normals [ corner [ 0 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 0 ] + low.normals [ corner [ 1 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 1 ] + low.normals [ corner [ 2 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 2 ] : face [ k ];

	float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

	if ( !( length > 1e-12f ) ) {

		length = math::sqrt ( face [ 0 ] * face [ 0 ] + face [ 1 ] * face [ 1 ] + face [ 2 ] * face [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			normal [ k ] = length > 0.0f ? face [ k ] : ( k == 2 ? 1.0f : 0.0f );

		length = length > 0.0f ? length : 1.0f;

	}

	for ( int32_t k = 0; k < 3; k++ )
		normal [ k ] /= length;

	float du1 = uv [ 1 ] [ 0 ] - uv [ 0 ] [ 0 ];
	float dv1 = uv [ 1 ] [ 1 ] - uv [ 0 ] [ 1 ];
	float du2 = uv [ 2 ] [ 0 ] - uv [ 0 ] [ 0 ];
	float dv2 = uv [ 2 ] [ 1 ] - uv [ 0 ] [ 1 ];
	float determinant = du1 * dv2 - du2 * dv1;
	float r = math::abs ( determinant ) > 1e-20f ? 1.0f / determinant : 0.0f;
	float t [ 3 ];
	float b [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		t [ k ] = ( e1 [ k ] * dv2 - e2 [ k ] * dv1 ) * r;
		b [ k ] = ( e2 [ k ] * du1 - e1 [ k ] * du2 ) * r;

	}

	float along = t [ 0 ] * normal [ 0 ] + t [ 1 ] * normal [ 1 ] + t [ 2 ] * normal [ 2 ];

	for ( int32_t k = 0; k < 3; k++ )
		tangent [ k ] = t [ k ] - normal [ k ] * along;

	length = math::sqrt ( tangent [ 0 ] * tangent [ 0 ] + tangent [ 1 ] * tangent [ 1 ] + tangent [ 2 ] * tangent [ 2 ] );

	if ( !( length > 1e-12f ) ) {

		float helper [ 3 ] = { math::abs ( normal [ 0 ] ) < 0.9f ? 1.0f : 0.0f, math::abs ( normal [ 0 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f };
		float dot = helper [ 0 ] * normal [ 0 ] + helper [ 1 ] * normal [ 1 ];

		for ( int32_t k = 0; k < 3; k++ )
			tangent [ k ] = helper [ k ] - normal [ k ] * dot;

		length = math::sqrt ( tangent [ 0 ] * tangent [ 0 ] + tangent [ 1 ] * tangent [ 1 ] + tangent [ 2 ] * tangent [ 2 ] );

	}

	for ( int32_t k = 0; k < 3; k++ )
		tangent [ k ] /= length;

	bitangent [ 0 ] = normal [ 1 ] * tangent [ 2 ] - normal [ 2 ] * tangent [ 1 ];
	bitangent [ 1 ] = normal [ 2 ] * tangent [ 0 ] - normal [ 0 ] * tangent [ 2 ];
	bitangent [ 2 ] = normal [ 0 ] * tangent [ 1 ] - normal [ 1 ] * tangent [ 0 ];

	if ( bitangent [ 0 ] * b [ 0 ] + bitangent [ 1 ] * b [ 1 ] + bitangent [ 2 ] * b [ 2 ] < 0.0f )
		for ( int32_t k = 0; k < 3; k++ )
			bitangent [ k ] = -bitangent [ k ];

}

void render::bake_hit_normal ( const trace_scene& high, const trace_hit& hit, const float* fallback, float* out ) {

	int32_t t = hit.triangle;
	uint32_t corner [ 3 ] = { high.indices [ static_cast < size_t > ( t * 3 ) ], high.indices [ static_cast < size_t > ( t * 3 + 1 ) ], high.indices [ static_cast < size_t > ( t * 3 + 2 ) ] };
	float w [ 3 ] = { 1.0f - hit.u - hit.v, hit.u, hit.v };
	bool smooth = high.normals.count ( ) == high.positions.count ( );

	if ( smooth )
		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = high.normals [ corner [ 0 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 0 ] + high.normals [ corner [ 1 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 1 ] + high.normals [ corner [ 2 ] * 3 + static_cast < uint32_t > ( k ) ] * w [ 2 ];
	else {

		const float* p0 = high.positions.data ( ) + static_cast < size_t > ( corner [ 0 ] ) * 3;
		const float* p1 = high.positions.data ( ) + static_cast < size_t > ( corner [ 1 ] ) * 3;
		const float* p2 = high.positions.data ( ) + static_cast < size_t > ( corner [ 2 ] ) * 3;
		float e1 [ 3 ] = { p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] };
		float e2 [ 3 ] = { p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] };

		out [ 0 ] = e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ];
		out [ 1 ] = e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ];
		out [ 2 ] = e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ];

	}

	float length = math::sqrt ( out [ 0 ] * out [ 0 ] + out [ 1 ] * out [ 1 ] + out [ 2 ] * out [ 2 ] );

	if ( !( length > 1e-12f ) ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = fallback [ k ];

		return;

	}

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] /= length;

	if ( out [ 0 ] * fallback [ 0 ] + out [ 1 ] * fallback [ 1 ] + out [ 2 ] * fallback [ 2 ] < -0.2f && !smooth )
		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = -out [ k ];

}

void render::bake_dilate ( int32_t size, int32_t passes, base::list < uint8_t >& covered, base::list < uint8_t >& rgba ) {

	base::list < uint8_t > next_covered;
	base::list < uint8_t > next_rgba;

	for ( int32_t pass = 0; pass < passes; pass++ ) {

		next_covered = covered;
		next_rgba = rgba;

		bool grew = false;

		for ( int32_t y = 0; y < size; y++ )
			for ( int32_t x = 0; x < size; x++ ) {

				size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x );

				if ( covered [ at ] )
					continue;

				int32_t sum [ 4 ] = { };
				int32_t count = 0;

				for ( int32_t dy = -1; dy <= 1; dy++ )
					for ( int32_t dx = -1; dx <= 1; dx++ ) {

						int32_t nx = x + dx;
						int32_t ny = y + dy;

						if ( ( !dx && !dy ) || nx < 0 || ny < 0 || nx >= size || ny >= size )
							continue;

						size_t neighbour = static_cast < size_t > ( ny ) * static_cast < size_t > ( size ) + static_cast < size_t > ( nx );

						if ( !covered [ neighbour ] )
							continue;

						for ( int32_t k = 0; k < 4; k++ )
							sum [ k ] += rgba [ neighbour * 4 + static_cast < size_t > ( k ) ];

						count++;

					}

				if ( !count )
					continue;

				for ( int32_t k = 0; k < 4; k++ )
					next_rgba [ at * 4 + static_cast < size_t > ( k ) ] = static_cast < uint8_t > ( ( sum [ k ] + count / 2 ) / count );

				next_covered [ at ] = 1;
				grew = true;

			}

		covered = next_covered;
		rgba = next_rgba;

		if ( !grew )
			break;

	}

}

bool render::bake_maps ( const trace_scene& high, const bake_low& low, const bake_settings& settings, bake_result& out ) {

	out = bake_result ( );

	if ( settings.size < 4 || settings.size > bake_size_limit || !low.positions || !low.uvs || !low.indices || low.index_count < 3 || high.nodes.empty ( ) )
		return false;

	int32_t size = settings.size;
	size_t texels = static_cast < size_t > ( size ) * static_cast < size_t > ( size );
	float low_corner [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high_corner [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t v = 0; v < low.vertex_count; v++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			low_corner [ k ] = base::min ( low_corner [ k ], low.positions [ v * 3 + k ] );
			high_corner [ k ] = base::max ( high_corner [ k ], low.positions [ v * 3 + k ] );

		}

	float diagonal = math::sqrt ( ( high_corner [ 0 ] - low_corner [ 0 ] ) * ( high_corner [ 0 ] - low_corner [ 0 ] ) + ( high_corner [ 1 ] - low_corner [ 1 ] ) * ( high_corner [ 1 ] - low_corner [ 1 ] ) + ( high_corner [ 2 ] - low_corner [ 2 ] ) * ( high_corner [ 2 ] - low_corner [ 2 ] ) );

	out.size = size;
	out.cage = settings.cage > 0.0f ? settings.cage : base::max ( diagonal * 0.03f, 1e-3f );
	out.ao_distance = settings.ao_distance > 0.0f ? settings.ao_distance : base::max ( diagonal * 0.25f, 1e-3f );
	out.normal_rgba.resize ( texels * 4 );
	out.ao_rgba.resize ( texels * 4 );
	out.ao.resize ( texels );
	out.covered.resize ( texels );

	base::list < bake_texel > owners;
	base::list < uint8_t > hit_flags;

	bake_rasterize ( low, size, owners );
	hit_flags.fill ( texels, 0 );

	float cage = out.cage;
	float reach = out.ao_distance;
	int32_t samples = base::max ( settings.ao_samples, 0 );

	auto rows = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t y = begin; y < end; y++ )
			for ( int32_t x = 0; x < size; x++ ) {

				size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( size ) + static_cast < size_t > ( x );
				const bake_texel& owner = owners [ at ];
				uint8_t* normal_texel = out.normal_rgba.data ( ) + at * 4;
				uint8_t* ao_texel = out.ao_rgba.data ( ) + at * 4;

				if ( owner.triangle < 0 ) {

					normal_texel [ 0 ] = 128;
					normal_texel [ 1 ] = 128;
					normal_texel [ 2 ] = 255;
					normal_texel [ 3 ] = 255;
					ao_texel [ 0 ] = ao_texel [ 1 ] = ao_texel [ 2 ] = ao_texel [ 3 ] = 255;
					out.ao [ at ] = 1.0f;
					out.covered [ at ] = 0;

					continue;

				}

				float point [ 3 ];
				float normal [ 3 ];
				float tangent [ 3 ];
				float bitangent [ 3 ];

				bake_frame ( low, owner.triangle, owner.b1, owner.b2, point, normal, tangent, bitangent );

				float surface [ 3 ] = { point [ 0 ], point [ 1 ], point [ 2 ] };
				float detail [ 3 ] = { normal [ 0 ], normal [ 1 ], normal [ 2 ] };
				float nudge = cage * 1e-3f;
				float best = 1e30f;
				trace_hit chosen;
				float chosen_origin [ 3 ] = { };
				float chosen_direction [ 3 ] = { };

				for ( int32_t side = settings.nearest ? 0 : 1; side < 2; side++ ) {

					trace_ray ray;
					trace_hit hit;
					float sign = side ? -1.0f : 1.0f;
					float start = settings.nearest ? nudge : cage;

					for ( int32_t k = 0; k < 3; k++ ) {

						ray.origin [ k ] = point [ k ] - normal [ k ] * start * sign;
						ray.direction [ k ] = normal [ k ] * sign;

					}

					ray.limit = settings.nearest ? cage + nudge : cage * 2.0f;
					prepare_ray ( ray );

					int32_t skipped [ bake_backface_skips ];
					int32_t skip_count = 0;
					bool facing = false;

					while ( !facing && skip_count < bake_backface_skips ) {

						if ( !trace_closest ( high, ray, hit, skipped, skip_count ) )
							break;

						float candidate [ 3 ];

						bake_hit_normal ( high, hit, normal, candidate );

						if ( candidate [ 0 ] * normal [ 0 ] + candidate [ 1 ] * normal [ 1 ] + candidate [ 2 ] * normal [ 2 ] > 0.0f )
							facing = true;
						else
							skipped [ skip_count++ ] = hit.triangle;

					}

					if ( !facing )
						continue;

					float gap = settings.nearest ? math::abs ( hit.distance - nudge ) : 0.0f;

					if ( gap < best ) {

						best = gap;
						chosen = hit;

						for ( int32_t k = 0; k < 3; k++ ) {

							chosen_origin [ k ] = ray.origin [ k ];
							chosen_direction [ k ] = ray.direction [ k ];

						}

					}

				}

				if ( chosen.triangle >= 0 ) {

					for ( int32_t k = 0; k < 3; k++ )
						surface [ k ] = chosen_origin [ k ] + chosen_direction [ k ] * chosen.distance;

					bake_hit_normal ( high, chosen, normal, detail );
					hit_flags [ at ] = 1;

				}

				float local [ 3 ] = {
					detail [ 0 ] * tangent [ 0 ] + detail [ 1 ] * tangent [ 1 ] + detail [ 2 ] * tangent [ 2 ],
					detail [ 0 ] * bitangent [ 0 ] + detail [ 1 ] * bitangent [ 1 ] + detail [ 2 ] * bitangent [ 2 ],
					detail [ 0 ] * normal [ 0 ] + detail [ 1 ] * normal [ 1 ] + detail [ 2 ] * normal [ 2 ]
				};

				for ( int32_t k = 0; k < 3; k++ )
					normal_texel [ k ] = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( math::round ( ( local [ k ] * 0.5f + 0.5f ) * 255.0f ) ), 0, 255 ) );

				normal_texel [ 3 ] = 255;

				float open = 1.0f;

				if ( samples > 0 ) {

					base::random random;
					uint64_t key = settings.seed * 0x9E3779B97F4A7C15ull + static_cast < uint64_t > ( y ) * 0x100000001B3ull + static_cast < uint64_t > ( x ) * 0xC2B2AE3D27D4EB4Full;
					float u_axis [ 3 ];
					float v_axis [ 3 ];
					float helper [ 3 ] = { math::abs ( detail [ 0 ] ) < 0.9f ? 1.0f : 0.0f, math::abs ( detail [ 0 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f };
					int32_t blocked = 0;

					random.seed ( key ^ ( key >> 29 ) );
					u_axis [ 0 ] = helper [ 1 ] * detail [ 2 ] - helper [ 2 ] * detail [ 1 ];
					u_axis [ 1 ] = helper [ 2 ] * detail [ 0 ] - helper [ 0 ] * detail [ 2 ];
					u_axis [ 2 ] = helper [ 0 ] * detail [ 1 ] - helper [ 1 ] * detail [ 0 ];

					float length = math::sqrt ( u_axis [ 0 ] * u_axis [ 0 ] + u_axis [ 1 ] * u_axis [ 1 ] + u_axis [ 2 ] * u_axis [ 2 ] );

					for ( int32_t k = 0; k < 3; k++ )
						u_axis [ k ] /= length;

					v_axis [ 0 ] = detail [ 1 ] * u_axis [ 2 ] - detail [ 2 ] * u_axis [ 1 ];
					v_axis [ 1 ] = detail [ 2 ] * u_axis [ 0 ] - detail [ 0 ] * u_axis [ 2 ];
					v_axis [ 2 ] = detail [ 0 ] * u_axis [ 1 ] - detail [ 1 ] * u_axis [ 0 ];

					for ( int32_t s = 0; s < samples; s++ ) {

						float r1 = ( static_cast < float > ( s ) + random.unit ( ) ) / static_cast < float > ( samples );
						float r2 = random.unit ( );
						float radius = math::sqrt ( r1 );
						float angle = 6.2831853f * r2;
						float sine = 0.0f;
						float cosine = 1.0f;

						math::sin_cos ( angle, sine, cosine );

						float a = radius * cosine;
						float b = radius * sine;
						float c = math::sqrt ( base::max ( 0.0f, 1.0f - r1 ) );
						trace_ray probe;

						for ( int32_t k = 0; k < 3; k++ ) {

							probe.direction [ k ] = u_axis [ k ] * a + v_axis [ k ] * b + detail [ k ] * c;
							probe.origin [ k ] = surface [ k ] + detail [ k ] * cage * 0.01f;

						}

						probe.limit = reach;
						prepare_ray ( probe );

						if ( trace_any ( high, probe ) )
							blocked++;

					}

					open = 1.0f - static_cast < float > ( blocked ) / static_cast < float > ( samples );

				}

				uint8_t level = static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( math::round ( open * 255.0f ) ), 0, 255 ) );

				ao_texel [ 0 ] = ao_texel [ 1 ] = ao_texel [ 2 ] = level;
				ao_texel [ 3 ] = 255;
				out.ao [ at ] = open;
				out.covered [ at ] = 1;

			}

	};

	platform::parallel_for ( size, 4, rows, settings.threads );

	for ( size_t i = 0; i < texels; i++ ) {

		out.texels += out.covered [ i ];
		out.hits += hit_flags [ i ];

	}

	base::list < uint8_t > normal_covered = out.covered;
	base::list < uint8_t > ao_covered = out.covered;

	bake_dilate ( size, settings.padding, normal_covered, out.normal_rgba );
	bake_dilate ( size, settings.padding, ao_covered, out.ao_rgba );

	return out.texels > 0;

}