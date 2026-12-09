#pragma once

#include "shell/api/api.h"

namespace shell {

	constexpr float list_row = 20.0f;

	constexpr float tip_delay = 0.5f;

	constexpr float tip_wrap_width = 380.0f;

	constexpr float tip_side_width = 160.0f;

	bool word_char ( wchar_t value );

	void field_erase ( plugin::field& value, int32_t from, int32_t to );

	void field_insert ( plugin::field& value, const wchar_t* text );

}