#pragma once

#include "assets/simulate/sim_types/sim_types.h"
#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t fluid_hash_room = 1 << 16;

	bool fluid_bake ( const sim_settings& settings, const mod_mesh& mesh, const sim_world& world, int32_t frames, sim_cache& out );

	bool mesh_contains ( const mod_mesh& mesh, const float* point );

	uint32_t fluid_cell_hash ( int32_t x, int32_t y, int32_t z );

}