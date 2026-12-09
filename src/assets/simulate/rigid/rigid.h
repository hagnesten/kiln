#pragma once

#include "assets/simulate/sim_types/sim_types.h"

namespace assets {

	constexpr float rigid_damping = 0.002f;

	void rigid_step ( base::list < sim_body >& bodies, const sim_world& world, float dt, float time );

	void rigid_corner_contacts ( sim_body& body, const sim_world& world );

	bool rigid_bake ( base::list < sim_body > bodies, const sim_world& world, int32_t frames, sim_cache& out );

}