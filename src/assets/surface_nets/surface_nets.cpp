#include "assets/surface_nets/surface_nets.h"

size_t assets::surface_corner ( const surface_grid& grid, int32_t x, int32_t y, int32_t z ) {

	size_t sx = static_cast < size_t > ( grid.n [ 0 ] + 1 );
	size_t sy = static_cast < size_t > ( grid.n [ 1 ] + 1 );

	return ( static_cast < size_t > ( z ) * sy + static_cast < size_t > ( y ) ) * sx + static_cast < size_t > ( x );

}

void assets::surface_nets ( const surface_grid& grid, base::list < float >& positions, base::list < uint32_t >& triangles ) {

	const int32_t* n = grid.n;
	const float* field = grid.field;
	int32_t sx = n [ 0 ] + 1;
	int32_t sy = n [ 1 ] + 1;
	int32_t sz = n [ 2 ] + 1;
	base::list < int32_t > cell_vertex;

	positions.clear ( );
	triangles.clear ( );
	cell_vertex.fill ( static_cast < size_t > ( n [ 0 ] ) * static_cast < size_t > ( n [ 1 ] ) * static_cast < size_t > ( n [ 2 ] ), -1 );

	auto cell_index = [ & ] ( int32_t x, int32_t y, int32_t z ) {

		return ( static_cast < size_t > ( z ) * static_cast < size_t > ( n [ 1 ] ) + static_cast < size_t > ( y ) ) * static_cast < size_t > ( n [ 0 ] ) + static_cast < size_t > ( x );

	};

	const int32_t edges [ 12 ] [ 2 ] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };

	for ( int32_t z = 0; z < n [ 2 ]; z++ ) {

		for ( int32_t y = 0; y < n [ 1 ]; y++ ) {

			for ( int32_t x = 0; x < n [ 0 ]; x++ ) {

				float values [ 8 ];
				int32_t inside = 0;

				for ( int32_t c = 0; c < 8; c++ ) {

					values [ c ] = field [ surface_corner ( grid, x + ( c & 1 ), y + ( ( c >> 1 ) & 1 ), z + ( ( c >> 2 ) & 1 ) ) ];
					inside += values [ c ] < 0.0f ? 1 : 0;

				}

				if ( inside == 0 || inside == 8 )
					continue;

				float sum [ 3 ] = { };
				int32_t crossings = 0;

				for ( const int32_t* edge : edges ) {

					float d0 = values [ edge [ 0 ] ];
					float d1 = values [ edge [ 1 ] ];

					if ( ( d0 < 0.0f ) == ( d1 < 0.0f ) )
						continue;

					float t = d0 / ( d0 - d1 );

					for ( int32_t k = 0; k < 3; k++ ) {

						float c0 = static_cast < float > ( ( edge [ 0 ] >> k ) & 1 );
						float c1 = static_cast < float > ( ( edge [ 1 ] >> k ) & 1 );

						sum [ k ] += c0 + ( c1 - c0 ) * t;

					}

					crossings++;

				}

				cell_vertex [ cell_index ( x, y, z ) ] = positions.count ( ) / 3;
				positions.push ( grid.low [ 0 ] + ( static_cast < float > ( x ) + sum [ 0 ] / static_cast < float > ( crossings ) ) * grid.cell );
				positions.push ( grid.low [ 1 ] + ( static_cast < float > ( y ) + sum [ 1 ] / static_cast < float > ( crossings ) ) * grid.cell );
				positions.push ( grid.low [ 2 ] + ( static_cast < float > ( z ) + sum [ 2 ] / static_cast < float > ( crossings ) ) * grid.cell );

			}

		}

	}

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		int32_t u_axis = ( axis + 1 ) % 3;
		int32_t v_axis = ( axis + 2 ) % 3;

		for ( int32_t z = 0; z < sz; z++ ) {

			for ( int32_t y = 0; y < sy; y++ ) {

				for ( int32_t x = 0; x < sx; x++ ) {

					int32_t at [ 3 ] = { x, y, z };

					if ( at [ axis ] >= n [ axis ] || at [ u_axis ] < 1 || at [ v_axis ] < 1 || at [ u_axis ] >= n [ u_axis ] || at [ v_axis ] >= n [ v_axis ] )
						continue;

					int32_t next [ 3 ] = { x, y, z };

					next [ axis ]++;

					float d0 = field [ surface_corner ( grid, x, y, z ) ];
					float d1 = field [ surface_corner ( grid, next [ 0 ], next [ 1 ], next [ 2 ] ) ];

					if ( ( d0 < 0.0f ) == ( d1 < 0.0f ) )
						continue;

					int32_t quad [ 4 ];
					bool complete = true;
					const int32_t offsets [ 4 ] [ 2 ] = { { -1, -1 }, { 0, -1 }, { 0, 0 }, { -1, 0 } };

					for ( int32_t q = 0; q < 4; q++ ) {

						int32_t c [ 3 ] = { x, y, z };

						c [ u_axis ] += offsets [ q ] [ 0 ];
						c [ v_axis ] += offsets [ q ] [ 1 ];
						quad [ q ] = cell_vertex [ cell_index ( c [ 0 ], c [ 1 ], c [ 2 ] ) ];
						complete = complete && quad [ q ] >= 0;

					}

					if ( !complete )
						continue;

					if ( d0 >= 0.0f ) {

						int32_t swap = quad [ 1 ];

						quad [ 1 ] = quad [ 3 ];
						quad [ 3 ] = swap;

					}

					auto gap = [ & ] ( int32_t i, int32_t j ) {

						float s = 0.0f;

						for ( int32_t k = 0; k < 3; k++ ) {

							float d = positions [ static_cast < size_t > ( i ) * 3 + static_cast < size_t > ( k ) ] - positions [ static_cast < size_t > ( j ) * 3 + static_cast < size_t > ( k ) ];

							s += d * d;

						}

						return s;

					};

					if ( gap ( quad [ 0 ], quad [ 2 ] ) <= gap ( quad [ 1 ], quad [ 3 ] ) ) {

						const int32_t order [ 6 ] = { quad [ 0 ], quad [ 1 ], quad [ 2 ], quad [ 0 ], quad [ 2 ], quad [ 3 ] };

						for ( int32_t value : order )
							triangles.push ( static_cast < uint32_t > ( value ) );

					} else {

						const int32_t order [ 6 ] = { quad [ 0 ], quad [ 1 ], quad [ 3 ], quad [ 1 ], quad [ 2 ], quad [ 3 ] };

						for ( int32_t value : order )
							triangles.push ( static_cast < uint32_t > ( value ) );

					}

				}

			}

		}

	}

}