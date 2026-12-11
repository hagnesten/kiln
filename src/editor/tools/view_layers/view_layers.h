#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t view_layer_limit = 32;

	bool view_layer_excludes ( const scene_view_layer& layer, const wchar_t* collection );

	void view_layer_set ( scene_view_layer& layer, const wchar_t* collection, bool excluded );

	void view_layer_file ( const wchar_t* path, const wchar_t* layer, base::writer& out );

}