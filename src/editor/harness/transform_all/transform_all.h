#pragma once

#include "shell/api/api.h"

namespace harness {

	constexpr int32_t transform_model_stride = 20;

	constexpr float transform_tolerance = 1e-3f;

	bool model_transform_all_mode ( plugin::host& owner );

}