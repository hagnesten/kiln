#include "assets/simulate/display/display.h"
#include "base/math/math.h"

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