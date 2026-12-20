#pragma once

#include "shell/api/api.h"

namespace shell {

	constexpr float list_row = 20.0f;

	constexpr float tip_delay = 0.5f;

	constexpr float tip_wrap_width = 380.0f;

	constexpr float tip_side_width = 160.0f;

	constexpr double field_double_click = 0.4;

	constexpr double caret_hold = 0.6;

	constexpr float caret_pulse_speed = 5.9f;

	constexpr float caret_floor = 0.08f;

	constexpr float caret_glide_time = 0.028f;

	bool word_char ( wchar_t value );

	void field_erase ( plugin::field& value, int32_t from, int32_t to );

	void field_insert ( plugin::field& value, const wchar_t* text );

}