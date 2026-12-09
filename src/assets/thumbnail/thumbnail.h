#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t thumbnail_cells = 128;

	bool mesh_thumbnail ( const float* positions, int32_t vertex_count, const uint32_t* triangles, int32_t index_count, int32_t size, base::list < uint8_t >& shades );

	int32_t thumbnail_coverage ( const base::list < uint8_t >& shades );

}