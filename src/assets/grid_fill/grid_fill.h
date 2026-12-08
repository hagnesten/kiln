#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	int32_t grid_fill ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, int32_t span, topology_edit& out, base::text& problem );

}