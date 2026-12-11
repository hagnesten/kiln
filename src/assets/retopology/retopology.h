#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"
#include "render/trace/scene/scene.h"

namespace assets {

	constexpr int32_t retopo_relax_limit = 100;

	struct retopo_face_report {

		int32_t reused = 0;
		int32_t added = 0;
		bool flipped = false;

	};

	void retopo_surface ( const mod_mesh& target, render::trace_scene& out );

	bool retopo_snap ( const render::trace_scene& surface, const float* point, float* out, float* normal, float offset = 0.0f );

	bool retopo_add_face ( base::list < float >& positions, base::list < uint32_t >& triangles, const render::trace_scene& surface, const float* points, int32_t count, float merge, float offset, retopo_face_report& report );

	int32_t retopo_relax ( base::list < float >& positions, const base::list < uint32_t >& triangles, const render::trace_scene& surface, int32_t rounds, float offset );

	int32_t retopo_snap_all ( base::list < float >& positions, const render::trace_scene& surface, float offset );

	float retopo_worst_gap ( const base::list < float >& positions, const render::trace_scene& surface );

	int32_t retopo_border_edges ( const base::list < uint32_t >& triangles );

}