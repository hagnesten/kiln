#pragma once

#include "render/trace/scene/scene.h"

namespace render {

	constexpr int32_t nearest_stack_limit = 1024;

	struct trace_closest_point {

		float point [ 3 ] = { };
		float distance = 0.0f;
		int32_t triangle = -1;
		float u = 0.0f;
		float v = 0.0f;

	};

	float point_triangle ( const float* p, const float* a, const float* e1, const float* e2, float* closest, float& u, float& v );

	bool trace_nearest ( const trace_scene& scene, const float* point, float limit, trace_closest_point& out );

}