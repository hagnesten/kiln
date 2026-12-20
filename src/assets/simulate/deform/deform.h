#pragma once

#include "assets/simulate/sim_types/sim_types.h"
#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t sim_float_limit = 64000000;

	constexpr float sew_pull = 0.04f;

	constexpr int32_t self_face_cells = 6;

	void deform_prepare ( const sim_settings& settings, const mod_mesh& mesh, deform_state& state );

	int32_t sew_borders ( deform_state& state, const base::list < int32_t >& border, float reach );

	void deform_step ( const sim_settings& settings, deform_state& state, const sim_world& world, float dt, float time );

	int32_t deform_self_collide ( deform_state& state, float thickness );

	bool deform_bake ( const sim_settings& settings, const mod_mesh& mesh, const sim_world& world, int32_t frames, sim_cache& out );

	void shape_rotation ( deform_state& state, const float* center );

}