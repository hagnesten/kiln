#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t comp_sequence_limit = 100000;

	bool compositor_is_plain ( const assets::node_graph& graph );

	bool frame_name_before ( const wchar_t* a, const wchar_t* b );

	bool is_pass_picture ( const wchar_t* name );

	bool load_linear_picture ( const wchar_t* path, int32_t& width, int32_t& height, base::list < float >& rgb );

}