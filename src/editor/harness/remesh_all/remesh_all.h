#pragma once

#include "shell/api/api.h"

namespace harness {

	constexpr int32_t remesh_triangle_cap = 40000;

	constexpr int32_t remesh_model_stride = 5;

	constexpr int32_t remesh_gate_resolution = 48;

	bool model_remesh_all_mode ( plugin::host& owner );

}