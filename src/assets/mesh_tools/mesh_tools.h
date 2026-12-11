#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr int32_t spin_step_limit = 256;

	void add_blended_vertex ( topology_edit& out, int32_t source, const float* position, int32_t with, float weight, int32_t third, float third_weight );

	void vertex_neighbors ( const topology_mesh& mesh, const base::list < int32_t >& canon, base::list < int32_t >& starts, base::list < int32_t >& links );

	int32_t poke_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, topology_edit& out );

	int32_t collapse_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out );

	int32_t dissolve_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out, base::text& problem );

	int32_t connect_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out, base::text& problem );

	int32_t spin_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, float degrees, int32_t axis, int32_t steps, topology_edit& out, base::text& problem );

	int32_t rip_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out, base::text& problem );

	constexpr int32_t refine_pass_limit = 6;

	constexpr int32_t refine_vertex_limit = 400000;

	int32_t refine_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, float longest, topology_edit& out, base::text& problem );

	int32_t slide_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, float amount, topology_edit& out, base::text& problem );

	int32_t degenerate_root ( base::list < int32_t >& parent, int32_t v );

	constexpr float symmetry_plane_share = 0.001f;

	int32_t symmetrize_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, int32_t axis, bool backward, topology_edit& out, base::text& problem );

	int32_t dissolve_degenerate (const topology_mesh& mesh, const base::list < uint8_t >& vertices, float distance, topology_edit& out, base::text& problem );

}