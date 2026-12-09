#pragma once

#include "editor/core/core.h"

namespace models {

	bool library_wanted ( const wchar_t* names, const wchar_t* name );

	void library_take_data ( const scene_object& from, scene_object& into );

}