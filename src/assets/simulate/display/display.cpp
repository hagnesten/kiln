#include "assets/simulate/display/display.h"
#include "assets/surface_nets/surface_nets.h"
#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool assets::fluid_surface ( const sim_cache& cache, int32_t frame, mod_mesh& out ) {

	out = mod_mesh ( );

	if ( cache.frames <= 0 || cache.grid [ 0 ] <= 0 )
		return false;

	frame = base::clamp ( frame, 0, cache.frames - 1 );

	const float* read = cache.data.data ( ) + static_cast < size_t > ( frame ) * static_cast < size_t > ( cache.stride );
	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
	double sizes = 0.0;
	int32_t alive = 0;

	for ( int32_t i = 0; i < cache.grid [ 0 ]; i++ ) {

		const float* p = read + i * 4;

		if ( p [ 3 ] <= 0.0f )
			continue;

		sizes += p [ 3 ];
		alive++;

		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], p [ k ] );
			high [ k ] = base::max ( high [ k ], p [ k ] );

		}

	}

	if ( !alive )
		return false;

	float size = static_cast < float > ( sizes / static_cast < double > ( alive ) );
	float reach = size * 1.5f;
	float extent = base::max ( high [ 0 ] - low [ 0 ], base::max ( high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] ) ) + reach * 2.0f;
	float cell = base::max ( size * 0.6f, extent / static_cast < float > ( fluid_surface_cells ) );
	surface_grid grid;
	base::list < float > field;

	for ( int32_t k = 0; k < 3; k++ ) {

		grid.low [ k ] = low [ k ] - reach;
		grid.n [ k ] = base::max ( 2, static_cast < int32_t > ( math::ceil ( ( high [ k ] - low [ k ] + reach * 2.0f ) / cell ) ) );

	}

	grid.cell = cell;
	field.fill ( static_cast < size_t > ( grid.n [ 0 ] + 1 ) * static_cast < size_t > ( grid.n [ 1 ] + 1 ) * static_cast < size_t > ( grid.n [ 2 ] + 1 ), 0.5f );

	for ( int32_t i = 0; i < cache.grid [ 0 ]; i++ ) {

		const float* p = read + i * 4;

		if ( p [ 3 ] <= 0.0f )
			continue;

		int32_t from [ 3 ];
		int32_t to [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			from [ k ] = base::max ( 0, static_cast < int32_t > ( math::floor ( ( p [ k ] - reach - grid.low [ k ] ) / cell ) ) );
			to [ k ] = base::min ( grid.n [ k ], static_cast < int32_t > ( math::ceil ( ( p [ k ] + reach - grid.low [ k ] ) / cell ) ) );

		}

		for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ )
			for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ )
				for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

					float d [ 3 ] = { grid.low [ 0 ] + static_cast < float > ( x ) * cell - p [ 0 ], grid.low [ 1 ] + static_cast < float > ( y ) * cell - p [ 1 ], grid.low [ 2 ] + static_cast < float > ( z ) * cell - p [ 2 ] };
					float closeness = 1.0f - ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] ) / ( reach * reach );

					if ( closeness > 0.0f )
						field [ surface_corner ( grid, x, y, z ) ] -= closeness * closeness * closeness;

				}

	}

	grid.field = field.data ( );
	surface_nets ( grid, out.positions, out.triangles );

	if ( out.triangles.empty ( ) )
		return false;

	mesh_normals ( out );

	return true;

}

void assets::append_octahedron ( mod_mesh& out, const float* center, float radius ) {

	const float corners [ 6 ] [ 3 ] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
	const int32_t faces [ 8 ] [ 3 ] = { { 0, 2, 4 }, { 2, 1, 4 }, { 1, 3, 4 }, { 3, 0, 4 }, { 2, 0, 5 }, { 1, 2, 5 }, { 3, 1, 5 }, { 0, 3, 5 } };

	for ( int32_t f = 0; f < 8; f++ ) {

		float normal [ 3 ] = { };

		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t k = 0; k < 3; k++ )
				normal [ k ] += corners [ faces [ f ] [ c ] ] [ k ] / 1.7320508f;

		for ( int32_t c = 0; c < 3; c++ ) {

			uint32_t index = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

			for ( int32_t k = 0; k < 3; k++ ) {

				out.positions.push ( center [ k ] + corners [ faces [ f ] [ c ] ] [ k ] * radius );
				out.normals.push ( normal [ k ] );

			}

			out.uvs.push ( 0.0f );
			out.uvs.push ( 0.0f );
			out.triangles.push ( index );

		}

	}

}

