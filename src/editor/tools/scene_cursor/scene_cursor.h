#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float cursor_pick_pixels = 14.0f;

	bool parse_cursor_values ( const wchar_t* text, float* out );

}