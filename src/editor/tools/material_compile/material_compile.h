#pragma once

#include "editor/core/core.h"
#include "assets/texture/texture.h"

namespace models {

	constexpr const wchar_t* material_compile_template = L"characters/models/shared/arms/glove_hardknuckle/materials/glove_hardknuckle_black.vmat";

	constexpr const wchar_t* material_flat_normal = L"materials/default/default_normal_tga_4fc2d3dd.vtex";

	constexpr const wchar_t* material_white_ao = L"materials/default/default_ao_tga_559f1ac6.vtex";

	constexpr int32_t material_compile_default_size = 2048;

	constexpr int32_t material_compile_smallest = 16;

	bool material_picture ( const wchar_t* path, assets::texture_image& out, base::writer& note );

	int32_t material_power_of_two ( int32_t value, int32_t cap );

}