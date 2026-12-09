#pragma once

#include "shell/window/window.h"
#include "platform/x11/connection/connection.h"

namespace shell {

	constexpr int32_t x11_edge = 6;

	constexpr int32_t x11_cursor_count = 5;

	constexpr uint32_t x11_event_mask = 0x1 | 0x2 | 0x4 | 0x8 | 0x10 | 0x20 | 0x40 | 0x8000 | 0x20000 | 0x200000;

	struct x11_atoms {

		uint32_t protocols = 0;
		uint32_t delete_window = 0;
		uint32_t net_name = 0;
		uint32_t utf8 = 0;
		uint32_t motif_hints = 0;
		uint32_t net_state = 0;
		uint32_t maximized_vertical = 0;
		uint32_t maximized_horizontal = 0;
		uint32_t fullscreen = 0;
		uint32_t move_resize = 0;
		uint32_t change_state = 0;

	};

	struct x11_shell {

		platform::x11_display display;
		x11_atoms atoms;
		uint32_t window = 0;
		uint32_t context = 0;
		uint32_t cursor_font = 0;
		uint32_t cursors [ x11_cursor_count ] = { };
		int32_t shown_cursor = -1;
		int32_t width = 0;
		int32_t height = 0;
		bool maximized = false;
		bool quit = false;
		bool button_held = false;
		double last_caption_click = -1.0;
		base::list < uint8_t > frame_bytes;

	};

	extern x11_shell x11;

	void x11_send_state ( uint32_t action, uint32_t first, uint32_t second );

	void x11_set_property ( uint32_t property, uint32_t type, uint32_t format, const void* data, uint32_t count );

	void x11_start_drag ( int32_t root_x, int32_t root_y, uint32_t direction );

	int32_t x11_edge_at ( int32_t x, int32_t y );

	void x11_present ( );

	void x11_update_cursor ( );

	void x11_handle ( const platform::x11_event& event );

}