#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float detail_chip = 22.0f;

	constexpr int32_t detail_bake_size = 1024;

	constexpr int32_t detail_bake_samples = 48;

	constexpr int32_t detail_remesh_resolution = 64;

	constexpr int32_t detail_remesh_relax = 30;

	void detail_pair ( const wchar_t* text, int32_t first, int32_t second, int32_t* out );

}