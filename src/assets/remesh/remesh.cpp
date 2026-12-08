#include "assets/remesh/remesh.h"
#include "assets/surface_nets/surface_nets.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

float assets::triangle_closest ( const float* p, const float* a, const float* b, const float* c, float* bary ) {

	auto dot = [ ] ( const float* x, const float* y ) {

		return x [ 0 ] * y [ 0 ] + x [ 1 ] * y [ 1 ] + x [ 2 ] * y [ 2 ];

	};

	auto finish = [ & ] ( float u, float v, float w ) {

		bary [ 0 ] = u;
		bary [ 1 ] = v;
		bary [ 2 ] = w;

		float s = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float d = p [ k ] - ( a [ k ] * u + b [ k ] * v + c [ k ] * w );

			s += d * d;

		}

		return s;

	};

	float ab [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float ac [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float ap [ 3 ] = { p [ 0 ] - a [ 0 ], p [ 1 ] - a [ 1 ], p [ 2 ] - a [ 2 ] };
	float d1 = dot ( ab, ap );
	float d2 = dot ( ac, ap );

	if ( d1 <= 0.0f && d2 <= 0.0f )
		return finish ( 1.0f, 0.0f, 0.0f );

	float bp [ 3 ] = { p [ 0 ] - b [ 0 ], p [ 1 ] - b [ 1 ], p [ 2 ] - b [ 2 ] };
	float d3 = dot ( ab, bp );
	float d4 = dot ( ac, bp );

	if ( d3 >= 0.0f && d4 <= d3 )
		return finish ( 0.0f, 1.0f, 0.0f );

	float vc = d1 * d4 - d3 * d2;

	if ( vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f && d1 - d3 > 0.0f ) {

		float v = d1 / ( d1 - d3 );

		return finish ( 1.0f - v, v, 0.0f );

	}

	float cp [ 3 ] = { p [ 0 ] - c [ 0 ], p [ 1 ] - c [ 1 ], p [ 2 ] - c [ 2 ] };
	float d5 = dot ( ab, cp );
	float d6 = dot ( ac, cp );

	if ( d6 >= 0.0f && d5 <= d6 )
		return finish ( 0.0f, 0.0f, 1.0f );

	float vb = d5 * d2 - d1 * d6;

	if ( vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f && d2 - d6 > 0.0f ) {

		float w = d2 / ( d2 - d6 );

		return finish ( 1.0f - w, 0.0f, w );

	}

	float va = d3 * d6 - d5 * d4;

	if ( va <= 0.0f && d4 - d3 >= 0.0f && d5 - d6 >= 0.0f && ( d4 - d3 ) + ( d5 - d6 ) > 0.0f ) {

		float w = ( d4 - d3 ) / ( ( d4 - d3 ) + ( d5 - d6 ) );

		return finish ( 0.0f, 1.0f - w, w );

	}

	float total = va + vb + vc;

	if ( !( total > 0.0f ) ) {

		float best = finish ( 1.0f, 0.0f, 0.0f );
		float at_b = finish ( 0.0f, 1.0f, 0.0f );
		float at_c = finish ( 0.0f, 0.0f, 1.0f );

		if ( best <= at_b && best <= at_c )
			return finish ( 1.0f, 0.0f, 0.0f );

		return at_b <= at_c ? finish ( 0.0f, 1.0f, 0.0f ) : at_c;

	}

	float v = vb / total;
	float w = vc / total;

	return finish ( 1.0f - v - w, v, w );

}

bool assets::voxel_remesh ( const topology_mesh& mesh, const remesh_settings& settings, topology_edit& out, remesh_report& report, base::text& problem ) {

	out = topology_edit ( );
	report = remesh_report ( );

	auto fail = [ & ] ( const wchar_t* text ) {

		problem = base::text ( text );

		return false;

	};

	int32_t triangle_count = mesh.triangles.count ( ) / 3;

	report.triangles_before = triangle_count;

	if ( !triangle_count )
		return fail ( L"the draw call has no triangles" );

	if ( settings.resolution < remesh_resolution_low || settings.resolution > remesh_resolution_high )
		return fail ( L"the resolution must be between 8 and 400 cells" );

	for ( uint32_t corner : mesh.triangles )
		if ( static_cast < int32_t > ( corner ) >= mesh.vertex_count || mesh.positions.count ( ) < static_cast < int32_t > ( corner + 1 ) * 3 )
			return fail ( L"a triangle uses a vertex outside the buffer" );

	auto vertex = [ & ] ( int32_t triangle, int32_t corner ) {

		return mesh.positions.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( triangle * 3 + corner ) ] ) * 3;

	};

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t t = 0; t < triangle_count; t++ )
		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], vertex ( t, c ) [ k ] );
				high [ k ] = base::max ( high [ k ], vertex ( t, c ) [ k ] );

			}

	float extent = base::max ( high [ 0 ] - low [ 0 ], base::max ( high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] ) );

	if ( !( extent > 0.0f ) || extent > 1e7f )
		return fail ( L"the draw call has no extent" );

	float cell = extent / static_cast < float > ( settings.resolution );
	float band = cell * 2.0f;
	int32_t n [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		low [ k ] -= band;
		n [ k ] = base::max ( static_cast < int32_t > ( math::ceil ( ( high [ k ] + band - low [ k ] ) / cell ) ), 2 );

	}

	int64_t corner_count = static_cast < int64_t > ( n [ 0 ] + 1 ) * ( n [ 1 ] + 1 ) * ( n [ 2 ] + 1 );

	if ( corner_count > remesh_corner_limit )
		return fail ( L"the grid is too fine; lower the resolution" );

	surface_grid grid;

	for ( int32_t k = 0; k < 3; k++ ) {

		grid.n [ k ] = n [ k ];
		grid.low [ k ] = low [ k ];
		report.grid [ k ] = n [ k ];

	}

	grid.cell = cell;
	report.cell = cell;

	base::list < float > field;
	base::list < int32_t > nearest;
	base::list < uint8_t > votes;

	field.fill ( static_cast < size_t > ( corner_count ), band * band );
	nearest.fill ( static_cast < size_t > ( corner_count ), -1 );
	votes.fill ( static_cast < size_t > ( corner_count ), 0 );

	for ( int32_t t = 0; t < triangle_count; t++ ) {

		const float* a = vertex ( t, 0 );
		const float* b = vertex ( t, 1 );
		const float* c = vertex ( t, 2 );
		int32_t from [ 3 ];
		int32_t to [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			float lo = base::min ( a [ k ], base::min ( b [ k ], c [ k ] ) ) - band;
			float hi = base::max ( a [ k ], base::max ( b [ k ], c [ k ] ) ) + band;

			from [ k ] = base::clamp ( static_cast < int32_t > ( math::ceil ( ( lo - low [ k ] ) / cell ) ), 0, n [ k ] );
			to [ k ] = base::clamp ( static_cast < int32_t > ( math::floor ( ( hi - low [ k ] ) / cell ) ), 0, n [ k ] );

		}

		for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ )
			for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ )
				for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

					float p [ 3 ] = { low [ 0 ] + static_cast < float > ( x ) * cell, low [ 1 ] + static_cast < float > ( y ) * cell, low [ 2 ] + static_cast < float > ( z ) * cell };
					float bary [ 3 ];
					float d = triangle_closest ( p, a, b, c, bary );
					size_t at = surface_corner ( grid, x, y, z );

					if ( d < field [ at ] ) {

						field [ at ] = d;
						nearest [ at ] = t;

					}

				}

	}

	const double jitter [ 3 ] = { 0.000137911, 0.000271853, 0.000419237 };
	base::list < int32_t > row_start;
	base::list < float > hit_depth;
	base::list < int8_t > hit_sign;
	base::list < int32_t > row_fill;

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		int32_t u = ( axis + 1 ) % 3;
		int32_t v = ( axis + 2 ) % 3;
		int32_t rows_u = n [ u ] + 1;
		int32_t rows_v = n [ v ] + 1;
		size_t row_count = static_cast < size_t > ( rows_u ) * static_cast < size_t > ( rows_v );

		row_start.fill ( row_count + 1, 0 );

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			if ( pass == 1 ) {

				for ( size_t r = 0; r < row_count; r++ )
					row_start [ r + 1 ] += row_start [ r ];

				hit_depth.resize ( static_cast < size_t > ( row_start [ row_count ] ) );
				hit_sign.resize ( static_cast < size_t > ( row_start [ row_count ] ) );
				row_fill.resize ( row_count );

				for ( size_t r = 0; r < row_count; r++ )
					row_fill [ r ] = row_start [ r ];

			}

			for ( int32_t t = 0; t < triangle_count; t++ ) {

				const float* corner [ 3 ] = { vertex ( t, 0 ), vertex ( t, 1 ), vertex ( t, 2 ) };
				double pu [ 3 ];
				double pv [ 3 ];

				for ( int32_t c = 0; c < 3; c++ ) {

					pu [ c ] = ( static_cast < double > ( corner [ c ] [ u ] ) - low [ u ] ) / cell - jitter [ u ];
					pv [ c ] = ( static_cast < double > ( corner [ c ] [ v ] ) - low [ v ] ) / cell - jitter [ v ];

				}

				double area = ( pu [ 1 ] - pu [ 0 ] ) * ( pv [ 2 ] - pv [ 0 ] ) - ( pv [ 1 ] - pv [ 0 ] ) * ( pu [ 2 ] - pu [ 0 ] );

				if ( area == 0.0 )
					continue;

				int32_t iu0 = base::clamp ( static_cast < int32_t > ( math::ceil ( static_cast < float > ( base::min ( pu [ 0 ], base::min ( pu [ 1 ], pu [ 2 ] ) ) ) ) ), 0, rows_u - 1 );
				int32_t iu1 = base::clamp ( static_cast < int32_t > ( math::floor ( static_cast < float > ( base::max ( pu [ 0 ], base::max ( pu [ 1 ], pu [ 2 ] ) ) ) ) ), -1, rows_u - 1 );
				int32_t iv0 = base::clamp ( static_cast < int32_t > ( math::ceil ( static_cast < float > ( base::min ( pv [ 0 ], base::min ( pv [ 1 ], pv [ 2 ] ) ) ) ) ), 0, rows_v - 1 );
				int32_t iv1 = base::clamp ( static_cast < int32_t > ( math::floor ( static_cast < float > ( base::max ( pv [ 0 ], base::max ( pv [ 1 ], pv [ 2 ] ) ) ) ) ), -1, rows_v - 1 );

				for ( int32_t iv = iv0; iv <= iv1; iv++ ) {

					for ( int32_t iu = iu0; iu <= iu1; iu++ ) {

						double qu = static_cast < double > ( iu );
						double qv = static_cast < double > ( iv );
						double w0 = ( pu [ 1 ] - qu ) * ( pv [ 2 ] - qv ) - ( pv [ 1 ] - qv ) * ( pu [ 2 ] - qu );
						double w1 = ( pu [ 2 ] - qu ) * ( pv [ 0 ] - qv ) - ( pv [ 2 ] - qv ) * ( pu [ 0 ] - qu );
						double w2 = ( pu [ 0 ] - qu ) * ( pv [ 1 ] - qv ) - ( pv [ 0 ] - qv ) * ( pu [ 1 ] - qu );
						bool inside = area > 0.0 ? ( w0 > 0.0 && w1 > 0.0 && w2 > 0.0 ) : ( w0 < 0.0 && w1 < 0.0 && w2 < 0.0 );

						if ( !inside )
							continue;

						size_t row = static_cast < size_t > ( iv ) * static_cast < size_t > ( rows_u ) + static_cast < size_t > ( iu );

						if ( pass == 0 ) {

							row_start [ row + 1 ]++;

							continue;

						}

						float depth = static_cast < float > ( ( w0 * corner [ 0 ] [ axis ] + w1 * corner [ 1 ] [ axis ] + w2 * corner [ 2 ] [ axis ] ) / area );
						int32_t slot = row_fill [ row ]++;

						hit_depth [ static_cast < size_t > ( slot ) ] = depth;
						hit_sign [ static_cast < size_t > ( slot ) ] = area > 0.0 ? -1 : 1;

					}

				}

			}

		}

		for ( size_t r = 0; r < row_count; r++ ) {

			int32_t first = row_start [ r ];
			int32_t last = row_start [ r + 1 ];

			for ( int32_t i = first + 1; i < last; i++ )
				for ( int32_t j = i; j > first && hit_depth [ static_cast < size_t > ( j - 1 ) ] > hit_depth [ static_cast < size_t > ( j ) ]; j-- ) {

					base::swap ( hit_depth [ static_cast < size_t > ( j - 1 ) ], hit_depth [ static_cast < size_t > ( j ) ] );
					base::swap ( hit_sign [ static_cast < size_t > ( j - 1 ) ], hit_sign [ static_cast < size_t > ( j ) ] );

				}

			int32_t total = 0;

			for ( int32_t i = first; i < last; i++ )
				total += hit_sign [ static_cast < size_t > ( i ) ];

			int32_t iu = static_cast < int32_t > ( r % static_cast < size_t > ( rows_u ) );
			int32_t iv = static_cast < int32_t > ( r / static_cast < size_t > ( rows_u ) );
			int32_t walked = first;
			int32_t prefix = 0;

			for ( int32_t i = 0; i <= n [ axis ] && first < last; i++ ) {

				float at = low [ axis ] + static_cast < float > ( i ) * cell;

				while ( walked < last && hit_depth [ static_cast < size_t > ( walked ) ] < at )
					prefix += hit_sign [ static_cast < size_t > ( walked++ ) ];

				int32_t c [ 3 ];

				c [ axis ] = i;
				c [ u ] = iu;
				c [ v ] = iv;

				size_t index = surface_corner ( grid, c [ 0 ], c [ 1 ], c [ 2 ] );

				votes [ index ] = static_cast < uint8_t > ( votes [ index ] + ( prefix != 0 ? 1 : 0 ) + ( prefix - total != 0 ? 1 : 0 ) );

			}

		}

	}

	for ( size_t at = 0; at < static_cast < size_t > ( corner_count ); at++ ) {

		float d = math::sqrt ( field [ at ] );

		if ( votes [ at ] >= 2 && votes [ at ] <= 4 )
			report.ambiguous++;

		field [ at ] = votes [ at ] >= 4 ? -d : d;

	}

	base::list < float > positions;
	base::list < uint32_t > triangles;

	grid.field = field.data ( );
	surface_nets ( grid, positions, triangles );

	int32_t vertex_count = positions.count ( ) / 3;

	if ( !vertex_count || triangles.empty ( ) )
		return fail ( L"the draw call encloses no volume at this resolution" );

	base::list < int32_t > closest;
	base::list < float > closest_bary;

	closest.fill ( static_cast < size_t > ( vertex_count ), -1 );
	closest_bary.fill ( static_cast < size_t > ( vertex_count ) * 3, 0.0f );

	auto locate = [ & ] ( int32_t index, float* p, bool move ) {

		int32_t cx [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			cx [ k ] = base::clamp ( static_cast < int32_t > ( math::floor ( ( p [ k ] - low [ k ] ) / cell ) ), 0, n [ k ] - 1 );

		float best = 1e30f;
		int32_t best_triangle = -1;
		float best_bary [ 3 ] = { };

		auto consider = [ & ] ( int32_t t ) {

			float bary [ 3 ];
			float d = triangle_closest ( p, vertex ( t, 0 ), vertex ( t, 1 ), vertex ( t, 2 ), bary );

			if ( d < best ) {

				best = d;
				best_triangle = t;
				best_bary [ 0 ] = bary [ 0 ];
				best_bary [ 1 ] = bary [ 1 ];
				best_bary [ 2 ] = bary [ 2 ];

			}

		};

		for ( int32_t dz = -1; dz <= 2; dz++ )
			for ( int32_t dy = -1; dy <= 2; dy++ )
				for ( int32_t dx = -1; dx <= 2; dx++ ) {

					int32_t x = cx [ 0 ] + dx;
					int32_t y = cx [ 1 ] + dy;
					int32_t z = cx [ 2 ] + dz;

					if ( x < 0 || y < 0 || z < 0 || x > n [ 0 ] || y > n [ 1 ] || z > n [ 2 ] )
						continue;

					int32_t t = nearest [ surface_corner ( grid, x, y, z ) ];

					if ( t >= 0 )
						consider ( t );

				}

		if ( best_triangle < 0 )
			for ( int32_t t = 0; t < triangle_count; t++ )
				consider ( t );

		if ( best_triangle < 0 )
			return 1e30f;

		closest [ static_cast < size_t > ( index ) ] = best_triangle;

		for ( int32_t k = 0; k < 3; k++ )
			closest_bary [ static_cast < size_t > ( index ) * 3 + static_cast < size_t > ( k ) ] = best_bary [ k ];

		if ( move )
			for ( int32_t k = 0; k < 3; k++ )
				p [ k ] = vertex ( best_triangle, 0 ) [ k ] * best_bary [ 0 ] + vertex ( best_triangle, 1 ) [ k ] * best_bary [ 1 ] + vertex ( best_triangle, 2 ) [ k ] * best_bary [ 2 ];

		return math::sqrt ( best );

	};

	for ( int32_t v = 0; v < vertex_count; v++ )
		locate ( v, positions.data ( ) + static_cast < size_t > ( v ) * 3, settings.project );

	if ( settings.smooth > 0 ) {

		base::list < float > sums;
		base::list < int32_t > counts;

		for ( int32_t pass = 0; pass < settings.smooth; pass++ ) {

			sums.fill ( static_cast < size_t > ( vertex_count ) * 3, 0.0f );
			counts.fill ( static_cast < size_t > ( vertex_count ), 0 );

			for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

				for ( int32_t c = 0; c < 3; c++ ) {

					uint32_t self = triangles [ static_cast < size_t > ( t + c ) ];
					uint32_t other = triangles [ static_cast < size_t > ( t + ( c + 1 ) % 3 ) ];

					for ( int32_t k = 0; k < 3; k++ ) {

						sums [ static_cast < size_t > ( self ) * 3 + static_cast < size_t > ( k ) ] += positions [ static_cast < size_t > ( other ) * 3 + static_cast < size_t > ( k ) ];
						sums [ static_cast < size_t > ( other ) * 3 + static_cast < size_t > ( k ) ] += positions [ static_cast < size_t > ( self ) * 3 + static_cast < size_t > ( k ) ];

					}

					counts [ self ]++;
					counts [ other ]++;

				}

			}

			for ( int32_t v = 0; v < vertex_count; v++ ) {

				size_t at = static_cast < size_t > ( v );

				if ( !counts [ at ] )
					continue;

				for ( int32_t k = 0; k < 3; k++ )
					positions [ at * 3 + static_cast < size_t > ( k ) ] = positions [ at * 3 + static_cast < size_t > ( k ) ] * 0.5f + sums [ at * 3 + static_cast < size_t > ( k ) ] / static_cast < float > ( counts [ at ] ) * 0.5f;

				locate ( v, positions.data ( ) + at * 3, settings.project );

			}

		}

	}

	for ( int32_t v = 0; v < vertex_count; v++ ) {

		size_t at = static_cast < size_t > ( v );
		const float* p = positions.data ( ) + at * 3;

		if ( !settings.project || closest [ at ] < 0 ) {

			report.worst_gap = base::max ( report.worst_gap, locate ( v, positions.data ( ) + at * 3, false ) );

			continue;

		}

		int32_t t = closest [ at ];
		float bary [ 3 ];
		float d = triangle_closest ( p, vertex ( t, 0 ), vertex ( t, 1 ), vertex ( t, 2 ), bary );

		for ( int32_t k = 0; k < 3; k++ )
			closest_bary [ at * 3 + static_cast < size_t > ( k ) ] = bary [ k ];

		report.worst_gap = base::max ( report.worst_gap, math::sqrt ( d ) );

	}

	for ( int32_t v = 0; v < vertex_count; v++ ) {

		size_t at = static_cast < size_t > ( v );
		int32_t t = base::max ( closest [ at ], 0 );

		out.sources.push ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 ) ] ) );
		out.blend_with.push ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + 1 ) ] ) );
		out.blend_weight.push ( closest_bary [ at * 3 + 1 ] );
		out.blend_third.push ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + 2 ) ] ) );
		out.blend_third_weight.push ( closest_bary [ at * 3 + 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( positions [ at * 3 + static_cast < size_t > ( k ) ] );

	}

	for ( uint32_t corner : triangles )
		out.triangles.push ( static_cast < uint32_t > ( mesh.vertex_count ) + corner );

	report.triangles_after = triangles.count ( ) / 3;
	report.vertices = vertex_count;

	return true;

}