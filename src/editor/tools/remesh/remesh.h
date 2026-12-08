#pragma once

#include "editor/core/core.h"
#include "assets/remesh/remesh.h"

namespace models {

	struct remesh_totals {

		int32_t triangles_before = 0;
		int32_t triangles_after = 0;
		int32_t vertices = 0;
		int32_t grid [ 3 ] = { };
		float cell = 0.0f;
		float worst_gap = 0.0f;
		int32_t on_shape = 0;
		int32_t ambiguous = 0;
		int64_t normals = 0;

	};

	bool remesh_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, int32_t other_call, const assets::boolean_shape& shape, assets::boolean_op op, const assets::remesh_settings& settings, doc_history::doc_step* step, remesh_totals& out, base::text& problem );

}