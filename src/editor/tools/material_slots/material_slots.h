#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t material_slot_limit = 16;

	constexpr int32_t tint_texture_size = 4;

	bool parse_slot_color ( const wchar_t* text, float* out );

	int32_t find_object_slot ( const scene_object& object, const wchar_t* name );

	bool face_matches_rule ( const float* a, const float* b, const float* c, const wchar_t* rule, const float* numbers, int32_t given );

}