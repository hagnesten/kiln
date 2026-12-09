#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"
#include "base/sort/sort.h"

void assets::mesh_normals ( mod_mesh& mesh ) {

	int32_t count = mesh.positions.count ( ) / 3;

	mesh.normals.clear ( );
	mesh.normals.fill ( static_cast < size_t > ( count ) * 3, 0.0f );

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		uint32_t index [ 3 ] = { mesh.triangles [ static_cast < size_t > ( t ) ], mesh.triangles [ static_cast < size_t > ( t + 1 ) ], mesh.triangles [ static_cast < size_t > ( t + 2 ) ] };

		if ( index [ 0 ] >= static_cast < uint32_t > ( count ) || index [ 1 ] >= static_cast < uint32_t > ( count ) || index [ 2 ] >= static_cast < uint32_t > ( count ) )
			continue;

		const float* a = mesh.positions.data ( ) + index [ 0 ] * 3;
		const float* b = mesh.positions.data ( ) + index [ 1 ] * 3;
		const float* c = mesh.positions.data ( ) + index [ 2 ] * 3;
		math::vec3 face = math::cross ( math::vec3 ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] ), math::vec3 ( c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] ) );

		for ( uint32_t corner : index ) {

			mesh.normals [ corner * 3 ] += face.x;
			mesh.normals [ corner * 3 + 1 ] += face.y;
			mesh.normals [ corner * 3 + 2 ] += face.z;

		}

	}

	for ( int32_t v = 0; v < count; v++ ) {

		float* n = mesh.normals.data ( ) + v * 3;
		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			n [ k ] = length > 1e-12f ? n [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

	}

}

void assets::mesh_bounds ( const mod_mesh& mesh, float* low, float* high ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		low [ k ] = 0.0f;
		high [ k ] = 0.0f;

	}

	for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			float value = mesh.positions [ static_cast < size_t > ( v + k ) ];

			low [ k ] = v == 0 ? value : base::min ( low [ k ], value );
			high [ k ] = v == 0 ? value : base::max ( high [ k ], value );

		}

}

void assets::append_mesh ( mod_mesh& out, const mod_mesh& part ) {

	uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );
	int32_t count = part.positions.count ( ) / 3;
	bool uv_out = out.uvs.count ( ) == static_cast < int32_t > ( first ) * 2;
	bool uv_in = part.uvs.count ( ) == count * 2;

	for ( float value : part.positions )
		out.positions.push ( value );

	for ( int32_t v = 0; uv_out && v < count; v++ ) {

		out.uvs.push ( uv_in ? part.uvs [ static_cast < size_t > ( v * 2 ) ] : 0.0f );
		out.uvs.push ( uv_in ? part.uvs [ static_cast < size_t > ( v * 2 + 1 ) ] : 0.0f );

	}

	for ( uint32_t index : part.triangles )
		out.triangles.push ( index + first );

}

void assets::mirror_mesh ( mod_mesh& mesh, int32_t axis, float merge ) {

	int32_t a = base::clamp ( axis, 0, 2 );
	mod_mesh copy = mesh;

	for ( int32_t v = 0; v + 2 < copy.positions.count ( ); v += 3 )
		copy.positions [ static_cast < size_t > ( v + a ) ] = -copy.positions [ static_cast < size_t > ( v + a ) ];

	for ( int32_t t = 0; t + 2 < copy.triangles.count ( ); t += 3 )
		base::swap ( copy.triangles [ static_cast < size_t > ( t + 1 ) ], copy.triangles [ static_cast < size_t > ( t + 2 ) ] );

	append_mesh ( mesh, copy );

	if ( merge > 0.0f )
		weld_mesh ( mesh, merge );

}

void assets::array_mesh ( mod_mesh& mesh, int32_t count, const float* offset ) {

	int32_t copies = base::clamp ( count, 1, 1000 );
	mod_mesh base_mesh = mesh;
	int32_t vertices = base_mesh.positions.count ( ) / 3;

	if ( static_cast < int64_t > ( vertices ) * copies > modifier_vertex_limit )
		copies = base::max ( 1, modifier_vertex_limit / base::max ( vertices, 1 ) );

	for ( int32_t c = 1; c < copies; c++ ) {

		mod_mesh copy = base_mesh;

		for ( int32_t v = 0; v + 2 < copy.positions.count ( ); v += 3 )
			for ( int32_t k = 0; k < 3; k++ )
				copy.positions [ static_cast < size_t > ( v + k ) ] += offset [ k ] * static_cast < float > ( c );

		append_mesh ( mesh, copy );

	}

}

