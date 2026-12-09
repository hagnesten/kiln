#pragma once

#include "assets/simulate/sim_types/sim_types.h"
#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	void particle_shapes ( const sim_cache& cache, int32_t frame, mod_mesh& out );

	void hair_shapes ( const sim_cache& cache, int32_t frame, float thickness, mod_mesh& out );

	void append_octahedron ( mod_mesh& out, const float* center, float radius );

}