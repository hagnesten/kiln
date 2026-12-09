#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float outliner_indent = 14.0f;

	constexpr float outliner_toggle = 18.0f;

	uint32_t outline_glyph ( assets::outline_kind kind );

	uint32_t scene_glyph ( scene_kind kind );

}