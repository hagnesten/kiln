#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float sculpt_panel_height = 456.0f;

	constexpr float sculpt_brush_button_height = 24.0f;

	constexpr float sculpt_chip = 22.0f;

	extern const wchar_t* const sculpt_alpha_tips [ 6 ];

	extern const wchar_t* const sculpt_method_tips [ 5 ];

	void sculpt_label ( const wchar_t* name, base::writer& out );

}