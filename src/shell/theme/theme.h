#pragma once

#include "shell/api/api.h"

namespace theme {

	constexpr float header_height = 34.0f;

	constexpr float status_height = 22.0f;

	constexpr float radius = 4.0f;

	constexpr int32_t tone_count = static_cast < int32_t > ( plugin::tone::COUNT );

	extern const uint32_t dark_tones [ tone_count ];

	extern const uint32_t light_tones [ tone_count ];

	render::color tone_color ( plugin::tone value, bool light );

}