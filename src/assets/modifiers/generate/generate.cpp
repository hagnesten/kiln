#include "assets/modifiers/generate/generate.h"
#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"
#include "base/sort/sort.h"

void assets::unique_edges ( const mod_mesh& mesh, base::list < uint32_t >& out ) {

	base::list < uint64_t > keys;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t e = 0; e < 3; e++ ) {

			uint32_t a = mesh.triangles [ static_cast < size_t > ( t + e ) ];
			uint32_t b = mesh.triangles [ static_cast < size_t > ( t + ( e + 1 ) % 3 ) ];

			if ( a != b )
				keys.push ( static_cast < uint64_t > ( base::min ( a, b ) ) << 32 | static_cast < uint64_t > ( base::max ( a, b ) ) );

		}

	base::sort ( keys.data ( ), keys.count ( ), [ ] ( uint64_t a, uint64_t b ) {

		return a < b;

	} );

	out.clear ( );

	for ( int32_t i = 0; i < keys.count ( ); i++ ) {

		if ( i && keys [ static_cast < size_t > ( i ) ] == keys [ static_cast < size_t > ( i - 1 ) ] )
			continue;

		out.push ( static_cast < uint32_t > ( keys [ static_cast < size_t > ( i ) ] >> 32 ) );
		out.push ( static_cast < uint32_t > ( keys [ static_cast < size_t > ( i ) ] & 0xFFFFFFFFu ) );

	}

}

void assets::wireframe_mesh ( mod_mesh& mesh, float thickness ) {

	base::list < uint32_t > edges;
	mod_mesh out;
	float half = base::max ( thickness, 1e-4f ) * 0.5f;

	unique_edges ( mesh, edges );

	for ( int32_t e = 0; e + 1 < edges.count ( ); e += 2 ) {

		const float* a = mesh.positions.data ( ) + edges [ static_cast < size_t > ( e ) ] * 3;
		const float* b = mesh.positions.data ( ) + edges [ static_cast < size_t > ( e + 1 ) ] * 3;
		math::vec3 along ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] );

		if ( math::dot ( along, along ) < 1e-16f )
			continue;

		math::vec3 dir = math::normalize ( along );
		math::vec3 helper = math::abs ( dir.z ) < 0.9f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
		math::vec3 side = math::normalize ( math::cross ( dir, helper ) );
		math::vec3 up = math::cross ( side, dir );
		uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );
		const float* ends [ 2 ] = { a, b };

		for ( int32_t end = 0; end < 2; end++ )
			for ( int32_t c = 0; c < 4; c++ ) {

				float sx = c == 0 || c == 3 ? -half : half;
				float sy = c < 2 ? -half : half;
				float extend = end ? half : -half;

				out.positions.push ( ends [ end ] [ 0 ] + side.x * sx + up.x * sy + dir.x * extend );
				out.positions.push ( ends [ end ] [ 1 ] + side.y * sx + up.y * sy + dir.y * extend );
				out.positions.push ( ends [ end ] [ 2 ] + side.z * sx + up.z * sy + dir.z * extend );

			}

		const uint32_t quads [ 6 ] [ 4 ] = { { 0, 1, 5, 4 }, { 1, 2, 6, 5 }, { 2, 3, 7, 6 }, { 3, 0, 4, 7 }, { 3, 2, 1, 0 }, { 4, 5, 6, 7 } };

		for ( const uint32_t* quad : quads ) {

			out.triangles.push ( first + quad [ 0 ] );
			out.triangles.push ( first + quad [ 1 ] );
			out.triangles.push ( first + quad [ 2 ] );
			out.triangles.push ( first + quad [ 0 ] );
			out.triangles.push ( first + quad [ 2 ] );
			out.triangles.push ( first + quad [ 3 ] );

		}

	}

	mesh = static_cast < mod_mesh&& > ( out );

}

