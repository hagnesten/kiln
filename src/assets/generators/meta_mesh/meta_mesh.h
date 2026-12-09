#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t meta_cell_limit = 96;

	bool metaball_mesh ( const base::list < float >& balls, float threshold, float cell, mod_mesh& out );

}