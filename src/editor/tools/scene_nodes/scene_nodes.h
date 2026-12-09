#pragma once

#include "editor/core/core.h"

namespace models {

	extern const wchar_t* const scene_kind_names [ 5 ];

	void matrix_local ( const float* position, const float* turn, float scale, scene_matrix& out );

	void matrix_multiply ( const scene_matrix& outer, const scene_matrix& inner, scene_matrix& out );

	void matrix_point ( const scene_matrix& matrix, const float* in, float* out );

	void matrix_vector ( const scene_matrix& matrix, const float* in, float* out );

	bool matrix_invert ( const scene_matrix& matrix, scene_matrix& out );

	void matrix_from_columns ( const float* columns, scene_matrix& out );

	void matrix_view_to_source ( const scene_matrix& view, scene_matrix& out );

}