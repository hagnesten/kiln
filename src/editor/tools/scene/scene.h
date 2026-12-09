#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr const wchar_t* scene_part_prefix = L"scene/";

	void turn_scene_point ( const float* turn, const float* in, float* out );

	void place_scene_point ( const scene_object& object, const float* in, float* out );

	void append_scene_object ( assets::model_mesh& display, const assets::mod_mesh& object, const scene_matrix& world, const wchar_t* material, const base::list < object_slot >* slots = nullptr );

	void catmull_rom ( const float* a, const float* b, const float* c, const float* d, float t, int32_t count, float* out );

	int32_t find_scene_name ( const wchar_t* name, const base::list < scene_camera >& cameras );

}