#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t face_grid_limit = 64;

	void face_centers ( const mod_mesh& mesh, base::list < float >& out );

	void transfer_face_slots ( const base::list < float >& centers, const base::list < int32_t >& slots, mod_mesh& mesh );

	bool face_slots_used ( const mod_mesh& mesh );

}