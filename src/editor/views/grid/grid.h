#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t grid_major_every = 5;

	constexpr int32_t grid_min_lines = 10;

	constexpr int32_t grid_max_lines = 40;

	float grid_step ( float extent );

	render::color grid_mix ( render::color a, render::color b, float t );

}