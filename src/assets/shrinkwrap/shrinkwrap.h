#pragma once

#include "render/trace/scene/scene.h"

namespace assets {

	struct shrinkwrap_report {

		int32_t moved = 0;
		float largest_move = 0.0f;
		float worst_gap = 0.0f;

	};

	bool shrinkwrap_points ( float* positions, int32_t count, const uint8_t* chosen, const render::trace_scene& target, float offset, int32_t threads, shrinkwrap_report& report );

}