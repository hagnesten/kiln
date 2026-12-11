#pragma once

#include "editor/core/core.h"
#include "editor/shared/scene_state/scene_state.h"

namespace models {

	struct scene_pool {

		base::list < uint64_t > hashes;
		base::list < int32_t > items;
		int32_t array = -1;

	};

	bool tree_to_bytes ( const assets::kv3_tree& tree, base::list < uint8_t >& out );

	bool bytes_to_tree ( const base::list < uint8_t >& bytes, assets::kv3_tree& out );

	void write_doc_step ( assets::kv3_tree& tree, int32_t parent, const doc_history::doc_step& step );

	void read_doc_step ( const assets::kv3_tree& tree, int32_t item, doc_history::doc_step& out );

	int32_t pool_scene_state ( assets::kv3_tree& tree, scene_pool& pool, const scene_state& state );

	bool read_pool_state ( const assets::kv3_tree& tree, int32_t pool, int32_t index, scene_state& out );

	void write_layer_state ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const layer_state& state );

	void read_layer_state ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key, layer_state& out );

	void write_history_canvas ( assets::kv3_tree& tree, int32_t parent, const assets::paint_canvas& canvas );

	void read_history_canvas ( const assets::kv3_tree& tree, int32_t item, const assets::model_mesh& mesh, assets::paint_canvas& out );

	void write_scene_step ( assets::kv3_tree& tree, int32_t parent, scene_pool& pool, const scene_step& step );

	void read_scene_step ( const assets::kv3_tree& tree, int32_t item, int32_t pool, const assets::model_mesh& mesh, scene_step& out );

	uint64_t doc_step_bytes ( const doc_history::doc_step& step );

	uint64_t scene_step_bytes ( const scene_step& step );

}