#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t lattice_corners = 8;

	bool curve_mesh ( mod_mesh& mesh, const base::list < float >& points, int32_t axis );

	bool lattice_mesh ( mod_mesh& mesh, const base::list < float >& corners );

	void matrix_mesh ( mod_mesh& mesh, const float* matrix );

}