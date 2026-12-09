#pragma once

#include "base/types/types.h"

namespace shell {

	constexpr const wchar_t* product_name = L"Kiln";

	constexpr float header_button = 28.0f;

	constexpr float tab_pad = 12.0f;

	constexpr float window_button_width = 46.0f;

	constexpr uint32_t close_hover = 0xD9483B;

	constexpr float logo_gap = 0.9f;

	constexpr uint32_t logo_top = 0xFFC07A;

	constexpr uint32_t logo_left = 0xEC6F2C;

	constexpr uint32_t logo_right = 0xA9381A;

	extern const uint32_t logo_tints [ 3 ];

	void logo_faces ( float gap, float out [ 3 ] [ 4 ] [ 2 ] );

}