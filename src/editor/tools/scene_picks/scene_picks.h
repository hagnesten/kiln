#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float scene_pick_pixels = 12.0f;

	constexpr float scene_click_slop = 4.0f;

	constexpr float scene_view_default_w = 1280.0f;

	constexpr float scene_view_default_h = 720.0f;

	bool same_scene_ref ( scene_ref a, scene_ref b );

}