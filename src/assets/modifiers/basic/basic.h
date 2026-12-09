#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr float weld_cell_floor = 1e-5f;

	void mesh_normals ( mod_mesh& mesh );

	void mesh_bounds ( const mod_mesh& mesh, float* low, float* high );

	void append_mesh ( mod_mesh& out, const mod_mesh& part );

	void mirror_mesh ( mod_mesh& mesh, int32_t axis, float merge );

	void array_mesh ( mod_mesh& mesh, int32_t count, const float* offset );

	void weld_mesh ( mod_mesh& mesh, float distance );

	void smooth_mesh ( mod_mesh& mesh, float factor, int32_t iterations );

	void displace_mesh ( mod_mesh& mesh, float strength, float scale, float seed );

	void solidify_mesh ( mod_mesh& mesh, float thickness );

	float value_noise ( float x, float y, float z, float seed );

}