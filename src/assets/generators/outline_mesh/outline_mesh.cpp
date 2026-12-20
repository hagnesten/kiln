#include "assets/generators/outline_mesh/outline_mesh.h"
#include "assets/poly_loops/poly_loops.h"
#include "base/math/math.h"

float assets::contour_area ( const float* points, int32_t count ) {

	float area = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		const float* a = points + i * 2;
		const float* b = points + ( ( i + 1 ) % count ) * 2;

		area += a [ 0 ] * b [ 1 ] - b [ 0 ] * a [ 1 ];

	}

	return area * 0.5f;

}

bool assets::contour_contains ( const float* points, int32_t count, float x, float y ) {

	bool inside = false;

	for ( int32_t i = 0, j = count - 1; i < count; j = i++ ) {

		const float* a = points + i * 2;
		const float* b = points + j * 2;

		if ( ( a [ 1 ] > y ) != ( b [ 1 ] > y ) && x < ( b [ 0 ] - a [ 0 ] ) * ( y - a [ 1 ] ) / ( b [ 1 ] - a [ 1 ] ) + a [ 0 ] )
			inside = !inside;

	}

	return inside;

}

void assets::bridge_holes ( base::list < float >& outer, base::list < base::list < float > >& holes ) {

	base::list < int32_t > order;

	for ( int32_t h = 0; h < holes.count ( ); h++ )
		order.push ( h );

	auto rightmost = [ & ] ( const base::list < float >& loop ) {

		int32_t best = 0;

		for ( int32_t i = 1; i < loop.count ( ) / 2; i++ )
			if ( loop [ static_cast < size_t > ( i * 2 ) ] > loop [ static_cast < size_t > ( best * 2 ) ] )
				best = i;

		return best;

	};

	for ( int32_t a = 0; a < order.count ( ); a++ )
		for ( int32_t b = a + 1; b < order.count ( ); b++ ) {

			const base::list < float >& ha = holes [ static_cast < size_t > ( order [ static_cast < size_t > ( a ) ] ) ];
			const base::list < float >& hb = holes [ static_cast < size_t > ( order [ static_cast < size_t > ( b ) ] ) ];

			if ( hb [ static_cast < size_t > ( rightmost ( hb ) * 2 ) ] > ha [ static_cast < size_t > ( rightmost ( ha ) * 2 ) ] )
				base::swap ( order [ static_cast < size_t > ( a ) ], order [ static_cast < size_t > ( b ) ] );

		}

	for ( int32_t h : order ) {

		const base::list < float >& hole = holes [ static_cast < size_t > ( h ) ];
		int32_t hole_count = hole.count ( ) / 2;
		int32_t m = rightmost ( hole );
		float mx = hole [ static_cast < size_t > ( m * 2 ) ];
		float my = hole [ static_cast < size_t > ( m * 2 + 1 ) ];
		int32_t count = outer.count ( ) / 2;
		int32_t best = -1;
		float best_x = 1e30f;

		for ( int32_t i = 0; i < count; i++ ) {

			const float* a = outer.data ( ) + i * 2;
			const float* b = outer.data ( ) + ( ( i + 1 ) % count ) * 2;

			if ( ( a [ 1 ] > my ) == ( b [ 1 ] > my ) )
				continue;

			float x = a [ 0 ] + ( my - a [ 1 ] ) * ( b [ 0 ] - a [ 0 ] ) / ( b [ 1 ] - a [ 1 ] );

			if ( x >= mx && x < best_x ) {

				best_x = x;
				best = a [ 0 ] > b [ 0 ] ? i : ( i + 1 ) % count;

			}

		}

		if ( best < 0 ) {

			float nearest = 1e30f;

			for ( int32_t i = 0; i < count; i++ ) {

				float dx = outer [ static_cast < size_t > ( i * 2 ) ] - mx;
				float dy = outer [ static_cast < size_t > ( i * 2 + 1 ) ] - my;

				if ( dx * dx + dy * dy < nearest ) {

					nearest = dx * dx + dy * dy;
					best = i;

				}

			}

		}

		base::list < float > merged;

		for ( int32_t i = 0; i <= best; i++ ) {

			merged.push ( outer [ static_cast < size_t > ( i * 2 ) ] );
			merged.push ( outer [ static_cast < size_t > ( i * 2 + 1 ) ] );

		}

		for ( int32_t k = 0; k <= hole_count; k++ ) {

			int32_t i = ( m + k ) % hole_count;

			merged.push ( hole [ static_cast < size_t > ( i * 2 ) ] );
			merged.push ( hole [ static_cast < size_t > ( i * 2 + 1 ) ] );

		}

		for ( int32_t i = best; i < count; i++ ) {

			merged.push ( outer [ static_cast < size_t > ( i * 2 ) ] );
			merged.push ( outer [ static_cast < size_t > ( i * 2 + 1 ) ] );

		}

		outer = merged;

	}

}

