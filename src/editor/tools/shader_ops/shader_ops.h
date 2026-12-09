#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t shader_preset_count = 5;

	extern const wchar_t* const shader_presets [ shader_preset_count ];

	bool shader_preset ( assets::node_graph& graph, const wchar_t* name );

}