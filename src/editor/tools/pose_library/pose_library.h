#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t pose_library_limit = 256;

	void blend_pose_matrix ( const float* from, const float* to, float amount, float* out );

	int32_t find_pose ( const base::list < pose_entry >& poses, const wchar_t* name );

}