#include "assets/thumbnail/thumbnail.h"
#include "base/math/math.h"

bool assets::mesh_thumbnail ( const float* positions, int32_t vertex_count, const uint32_t* triangles, int32_t index_count, int32_t size, base::list < uint8_t >& shades ) {

	shades.clear ( );

	if ( !positions || !triangles || vertex_count < 3 || index_count < 3 || size < 4 )
		return false;

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t v = 0; v < vertex_count; v++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], positions [ v * 3 + k ] );
			high [ k ] = base::max ( high [ k ], positions [ v * 3 + k ] );

		}

	float center [ 3 ] = { ( low [ 0 ] + high [ 0 ] ) * 0.5f, ( low [ 1 ] + high [ 1 ] ) * 0.5f, ( low [ 2 ] + high [ 2 ] ) * 0.5f };
	float radius = 0.0f;

	for ( int32_t v = 0; v < vertex_count; v++ ) {

		float dx = positions [ v * 3 ] - center [ 0 ];
		float dy = positions [ v * 3 + 1 ] - center [ 1 ];
		float dz = positions [ v * 3 + 2 ] - center [ 2 ];

		radius = base::max ( radius, dx * dx + dy * dy + dz * dz );

	}

	radius = math::sqrt ( radius );

	if ( radius < 1e-9f )
		return false;

	float yaw_cos = math::cos ( 0.65f );
	float yaw_sin = math::sin ( 0.65f );
	float pitch_cos = math::cos ( 0.42f );
	float pitch_sin = math::sin ( 0.42f );
	float scale = static_cast < float > ( size ) * 0.48f / radius;
	float half = static_cast < float > ( size ) * 0.5f;
	base::list < float > screen;
	base::list < float > depth;
	const float light [ 3 ] = { 0.38f, 0.62f, 0.69f };

	for ( int32_t v = 0; v < vertex_count; v++ ) {

		float x = center [ 0 ] - positions [ v * 3 ];
		float y = positions [ v * 3 + 2 ] - center [ 2 ];
		float z = positions [ v * 3 + 1 ] - center [ 1 ];
		float turned_x = x * yaw_cos - z * yaw_sin;
		float turned_z = z * yaw_cos + x * yaw_sin;
		float lifted_y = y * pitch_cos - turned_z * pitch_sin;
		float lifted_z = turned_z * pitch_cos + y * pitch_sin;

		screen.push ( half + turned_x * scale );
		screen.push ( half - lifted_y * scale );
		screen.push ( lifted_z );

	}

	shades.resize ( static_cast < size_t > ( size * size ) );
	depth.resize ( static_cast < size_t > ( size * size ) );

	for ( int32_t i = 0; i < size * size; i++ ) {

		shades [ static_cast < size_t > ( i ) ] = 0;
		depth [ static_cast < size_t > ( i ) ] = -1e30f;

	}

	for ( int32_t t = 0; t + 2 < index_count; t += 3 ) {

		uint32_t ia = triangles [ t ];
		uint32_t ib = triangles [ t + 1 ];
		uint32_t ic = triangles [ t + 2 ];

		if ( ia >= static_cast < uint32_t > ( vertex_count ) || ib >= static_cast < uint32_t > ( vertex_count ) || ic >= static_cast < uint32_t > ( vertex_count ) )
			continue;

		const float* a = screen.data ( ) + ia * 3;
		const float* b = screen.data ( ) + ib * 3;
		const float* c = screen.data ( ) + ic * 3;
		float ux = ( b [ 0 ] - a [ 0 ] ) / scale;
		float uy = ( a [ 1 ] - b [ 1 ] ) / scale;
		float uz = b [ 2 ] - a [ 2 ];
		float vx = ( c [ 0 ] - a [ 0 ] ) / scale;
		float vy = ( a [ 1 ] - c [ 1 ] ) / scale;
		float vz = c [ 2 ] - a [ 2 ];
		float nx = uy * vz - uz * vy;
		float ny = uz * vx - ux * vz;
		float nz = ux * vy - uy * vx;
		float length = math::sqrt ( nx * nx + ny * ny + nz * nz );
		float area = ( b [ 0 ] - a [ 0 ] ) * ( c [ 1 ] - a [ 1 ] ) - ( c [ 0 ] - a [ 0 ] ) * ( b [ 1 ] - a [ 1 ] );

		if ( length < 1e-20f || math::abs ( area ) < 1e-9f )
			continue;

		float lit = math::abs ( nx * light [ 0 ] + ny * light [ 1 ] + nz * light [ 2 ] ) / length;
		uint8_t shade = static_cast < uint8_t > ( base::clamp ( 40.0f + lit * 215.0f, 1.0f, 255.0f ) );
		int32_t left = base::max ( static_cast < int32_t > ( math::floor ( base::min ( a [ 0 ], base::min ( b [ 0 ], c [ 0 ] ) ) ) ), 0 );
		int32_t right = base::min ( static_cast < int32_t > ( math::ceil ( base::max ( a [ 0 ], base::max ( b [ 0 ], c [ 0 ] ) ) ) ), size - 1 );
		int32_t top = base::max ( static_cast < int32_t > ( math::floor ( base::min ( a [ 1 ], base::min ( b [ 1 ], c [ 1 ] ) ) ) ), 0 );
		int32_t bottom = base::min ( static_cast < int32_t > ( math::ceil ( base::max ( a [ 1 ], base::max ( b [ 1 ], c [ 1 ] ) ) ) ), size - 1 );

		for ( int32_t py = top; py <= bottom; py++ )
			for ( int32_t px = left; px <= right; px++ ) {

				float sx = static_cast < float > ( px ) + 0.5f;
				float sy = static_cast < float > ( py ) + 0.5f;
				float w0 = ( ( b [ 0 ] - sx ) * ( c [ 1 ] - sy ) - ( c [ 0 ] - sx ) * ( b [ 1 ] - sy ) ) / area;
				float w1 = ( ( c [ 0 ] - sx ) * ( a [ 1 ] - sy ) - ( a [ 0 ] - sx ) * ( c [ 1 ] - sy ) ) / area;
				float w2 = 1.0f - w0 - w1;

				if ( w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f )
					continue;

				float z = w0 * a [ 2 ] + w1 * b [ 2 ] + w2 * c [ 2 ];
				size_t cell = static_cast < size_t > ( py * size + px );

				if ( z <= depth [ cell ] )
					continue;

				depth [ cell ] = z;
				shades [ cell ] = shade;

			}

	}

	return thumbnail_coverage ( shades ) > 0;

}

int32_t assets::thumbnail_coverage ( const base::list < uint8_t >& shades ) {

	int32_t covered = 0;

	for ( uint8_t shade : shades )
		covered += shade ? 1 : 0;

	return covered;

}