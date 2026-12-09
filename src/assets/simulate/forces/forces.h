#pragma once

#include "assets/simulate/sim_types/sim_types.h"

namespace assets {

	void field_force ( const sim_world& world, const float* point, float time, float* out );

	void quat_multiply ( const float* a, const float* b, float* out );

	void quat_rotate ( const float* q, const float* v, float* out );

	void quat_normalize ( float* q );

	void quat_matrix ( const float* q, float* m );

}