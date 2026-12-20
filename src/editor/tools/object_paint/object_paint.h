#pragma once

#include "editor/core/core.h"

namespace models {

	void object_paint_surface ( const assets::mod_mesh& mesh, const scene_matrix& world, assets::paint_surface& out );

	void object_paint_scene ( const assets::paint_surface& surface, render::trace_scene& out );

}