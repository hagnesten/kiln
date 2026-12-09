#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t render_field_count = 14;

	constexpr float render_chip = 22.0f;

	extern const wchar_t* const render_field_names [ render_field_count ];

	extern const wchar_t* const render_field_tips [ render_field_count ];

	void render_field_value ( const studio_request& request, int32_t field, base::writer& out );

	void render_field_store ( studio_request& request, int32_t field, double value );

}