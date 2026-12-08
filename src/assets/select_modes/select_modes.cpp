#include "assets/select_modes/select_modes.h"
#include "base/strings/strings.h"

const wchar_t* const assets::select_mode_names [ 3 ] = { L"vertex", L"edge", L"face" };

int32_t assets::select_mode_index ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < 3; k++ )
		if ( base::same_text ( name, select_mode_names [ k ] ) )
			return k;

	return -1;

}

int32_t assets::filter_selection ( const uint32_t* indices, int32_t index_count, int32_t vertex_count, int32_t mode, base::list < int32_t >& selection ) {

	if ( mode == select_vertex || vertex_count <= 0 )
		return selection.count ( );

	base::list < uint8_t > picked;
	base::list < uint8_t > keep;

	picked.fill ( static_cast < size_t > ( vertex_count ), 0 );
	keep.fill ( static_cast < size_t > ( vertex_count ), 0 );

	for ( int32_t v : selection )
		if ( v >= 0 && v < vertex_count )
			picked [ static_cast < size_t > ( v ) ] = 1;

	for ( int32_t t = 0; t + 2 < index_count; t += 3 ) {

		uint32_t corner [ 3 ] = { indices [ t ], indices [ t + 1 ], indices [ t + 2 ] };

		if ( corner [ 0 ] >= static_cast < uint32_t > ( vertex_count ) || corner [ 1 ] >= static_cast < uint32_t > ( vertex_count ) || corner [ 2 ] >= static_cast < uint32_t > ( vertex_count ) )
			continue;

		bool in [ 3 ] = { picked [ corner [ 0 ] ] != 0, picked [ corner [ 1 ] ] != 0, picked [ corner [ 2 ] ] != 0 };

		if ( mode == select_face ) {

			if ( in [ 0 ] && in [ 1 ] && in [ 2 ] )
				for ( uint32_t c : corner )
					keep [ c ] = 1;

			continue;

		}

		for ( int32_t k = 0; k < 3; k++ )
			if ( in [ k ] && in [ ( k + 1 ) % 3 ] ) {

				keep [ corner [ k ] ] = 1;
				keep [ corner [ ( k + 1 ) % 3 ] ] = 1;

			}

	}

	base::list < int32_t > kept;

	for ( int32_t v : selection )
		if ( v >= 0 && v < vertex_count && keep [ static_cast < size_t > ( v ) ] )
			kept.push ( v );

	selection = static_cast < base::list < int32_t >&& > ( kept );

	return selection.count ( );

}