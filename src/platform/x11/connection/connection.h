#pragma once

#include "platform/x11/request/request.h"

namespace platform {

	constexpr int32_t x11_packet_size = 32;

	constexpr int32_t x11_reply_code = 1;

	constexpr int32_t x11_generic_code = 35;

	struct x11_event {

		uint8_t bytes [ x11_packet_size ] = { };

	};

	struct x11_socket_address {

		uint16_t family = 1;
		char path [ 108 ] = { };

	};

	struct x11_poll_entry {

		int32_t file = -1;
		int16_t wanted = 1;
		int16_t got = 0;

	};

	struct x11_display {

		int64_t socket = -1;
		uint32_t id_base = 0;
		uint32_t id_mask = 0;
		uint32_t next_id = 1;
		uint32_t root = 0;
		uint32_t visual = 0;
		uint32_t white = 0;
		uint32_t black = 0;
		uint32_t depth = 24;
		uint32_t max_request = 65535;
		uint32_t min_key = 8;
		uint32_t max_key = 255;
		int32_t screen_width = 0;
		int32_t screen_height = 0;
		int32_t keysyms_per = 0;
		base::list < uint32_t > keysyms;
		base::list < uint8_t > inbox;
		base::list < x11_event > events;
		base::list < uint8_t > outbox;

	};

	int32_t x11_display_number ( );

	bool x11_cookie ( int32_t display_number, base::list < uint8_t >& cookie );

	bool x11_open ( x11_display& display );

	void x11_close ( x11_display& display );

	uint32_t x11_new_id ( x11_display& display );

	void x11_send ( x11_display& display, const x11_request& request );

	bool x11_flush ( x11_display& display );

	bool x11_fill ( x11_display& display, int32_t timeout_ms );

	bool x11_take_packet ( x11_display& display, base::list < uint8_t >& packet );

	bool x11_reply ( x11_display& display, base::list < uint8_t >& reply );

	bool x11_pump ( x11_display& display, int32_t timeout_ms );

	uint32_t x11_atom ( x11_display& display, const char* name );

	bool x11_load_keymap ( x11_display& display );

	uint32_t x11_keysym ( const x11_display& display, uint32_t code, int32_t column );

}