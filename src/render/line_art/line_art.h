#pragma once

#include "render/trace/film/film.h"

namespace render {

	constexpr float line_art_thickest = 16.0f;

	struct line_art_settings {

		bool silhouette = true;
		bool crease = true;
		bool border = true;
		float crease_angle = 50.0f;
		float thickness = 1.6f;
		float color [ 3 ] = { 0.06f, 0.06f, 0.07f };
		float paper = 0.0f;
		float depth_gap = 0.04f;

	};

	struct line_art_report {

		int32_t silhouette = 0;
		int32_t crease = 0;
		int32_t border = 0;
		int32_t inked = 0;

	};

	void line_art_edges ( const trace_buffers& buffers, const line_art_settings& settings, base::list < uint8_t >& kinds, line_art_report& report );

	void line_art_cover ( int32_t width, int32_t height, const base::list < uint8_t >& kinds, float thickness, base::list < float >& cover );

	bool line_art_pixels ( const trace_buffers& buffers, const line_art_settings& settings, base::list < uint8_t >& bgra, line_art_report& report );

	bool line_art_linear ( trace_buffers& buffers, const line_art_settings& settings, line_art_report& report );

}