void assets::skin_mesh ( mod_mesh& mesh, float radius ) {

	base::list < uint32_t > edges;
	mod_mesh out;
	float r = base::max ( radius, 1e-4f );
	int32_t count = mesh.positions.count ( ) / 3;

	unique_edges ( mesh, edges );

	for ( int32_t e = 0; e + 1 < edges.count ( ); e += 2 ) {

		const float* a = mesh.positions.data ( ) + edges [ static_cast < size_t > ( e ) ] * 3;
		const float* b = mesh.positions.data ( ) + edges [ static_cast < size_t > ( e + 1 ) ] * 3;
		math::vec3 along ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] );

		if ( math::dot ( along, along ) < 1e-16f )
			continue;

		math::vec3 dir = math::normalize ( along );
		math::vec3 helper = math::abs ( dir.z ) < 0.9f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
		math::vec3 side = math::normalize ( math::cross ( dir, helper ) );
		math::vec3 up = math::cross ( side, dir );
		uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );
		const float* ends [ 2 ] = { a, b };

		for ( int32_t end = 0; end < 2; end++ )
			for ( int32_t s = 0; s < skin_sides; s++ ) {

				float sine = 0.0f;
				float cosine = 1.0f;

				math::sin_cos ( 6.28318531f * static_cast < float > ( s ) / skin_sides, sine, cosine );
				out.positions.push ( ends [ end ] [ 0 ] + ( side.x * cosine + up.x * sine ) * r );
				out.positions.push ( ends [ end ] [ 1 ] + ( side.y * cosine + up.y * sine ) * r );
				out.positions.push ( ends [ end ] [ 2 ] + ( side.z * cosine + up.z * sine ) * r );

			}

		for ( int32_t s = 0; s < skin_sides; s++ ) {

			uint32_t s0 = first + static_cast < uint32_t > ( s );
			uint32_t s1 = first + static_cast < uint32_t > ( ( s + 1 ) % skin_sides );

			out.triangles.push ( s0 );
			out.triangles.push ( s1 );
			out.triangles.push ( s1 + skin_sides );
			out.triangles.push ( s0 );
			out.triangles.push ( s1 + skin_sides );
			out.triangles.push ( s0 + skin_sides );

		}

	}

	const float octa [ 6 ] [ 3 ] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
	const uint32_t faces [ 8 ] [ 3 ] = { { 0, 2, 4 }, { 2, 1, 4 }, { 1, 3, 4 }, { 3, 0, 4 }, { 2, 0, 5 }, { 1, 2, 5 }, { 3, 1, 5 }, { 0, 3, 5 } };

	for ( int32_t v = 0; v < count; v++ ) {

		uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

		for ( const float* corner : octa )
			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( mesh.positions [ static_cast < size_t > ( v * 3 + k ) ] + corner [ k ] * r * 1.08f );

		for ( const uint32_t* face : faces )
			for ( int32_t k = 0; k < 3; k++ )
				out.triangles.push ( first + face [ k ] );

	}

	mesh = static_cast < mod_mesh&& > ( out );

}

void assets::screw_mesh ( mod_mesh& mesh, float angle, int32_t steps, int32_t axis, float rise ) {

	base::list < uint32_t > edges;
	mod_mesh out;
	int32_t count = mesh.positions.count ( ) / 3;
	int32_t rings = base::clamp ( steps, 1, 512 );
	int32_t a = base::clamp ( axis, 0, 2 );
	int32_t u = ( a + 1 ) % 3;
	int32_t w = ( a + 2 ) % 3;

	unique_edges ( mesh, edges );

	for ( int32_t r = 0; r <= rings; r++ ) {

		float t = static_cast < float > ( r ) / static_cast < float > ( rings );
		float sine = 0.0f;
		float cosine = 1.0f;

		math::sin_cos ( math::radians ( angle ) * t, sine, cosine );

		for ( int32_t v = 0; v < count; v++ ) {

			const float* p = mesh.positions.data ( ) + v * 3;
			float made [ 3 ];

			made [ a ] = p [ a ] + rise * t;
			made [ u ] = p [ u ] * cosine - p [ w ] * sine;
			made [ w ] = p [ u ] * sine + p [ w ] * cosine;

			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( made [ k ] );

		}

	}

	for ( int32_t r = 0; r < rings; r++ )
		for ( int32_t e = 0; e + 1 < edges.count ( ); e += 2 ) {

			uint32_t p0 = static_cast < uint32_t > ( r * count ) + edges [ static_cast < size_t > ( e ) ];
			uint32_t p1 = static_cast < uint32_t > ( r * count ) + edges [ static_cast < size_t > ( e + 1 ) ];
			uint32_t q0 = p0 + static_cast < uint32_t > ( count );
			uint32_t q1 = p1 + static_cast < uint32_t > ( count );

			out.triangles.push ( p0 );
			out.triangles.push ( p1 );
			out.triangles.push ( q1 );
			out.triangles.push ( p0 );
			out.triangles.push ( q1 );
			out.triangles.push ( q0 );

		}

	mesh = static_cast < mod_mesh&& > ( out );

}