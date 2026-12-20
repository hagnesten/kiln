#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"

namespace shell {

	struct key_chord {

		uint32_t code = 0;
		bool control = false;
		bool shift = false;
		bool alt = false;

	};

	struct key_action {

		const wchar_t* id;
		const char* tool;
		const wchar_t* args;
		const wchar_t* label;
		key_chord first;
		key_chord second;

	};

	enum class app_action : int32_t {

		NONE,
		FINDER,
		OPEN_FILE,
		OPEN_ARCHIVE,
		THEME,
		FULLSCREEN,
		SHORTCUTS,
		TOUR,
		CONSOLE,
		ASSETS,
		WATCH

	};

	constexpr int32_t key_action_count = 298;

	extern const key_action key_actions [ key_action_count ];

	int32_t find_key_action ( const wchar_t* id );

	app_action key_app_action ( const wchar_t* id );

	bool chord_matches ( const key_chord& chord, uint32_t code, bool control, bool shift, bool alt );

	void chord_text ( const key_chord& chord, base::writer& out );

	const wchar_t* key_name ( uint32_t code );

}