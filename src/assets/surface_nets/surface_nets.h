#pragma once

#include "base/list/list.h"

namespace assets {

	struct surface_grid {

		int32_t n [ 3 ] = { };
		float low [ 3 ] = { };
		float cell = 1.0f;
		const float* field = nullptr;

	};

	size_t surface_corner ( const surface_grid& grid, int32_t x, int32_t y, int32_t z );

	void surface_nets ( const surface_grid& grid, base::list < float >& positions, base::list < uint32_t >& triangles );

}