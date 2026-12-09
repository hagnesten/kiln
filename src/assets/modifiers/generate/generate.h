#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t skin_sides = 8;

	void unique_edges ( const mod_mesh& mesh, base::list < uint32_t >& out );

	void wireframe_mesh ( mod_mesh& mesh, float thickness );

	void skin_mesh ( mod_mesh& mesh, float radius );

	void screw_mesh ( mod_mesh& mesh, float angle, int32_t steps, int32_t axis, float rise );

}