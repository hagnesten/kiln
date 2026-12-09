#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t edge_mark_stride = 8;

	constexpr int32_t edge_mark_crease = 6;

	constexpr int32_t edge_mark_bevel = 7;

	constexpr float edge_mark_tolerance = 1e-3f;

	int32_t find_edge_mark ( const base::list < float >& marks, const float* a, const float* b );

	float edge_mark_value ( const base::list < float >& marks, const float* a, const float* b, int32_t slot );

	void set_edge_mark ( base::list < float >& marks, const float* a, const float* b, int32_t slot, float value );

	int32_t count_edge_marks ( const base::list < float >& marks, int32_t slot );

	bool any_edge_mark ( const base::list < float >& marks, int32_t slot );

}