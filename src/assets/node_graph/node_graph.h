#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t node_value_count = 6;

	constexpr int32_t node_input_limit = 5;

	constexpr int32_t node_graph_limit = 128;

	struct node_kind_info {

		const wchar_t* name;
		const wchar_t* about;
		int32_t inputs;
		bool output;
		const wchar_t* fields [ node_value_count ];
		float defaults [ node_value_count ];
		const wchar_t* sockets [ node_input_limit ];

	};

	struct graph_node {

		int32_t kind = 0;
		float x = 0.0f;
		float y = 0.0f;
		float values [ node_value_count ] = { };

	};

	struct graph_link {

		int32_t from = -1;
		int32_t to = -1;
		int32_t socket = 0;

	};

	struct node_graph {

		base::list < graph_node > nodes;
		base::list < graph_link > links;

	};

	int32_t graph_add ( node_graph& graph, const node_kind_info* kinds, int32_t kind_count, int32_t kind, float x, float y );

	bool graph_remove ( node_graph& graph, int32_t node );

	bool graph_reaches ( const node_graph& graph, int32_t from, int32_t to );

	bool graph_connect ( node_graph& graph, const node_kind_info* kinds, int32_t from, int32_t to, int32_t socket );

	bool graph_disconnect ( node_graph& graph, int32_t to, int32_t socket );

	int32_t graph_source ( const node_graph& graph, int32_t to, int32_t socket );

	int32_t graph_find_kind ( const node_kind_info* kinds, int32_t kind_count, const wchar_t* name );

}