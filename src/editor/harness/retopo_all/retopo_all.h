#pragma once

#include "shell/api/api.h"

namespace harness {

	constexpr int32_t retopo_model_stride = 20;

	constexpr int32_t retopo_triangle_cap = 20000;

	bool model_retopo_all_mode ( plugin::host& owner );

}