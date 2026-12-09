#include "assets/vertex_tints/vertex_tints.h"
#include "base/math/math.h"

uint64_t assets::tint_key ( const float* position ) {

	uint64_t key = 1469598103934665603ull;

	for ( int32_t k = 0; k < 3; k++ ) {

		int64_t cell = static_cast < int64_t > ( math::round ( position [ k ] * tint_snap ) );

		key = ( key ^ static_cast < uint64_t > ( cell ) ) * 1099511628211ull;

	}

	return key;

}

bool assets::tint_same ( const float* a, const float* b ) {

	for ( int32_t k = 0; k < 3; k++ )
		if ( math::round ( a [ k ] * tint_snap ) != math::round ( b [ k ] * tint_snap ) )
			return false;

	return true;

}

void assets::apply_vertex_tints ( const base::list < float >& tints, model_mesh& mesh ) {

	for ( model_vertex& vertex : mesh.vertices )
		for ( int32_t k = 0; k < 4; k++ )
			vertex.color [ k ] = 1.0f;

	int32_t entries = tints.count ( ) / tint_stride;

	if ( entries <= 0 )
		return;

	size_t room = 16;

	while ( room < static_cast < size_t > ( entries ) * 2 )
		room *= 2;

	base::list < int32_t > table;

	table.fill ( room, -1 );

	for ( int32_t e = 0; e < entries; e++ ) {

		size_t slot = static_cast < size_t > ( tint_key ( tints.data ( ) + static_cast < size_t > ( e ) * tint_stride ) ) & ( room - 1 );

		while ( table [ slot ] >= 0 )
			slot = ( slot + 1 ) & ( room - 1 );

		table [ slot ] = e;

	}

	for ( model_vertex& vertex : mesh.vertices ) {

		size_t slot = static_cast < size_t > ( tint_key ( vertex.position ) ) & ( room - 1 );

		while ( table [ slot ] >= 0 ) {

			const float* entry = tints.data ( ) + static_cast < size_t > ( table [ slot ] ) * tint_stride;

			if ( tint_same ( entry, vertex.position ) ) {

				for ( int32_t k = 0; k < 4; k++ )
					vertex.color [ k ] = entry [ 3 + k ];

				break;

			}

			slot = ( slot + 1 ) & ( room - 1 );

		}

	}

}

void assets::capture_vertex_tints ( const model_mesh& mesh, base::list < float >& out ) {

	out.clear ( );

	for ( const model_vertex& vertex : mesh.vertices ) {

		if ( vertex.color [ 0 ] == 1.0f && vertex.color [ 1 ] == 1.0f && vertex.color [ 2 ] == 1.0f && vertex.color [ 3 ] == 1.0f )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			out.push ( vertex.position [ k ] );

		for ( int32_t k = 0; k < 4; k++ )
			out.push ( vertex.color [ k ] );

	}

}

int32_t assets::count_tinted ( const model_mesh& mesh ) {

	int32_t count = 0;

	for ( const model_vertex& vertex : mesh.vertices )
		if ( vertex.color [ 0 ] != 1.0f || vertex.color [ 1 ] != 1.0f || vertex.color [ 2 ] != 1.0f || vertex.color [ 3 ] != 1.0f )
			count++;

	return count;

}