#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr float coarsen_turn_limit = 0.3f;

	constexpr int32_t coarsen_pass_limit = 4;

	struct coarsen_fan {

		base::list < int32_t > first;
		base::list < int32_t > faces;

	};

	void coarsen_fans ( const base::list < uint32_t >& triangles, int32_t vertex_count, coarsen_fan& out );

	bool coarsen_allowed ( const topology_mesh& mesh, const base::list < uint32_t >& triangles, const coarsen_fan& fan, uint32_t keep, uint32_t gone );

	int32_t coarsen_edges ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, float shortest, topology_edit& out, base::text& problem );

}