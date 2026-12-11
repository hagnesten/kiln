#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t motion_sample_limit = 2000;

	constexpr int32_t ghost_count_limit = 8;

	constexpr float motion_tick_size = 0.6f;

	void ghost_frames ( float current, int32_t count, int32_t step, int32_t first, int32_t last, base::list < float >& out );

	void box_corners ( const base::list < float >& positions, float* low, float* high );

}