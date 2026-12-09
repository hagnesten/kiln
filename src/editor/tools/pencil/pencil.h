#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t pencil_stroke_limit = 4096;

	constexpr int32_t pencil_point_limit = 4096;

	constexpr float pencil_spacing = 3.0f;

	bool parse_pencil_points ( const wchar_t* text, base::list < float >& out );

}