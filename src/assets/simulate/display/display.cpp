#include "assets/simulate/display/display.h"
#include "assets/surface_nets/surface_nets.h"
#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void assets::taubin_smooth ( mod_mesh& mesh, int32_t rounds ) {

	int32_t count = mesh.positions.count ( ) / 3;

	if ( count < 4 || rounds <= 0 )
		return;

	base::list < int32_t > degree;
	base::list < float > sum;
	base::list < float > moved;

	degree.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t c = 0; c < 3; c++ )
			degree [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + c ) ] ) ] += 2;

	for ( int32_t pass = 0; pass < rounds * 2; pass++ ) {

		float factor = pass % 2 ? -0.53f : 0.5f;

		sum.fill ( static_cast < size_t > ( count ) * 3, 0.0f );

		for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
			for ( int32_t c = 0; c < 3; c++ ) {

				int32_t self = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t + c ) ] );
				int32_t next = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t + ( c + 1 ) % 3 ) ] );
				int32_t last = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t + ( c + 2 ) % 3 ) ] );

				for ( int32_t k = 0; k < 3; k++ )
					sum [ static_cast < size_t > ( self * 3 + k ) ] += mesh.positions [ static_cast < size_t > ( next * 3 + k ) ] + mesh.positions [ static_cast < size_t > ( last * 3 + k ) ];

			}

		moved = mesh.positions;

		for ( int32_t v = 0; v < count; v++ ) {

			int32_t links = degree [ static_cast < size_t > ( v ) ];

			if ( !links )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				float mean = sum [ static_cast < size_t > ( v * 3 + k ) ] / static_cast < float > ( links );

				moved [ static_cast < size_t > ( v * 3 + k ) ] += ( mean - mesh.positions [ static_cast < size_t > ( v * 3 + k ) ] ) * factor;

			}

		}

		mesh.positions = static_cast < base::list < float >&& > ( moved );

	}

}

float assets::surface_roughness ( const mod_mesh& mesh ) {

	if ( mesh.normals.count ( ) != mesh.positions.count ( ) || mesh.triangles.empty ( ) )
		return 0.0f;

	double total = 0.0;
	int32_t edges = 0;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t c = 0; c < 3; c++ ) {

			const float* a = mesh.normals.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + c ) ] ) * 3;
			const float* b = mesh.normals.data ( ) + static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + ( c + 1 ) % 3 ) ] ) * 3;

			total += 1.0 - static_cast < double > ( base::clamp ( a [ 0 ] * b [ 0 ] + a [ 1 ] * b [ 1 ] + a [ 2 ] * b [ 2 ], -1.0f, 1.0f ) );
			edges++;

		}

	return static_cast < float > ( total / static_cast < double > ( base::max ( edges, 1 ) ) );

}

bool assets::fluid_surface ( const sim_cache& cache, int32_t frame, mod_mesh& out, int32_t rounds ) {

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
	float reach = size * ( rounds > 0 ? fluid_blur_reach : 1.5f );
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

	int32_t sides [ 3 ] = { grid.n [ 0 ] + 1, grid.n [ 1 ] + 1, grid.n [ 2 ] + 1 };
	base::list < float > blurred;

	for ( int32_t pass = 0; pass < ( rounds > 0 ? fluid_blur_passes : 0 ); pass++ )
		for ( int32_t axis = 0; axis < 3; axis++ ) {

			int32_t step = axis == 0 ? 1 : axis == 1 ? sides [ 0 ] : sides [ 0 ] * sides [ 1 ];

			blurred = field;

			for ( int32_t z = 0; z < sides [ 2 ]; z++ )
				for ( int32_t y = 0; y < sides [ 1 ]; y++ )
					for ( int32_t x = 0; x < sides [ 0 ]; x++ ) {

						int32_t at = ( z * sides [ 1 ] + y ) * sides [ 0 ] + x;
						int32_t place = axis == 0 ? x : axis == 1 ? y : z;

						if ( place == 0 || place == sides [ axis ] - 1 )
							continue;

						blurred [ static_cast < size_t > ( at ) ] = ( field [ static_cast < size_t > ( at - step ) ] + field [ static_cast < size_t > ( at ) ] * 2.0f + field [ static_cast < size_t > ( at + step ) ] ) * 0.25f;

					}

			field = static_cast < base::list < float >&& > ( blurred );

		}

	grid.field = field.data ( );
	surface_nets ( grid, out.positions, out.triangles );

	if ( out.triangles.empty ( ) )
		return false;

	taubin_smooth ( out, rounds );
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