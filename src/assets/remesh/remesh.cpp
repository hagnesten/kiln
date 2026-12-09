#include "assets/remesh/remesh.h"
#include "assets/surface_nets/surface_nets.h"
#include "platform/parallel/parallel.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

float assets::triangle_closest ( const float* p, const float* a, const float* b, const float* c, float* bary ) {

	const float* corner [ 3 ] = { a, b, c };
	double best = 1e300;
	double weights [ 3 ] = { 1.0, 0.0, 0.0 };

	auto consider = [ & ] ( double u, double v, double w ) {

		double s = 0.0;

		for ( int32_t k = 0; k < 3; k++ ) {

			double d = static_cast < double > ( p [ k ] ) - ( a [ k ] * u + b [ k ] * v + c [ k ] * w );

			s += d * d;

		}

		if ( s < best ) {

			best = s;
			weights [ 0 ] = u;
			weights [ 1 ] = v;
			weights [ 2 ] = w;

		}

	};

	double e0 [ 3 ];
	double e1 [ 3 ];
	double ep [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		e0 [ k ] = static_cast < double > ( b [ k ] ) - a [ k ];
		e1 [ k ] = static_cast < double > ( c [ k ] ) - a [ k ];
		ep [ k ] = static_cast < double > ( p [ k ] ) - a [ k ];

	}

	double d00 = e0 [ 0 ] * e0 [ 0 ] + e0 [ 1 ] * e0 [ 1 ] + e0 [ 2 ] * e0 [ 2 ];
	double d01 = e0 [ 0 ] * e1 [ 0 ] + e0 [ 1 ] * e1 [ 1 ] + e0 [ 2 ] * e1 [ 2 ];
	double d11 = e1 [ 0 ] * e1 [ 0 ] + e1 [ 1 ] * e1 [ 1 ] + e1 [ 2 ] * e1 [ 2 ];
	double d20 = ep [ 0 ] * e0 [ 0 ] + ep [ 1 ] * e0 [ 1 ] + ep [ 2 ] * e0 [ 2 ];
	double d21 = ep [ 0 ] * e1 [ 0 ] + ep [ 1 ] * e1 [ 1 ] + ep [ 2 ] * e1 [ 2 ];
	double denominator = d00 * d11 - d01 * d01;

	if ( denominator > 1e-12 * d00 * d11 ) {

		double v = ( d11 * d20 - d01 * d21 ) / denominator;
		double w = ( d00 * d21 - d01 * d20 ) / denominator;

		if ( v >= 0.0 && w >= 0.0 && v + w <= 1.0 )
			consider ( 1.0 - v - w, v, w );

	}

	for ( int32_t edge = 0; edge < 3; edge++ ) {

		const float* from = corner [ edge ];
		const float* to = corner [ ( edge + 1 ) % 3 ];
		double along = 0.0;
		double length = 0.0;

		for ( int32_t k = 0; k < 3; k++ ) {

			double d = static_cast < double > ( to [ k ] ) - from [ k ];

			along += ( static_cast < double > ( p [ k ] ) - from [ k ] ) * d;
			length += d * d;

		}

		double t = length > 0.0 ? along / length : 0.0;

		t = t < 0.0 ? 0.0 : ( t > 1.0 ? 1.0 : t );

		double share [ 3 ] = { };

		share [ edge ] = 1.0 - t;
		share [ ( edge + 1 ) % 3 ] = t;
		consider ( share [ 0 ], share [ 1 ], share [ 2 ] );

	}

	for ( int32_t k = 0; k < 3; k++ )
		bary [ k ] = static_cast < float > ( weights [ k ] );

	return static_cast < float > ( best );

}

float assets::shape_distance ( const boolean_shape& shape, const float* p ) {

	float d [ 3 ] = { p [ 0 ] - shape.center [ 0 ], p [ 1 ] - shape.center [ 1 ], p [ 2 ] - shape.center [ 2 ] };

	if ( shape.kind == shape_kind::SPHERE )
		return math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] ) - shape.size [ 0 ];

	if ( shape.kind == shape_kind::BOX ) {

		float q [ 3 ];
		float outside = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			q [ k ] = math::abs ( d [ k ] ) - shape.size [ k ];
			outside += base::max ( q [ k ], 0.0f ) * base::max ( q [ k ], 0.0f );

		}

		return math::sqrt ( outside ) + base::min ( base::max ( q [ 0 ], base::max ( q [ 1 ], q [ 2 ] ) ), 0.0f );

	}

	return 1e30f;

}