void assets::particle_shapes ( const sim_cache& cache, int32_t frame, mod_mesh& out ) {

	if ( cache.frames <= 0 || cache.grid [ 0 ] <= 0 )
		return;

	frame = base::clamp ( frame, 0, cache.frames - 1 );

	const float* read = cache.data.data ( ) + static_cast < size_t > ( frame ) * static_cast < size_t > ( cache.stride );

	for ( int32_t i = 0; i < cache.grid [ 0 ]; i++ )
		if ( read [ i * 4 + 3 ] > 0.0f )
			append_octahedron ( out, read + i * 4, read [ i * 4 + 3 ] * 0.5f );

}

void assets::hair_shapes ( const sim_cache& cache, int32_t frame, float thickness, mod_mesh& out ) {

	if ( cache.frames <= 0 || cache.grid [ 0 ] <= 0 || cache.grid [ 1 ] < 2 )
		return;

	frame = base::clamp ( frame, 0, cache.frames - 1 );

	const float* read = cache.data.data ( ) + static_cast < size_t > ( frame ) * static_cast < size_t > ( cache.stride );
	int32_t knots = cache.grid [ 1 ];
	float radius = base::max ( thickness * 0.5f, 0.005f );

	for ( int32_t s = 0; s < cache.grid [ 0 ]; s++ ) {

		const float* chain = read + s * knots * 3;
		uint32_t base_index = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

		for ( int32_t j = 0; j < knots; j++ ) {

			const float* at = chain + j * 3;
			const float* from = chain + base::max ( j - 1, 0 ) * 3;
			const float* to = chain + base::min ( j + 1, knots - 1 ) * 3;
			float d [ 3 ] = { to [ 0 ] - from [ 0 ], to [ 1 ] - from [ 1 ], to [ 2 ] - from [ 2 ] };
			float length = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

			for ( int32_t k = 0; k < 3; k++ )
				d [ k ] /= base::max ( length, 1e-6f );

			float side [ 3 ] = { math::abs ( d [ 2 ] ) < 0.9f ? -d [ 1 ] : 0.0f, math::abs ( d [ 2 ] ) < 0.9f ? d [ 0 ] : -d [ 2 ], math::abs ( d [ 2 ] ) < 0.9f ? 0.0f : d [ 1 ] };
			float side_length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] );

			for ( int32_t k = 0; k < 3; k++ )
				side [ k ] /= base::max ( side_length, 1e-6f );

			float up [ 3 ] = { d [ 1 ] * side [ 2 ] - d [ 2 ] * side [ 1 ], d [ 2 ] * side [ 0 ] - d [ 0 ] * side [ 2 ], d [ 0 ] * side [ 1 ] - d [ 1 ] * side [ 0 ] };
			float taper = radius * ( 1.0f - 0.8f * static_cast < float > ( j ) / static_cast < float > ( knots - 1 ) );

			for ( int32_t r = 0; r < 3; r++ ) {

				float angle = 6.2831853f * static_cast < float > ( r ) / 3.0f;
				float c = math::cos ( angle );
				float n = math::sin ( angle );

				for ( int32_t k = 0; k < 3; k++ ) {

					float normal = side [ k ] * c + up [ k ] * n;

					out.positions.push ( at [ k ] + normal * taper );
					out.normals.push ( normal );

				}

				out.uvs.push ( static_cast < float > ( r ) / 3.0f );
				out.uvs.push ( static_cast < float > ( j ) / static_cast < float > ( knots - 1 ) );

			}

		}

		for ( int32_t j = 0; j + 1 < knots; j++ )
			for ( int32_t r = 0; r < 3; r++ ) {

				uint32_t a = base_index + static_cast < uint32_t > ( j * 3 + r );
				uint32_t b = base_index + static_cast < uint32_t > ( j * 3 + ( r + 1 ) % 3 );
				uint32_t c = a + 3;
				uint32_t d = b + 3;

				out.triangles.push ( a );
				out.triangles.push ( b );
				out.triangles.push ( d );
				out.triangles.push ( a );
				out.triangles.push ( d );
				out.triangles.push ( c );

			}

	}

}