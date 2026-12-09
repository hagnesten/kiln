#pragma once

#include "assets/remesh/remesh.h"
#include "render/trace/scene/scene.h"

namespace assets {

	constexpr int32_t quad_field_rounds = 40;

	struct quad_settings {

		int32_t resolution = 64;
		int32_t relax = 30;
		float follow = 0.5f;
		int32_t threads = 0;

	};

	struct quad_report {

		int32_t quads = 0;
		int32_t vertices = 0;
		float alignment_before = 0.0f;
		float alignment_after = 0.0f;
		float worst_gap = 0.0f;
		int32_t flipped = 0;
		float edge = 0.0f;

	};

	void surface_scene ( const topology_mesh& mesh, render::trace_scene& out );

	bool pair_quads ( const base::list < uint32_t >& triangles, base::list < int32_t >& quads );

	float field_alignment ( const float* positions, const base::list < int32_t >& quads, const base::list < float >& field, const base::list < float >& normals );

	bool quad_remesh ( const topology_mesh& mesh, const quad_settings& settings, topology_edit& out, quad_report& report, base::text& problem );

}