void assets::shape_project ( const boolean_shape& shape, float* p ) {

	float d [ 3 ] = { p [ 0 ] - shape.center [ 0 ], p [ 1 ] - shape.center [ 1 ], p [ 2 ] - shape.center [ 2 ] };

	if ( shape.kind == shape_kind::SPHERE ) {

		float length = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

		if ( length < 1e-12f )
			d [ 2 ] = length = 1.0f;

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] = shape.center [ k ] + d [ k ] / length * shape.size [ 0 ];

		return;

	}

	if ( shape.kind != shape_kind::BOX )
		return;

	bool inside = true;

	for ( int32_t k = 0; k < 3; k++ )
		inside = inside && math::abs ( d [ k ] ) <= shape.size [ k ];

	if ( !inside ) {

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] = shape.center [ k ] + base::clamp ( d [ k ], -shape.size [ k ], shape.size [ k ] );

		return;

	}

	int32_t axis = 0;
	float room = 1e30f;

	for ( int32_t k = 0; k < 3; k++ ) {

		float gap = shape.size [ k ] - math::abs ( d [ k ] );

		if ( gap < room ) {

			room = gap;
			axis = k;

		}

	}

	p [ axis ] = shape.center [ axis ] + ( d [ axis ] < 0.0f ? -shape.size [ axis ] : shape.size [ axis ] );

}

bool assets::parse_boolean_op ( const wchar_t* name, boolean_op& out ) {

	const wchar_t* names [ 3 ] = { L"union", L"subtract", L"intersect" };

	for ( int32_t i = 0; name && i < 3; i++ ) {

		const wchar_t* a = name;
		const wchar_t* b = names [ i ];

		while ( *a && *b && ( *a | 32 ) == *b ) {

			a++;
			b++;

		}

		if ( !*a && !*b ) {

			out = static_cast < boolean_op > ( i + 1 );

			return true;

		}

	}

	return false;

}

bool assets::voxel_remesh ( const topology_mesh& mesh, const remesh_settings& settings, topology_edit& out, remesh_report& report, base::text& problem ) {

	base::list < uint32_t > none;
	boolean_shape shape;

	return voxel_combine ( mesh, none, shape, boolean_op::NONE, settings, out, report, problem );

}

