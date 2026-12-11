#pragma once

#include "editor/core/core.h"
#include "assets/studio_mdl/studio_mdl.h"

namespace models {

	constexpr int32_t source1_texture_limit = 2048;

	constexpr int32_t source1_flat_size = 8;

	void source1_narrow ( const wchar_t* text, base::list < char >& out );

	void source1_wide ( const char* text, base::writer& out );

}