#pragma once

#include "assets/simulate/sim_types/sim_types.h"
#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	bool particles_bake ( const sim_settings& settings, const mod_mesh& emitter, const sim_world& world, int32_t frames, sim_cache& out );

	bool hair_bake ( const sim_settings& settings, const mod_mesh& emitter, const sim_world& world, int32_t frames, sim_cache& out );

	int32_t particles_alive ( const sim_cache& cache, int32_t frame );

}