#pragma once

#include "base/types/types.h"

namespace shell {

	constexpr float menu_bar_height = 26.0f;

	constexpr float menu_row = 26.0f;

	constexpr float menu_gap = 9.0f;

	constexpr int32_t menu_count = 15;

	constexpr int32_t menu_item_room = 40;

	struct app_menu {

		const wchar_t* title;
		const wchar_t* items;

	};

	extern const app_menu app_menus [ menu_count ];

	extern const wchar_t* const workspace_menus [ 8 ];

	int32_t menu_items ( const wchar_t* items, wchar_t out [ menu_item_room ] [ 64 ] );

	int32_t find_menu ( const wchar_t* title );

}