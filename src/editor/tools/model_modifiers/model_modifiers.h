#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t carry_grid = 32;

	void carry_model_attributes ( assets::model_mesh& display, const base::list < int32_t >& sources, int32_t first_vertex );

	void apply_model_modifiers ( const base::list < assets::modifier_spec >& stack, assets::model_mesh& display, int32_t model_parts, base::text& problem );

}