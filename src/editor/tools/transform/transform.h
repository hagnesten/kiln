#pragma once

#include "editor/core/core.h"
#include "editor/shared/doc_history/doc_history.h"

namespace models {

	struct transform_settings {

		float offset [ 3 ] = { };
		float rotate [ 3 ] = { };
		float scale = 1.0f;
		float radius = 0.0f;
		float snap = 0.0f;
		bool use_pivot = false;
		float pivot [ 3 ] = { };
		const float* pivots = nullptr;
		bool use_axis = false;
		float axis [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float degrees = 0.0f;

	};

	struct transform_totals {

		int32_t moved = 0;
		int32_t partial = 0;
		int64_t normals = 0;
		float center [ 3 ] = { };

	};

	float proportional_weight ( float distance, float radius );

	void apply_transform ( const transform_settings& settings, const float* center, const float* rotation, const float* point, float* out );

	int32_t selection_pivots ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, base::list < float >& pivots );

	bool transform_vertices_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, const transform_settings& settings, doc_history::doc_step* step, transform_totals& totals );

}