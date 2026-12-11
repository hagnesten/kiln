#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/writer/writer.h"
#include "shell/keymap/keymap.h"

namespace models {

	enum class here_place : int32_t {

		EMPTY,
		MODEL,
		SELECTION,
		SCULPT,
		PAINT,
		VERTEX_PAINT,
		PENCIL,
		SCENE_OBJECT,
		BONE,
		ATTACHMENT,
		HITBOX,
		MESH,
		MATERIAL,
		PHYSICS,
		ANIMATION

	};

	constexpr int32_t here_place_count = 15;

	constexpr int32_t here_action_limit = 16;

	struct here_entry {

		const wchar_t* name;
		const wchar_t* title;
		const wchar_t* explain;
		const wchar_t* actions;

	};

	extern const here_entry here_entries [ here_place_count ];

	int32_t here_actions ( int32_t place, base::list < int32_t >& out );

	int32_t here_place_named ( const wchar_t* name );

	void here_finder_keys ( const shell::key_chord* bindings, base::writer& out );

}