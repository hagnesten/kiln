#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t geo_preset_count = 5;

	extern const wchar_t* const geo_presets [ geo_preset_count ];

	bool geo_preset ( assets::node_graph& graph, const wchar_t* name );

}