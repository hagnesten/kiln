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

	base::list < uint8_t > known;

	known.fill ( mesh.vertices.size ( ), 0 );

	for ( int32_t v = 0; v < mesh.vertices.count ( ); v++ ) {

		model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
		size_t slot = static_cast < size_t > ( tint_key ( vertex.position ) ) & ( room - 1 );

		while ( table [ slot ] >= 0 ) {

			const float* entry = tints.data ( ) + static_cast < size_t > ( table [ slot ] ) * tint_stride;

			if ( tint_same ( entry, vertex.position ) ) {

				for ( int32_t k = 0; k < 4; k++ )
					vertex.color [ k ] = entry [ 3 + k ];

				known [ static_cast < size_t > ( v ) ] = 1;

				break;

			}

			slot = ( slot + 1 ) & ( room - 1 );

		}

	}

	fill_new_tints ( mesh, known );

}

void assets::fill_new_tints ( model_mesh& mesh, base::list < uint8_t >& known ) {

	base::list < float > sums;
	base::list < int32_t > counts;

	for ( int32_t pass = 0; pass < tint_fill_passes; pass++ ) {

		bool missing = false;

		sums.fill ( mesh.vertices.size ( ) * 4, 0.0f );
		counts.fill ( mesh.vertices.size ( ), 0 );

		for ( int32_t i = 0; i + 2 < mesh.indices.count ( ); i += 3 ) {

			uint32_t corner [ 3 ] = { mesh.indices [ static_cast < size_t > ( i ) ], mesh.indices [ static_cast < size_t > ( i + 1 ) ], mesh.indices [ static_cast < size_t > ( i + 2 ) ] };

			if ( corner [ 0 ] >= mesh.vertices.size ( ) || corner [ 1 ] >= mesh.vertices.size ( ) || corner [ 2 ] >= mesh.vertices.size ( ) )
				continue;

			for ( int32_t a = 0; a < 3; a++ ) {

				if ( known [ corner [ a ] ] )
					continue;

				missing = true;

				for ( int32_t b = 0; b < 3; b++ ) {

					if ( b == a || !known [ corner [ b ] ] )
						continue;

					for ( int32_t k = 0; k < 4; k++ )
						sums [ static_cast < size_t > ( corner [ a ] ) * 4 + static_cast < size_t > ( k ) ] += mesh.vertices [ corner [ b ] ].color [ k ];

					counts [ corner [ a ] ]++;

				}

			}

		}

		if ( !missing )
			return;

		bool filled = false;

		for ( int32_t v = 0; v < mesh.vertices.count ( ); v++ ) {

			if ( known [ static_cast < size_t > ( v ) ] || counts [ static_cast < size_t > ( v ) ] == 0 )
				continue;

			for ( int32_t k = 0; k < 4; k++ )
				mesh.vertices [ static_cast < size_t > ( v ) ].color [ k ] = sums [ static_cast < size_t > ( v ) * 4 + static_cast < size_t > ( k ) ] / static_cast < float > ( counts [ static_cast < size_t > ( v ) ] );

			known [ static_cast < size_t > ( v ) ] = 1;
			filled = true;

		}

		if ( !filled )
			return;

	}

}

void assets::capture_vertex_tints ( const model_mesh& mesh, base::list < float >& out ) {

	out.clear ( );

	if ( count_tinted ( mesh ) == 0 )
		return;

	for ( const model_vertex& vertex : mesh.vertices ) {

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