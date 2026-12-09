#pragma once

#include "assets/uv_unwrap/uv_unwrap.h"

namespace assets {

	constexpr int32_t uv_solver_iterations = 2000;

	struct uv_angle_report {

		int32_t charts = 0;
		int32_t flipped = 0;
		double angle_error_box = 0.0;
		double angle_error = 0.0;
		bool fell_back = false;

	};

	double uv_angle_error ( const float* positions, const float* uvs, const base::list < uint32_t >& triangles );

	bool flatten_chart ( const float* positions, const base::list < int32_t >& vertices, const base::list < uint32_t >& triangles, base::list < float >& uvs );

	bool unwrap_angle ( const float* positions, int32_t vertex_count, const base::list < uint32_t >& triangles, float margin, uv_unwrap_result& out, uv_angle_report& report );

}