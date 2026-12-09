#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	struct select_graph {

		base::list < int32_t > canon;
		base::list < int32_t > starts;
		base::list < int32_t > links;

	};

	void build_select_graph ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, select_graph& out );

	void spread_canon ( const select_graph& graph, base::list < uint8_t >& marks );

	int32_t select_linked ( const select_graph& graph, base::list < uint8_t >& marks );

	int32_t select_less ( const select_graph& graph, base::list < uint8_t >& marks );

	int32_t select_more ( const select_graph& graph, base::list < uint8_t >& marks );

	int32_t select_path ( const select_graph& graph, const float* positions, int32_t from, int32_t to, base::list < uint8_t >& marks );

	int32_t select_similar ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, float degrees, base::list < uint8_t >& marks );

}