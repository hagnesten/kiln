#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float element_pick_pixels = 12.0f;

	constexpr float element_match_share = 0.001f;

	int32_t selected_edges ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, const scene_matrix& into, base::list < float >& ends );

	int32_t selected_faces ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, const scene_matrix& into, base::list < float >& centers );

	int32_t match_faces ( const assets::mod_mesh& mesh, const base::list < float >& centers, base::list < int32_t >& faces );

}