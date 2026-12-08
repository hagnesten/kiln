#pragma once

#include "shell/api/api.h"

namespace harness {

	constexpr int32_t modeling_model_stride = 20;

	constexpr int32_t modeling_triangle_cap = 20000;

	bool model_modeling_all_mode ( plugin::host& owner );

}