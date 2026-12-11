#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t override_group_count = 5;

	extern const wchar_t* const override_group_names [ override_group_count ];

	bool library_wanted ( const wchar_t* names, const wchar_t* name );

	void library_take_data ( const scene_object& from, scene_object& into );

	int32_t override_groups_from ( const wchar_t* names, bool& known );

}