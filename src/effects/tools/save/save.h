#pragma once

#include "effects/core/core.h"
#include "editor/shared/disk/disk.h"

namespace particles {

	constexpr int32_t editor_change_limit = 200;

	using disk::game_root_count;

	using disk::game_roots;

	using disk::game_path_start;

	using disk::native_path;

	using disk::make_folders;

	using disk::write_bytes;

	using disk::read_bytes_from_disk;

	bool resource_key ( const wchar_t* key );

	void mark_resources ( assets::kv3_tree& tree, base::list < base::text >& refs );

}