#include "assets/generators/meta_mesh/meta_mesh.h"
#include "assets/surface_nets/surface_nets.h"
#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"

bool assets::metaball_mesh ( const base::list < float >& balls, float threshold, float cell, mod_mesh& out ) {

	out = mod_mesh ( );

	int32_t count = balls.count ( ) / 4;

	if ( !count )
		return false;

	threshold = base::max ( threshold, 0.05f );

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t b = 0; b < count; b++ ) {

		const float* ball = balls.data ( ) + b * 4;
		float reach = math::abs ( ball [ 3 ] ) * 1.6f / math::sqrt ( threshold );

		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], ball [ k ] - reach );
			high [ k ] = base::max ( high [ k ], ball [ k ] + reach );

		}

	}

	float extent = base::max ( high [ 0 ] - low [ 0 ], base::max ( high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] ) );

	cell = base::max ( cell, extent / static_cast < float > ( meta_cell_limit ) );

	surface_grid grid;
	base::list < float > field;

	for ( int32_t k = 0; k < 3; k++ ) {

		grid.n [ k ] = base::max ( 2, static_cast < int32_t > ( math::ceil ( ( high [ k ] - low [ k ] ) / cell ) ) );
		grid.low [ k ] = low [ k ];

	}

	grid.cell = cell;
	field.resize ( static_cast < size_t > ( grid.n [ 0 ] + 1 ) * static_cast < size_t > ( grid.n [ 1 ] + 1 ) * static_cast < size_t > ( grid.n [ 2 ] + 1 ) );

	for ( int32_t z = 0; z <= grid.n [ 2 ]; z++ )
		for ( int32_t y = 0; y <= grid.n [ 1 ]; y++ )
			for ( int32_t x = 0; x <= grid.n [ 0 ]; x++ ) {

				float p [ 3 ] = { low [ 0 ] + x * cell, low [ 1 ] + y * cell, low [ 2 ] + z * cell };
				float sum = 0.0f;

				for ( int32_t b = 0; b < count; b++ ) {

					const float* ball = balls.data ( ) + b * 4;
					float d2 = ( p [ 0 ] - ball [ 0 ] ) * ( p [ 0 ] - ball [ 0 ] ) + ( p [ 1 ] - ball [ 1 ] ) * ( p [ 1 ] - ball [ 1 ] ) + ( p [ 2 ] - ball [ 2 ] ) * ( p [ 2 ] - ball [ 2 ] );
					float r2 = ball [ 3 ] * ball [ 3 ];
					float sign = ball [ 3 ] < 0.0f ? -1.0f : 1.0f;

					sum += sign * r2 / base::max ( d2, 1e-6f );

				}

				field [ surface_corner ( grid, x, y, z ) ] = threshold - sum;

			}

	grid.field = field.data ( );
	surface_nets ( grid, out.positions, out.triangles );

	if ( out.triangles.empty ( ) )
		return false;

	mesh_normals ( out );

	return true;

}