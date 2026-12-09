#include "assets/import_corners/import_corners.h"
#include "base/sort/sort.h"

void assets::y_up_corner ( import_corner& corner ) {

	float y = corner.values [ 1 ];
	float ny = corner.values [ 4 ];

	corner.values [ 1 ] = -corner.values [ 2 ];
	corner.values [ 2 ] = y;
	corner.values [ 4 ] = -corner.values [ 5 ];
	corner.values [ 5 ] = ny;

}

void assets::corners_to_mesh ( base::list < import_corner >& corners, bool normals, bool uvs, import_mesh& out ) {

	base::list < int32_t > order;
	base::list < int32_t > vertex_of;

	for ( int32_t i = 0; i < corners.count ( ); i++ )
		order.push ( i );

	auto before = [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 8; k++ ) {

			float x = corners [ static_cast < size_t > ( a ) ].values [ k ];
			float y = corners [ static_cast < size_t > ( b ) ].values [ k ];

			if ( x != y )
				return x < y;

		}

		return a < b;

	};

	base::sort ( order.data ( ), order.count ( ), before );
	vertex_of.fill ( static_cast < size_t > ( corners.count ( ) ), -1 );

	int32_t vertices = 0;

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		int32_t c = order [ static_cast < size_t > ( i ) ];

		if ( i > 0 ) {

			int32_t p = order [ static_cast < size_t > ( i - 1 ) ];
			bool same = true;

			for ( int32_t k = 0; k < 8 && same; k++ )
				same = corners [ static_cast < size_t > ( c ) ].values [ k ] == corners [ static_cast < size_t > ( p ) ].values [ k ];

			if ( same ) {

				vertex_of [ static_cast < size_t > ( c ) ] = vertex_of [ static_cast < size_t > ( p ) ];

				continue;

			}

		}

		const float* v = corners [ static_cast < size_t > ( c ) ].values;

		vertex_of [ static_cast < size_t > ( c ) ] = vertices++;

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( v [ k ] );

		for ( int32_t k = 0; normals && k < 3; k++ )
			out.normals.push ( v [ 3 + k ] );

		for ( int32_t k = 0; uvs && k < 2; k++ )
			out.uvs.push ( v [ 6 + k ] );

	}

	for ( int32_t i = 0; i < corners.count ( ); i++ )
		out.triangles.push ( static_cast < uint32_t > ( vertex_of [ static_cast < size_t > ( i ) ] ) );

}