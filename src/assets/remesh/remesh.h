#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr int32_t remesh_resolution_low = 8;
	constexpr int32_t remesh_resolution_high = 400;
	constexpr int64_t remesh_corner_limit = 24000000;

	struct remesh_settings {

		int32_t resolution = 96;
		int32_t smooth = 0;
		bool project = true;

	};

	struct remesh_report {

		int32_t triangles_before = 0;
		int32_t triangles_after = 0;
		int32_t vertices = 0;
		int32_t grid [ 3 ] = { };
		float cell = 0.0f;
		int32_t ambiguous = 0;
		float worst_gap = 0.0f;

	};

	float triangle_closest ( const float* p, const float* a, const float* b, const float* c, float* bary );

	bool voxel_remesh ( const topology_mesh& mesh, const remesh_settings& settings, topology_edit& out, remesh_report& report, base::text& problem );

}