void assets::weld_mesh ( mod_mesh& mesh, float distance ) {

	int32_t count = mesh.positions.count ( ) / 3;
	float cell = base::max ( distance, weld_cell_floor );
	base::list < int32_t > order;
	base::list < int64_t > keys;
	base::list < int32_t > target;

	target.resize ( static_cast < size_t > ( count ) );

	for ( int32_t v = 0; v < count; v++ ) {

		const float* p = mesh.positions.data ( ) + v * 3;
		int64_t kx = static_cast < int64_t > ( math::floor ( p [ 0 ] / cell + 0.5f ) );
		int64_t ky = static_cast < int64_t > ( math::floor ( p [ 1 ] / cell + 0.5f ) );
		int64_t kz = static_cast < int64_t > ( math::floor ( p [ 2 ] / cell + 0.5f ) );

		keys.push ( ( kx * 73856093LL ) ^ ( ky * 19349663LL ) ^ ( kz * 83492791LL ) );
		order.push ( v );
		target [ static_cast < size_t > ( v ) ] = v;

	}

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		return keys [ static_cast < size_t > ( a ) ] < keys [ static_cast < size_t > ( b ) ];

	} );

	for ( int32_t i = 0; i < count; ) {

		int32_t end = i;

		while ( end < count && keys [ static_cast < size_t > ( order [ static_cast < size_t > ( end ) ] ) ] == keys [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ] )
			end++;

		for ( int32_t a = i; a < end; a++ ) {

			int32_t va = order [ static_cast < size_t > ( a ) ];

			if ( target [ static_cast < size_t > ( va ) ] != va )
				continue;

			for ( int32_t b = a + 1; b < end; b++ ) {

				int32_t vb = order [ static_cast < size_t > ( b ) ];
				const float* pa = mesh.positions.data ( ) + va * 3;
				const float* pb = mesh.positions.data ( ) + vb * 3;
				float dx = pa [ 0 ] - pb [ 0 ];
				float dy = pa [ 1 ] - pb [ 1 ];
				float dz = pa [ 2 ] - pb [ 2 ];

				if ( target [ static_cast < size_t > ( vb ) ] == vb && dx * dx + dy * dy + dz * dz <= distance * distance )
					target [ static_cast < size_t > ( vb ) ] = va;

			}

		}

		i = end;

	}

	base::list < int32_t > fresh;
	mod_mesh out;
	bool uvs = mesh.uvs.count ( ) == count * 2;

	fresh.fill ( static_cast < size_t > ( count ), -1 );

	for ( int32_t v = 0; v < count; v++ ) {

		if ( target [ static_cast < size_t > ( v ) ] != v )
			continue;

		fresh [ static_cast < size_t > ( v ) ] = out.positions.count ( ) / 3;

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( mesh.positions [ static_cast < size_t > ( v * 3 + k ) ] );

		for ( int32_t k = 0; uvs && k < 2; k++ )
			out.uvs.push ( mesh.uvs [ static_cast < size_t > ( v * 2 + k ) ] );

	}

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		uint32_t made [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t index = mesh.triangles [ static_cast < size_t > ( t + k ) ];

			made [ k ] = index < static_cast < uint32_t > ( count ) ? static_cast < uint32_t > ( fresh [ static_cast < size_t > ( target [ index ] ) ] ) : 0u;

		}

		if ( made [ 0 ] == made [ 1 ] || made [ 1 ] == made [ 2 ] || made [ 0 ] == made [ 2 ] )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			out.triangles.push ( made [ k ] );

	}

	mesh = static_cast < mod_mesh&& > ( out );

}

void assets::smooth_mesh ( mod_mesh& mesh, float factor, int32_t iterations ) {

	int32_t count = mesh.positions.count ( ) / 3;
	base::list < float > sum;
	base::list < int32_t > links;

	for ( int32_t pass = 0; pass < base::clamp ( iterations, 1, 200 ); pass++ ) {

		sum.clear ( );
		links.clear ( );
		sum.fill ( static_cast < size_t > ( count ) * 3, 0.0f );
		links.fill ( static_cast < size_t > ( count ), 0 );

		for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
			for ( int32_t e = 0; e < 3; e++ ) {

				uint32_t a = mesh.triangles [ static_cast < size_t > ( t + e ) ];
				uint32_t b = mesh.triangles [ static_cast < size_t > ( t + ( e + 1 ) % 3 ) ];

				if ( a >= static_cast < uint32_t > ( count ) || b >= static_cast < uint32_t > ( count ) )
					continue;

				for ( int32_t k = 0; k < 3; k++ ) {

					sum [ a * 3 + k ] += mesh.positions [ b * 3 + k ];
					sum [ b * 3 + k ] += mesh.positions [ a * 3 + k ];

				}

				links [ a ]++;
				links [ b ]++;

			}

		for ( int32_t v = 0; v < count; v++ ) {

			if ( !links [ static_cast < size_t > ( v ) ] )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				float average = sum [ static_cast < size_t > ( v * 3 + k ) ] / static_cast < float > ( links [ static_cast < size_t > ( v ) ] );
				float& value = mesh.positions [ static_cast < size_t > ( v * 3 + k ) ];

				value += ( average - value ) * base::clamp ( factor, 0.0f, 1.0f );

			}

		}

	}

}

