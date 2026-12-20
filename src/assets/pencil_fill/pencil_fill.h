#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "assets/pencil_effects/pencil_effects.h"
#include "loader/images/images.h"

namespace assets {

	constexpr int32_t pencil_fill_style_count = 4;

	constexpr int32_t pencil_fill_texture = 128;

	extern const wchar_t* const pencil_fill_style_names [ pencil_fill_style_count ];

	struct pencil_fill_frame {

		float origin [ 3 ] = { };
		float axis_u [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float axis_v [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float low [ 2 ] = { };
		float high [ 2 ] = { 1.0f, 1.0f };

	};

	int32_t find_pencil_fill_style ( const wchar_t* name );

	bool make_pencil_fill_frame ( const base::list < float >& points, pencil_fill_frame& out );

	void pencil_fill_uv ( const pencil_fill_frame& frame, const float* point, float* uv );

	void pencil_fill_shade ( const pencil_line& line, float u, float v, const loader::picture* picture, float* out );

	void pencil_fill_rgba ( const pencil_line& line, const loader::picture* picture, int32_t size, base::list < uint8_t >& out );

}