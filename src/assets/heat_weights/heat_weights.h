#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t heat_iteration_limit = 600;

	constexpr float heat_tolerance = 1e-6f;

	constexpr int32_t heat_grid_limit = 48;

	constexpr float heat_sight_margin = 0.03f;

	struct heat_grid {

		float low [ 3 ] = { };
		float cell = 1.0f;
		int32_t size [ 3 ] = { 1, 1, 1 };
		base::list < int32_t > starts;
		base::list < int32_t > items;

	};

	float segment_distance ( const float* point, const float* head, const float* tail );

	void closest_on_segment ( const float* point, const float* head, const float* tail, float* out );

	void build_heat_grid ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, heat_grid& grid );

	bool segment_blocked ( const heat_grid& grid, const float* positions, const uint32_t* indices, const int32_t* weld, int32_t skip, const float* from, const float* to );

	bool heat_weights ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, const float* segments, int32_t bones, base::list < float >& out, bool visibility = true );

}