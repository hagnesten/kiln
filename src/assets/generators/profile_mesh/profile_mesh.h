#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t profile_shape_count = 5;

	extern const wchar_t* const profile_shape_names [ profile_shape_count ];

	bool profile_shape ( const wchar_t* name, base::list < float >& out );

	void path_frames ( const base::list < float >& path, bool closed, base::list < float >& tangents, base::list < float >& normals, base::list < float >& binormals );

	bool curve_sweep ( const base::list < float >& path, const base::list < float >& profile, bool closed, float scale, float taper, mod_mesh& out );

}