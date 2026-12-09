#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	float contour_area ( const float* points, int32_t count );

	bool contour_contains ( const float* points, int32_t count, float x, float y );

	void bridge_holes ( base::list < float >& outer, base::list < base::list < float > >& holes );

	bool outline_mesh ( const base::list < float >& points, const base::list < int32_t >& ends, float depth, mod_mesh& out );

}