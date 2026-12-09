#pragma once

#include "shell/api/api.h"

namespace harness {

	constexpr int32_t bench_dabs = 300;

	constexpr float bench_mean_limit_ms = 8.0f;

	constexpr float bench_slow_limit_ms = 16.0f;

	bool model_sculpt_bench_mode ( plugin::host& owner );

}