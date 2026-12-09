#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t scene_property_count = 15;

	constexpr int32_t scene_path_point_limit = 64;

	extern const wchar_t* const constraint_kind_names [ constraint_kind_count ];

	extern const wchar_t* const constraint_kind_abouts [ constraint_kind_count ];

	bool scene_driver_lookup ( void* context, const wchar_t* name, double& value );

	void scene_aim_turn ( const float* from, const float* to, float* turn );

}