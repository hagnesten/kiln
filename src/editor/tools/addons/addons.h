#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t addon_limit = 128;

	constexpr int32_t addon_line_limit = 4096;

	constexpr int32_t addon_index_base = 100000;

	constexpr int32_t addon_input_limit = 16;

	bool parse_addon ( const wchar_t* path, const base::list < uint8_t >& bytes, addon_entry& out );

}