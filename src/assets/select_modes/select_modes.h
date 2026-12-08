#pragma once

#include "base/list/list.h"

namespace assets {

	constexpr int32_t select_vertex = 0;

	constexpr int32_t select_edge = 1;

	constexpr int32_t select_face = 2;

	extern const wchar_t* const select_mode_names [ 3 ];

	int32_t select_mode_index ( const wchar_t* name );

	int32_t filter_selection ( const uint32_t* indices, int32_t index_count, int32_t vertex_count, int32_t mode, base::list < int32_t >& selection );

}