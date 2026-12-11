#pragma once

#include "editor/core/core.h"
#include "assets/simulate/particles/particles.h"

namespace models {

	constexpr float groom_default_radius = 4.0f;

	constexpr float groom_default_strength = 0.8f;

	constexpr float groom_ring_width = 1.5f;

	void vector_view_to_source ( const float* view, float* out );

}