#pragma once

#include "editor/core/core.h"

namespace models {

	bool stacked_part ( const assets::model_mesh& source, int32_t part, const base::list < assets::modifier_spec >& stack, assets::import_mesh& out, base::text& problem );

}