#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr int32_t remesh_resolution_low = 8;
	constexpr int32_t remesh_resolution_high = 400;
	constexpr int64_t remesh_corner_limit = 24000000;

	enum class boolean_op : int32_t {

		NONE,
		UNION,
		SUBTRACT,
		INTERSECT,

	};

	enum class shape_kind : int32_t {

		NONE,
		SPHERE,
		BOX,

	};

	struct boolean_shape {

		shape_kind kind = shape_kind::NONE;
		float center [ 3 ] = { };
		float size [ 3 ] = { };

	};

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
		int32_t on_shape = 0;
		float worst_gap = 0.0f;

	};

	float triangle_closest ( const float* p, const float* a, const float* b, const float* c, float* bary );

	float shape_distance ( const boolean_shape& shape, const float* p );

	void shape_project ( const boolean_shape& shape, float* p );

	bool parse_boolean_op ( const wchar_t* name, boolean_op& out );

	bool voxel_combine ( const topology_mesh& mesh, const base::list < uint32_t >& other, const boolean_shape& shape, boolean_op op, const remesh_settings& settings, topology_edit& out, remesh_report& report, base::text& problem );

	bool voxel_remesh ( const topology_mesh& mesh, const remesh_settings& settings, topology_edit& out, remesh_report& report, base::text& problem );

}