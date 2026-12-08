#pragma once

#include "shell/api/api.h"

namespace harness {

	constexpr int32_t boolean_model_stride = 10;

	constexpr int32_t boolean_gate_resolution = 48;

	bool model_boolean_all_mode ( plugin::host& owner );

}