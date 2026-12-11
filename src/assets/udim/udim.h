#pragma once

#include "base/list/list.h"
#include "base/writer/writer.h"

namespace assets {

	constexpr int32_t udim_first = 1001;

	constexpr int32_t udim_columns = 10;

	constexpr int32_t udim_grid_limit = 10;

	int32_t udim_number ( int32_t column, int32_t row );

	bool udim_cell ( int32_t number, int32_t& column, int32_t& row );

	void udim_triangle_tile ( const float* uvs, int32_t stride, const uint32_t* corners, int32_t& column, int32_t& row );

	int32_t udim_tiles_used ( const float* uvs, int32_t stride, int32_t vertices, const uint32_t* triangles, int32_t indices, base::list < int32_t >& tiles );

	int32_t udim_grid_for ( const base::list < int32_t >& tiles );

	void udim_remap ( float* uvs, int32_t stride, int32_t vertices, const uint32_t* triangles, int32_t indices, int32_t grid );

	bool udim_path ( const wchar_t* pattern, int32_t number, base::writer& out );

}