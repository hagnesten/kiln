#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float uv_stitch_distance = 1e-3f;

	bool set_uvs_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& indices, const base::list < float >& uvs, doc_history::doc_step* step, int32_t& written );

	bool fit_pinned_charts ( const assets::model_mesh& mesh, int32_t mesh_index, const base::list < int32_t >& pins, const base::list < float >& pinned, base::list < int32_t >& indices, base::list < float >& uvs );

}