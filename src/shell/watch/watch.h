#pragma once

#include "base/list/list.h"
#include "base/text/text.h"
#include "base/math/math.h"
#include "platform/threads/threads.h"
#include "shell/menus/menus.h"
#include "shell/workspaces/workspaces.h"

namespace shell {

	constexpr float watch_strip_height = 30.0f;

	constexpr int32_t watch_pace_count = 3;

	constexpr int32_t watch_said_room = 6;

	enum class watch_phase : int32_t {

		IDLE,
		TO_TAB,
		PRESS_TAB,
		TO_MENU,
		OPEN_MENU,
		TO_ITEM,
		PRESS_ITEM,
		SHOW,

	};

	struct watch_state {

		bool serving = false;
		bool on = false;
		bool paused = false;
		int32_t pace = 1;
		void* reader = nullptr;
		platform::lock gate;
		base::list < char > inbox;
		base::list < char > partial;
		volatile int32_t closed = 0;
		int64_t output = -1;
		base::list < base::list < char > > waiting;
		base::list < char > current;
		watch_phase phase = watch_phase::IDLE;
		double phase_began = 0.0;
		math::vec2 from;
		math::vec2 at;
		math::vec2 target;
		bool cursor_seen = false;
		int32_t want_workspace = -1;
		int32_t want_menu = -1;
		wchar_t want_item [ 64 ] = { };
		math::rect item_cell;
		bool item_seen = false;
		math::rect lit_area;
		double lit_at = -10.0;
		double pressed_at = -10.0;
		base::text who;
		base::text words;
		int64_t done = 0;
		math::rect tab_cells [ workspace_count ];
		math::rect menu_cells [ menu_count ];

	};

	extern const wchar_t* const watch_paces [ watch_pace_count ];

	extern const float watch_pace_scale [ watch_pace_count ];

	uint32_t watch_reader ( void* argument );

	float watch_ease ( float t );

}