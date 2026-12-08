#pragma once

#include "shell/api/api.h"
#include "assets/model_build/model_build.h"

namespace harness {

	constexpr int32_t build_model_stride = 20;

	constexpr float build_normal_error = 0.004f;

	void winding_votes ( const base::list < float >& positions, const base::list < uint32_t >& triangles, const base::list < float >& normals, int64_t& agree, int64_t& disagree );

	bool check_built_model ( const assets::build_model& built, int32_t& vertex_moves, float& normal_error, base::text& problem );

	extern int32_t hulls_checked;

	bool model_build_all_mode ( plugin::host& owner );

}