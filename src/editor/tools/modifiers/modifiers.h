#pragma once

#include "editor/core/core.h"
#include "assets/modifiers/stack/stack.h"

namespace models {

	void hash_bytes ( uint64_t& hash, const void* data, size_t size );

	void geometry_mesh ( const scene_object& object, assets::mod_mesh& out );

	void transform_mod_mesh ( assets::mod_mesh& mesh, const scene_matrix& matrix );

}