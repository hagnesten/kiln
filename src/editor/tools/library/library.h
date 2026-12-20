#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t override_group_count = 5;

	extern const wchar_t* const override_group_names [ override_group_count ];

	bool library_wanted ( const wchar_t* names, const wchar_t* name );

	void library_take_data ( const scene_object& from, scene_object& into );

	void library_take_light ( const scene_light& from, scene_light& into );

	int32_t library_find ( const assets::kv3_tree& tree, const wchar_t* group, const wchar_t* name );

	int32_t override_groups_from ( const wchar_t* names, bool& known );

}