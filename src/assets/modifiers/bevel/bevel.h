#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr float bevel_weld = 1e-4f;

	int32_t corner_root ( base::list < int32_t >& parent, int32_t at );

	bool bevel_mesh ( mod_mesh& mesh, float width, float angle, bool weighted );

}