bool assets::voxel_combine ( const topology_mesh& mesh, const base::list < uint32_t >& other, const boolean_shape& shape, boolean_op op, const remesh_settings& settings, topology_edit& out, remesh_report& report, base::text& problem ) {

	out = topology_edit ( );
	report = remesh_report ( );

	auto fail = [ & ] ( const wchar_t* text ) {

		problem = base::text ( text );

		return false;

	};

	int32_t count_a = mesh.triangles.count ( ) / 3;
	int32_t count_b = op == boolean_op::NONE ? 0 : other.count ( ) / 3;
	bool with_shape = op != boolean_op::NONE && shape.kind != shape_kind::NONE;
	base::list < uint32_t > all;

	report.triangles_before = count_a;

	if ( !count_a )
		return fail ( L"the draw call has no triangles" );

	if ( op != boolean_op::NONE && !count_b && !with_shape )
		return fail ( L"a boolean needs another draw call or a shape" );

	if ( with_shape && !( shape.size [ 0 ] > 0.0f ) )
		return fail ( L"the shape has no size" );

	if ( settings.resolution < remesh_resolution_low || settings.resolution > remesh_resolution_high )
		return fail ( L"the resolution must be between 8 and 400 cells" );

	for ( uint32_t corner : mesh.triangles )
		all.push ( corner );

	for ( int32_t i = 0; i < count_b * 3; i++ )
		all.push ( other [ static_cast < size_t > ( i ) ] );

	for ( uint32_t corner : all )
		if ( static_cast < int32_t > ( corner ) >= mesh.vertex_count || mesh.positions.count ( ) < static_cast < int32_t > ( corner + 1 ) * 3 )
			return fail ( L"a triangle uses a vertex outside the buffer" );

	int32_t triangle_count = count_a + count_b;

	auto vertex = [ & ] ( int32_t triangle, int32_t corner ) {

		return mesh.positions.data ( ) + static_cast < size_t > ( all [ static_cast < size_t > ( triangle * 3 + corner ) ] ) * 3;

	};

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
	int32_t bounded = op == boolean_op::UNION ? triangle_count : count_a;

	for ( int32_t t = 0; t < bounded; t++ )
		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], vertex ( t, c ) [ k ] );
				high [ k ] = base::max ( high [ k ], vertex ( t, c ) [ k ] );

			}

	if ( with_shape && op == boolean_op::UNION )
		for ( int32_t k = 0; k < 3; k++ ) {

			float reach = shape.kind == shape_kind::SPHERE ? shape.size [ 0 ] : shape.size [ k ];

			low [ k ] = base::min ( low [ k ], shape.center [ k ] - reach );
			high [ k ] = base::max ( high [ k ], shape.center [ k ] + reach );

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

	auto corner_point = [ & ] ( int32_t x, int32_t y, int32_t z, float* p ) {

		p [ 0 ] = low [ 0 ] + static_cast < float > ( x ) * cell;
		p [ 1 ] = low [ 1 ] + static_cast < float > ( y ) * cell;
		p [ 2 ] = low [ 2 ] + static_cast < float > ( z ) * cell;

	};

	auto build = [ & ] ( int32_t first_triangle, int32_t end_triangle, base::list < float >& field, base::list < int32_t >& nearest ) {

		base::list < uint8_t > votes;

		field.fill ( static_cast < size_t > ( corner_count ), band * band );
		nearest.fill ( static_cast < size_t > ( corner_count ), -1 );
		votes.fill ( static_cast < size_t > ( corner_count ), 0 );

		auto band_slab = [ & ] ( int32_t slab_begin, int32_t slab_end ) {

		for ( int32_t t = first_triangle; t < end_triangle; t++ ) {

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

			from [ 2 ] = base::max ( from [ 2 ], slab_begin );
			to [ 2 ] = base::min ( to [ 2 ], slab_end - 1 );

			for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ )
				for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ )
					for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

						float p [ 3 ];
						float bary [ 3 ];

						corner_point ( x, y, z, p );

						float d = triangle_closest ( p, a, b, c, bary );
						size_t at = surface_corner ( grid, x, y, z );

						if ( d < field [ at ] ) {

							field [ at ] = d;
							nearest [ at ] = t;

						}

					}

		}

		};

		platform::parallel_for ( n [ 2 ] + 1, 2, band_slab );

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

				for ( int32_t t = first_triangle; t < end_triangle; t++ ) {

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

			auto vote_rows = [ & ] ( int32_t row_begin, int32_t row_end ) {

			for ( size_t r = static_cast < size_t > ( row_begin ); r < static_cast < size_t > ( row_end ); r++ ) {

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

			};

			platform::parallel_for ( static_cast < int32_t > ( row_count ), 256, vote_rows );

		}

		for ( size_t at = 0; at < static_cast < size_t > ( corner_count ); at++ ) {

			float d = math::sqrt ( field [ at ] );

			if ( votes [ at ] >= 2 && votes [ at ] <= 4 )
				report.ambiguous++;

			field [ at ] = votes [ at ] >= 4 ? -d : d;

		}

	};

	base::list < float > field;
	base::list < int32_t > nearest;
	base::list < float > field_b;
	base::list < int32_t > nearest_b;

	build ( 0, count_a, field, nearest );

	if ( count_b )
		build ( count_a, triangle_count, field_b, nearest_b );

	if ( op != boolean_op::NONE ) {

		for ( int32_t z = 0; z <= n [ 2 ]; z++ )
			for ( int32_t y = 0; y <= n [ 1 ]; y++ )
				for ( int32_t x = 0; x <= n [ 0 ]; x++ ) {

					size_t at = surface_corner ( grid, x, y, z );
					float a = field [ at ];
					float b = 0.0f;

					if ( count_b )
						b = field_b [ at ];
					else {

						float p [ 3 ];

						corner_point ( x, y, z, p );
						b = base::clamp ( shape_distance ( shape, p ), -band * 4.0f, band * 4.0f );

					}

					field [ at ] = op == boolean_op::UNION ? base::min ( a, b ) : ( op == boolean_op::SUBTRACT ? base::max ( a, -b ) : base::max ( a, b ) );

				}

	}

	base::list < float > positions;
	base::list < uint32_t > triangles;

	grid.field = field.data ( );
	surface_nets ( grid, positions, triangles );

	int32_t vertex_count = positions.count ( ) / 3;

	if ( !vertex_count || triangles.empty ( ) )
		return fail ( op == boolean_op::NONE ? L"the draw call encloses no volume at this resolution" : L"the boolean leaves no volume at this resolution" );

	base::list < int32_t > closest;
	base::list < float > closest_bary;
	base::list < uint8_t > on_shape;

	closest.fill ( static_cast < size_t > ( vertex_count ), -1 );
	closest_bary.fill ( static_cast < size_t > ( vertex_count ) * 3, 0.0f );
	on_shape.fill ( static_cast < size_t > ( vertex_count ), 0 );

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

					size_t at = surface_corner ( grid, x, y, z );

					if ( nearest [ at ] >= 0 )
						consider ( nearest [ at ] );

					if ( count_b && nearest_b [ at ] >= 0 )
						consider ( nearest_b [ at ] );

				}

		if ( best_triangle < 0 )
			for ( int32_t t = 0; t < triangle_count; t++ )
				consider ( t );

		if ( best_triangle < 0 )
			return 1e30f;

		closest [ static_cast < size_t > ( index ) ] = best_triangle;

		for ( int32_t k = 0; k < 3; k++ )
			closest_bary [ static_cast < size_t > ( index ) * 3 + static_cast < size_t > ( k ) ] = best_bary [ k ];

		float to_shape = with_shape ? math::abs ( shape_distance ( shape, p ) ) : 1e30f;
		bool wrong_side = false;

		if ( with_shape ) {

			float q [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				q [ k ] = vertex ( best_triangle, 0 ) [ k ] * best_bary [ 0 ] + vertex ( best_triangle, 1 ) [ k ] * best_bary [ 1 ] + vertex ( best_triangle, 2 ) [ k ] * best_bary [ 2 ];

			float side = shape_distance ( shape, q );

			wrong_side = op == boolean_op::INTERSECT ? side > 0.0f : side < 0.0f;

		}

		on_shape [ static_cast < size_t > ( index ) ] = with_shape && ( wrong_side || to_shape < math::sqrt ( best ) ) ? 1 : 0;

		if ( move && on_shape [ static_cast < size_t > ( index ) ] ) {

			shape_project ( shape, p );

			return 0.0f;

		}

		if ( move )
			for ( int32_t k = 0; k < 3; k++ )
				p [ k ] = vertex ( best_triangle, 0 ) [ k ] * best_bary [ 0 ] + vertex ( best_triangle, 1 ) [ k ] * best_bary [ 1 ] + vertex ( best_triangle, 2 ) [ k ] * best_bary [ 2 ];

		return math::sqrt ( best );

	};

	auto locate_range = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t v = begin; v < end; v++ )
			locate ( v, positions.data ( ) + static_cast < size_t > ( v ) * 3, settings.project );

	};

	platform::parallel_for ( vertex_count, 512, locate_range );

	if ( settings.smooth > 0 ) {

		base::list < float > sums;
		base::list < int32_t > counts;

		for ( int32_t pass = 0; pass < settings.smooth; pass++ ) {

			sums.fill ( static_cast < size_t > ( vertex_count ) * 3, 0.0f );
			counts.fill ( static_cast < size_t > ( vertex_count ), 0 );

			for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

				for ( int32_t c = 0; c < 3; c++ ) {

					uint32_t self = triangles [ static_cast < size_t > ( t + c ) ];
					uint32_t next = triangles [ static_cast < size_t > ( t + ( c + 1 ) % 3 ) ];

					for ( int32_t k = 0; k < 3; k++ ) {

						sums [ static_cast < size_t > ( self ) * 3 + static_cast < size_t > ( k ) ] += positions [ static_cast < size_t > ( next ) * 3 + static_cast < size_t > ( k ) ];
						sums [ static_cast < size_t > ( next ) * 3 + static_cast < size_t > ( k ) ] += positions [ static_cast < size_t > ( self ) * 3 + static_cast < size_t > ( k ) ];

					}

					counts [ self ]++;
					counts [ next ]++;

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

		if ( on_shape [ at ] ) {

			report.on_shape++;
			report.worst_gap = base::max ( report.worst_gap, settings.project ? math::abs ( shape_distance ( shape, p ) ) : 0.0f );

			continue;

		}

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

		out.sources.push ( static_cast < int32_t > ( all [ static_cast < size_t > ( t * 3 ) ] ) );
		out.blend_with.push ( static_cast < int32_t > ( all [ static_cast < size_t > ( t * 3 + 1 ) ] ) );
		out.blend_weight.push ( closest_bary [ at * 3 + 1 ] );
		out.blend_third.push ( static_cast < int32_t > ( all [ static_cast < size_t > ( t * 3 + 2 ) ] ) );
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