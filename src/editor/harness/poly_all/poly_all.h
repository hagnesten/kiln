#pragma once

#include "shell/api/api.h"
#include "assets/mesh_topology/mesh_topology.h"

namespace harness {

	constexpr int32_t poly_model_stride = 20;

	constexpr int32_t poly_triangle_cap = 20000;

	void apply_edit_to_mesh ( const assets::topology_mesh& mesh, const assets::topology_edit& edit, assets::topology_mesh& out );

	bool model_poly_all_mode ( plugin::host& owner );

}