float assets::value_noise ( float x, float y, float z, float seed ) {

	auto hash = [ & ] ( int32_t i, int32_t j, int32_t k ) {

		uint32_t h = static_cast < uint32_t > ( i ) * 374761393u + static_cast < uint32_t > ( j ) * 668265263u + static_cast < uint32_t > ( k ) * 2147483647u + static_cast < uint32_t > ( seed * 1000.0f ) * 144665u;

		h = ( h ^ ( h >> 13 ) ) * 1274126177u;

		return static_cast < float > ( ( h ^ ( h >> 16 ) ) & 0xFFFFu ) / 65535.0f * 2.0f - 1.0f;

	};

	int32_t ix = static_cast < int32_t > ( math::floor ( x ) );
	int32_t iy = static_cast < int32_t > ( math::floor ( y ) );
	int32_t iz = static_cast < int32_t > ( math::floor ( z ) );
	float fx = x - static_cast < float > ( ix );
	float fy = y - static_cast < float > ( iy );
	float fz = z - static_cast < float > ( iz );
	float ux = fx * fx * ( 3.0f - 2.0f * fx );
	float uy = fy * fy * ( 3.0f - 2.0f * fy );
	float uz = fz * fz * ( 3.0f - 2.0f * fz );
	float result = 0.0f;

	for ( int32_t c = 0; c < 8; c++ ) {

		int32_t dx = c & 1;
		int32_t dy = ( c >> 1 ) & 1;
		int32_t dz = ( c >> 2 ) & 1;
		float weight = ( dx ? ux : 1.0f - ux ) * ( dy ? uy : 1.0f - uy ) * ( dz ? uz : 1.0f - uz );

		result += weight * hash ( ix + dx, iy + dy, iz + dz );

	}

	return result;

}

void assets::displace_mesh ( mod_mesh& mesh, float strength, float scale, float seed ) {

	mesh_normals ( mesh );

	int32_t count = mesh.positions.count ( ) / 3;
	float frequency = scale > 0.0f ? scale : 0.0f;

	for ( int32_t v = 0; v < count; v++ ) {

		float* p = mesh.positions.data ( ) + v * 3;
		const float* n = mesh.normals.data ( ) + v * 3;
		float amount = frequency > 0.0f ? value_noise ( p [ 0 ] * frequency, p [ 1 ] * frequency, p [ 2 ] * frequency, seed ) * strength : strength;

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] += n [ k ] * amount;

	}

}

void assets::solidify_mesh ( mod_mesh& mesh, float thickness ) {

	mesh_normals ( mesh );

	int32_t count = mesh.positions.count ( ) / 3;
	int32_t faces = mesh.triangles.count ( ) / 3;
	mod_mesh inner = mesh;
	base::list < uint64_t > edges;

	for ( int32_t v = 0; v < count; v++ )
		for ( int32_t k = 0; k < 3; k++ )
			inner.positions [ static_cast < size_t > ( v * 3 + k ) ] -= mesh.normals [ static_cast < size_t > ( v * 3 + k ) ] * thickness;

	for ( int32_t t = 0; t + 2 < inner.triangles.count ( ); t += 3 )
		base::swap ( inner.triangles [ static_cast < size_t > ( t + 1 ) ], inner.triangles [ static_cast < size_t > ( t + 2 ) ] );

	auto edge_key = [ & ] ( uint32_t a, uint32_t b ) {

		return static_cast < uint64_t > ( base::min ( a, b ) ) << 32 | static_cast < uint64_t > ( base::max ( a, b ) );

	};

	for ( int32_t f = 0; f < faces; f++ )
		for ( int32_t e = 0; e < 3; e++ )
			edges.push ( edge_key ( mesh.triangles [ static_cast < size_t > ( f * 3 + e ) ], mesh.triangles [ static_cast < size_t > ( f * 3 + ( e + 1 ) % 3 ) ] ) );

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) {

		return a < b;

	} );

	base::list < uint32_t > rims;

	for ( int32_t f = 0; f < faces; f++ )
		for ( int32_t e = 0; e < 3; e++ ) {

			uint32_t a = mesh.triangles [ static_cast < size_t > ( f * 3 + e ) ];
			uint32_t b = mesh.triangles [ static_cast < size_t > ( f * 3 + ( e + 1 ) % 3 ) ];
			uint64_t key = edge_key ( a, b );
			int32_t at = base::lower_bound ( edges, key );
			int32_t end = at;

			while ( end < edges.count ( ) && edges [ static_cast < size_t > ( end ) ] == key )
				end++;

			if ( end - at == 1 ) {

				rims.push ( a );
				rims.push ( b );

			}

		}

	uint32_t shift = static_cast < uint32_t > ( count );

	append_mesh ( mesh, inner );

	for ( int32_t r = 0; r + 1 < rims.count ( ); r += 2 ) {

		uint32_t a = rims [ static_cast < size_t > ( r ) ];
		uint32_t b = rims [ static_cast < size_t > ( r + 1 ) ];

		mesh.triangles.push ( b );
		mesh.triangles.push ( a );
		mesh.triangles.push ( a + shift );
		mesh.triangles.push ( b );
		mesh.triangles.push ( a + shift );
		mesh.triangles.push ( b + shift );

	}

}