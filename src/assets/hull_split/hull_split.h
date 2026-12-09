#pragma once

#include "assets/hull_write/hull_write.h"

namespace assets {

	constexpr int32_t hull_split_depth = 6;

	struct hull_piece {

		base::list < float > points;

	};

	int32_t hull_half_edges ( const float* points, int32_t count );

	bool hull_fits ( const float* points, int32_t count );

	bool clip_hull_points ( const float* points, int32_t count, const double* normal, double offset, base::list < float >& below, base::list < float >& above );

	bool split_hull ( const float* points, int32_t count, base::list < hull_piece >& pieces, int32_t depth = 0 );

	bool store_split_hull ( kv3_tree& tree, int32_t hull_item, const float* points, int32_t count, int32_t& written );

}