#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float sculpt_detail_least = 0.01f;

	constexpr float sculpt_collapse_share = 0.4f;

	constexpr int32_t sculpt_alpha_size_limit = 512;

	constexpr int32_t sculpt_pulse_dabs = 8;

	constexpr int32_t sculpt_pulse_points = 4;

	constexpr float sculpt_pulse_reach = 1.25f;

	bool sculpt_switch ( const wchar_t* value, bool current );

}