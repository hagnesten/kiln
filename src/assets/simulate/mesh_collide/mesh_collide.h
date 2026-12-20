#pragma once

#include "assets/simulate/sim_types/sim_types.h"

namespace assets {

	bool build_mesh_collider ( const base::list < float >& positions, const base::list < uint32_t >& triangles, sim_collider& out );

	bool mesh_collider_push ( const sim_collider& collider, float* point, const float* previous, float thickness, float friction );

}