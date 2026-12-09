#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t multires_level_limit = 4;

	void whole_doc_step ( const assets::editable_doc& before, const assets::editable_doc& after, doc_history::doc_step& step );

}