#pragma once

#include "assets/simulate/sim_types/sim_types.h"
#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t smoke_pressure_passes = 30;

	constexpr int32_t smoke_shape_limit = 6000;

	bool smoke_bake ( const sim_settings& settings, const mod_mesh& mesh, const sim_world& world, int32_t frames, sim_cache& out );

	void smoke_shapes ( const sim_cache& cache, int32_t frame, mod_mesh& out );

	float smoke_sample ( const sim_cache& cache, int32_t frame, const float* point, float* heat );

	float grid_sample ( const float* field, const int32_t* size, float x, float y, float z );

}