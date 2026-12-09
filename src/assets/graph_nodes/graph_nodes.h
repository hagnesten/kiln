#pragma once

#include "assets/kv3_edit/kv3_edit.h"
#include "base/text/text.h"

namespace assets {

	bool graph_index_key ( const wchar_t* key, bool& many );

	int32_t graph_nodes_item ( const kv3_tree& tree );

	int32_t graph_node_count ( const kv3_tree& tree );

	int32_t graph_references ( const kv3_tree& tree, int32_t node );

	void graph_renumber_after_removal ( kv3_tree& tree, int32_t removed );

	int32_t graph_add_node ( kv3_tree& tree, int32_t source, const wchar_t* path, base::text& problem );

	bool graph_remove_node ( kv3_tree& tree, int32_t node, base::text& problem );

	int32_t graph_add_transition ( kv3_tree& tree, int32_t machine, int32_t state, int32_t target, int32_t condition, int32_t blend, base::text& problem );

	bool graph_remove_transition ( kv3_tree& tree, int32_t machine, int32_t state, int32_t transition, base::text& problem );

}