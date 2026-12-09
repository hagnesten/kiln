#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace shell {

	enum class input_kind : int32_t {

		TEXT,
		NUMBER,
		FLAG,
		CHOICE,
		COLOR,
		VECTOR

	};

	constexpr int32_t choice_room = 24;

	constexpr int32_t choice_letters = 24;

	constexpr float form_chip_height = 24.0f;

	constexpr float form_swatch = 26.0f;

	constexpr float picker_height = 120.0f;

	constexpr float picker_hue = 14.0f;

	constexpr int32_t picker_columns = 32;

	constexpr int32_t picker_rows = 12;

	struct input_shape {

		input_kind kind = input_kind::TEXT;
		base::list < base::text > choices;
		int32_t fallback_choice = -1;
		double fallback = 0.0;
		bool has_fallback = false;

	};

	void shape_input ( const wchar_t* about, bool number, bool flag, input_shape& out );

	int32_t read_numbers ( const wchar_t* text, double* out, int32_t room );

	void hsv_to_rgb ( float h, float s, float v, float* rgb );

	void rgb_to_hsv ( const float* rgb, float& h, float& s, float& v );

}