#pragma once

#include "assets/simulate/sim_types/sim_types.h"
#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	void particle_shapes ( const sim_cache& cache, int32_t frame, mod_mesh& out );

	constexpr int32_t fluid_surface_cells = 128;

	constexpr int32_t fluid_smooth_rounds = 10;

	constexpr int32_t fluid_blur_passes = 1;

	constexpr float fluid_blur_reach = 1.8f;

	bool fluid_surface ( const sim_cache& cache, int32_t frame, mod_mesh& out, int32_t rounds = fluid_smooth_rounds );

	void taubin_smooth ( mod_mesh& mesh, int32_t rounds );

	float surface_roughness ( const mod_mesh& mesh );

	void hair_shapes ( const sim_cache& cache, int32_t frame, float thickness, mod_mesh& out );

	void append_octahedron ( mod_mesh& out, const float* center, float radius );

}