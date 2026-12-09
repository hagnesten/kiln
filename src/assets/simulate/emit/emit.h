#pragma once

#include "assets/simulate/sim_types/sim_types.h"
#include "assets/modifiers/modifier_types/modifier_types.h"
#include "base/random/random.h"

namespace assets {

	void surface_prepare ( const mod_mesh& mesh, surface_sampler& out );

	bool surface_point ( const mod_mesh& mesh, const surface_sampler& sampler, base::random& random, float* point, float* normal );

	void sim_collide ( const sim_world& world, float* point, const float* previous, float thickness, float friction );

}