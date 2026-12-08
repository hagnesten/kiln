#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr float quad_planarity = 0.94f;

	constexpr int32_t loop_cut_limit = 16;

	struct poly_quads {

		base::list < int32_t > canon;
		base::list < int32_t > partner;

	};

	void find_quads ( const topology_mesh& mesh, poly_quads& out );

	bool quad_corners ( const topology_mesh& mesh, const poly_quads& quads, int32_t triangle, int32_t* corners );

	int32_t quad_side ( const topology_mesh& mesh, const poly_quads& quads, int32_t triangle, int32_t a, int32_t b );

	bool edge_ring ( const topology_mesh& mesh, const poly_quads& quads, int32_t a, int32_t b, base::list < int32_t >& triangles, base::list < int32_t >& sides );

	bool edge_loop ( const topology_mesh& mesh, const poly_quads& quads, int32_t a, int32_t b, base::list < int32_t >& vertices );

	int32_t loop_cut ( const topology_mesh& mesh, int32_t a, int32_t b, int32_t cuts, topology_edit& out, base::text& problem );

	bool position_before ( const topology_mesh& mesh, int32_t a, int32_t b );

	bool ear_clip ( const float* points, int32_t count, const float* normal, base::list < int32_t >& out );

	void hole_loops ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, base::list < int32_t >& flat, base::list < int32_t >& starts );

	bool loop_normal ( const topology_mesh& mesh, const int32_t* loop, int32_t count, float* normal );

	int32_t fill_holes ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out, base::text& problem );

	int32_t knife_plane ( const topology_mesh& mesh, const base::list < uint8_t >& faces, int32_t axis, float offset, topology_edit& out, base::text& problem );

}