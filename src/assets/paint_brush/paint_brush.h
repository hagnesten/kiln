#pragma once

#include "assets/paint/paint.h"

namespace assets {

	enum class brush_mode : int32_t {

		DRAW,
		ERASE,
		SOFTEN,
		SMEAR,
		CLONE,
		STENCIL

	};

	constexpr int32_t brush_mode_count = 6;

	extern const wchar_t* const brush_mode_names [ brush_mode_count ];

	extern const wchar_t* const brush_mode_about [ brush_mode_count ];

	struct paint_brush {

		brush_mode mode = brush_mode::DRAW;
		float color [ 3 ] = { 0.8f, 0.2f, 0.1f };
		float radius = 1.5f;
		float strength = 0.6f;
		float hardness = 0.4f;
		int32_t clone [ 2 ] = { 64, 0 };

	};

	struct brush_stamp {

		bool uv = false;
		float center [ 3 ] = { };
		float normal [ 3 ] = { };
		bool has_previous = false;
		float previous [ 3 ] = { };

	};

	int32_t brush_find_mode ( const wchar_t* name );

	void brush_ready ( paint_canvas& canvas );

	float brush_weight ( const paint_brush& brush, float distance );

	int32_t paint_dab ( paint_canvas& canvas, const paint_brush& brush, const brush_stamp& stamp, base::list < float >* layer_rgb = nullptr, base::list < float >* layer_alpha = nullptr );

}