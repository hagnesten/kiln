#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float gizmo_radius = 30.0f;

	constexpr float gizmo_ball = 8.0f;

	constexpr float shading_height = 24.0f;

	constexpr int32_t shading_count = 6;

	extern const plugin::scene_view shading_modes [ shading_count ];

	extern const wchar_t* const shading_labels [ shading_count ];

	extern const wchar_t* const shading_tips [ shading_count ];

	extern const uint32_t gizmo_colors [ 3 ];

	constexpr const wchar_t* traced_label = L"Traced";

	constexpr const wchar_t* realtime_label = L"Realtime";

}