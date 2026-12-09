#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float transform_gizmo_reach = 0.16f;

	constexpr float transform_gizmo_grab = 7.0f;

	constexpr float mode_cell = 28.0f;

	constexpr float mode_gap = 8.0f;

	extern const wchar_t* const select_mode_tips [ 3 ];

	extern const wchar_t* const gizmo_mode_tips [ 3 ];

	extern const wchar_t* const gizmo_space_names [ 2 ];

	constexpr int32_t gizmo_pivot_count = 4;

	extern const wchar_t* const gizmo_pivot_names [ gizmo_pivot_count ];

	constexpr float gizmo_option_chip = 22.0f;

	void gizmo_amounts ( int32_t mode, int32_t axis, math::vec2 delta, math::vec2 screen_axis, float pixels_per_unit, float step, float* offset, float* rotate, float& scale );

	float gizmo_drag_amount ( int32_t mode, int32_t axis, const float* offset, const float* rotate, float scale );

}