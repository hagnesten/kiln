#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t scene_word_room = 128;

	int32_t scene_property_group ( const wchar_t* property, const wchar_t** out );

	int32_t scene_read_numbers ( const wchar_t* text, float* out, int32_t room );

	void scene_first_word ( const wchar_t* text, wchar_t* word, int32_t room, const wchar_t*& rest );

}