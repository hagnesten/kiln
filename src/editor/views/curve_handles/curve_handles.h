#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float curve_handle_grab = 9.0f;

	constexpr float curve_handle_size = 4.0f;

	bool curve_is_bezier ( const scene_object& item );

	int32_t generator_stride ( const scene_generator& generator, int32_t count );

}