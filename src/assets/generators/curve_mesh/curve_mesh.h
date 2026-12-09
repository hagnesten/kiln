#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t curve_point_limit = 4096;

	void curve_samples ( const base::list < float >& points, bool closed, bool spline, int32_t resolution, base::list < float >& out );

	void bezier_polyline ( const base::list < float >& knots, bool closed, int32_t resolution, base::list < float >& out );

	void bezier_from_anchors ( const base::list < float >& anchors, bool closed, base::list < float >& out );

	void bspline_point ( const base::list < float >& points, int32_t degree, float t, float* out );

	bool curve_tube ( const base::list < float >& points, float radius, int32_t sides, int32_t resolution, bool closed, bool spline, float taper, mod_mesh& out );

	bool nurbs_surface ( const base::list < float >& grid, const base::list < float >& weights, int32_t columns, int32_t rows, int32_t degree, int32_t resolution, mod_mesh& out );

	float bspline_basis ( int32_t i, int32_t degree, float t, const float* knots );

}