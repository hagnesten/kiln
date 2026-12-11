#pragma once

#include "editor/core/core.h"
#include "assets/model_build/model_build.h"
#include "assets/mesh_import/mesh_import.h"

namespace models {

	constexpr const wchar_t* new_model_path = L"models/kiln/untitled.vmdl";

	bool import_skeleton ( const assets::import_mesh& source, assets::build_model& built, assets::build_part& part );

	constexpr const wchar_t* imported_material_folder = L"materials/imported/";

	int32_t split_import_parts ( const assets::import_mesh& source, assets::build_model& built, bool rigged );

	bool open_built_model ( editor& owner, const assets::build_model& built, base::text& problem );

}