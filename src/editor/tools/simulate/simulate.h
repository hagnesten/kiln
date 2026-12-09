#pragma once

#include "editor/core/core.h"
#include "assets/simulate/sim_table/sim_table.h"

namespace models {

	constexpr int32_t sim_default_frames = 72;

	void append_mod_mesh ( assets::mod_mesh& into, const assets::mod_mesh& from );

	void matrix_from_floats ( const float* m, scene_matrix& out );

}