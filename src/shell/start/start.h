#pragma once

#include "base/types/types.h"

namespace shell {

	constexpr int32_t template_count = 6;

	constexpr float start_column = 380.0f;

	constexpr float template_card = 64.0f;

	extern const wchar_t* const template_keys [ template_count ];

	extern const wchar_t* const template_titles [ template_count ];

	extern const wchar_t* const template_notes [ template_count ];

	extern const uint32_t template_glyphs [ template_count ];

	constexpr int32_t start_shape_count = 6;

	extern const wchar_t* const start_shape_titles [ start_shape_count ];

	extern const uint32_t start_shape_glyphs [ start_shape_count ];

	constexpr int32_t starter_count = 3;

	extern const wchar_t* const starter_keys [ starter_count ];

	extern const wchar_t* const starter_titles [ starter_count ];

	extern const uint32_t starter_glyphs [ starter_count ];

}