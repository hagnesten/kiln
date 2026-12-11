#pragma once

#include "assets/simulate/sim_types/sim_types.h"
#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	bool particles_bake ( const sim_settings& settings, const mod_mesh& emitter, const sim_world& world, int32_t frames, sim_cache& out );

	int32_t hair_strand_count ( const sim_settings& settings );

	int32_t hair_segment_count ( const sim_settings& settings );

	bool hair_roots ( const sim_settings& settings, const mod_mesh& emitter, base::list < float >& roots, base::list < float >& directions );

	bool hair_rest ( const sim_settings& settings, const mod_mesh& emitter, base::list < float >& out, base::list < float >& pieces );

	void hair_store_groom ( sim_settings& settings, const base::list < float >& rest );

	int32_t hair_comb ( sim_settings& settings, const mod_mesh& emitter, const float* center, float radius, const float* delta, float strength );

	int32_t hair_cut ( sim_settings& settings, const mod_mesh& emitter, const float* center, float radius );

	bool hair_bake ( const sim_settings& settings, const mod_mesh& emitter, const sim_world& world, int32_t frames, sim_cache& out );

	int32_t particles_alive ( const sim_cache& cache, int32_t frame );

}