#pragma once

#include "editor/core/core.h"

namespace models {

	void apply_model_modifiers ( const base::list < assets::modifier_spec >& stack, assets::model_mesh& display, int32_t model_parts, base::text& problem );

}