bool assets::outline_mesh ( const base::list < float >& points, const base::list < int32_t >& ends, float depth, mod_mesh& out ) {

	out = mod_mesh ( );

	base::list < base::list < float > > loops;
	base::list < float > areas;
	int32_t start = 0;

	for ( int32_t end : ends ) {

		base::list < float >& loop = loops.emplace ( );

		for ( int32_t i = start; i <= end && i * 2 + 1 < points.count ( ); i++ ) {

			float x = points [ static_cast < size_t > ( i * 2 ) ];
			float y = points [ static_cast < size_t > ( i * 2 + 1 ) ];
			int32_t last = loop.count ( ) / 2 - 1;

			if ( last >= 0 && math::abs ( loop [ static_cast < size_t > ( last * 2 ) ] - x ) < 1e-6f && math::abs ( loop [ static_cast < size_t > ( last * 2 + 1 ) ] - y ) < 1e-6f )
				continue;

			loop.push ( x );
			loop.push ( y );

		}

		while ( loop.count ( ) >= 4 && math::abs ( loop [ 0 ] - loop [ static_cast < size_t > ( loop.count ( ) - 2 ) ] ) < 1e-6f && math::abs ( loop [ 1 ] - loop.back ( ) ) < 1e-6f ) {

			loop.pop ( );
			loop.pop ( );

		}

		areas.push ( loop.count ( ) >= 6 ? contour_area ( loop.data ( ), loop.count ( ) / 2 ) : 0.0f );
		start = end + 1;

	}

	int32_t biggest = -1;

	for ( int32_t l = 0; l < loops.count ( ); l++ )
		if ( biggest < 0 || math::abs ( areas [ static_cast < size_t > ( l ) ] ) > math::abs ( areas [ static_cast < size_t > ( biggest ) ] ) )
			biggest = l;

	if ( biggest < 0 || areas [ static_cast < size_t > ( biggest ) ] == 0.0f )
		return false;

	float outer_sign = areas [ static_cast < size_t > ( biggest ) ] > 0.0f ? 1.0f : -1.0f;

	for ( int32_t l = 0; l < loops.count ( ); l++ ) {

		base::list < float >& loop = loops [ static_cast < size_t > ( l ) ];
		int32_t count = loop.count ( ) / 2;
		bool outer = areas [ static_cast < size_t > ( l ) ] * outer_sign > 0.0f;
		bool flip = outer ? areas [ static_cast < size_t > ( l ) ] < 0.0f : areas [ static_cast < size_t > ( l ) ] > 0.0f;

		for ( int32_t i = 0; flip && i < count / 2; i++ ) {

			base::swap ( loop [ static_cast < size_t > ( i * 2 ) ], loop [ static_cast < size_t > ( ( count - 1 - i ) * 2 ) ] );
			base::swap ( loop [ static_cast < size_t > ( i * 2 + 1 ) ], loop [ static_cast < size_t > ( ( count - 1 - i ) * 2 + 1 ) ] );

		}

		areas [ static_cast < size_t > ( l ) ] = outer ? 1.0f : -1.0f;

	}

	auto place = [ & ] ( float x, float y, float z, float nx, float ny, float nz ) {

		out.positions.push ( x );
		out.positions.push ( depth - z );
		out.positions.push ( y );
		out.normals.push ( nx );
		out.normals.push ( -nz );
		out.normals.push ( ny );
		out.uvs.push ( x );
		out.uvs.push ( y );

		return static_cast < uint32_t > ( out.positions.count ( ) / 3 - 1 );

	};

	for ( int32_t l = 0; l < loops.count ( ); l++ ) {

		if ( areas [ static_cast < size_t > ( l ) ] < 0.0f || loops [ static_cast < size_t > ( l ) ].count ( ) < 6 )
			continue;

		base::list < float > outer = loops [ static_cast < size_t > ( l ) ];
		base::list < base::list < float > > holes;

		for ( int32_t h = 0; h < loops.count ( ); h++ ) {

			const base::list < float >& hole = loops [ static_cast < size_t > ( h ) ];

			if ( areas [ static_cast < size_t > ( h ) ] > 0.0f || hole.count ( ) < 6 )
				continue;

			if ( contour_contains ( loops [ static_cast < size_t > ( l ) ].data ( ), loops [ static_cast < size_t > ( l ) ].count ( ) / 2, hole [ 0 ], hole [ 1 ] ) )
				holes.push ( hole );

		}

		bridge_holes ( outer, holes );

		int32_t count = outer.count ( ) / 2;
		base::list < float > flat;
		base::list < int32_t > pieces;
		const float up [ 3 ] = { 0.0f, 0.0f, 1.0f };

		for ( int32_t i = 0; i < count; i++ ) {

			flat.push ( outer [ static_cast < size_t > ( i * 2 ) ] );
			flat.push ( outer [ static_cast < size_t > ( i * 2 + 1 ) ] );
			flat.push ( 0.0f );

		}

		if ( !ear_clip ( flat.data ( ), count, up, pieces ) )
			continue;

		for ( int32_t side = 0; side < 2; side++ ) {

			uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );
			float z = side ? depth : 0.0f;

			for ( int32_t i = 0; i < count; i++ )
				place ( outer [ static_cast < size_t > ( i * 2 ) ], outer [ static_cast < size_t > ( i * 2 + 1 ) ], z, 0.0f, 0.0f, side ? 1.0f : -1.0f );

			for ( int32_t t = 0; t + 2 < pieces.count ( ); t += 3 ) {

				out.triangles.push ( first + static_cast < uint32_t > ( pieces [ static_cast < size_t > ( t ) ] ) );
				out.triangles.push ( first + static_cast < uint32_t > ( pieces [ static_cast < size_t > ( t + ( side ? 1 : 2 ) ) ] ) );
				out.triangles.push ( first + static_cast < uint32_t > ( pieces [ static_cast < size_t > ( t + ( side ? 2 : 1 ) ) ] ) );

			}

		}

	}

	for ( const base::list < float >& loop : loops ) {

		int32_t count = loop.count ( ) / 2;

		for ( int32_t i = 0; count >= 3 && i < count; i++ ) {

			const float* a = loop.data ( ) + i * 2;
			const float* b = loop.data ( ) + ( ( i + 1 ) % count ) * 2;
			float dx = b [ 0 ] - a [ 0 ];
			float dy = b [ 1 ] - a [ 1 ];
			float length = math::sqrt ( dx * dx + dy * dy );
			float nx = length > 1e-9f ? dy / length : 0.0f;
			float ny = length > 1e-9f ? -dx / length : 0.0f;
			uint32_t a0 = place ( a [ 0 ], a [ 1 ], 0.0f, nx, ny, 0.0f );
			uint32_t b0 = place ( b [ 0 ], b [ 1 ], 0.0f, nx, ny, 0.0f );
			uint32_t b1 = place ( b [ 0 ], b [ 1 ], depth, nx, ny, 0.0f );
			uint32_t a1 = place ( a [ 0 ], a [ 1 ], depth, nx, ny, 0.0f );

			out.triangles.push ( a0 );
			out.triangles.push ( b0 );
			out.triangles.push ( b1 );
			out.triangles.push ( a0 );
			out.triangles.push ( b1 );
			out.triangles.push ( a1 );

		}

	}

	return !out.triangles.empty ( );

}