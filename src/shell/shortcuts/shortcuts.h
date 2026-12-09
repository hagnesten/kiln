#pragma once

#include "shell/keymap/keymap.h"
#include "base/list/list.h"

namespace shell {

	constexpr float shortcut_row = 30.0f;

	constexpr float shortcut_cell = 150.0f;

	constexpr int32_t keys_file_room = 1 << 16;

	const wchar_t* action_menu ( int32_t action );

	void write_bindings ( const key_chord bindings [ key_action_count ] [ 2 ], base::list < char >& out );

	bool read_bindings ( const char* text, key_chord bindings [ key_action_count ] [ 2 ] );

	bool modifier_key ( uint32_t code );

}