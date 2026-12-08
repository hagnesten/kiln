#pragma once

#include "editor/core/core.h"
#include "assets/model_build/model_build.h"

namespace models {

	constexpr const wchar_t* new_model_path = L"models/kiln/untitled.vmdl";

	bool open_built_model ( editor& owner, const assets::build_model& built, base::text& problem );

}