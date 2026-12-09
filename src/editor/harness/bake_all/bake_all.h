#pragma once

#include "shell/api/api.h"

namespace harness {

	constexpr int32_t bake_model_stride = 20;

	constexpr int32_t bake_gate_size = 256;

	constexpr int32_t bake_triangle_cap = 60000;

	bool model_bake_all_mode ( plugin::host& owner );

}