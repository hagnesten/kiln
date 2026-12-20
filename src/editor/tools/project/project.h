#pragma once

#include "editor/core/core.h"
#include "assets/kv3_edit/kv3_edit.h"

namespace models {

	constexpr int32_t project_version = 1;

	constexpr uint64_t project_size_limit = 1ull << 31;

	int32_t project_add ( assets::kv3_tree& tree, int32_t parent, assets::kv3_kind kind, const wchar_t* key );

	void project_number ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, double value );

	void project_text ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const wchar_t* value );

	void project_vector ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const float* values, int32_t count );

	void project_floats ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const base::list < float >& values );

	void project_bytes ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const base::list < uint8_t >& values );

	void project_indices ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const base::list < uint32_t >& values );

	void read_project_vector ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key, float* out, int32_t count );

	void read_project_floats ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key, base::list < float >& out );

	const base::list < uint8_t >* read_project_bytes ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key );

	void read_project_indices ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key, base::list < uint32_t >& out );

	void project_links ( assets::kv3_tree& tree, int32_t parent, const scene_links& links );

	void read_project_links ( const assets::kv3_tree& tree, int32_t parent, scene_links& links );

	void project_library ( assets::kv3_tree& tree, int32_t parent, const base::text& library, const base::text& library_name );

	void read_project_library ( const assets::kv3_tree& tree, int32_t parent, base::text& library, base::text& library_name );

	void project_paint_stack ( assets::kv3_tree& tree, int32_t parent, const assets::paint_stack& stack );

	bool read_paint_stack ( const assets::kv3_tree& tree, int32_t item, assets::paint_stack& out );

	void write_scene_tree ( const scene_view& view, assets::kv3_tree& out, int32_t root );

	void read_scene_tree ( const assets::kv3_tree& tree, scene_state& out );

	bool build_project_tree ( editor& owner, assets::kv3_tree& out, base::text& problem );

}