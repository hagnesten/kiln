#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr int32_t bevel_segment_limit = 16;

	void bevel_steps ( float inset, float height, int32_t segments, float* insets, float* heights );

	int32_t bevel_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, float inset, float height, int32_t segments, topology_edit& out, base::text& problem );

}