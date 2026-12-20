#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t scene_field_count = scene_field_room;

	constexpr float scene_field_height = 26.0f;

	constexpr float scene_label_width = 84.0f;

	enum class scene_field : int32_t {

		NAME,
		PARENT,
		COLLECTION,
		POSITION,
		TURN,
		SCALE,
		TARGET,
		COLOR,
		AMOUNT,
		SIZE,
		TAGS

	};

	void vector_text ( const float* values, int32_t count, base::writer& out );

	int32_t scene_numbers ( const wchar_t* text, float* out, int32_t room );

}