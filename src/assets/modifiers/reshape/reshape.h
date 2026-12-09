#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"
#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	void to_topology ( const mod_mesh& mesh, topology_mesh& out );

	void compact_mesh ( mod_mesh& mesh );

	void from_edit ( mod_mesh& mesh, const topology_edit& edit );

	bool subdivide_mesh ( mod_mesh& mesh, int32_t levels, base::text& problem );

	bool remesh_mesh ( mod_mesh& mesh, int32_t resolution, int32_t smooth, base::text& problem );

	bool decimate_mesh ( mod_mesh& mesh, float keep, base::text& problem );

	bool boolean_mesh ( mod_mesh& mesh, const mod_mesh& other, int32_t op, int32_t resolution, base::text& problem );

	bool shrinkwrap_mesh ( mod_mesh& mesh, const mod_mesh& target, float offset, base::text& problem );

}