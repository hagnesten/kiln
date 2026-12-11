#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t paint_brush_points = 600;

	constexpr float dynamic_paint_radius = 3.0f;

	struct paint_brush_cloud {

		base::list < float > points;
		float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	};

	float brush_distance ( const paint_brush_cloud& cloud, const float* point, float reach );

}