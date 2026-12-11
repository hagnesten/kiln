#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t material_field_count = 15;

	constexpr float material_field_row = 42.0f;

	struct material_field_info {

		const wchar_t* caption;
		const wchar_t* about;
		int32_t numbers;

	};

	extern const material_field_info material_field_infos [ material_field_count ];

	float* material_field_value ( pbr_material& material, int32_t field );

}