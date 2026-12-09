#pragma once

#include "editor/core/core.h"

namespace models {

	extern const wchar_t* const edge_weight_names [ 2 ];

	int32_t find_edge_weight_kind ( const wchar_t* name );

	void mesh_edges_over ( const assets::mod_mesh& mesh, float angle, bool every, base::list < float >& ends );

}