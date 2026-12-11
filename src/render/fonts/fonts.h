#pragma once

#include "base/list/list.h"
#include "base/math/math.h"
#include "render/colors/colors.h"

namespace render {

	struct text_layout;

	enum class font : int32_t {

		UI,
		UI_STRONG,
		SMALL,
		SMALL_STRONG,
		TINY,
		HEADING,
		TITLE,
		DISPLAY,
		MONO,
		MONO_STRONG,
		MONO_SMALL,
		BRAND,
		CODE,
		COUNT,

	};
	enum class align : int32_t {

		LEFT,
		CENTER,
		RIGHT,

	};
	struct text_entry {

		uint64_t key = 0;
		text_layout* layout = nullptr;
		float width = 0.0f;
		float height = 0.0f;
		float baseline = 0.0f;
		float cap = 0.0f;
		float full = 0.0f;
		uint32_t used = 0;

	};
	struct text_clip {

		wchar_t words [ 96 ] = { };
		int32_t why = 0;
		float left = 0.0f;
		float top = 0.0f;
		float right = 0.0f;
		float room = 0.0f;

	};
	struct glyph_entry {

		uint32_t code = 0;
		uint16_t index = 0;
		float middle_x = 0.0f;
		float middle_y = 0.0f;

	};
	struct text_item {

		text_layout* layout;
		float x;
		float y;
		float scale;
		color tint;
		float clip [ 4 ];
		float bounds [ 4 ];

	};
	struct glyph_item {

		uint16_t index;
		float size;
		float x;
		float y;
		float scale;
		color tint;
		float clip [ 4 ];
		float bounds [ 4 ];

	};

}