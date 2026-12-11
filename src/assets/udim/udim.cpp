#include "assets/udim/udim.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

int32_t assets::udim_number ( int32_t column, int32_t row ) {

	return udim_first + column + row * udim_columns;

}

bool assets::udim_cell ( int32_t number, int32_t& column, int32_t& row ) {

	int32_t local = number - udim_first;

	if ( local < 0 || local >= udim_columns * udim_grid_limit )
		return false;

	column = local % udim_columns;
	row = local / udim_columns;

	return true;

}

void assets::udim_triangle_tile ( const float* uvs, int32_t stride, const uint32_t* corners, int32_t& column, int32_t& row ) {

	float u = 0.0f;
	float v = 0.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		u += uvs [ static_cast < size_t > ( corners [ k ] ) * static_cast < size_t > ( stride ) ] / 3.0f;
		v += uvs [ static_cast < size_t > ( corners [ k ] ) * static_cast < size_t > ( stride ) + 1 ] / 3.0f;

	}

	column = base::clamp ( static_cast < int32_t > ( math::floor ( u ) ), 0, udim_columns - 1 );
	row = base::clamp ( static_cast < int32_t > ( math::floor ( v ) ), 0, udim_grid_limit - 1 );

}

int32_t assets::udim_tiles_used ( const float* uvs, int32_t stride, int32_t vertices, const uint32_t* triangles, int32_t indices, base::list < int32_t >& tiles ) {

	tiles.clear ( );

	for ( int32_t t = 0; t + 2 < indices; t += 3 ) {

		const uint32_t* corners = triangles + t;

		if ( corners [ 0 ] >= static_cast < uint32_t > ( vertices ) || corners [ 1 ] >= static_cast < uint32_t > ( vertices ) || corners [ 2 ] >= static_cast < uint32_t > ( vertices ) )
			continue;

		int32_t column = 0;
		int32_t row = 0;

		udim_triangle_tile ( uvs, stride, corners, column, row );

		int32_t number = udim_number ( column, row );
		bool known = false;

		for ( int32_t item : tiles )
			known = known || item == number;

		if ( !known )
			tiles.push ( number );

	}

	for ( int32_t i = 1; i < tiles.count ( ); i++ )
		for ( int32_t j = i; j > 0 && tiles [ static_cast < size_t > ( j - 1 ) ] > tiles [ static_cast < size_t > ( j ) ]; j-- ) {

			int32_t keep = tiles [ static_cast < size_t > ( j ) ];

			tiles [ static_cast < size_t > ( j ) ] = tiles [ static_cast < size_t > ( j - 1 ) ];
			tiles [ static_cast < size_t > ( j - 1 ) ] = keep;

		}

	return tiles.count ( );

}

int32_t assets::udim_grid_for ( const base::list < int32_t >& tiles ) {

	int32_t grid = 1;

	for ( int32_t number : tiles ) {

		int32_t column = 0;
		int32_t row = 0;

		if ( udim_cell ( number, column, row ) )
			grid = base::max ( grid, base::max ( column, row ) + 1 );

	}

	return grid;

}

void assets::udim_remap ( float* uvs, int32_t stride, int32_t vertices, const uint32_t* triangles, int32_t indices, int32_t grid ) {

	if ( grid < 1 )
		return;

	base::list < uint8_t > done;
	float scale = 1.0f / static_cast < float > ( grid );

	done.fill ( static_cast < size_t > ( base::max ( vertices, 0 ) ), 0 );

	for ( int32_t t = 0; t + 2 < indices; t += 3 ) {

		const uint32_t* corners = triangles + t;

		if ( corners [ 0 ] >= static_cast < uint32_t > ( vertices ) || corners [ 1 ] >= static_cast < uint32_t > ( vertices ) || corners [ 2 ] >= static_cast < uint32_t > ( vertices ) )
			continue;

		int32_t column = 0;
		int32_t row = 0;

		udim_triangle_tile ( uvs, stride, corners, column, row );

		for ( int32_t k = 0; k < 3; k++ ) {

			size_t vertex = static_cast < size_t > ( corners [ k ] );

			if ( done [ vertex ] )
				continue;

			float* uv = uvs + vertex * static_cast < size_t > ( stride );

			uv [ 0 ] = ( static_cast < float > ( column ) + base::clamp ( uv [ 0 ] - static_cast < float > ( column ), 0.0f, 1.0f ) ) * scale;
			uv [ 1 ] = ( static_cast < float > ( row ) + base::clamp ( uv [ 1 ] - static_cast < float > ( row ), 0.0f, 1.0f ) ) * scale;
			done [ vertex ] = 1;

		}

	}

}

bool assets::udim_path ( const wchar_t* pattern, int32_t number, base::writer& out ) {

	out.clear ( );

	if ( !pattern || !*pattern )
		return false;

	const wchar_t* token = L"<UDIM>";
	const wchar_t* digits = L"1001";

	for ( const wchar_t* at = pattern; *at; at++ ) {

		bool angled = true;
		bool numbered = true;

		for ( int32_t k = 0; token [ k ]; k++ )
			angled = angled && at [ k ] == token [ k ];

		for ( int32_t k = 0; digits [ k ]; k++ )
			numbered = numbered && at [ k ] == digits [ k ];

		if ( angled || numbered ) {

			for ( const wchar_t* before = pattern; before < at; before++ ) {

				wchar_t one [ 2 ] = { *before, 0 };

				out.add ( one );

			}

			out.number ( number ).add ( at + ( angled ? 6 : 4 ) );

			return true;

		}

	}

	return false;

}