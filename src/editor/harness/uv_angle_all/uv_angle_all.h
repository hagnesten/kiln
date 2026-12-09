#pragma once

#include "shell/api/api.h"

namespace harness {

	constexpr int32_t uv_angle_stride = 20;

	constexpr int32_t uv_angle_triangle_cap = 20000;

	bool model_uv_angle_all_mode ( plugin::host& owner );

}