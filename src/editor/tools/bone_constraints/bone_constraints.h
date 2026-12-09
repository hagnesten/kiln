#pragma once

#include "editor/core/core.h"

namespace models {

	extern const wchar_t* const bone_constraint_names [ bone_constraint_kind_count ];

	extern const wchar_t* const bone_constraint_about [ bone_constraint_kind_count ];

	constexpr int32_t bone_constraint_limit = 256;

	int32_t find_bone_constraint_kind ( const wchar_t* name );

	void multiply_bone_matrix ( const float* a, const float* b, float* out );

	void turn_bone_frame ( float* matrix, const float* pivot, const float* from, const float* to, float amount );

	void source_matrix_to_view ( const scene_matrix& source, float* out );

}