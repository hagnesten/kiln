#pragma once

#include "editor/core/core.h"
#include "assets/kv3_edit/kv3_edit.h"

namespace models {

	void read_project_material ( const assets::kv3_tree& tree, int32_t item, pbr_material& made );

	void read_project_camera ( const assets::kv3_tree& tree, int32_t item, scene_camera& made );

	void read_project_light ( const assets::kv3_tree& tree, int32_t item, scene_light& made );

	void read_project_object ( const assets::kv3_tree& tree, int32_t item, scene_object& made );

	void read_project_empty ( const assets::kv3_tree& tree, int32_t item, scene_empty& made );

	void write_project_object ( assets::kv3_tree& tree, int32_t objects, const scene_object& object );

	void write_project_graph ( assets::kv3_tree& tree, int32_t parent, const wchar_t* nodes_key, const wchar_t* links_key, const assets::node_graph& graph, const assets::node_kind_info* kinds );

	bool read_project_graph ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* nodes_key, const wchar_t* links_key, assets::node_graph& graph, const assets::node_kind_info* kinds, int32_t kind_count );

	bool read_project_file ( const wchar_t* path, assets::kv3_tree& tree );

	int32_t project_list_count ( const assets::kv3_tree& tree, const wchar_t* key );

	int32_t project_list_item ( const assets::kv3_tree& tree, const wchar_t* key, int32_t index );

}