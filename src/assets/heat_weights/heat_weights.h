#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t heat_iteration_limit = 600;

	constexpr float heat_tolerance = 1e-6f;

	float segment_distance ( const float* point, const float* head, const float* tail );

	bool heat_weights ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, const float* segments, int32_t bones, base::list < float >& out );

}