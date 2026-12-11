#pragma once

#include "editor/core/core.h"
#include "assets/generators/ocean_mesh/ocean_mesh.h"

namespace models {

	void ocean_settings_of ( const scene_generator& generator, float seconds, assets::ocean_settings& out );

	float ocean_height_at ( const assets::ocean_settings& settings, float x, float y );

}