#include "assets/grid_fill/grid_fill.h"
#include "assets/poly_loops/poly_loops.h"
#include "base/math/math.h"

int32_t assets::grid_fill ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, int32_t span, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	base::list < int32_t > flat;
	base::list < int32_t > starts;
	int32_t filled = 0;
	bool odd = false;

	hole_loops ( mesh, vertices, flat, starts );

	for ( uint32_t value : mesh.triangles )
		out.triangles.push ( value );

	for ( int32_t h = 0; h + 1 < starts.count ( ); h++ ) {

		const int32_t* loop = flat.data ( ) + starts [ static_cast < size_t > ( h ) ];
		int32_t n = starts [ static_cast < size_t > ( h + 1 ) ] - starts [ static_cast < size_t > ( h ) ];

		if ( n < 4 || n % 2 ) {

			odd = odd || n % 2;

			continue;

		}

		float normal [ 3 ];

		if ( !loop_normal ( mesh, loop, n, normal ) )
			continue;

		int32_t half = n / 2;
		int32_t a = span > 0 ? base::max ( 1, base::min ( span, half - 1 ) ) : base::max ( 1, half / 2 );
		int32_t b = half - a;
		int32_t columns = a + 1;
		base::list < int32_t > grid;

		grid.fill ( static_cast < size_t > ( columns * ( b + 1 ) ), -1 );

		auto bottom = [ & ] ( int32_t i ) { return loop [ i ]; };
		auto right = [ & ] ( int32_t j ) { return loop [ a + j ]; };
		auto top = [ & ] ( int32_t i ) { return loop [ 2 * a + b - i ]; };
		auto left = [ & ] ( int32_t j ) { return loop [ ( n - j ) % n ]; };
		auto at = [ & ] ( int32_t v ) { return mesh.positions.data ( ) + static_cast < size_t > ( v ) * 3; };

		for ( int32_t i = 0; i <= a; i++ ) {

			grid [ static_cast < size_t > ( i ) ] = bottom ( i );
			grid [ static_cast < size_t > ( b * columns + i ) ] = top ( i );

		}

		for ( int32_t j = 0; j <= b; j++ ) {

			grid [ static_cast < size_t > ( j * columns ) ] = left ( j );
			grid [ static_cast < size_t > ( j * columns + a ) ] = right ( j );

		}

		for ( int32_t j = 1; j < b; j++ )
			for ( int32_t i = 1; i < a; i++ ) {

				float u = static_cast < float > ( i ) / static_cast < float > ( a );
				float v = static_cast < float > ( j ) / static_cast < float > ( b );
				const float* pb = at ( bottom ( i ) );
				const float* pt = at ( top ( i ) );
				const float* pl = at ( left ( j ) );
				const float* pr = at ( right ( j ) );
				const float* c00 = at ( bottom ( 0 ) );
				const float* c10 = at ( bottom ( a ) );
				const float* c01 = at ( top ( 0 ) );
				const float* c11 = at ( top ( a ) );
				int32_t index = mesh.vertex_count + out.sources.count ( );

				out.sources.push ( bottom ( i ) );
				out.blend_with.push ( top ( i ) );
				out.blend_weight.push ( v );

				for ( int32_t k = 0; k < 3; k++ ) {

					float ruled = ( 1.0f - v ) * pb [ k ] + v * pt [ k ] + ( 1.0f - u ) * pl [ k ] + u * pr [ k ];
					float corners = ( 1.0f - u ) * ( 1.0f - v ) * c00 [ k ] + u * ( 1.0f - v ) * c10 [ k ] + ( 1.0f - u ) * v * c01 [ k ] + u * v * c11 [ k ];

					out.positions.push ( ruled - corners );

				}

				grid [ static_cast < size_t > ( j * columns + i ) ] = index;

			}

		auto position = [ & ] ( int32_t v ) {

			return v < mesh.vertex_count ? at ( v ) : out.positions.data ( ) + static_cast < size_t > ( v - mesh.vertex_count ) * 3;

		};

		auto emit = [ & ] ( int32_t p, int32_t q, int32_t r ) {

			const float* pp = position ( p );
			const float* pq = position ( q );
			const float* pr = position ( r );
			float e [ 3 ] = { pq [ 0 ] - pp [ 0 ], pq [ 1 ] - pp [ 1 ], pq [ 2 ] - pp [ 2 ] };
			float f [ 3 ] = { pr [ 0 ] - pp [ 0 ], pr [ 1 ] - pp [ 1 ], pr [ 2 ] - pp [ 2 ] };
			float c [ 3 ] = { e [ 1 ] * f [ 2 ] - e [ 2 ] * f [ 1 ], e [ 2 ] * f [ 0 ] - e [ 0 ] * f [ 2 ], e [ 0 ] * f [ 1 ] - e [ 1 ] * f [ 0 ] };

			if ( c [ 0 ] * normal [ 0 ] + c [ 1 ] * normal [ 1 ] + c [ 2 ] * normal [ 2 ] < 0.0f )
				base::swap ( q, r );

			out.triangles.push ( static_cast < uint32_t > ( p ) );
			out.triangles.push ( static_cast < uint32_t > ( q ) );
			out.triangles.push ( static_cast < uint32_t > ( r ) );

		};

		for ( int32_t j = 0; j < b; j++ )
			for ( int32_t i = 0; i < a; i++ ) {

				int32_t p00 = grid [ static_cast < size_t > ( j * columns + i ) ];
				int32_t p10 = grid [ static_cast < size_t > ( j * columns + i + 1 ) ];
				int32_t p01 = grid [ static_cast < size_t > ( ( j + 1 ) * columns + i ) ];
				int32_t p11 = grid [ static_cast < size_t > ( ( j + 1 ) * columns + i + 1 ) ];

				emit ( p00, p10, p11 );
				emit ( p00, p11, p01 );

			}

		filled++;

	}

	if ( !filled )
		problem = base::text ( odd ? L"grid fill needs a hole with an even number of border vertices" : L"no closed hole runs through the selected vertices" );

	return filled;

}