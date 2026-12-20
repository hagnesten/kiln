#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	constexpr int32_t sculpt_brush_count = 22;

	constexpr int32_t sculpt_alpha_count = 7;

	constexpr int32_t sculpt_method_count = 5;

	constexpr int32_t sculpt_dab_limit = 4096;

	enum class sculpt_brush : int32_t {

		draw,
		clay,
		inflate,
		smooth,
		flatten,
		pinch,
		crease,
		grab,
		scrape,
		layer,
		blob,
		snake_hook,
		thumb,
		rotate,
		elastic,
		pose,
		boundary,
		cloth,
		multiplane,
		fill,
		mask,
		face_set

	};

	enum class sculpt_alpha : int32_t {

		none,
		noise,
		square,
		ring,
		stripes,
		dots,
		image

	};

	enum class sculpt_method : int32_t {

		space,
		dots,
		airbrush,
		line,
		anchored

	};

	extern const wchar_t* const sculpt_brush_names [ sculpt_brush_count ];

	extern const wchar_t* const sculpt_brush_abouts [ sculpt_brush_count ];

	extern const wchar_t* const sculpt_alpha_names [ sculpt_alpha_count ];

	extern const wchar_t* const sculpt_method_names [ sculpt_method_count ];

	struct sculpt_settings {

		sculpt_brush brush = sculpt_brush::draw;
		float radius = 1.0f;
		float strength = 0.5f;
		float spacing = 0.25f;
		float delta [ 3 ] = { };
		int32_t mirror = -1;
		int32_t symmetry = 0;
		bool subtract = false;
		bool front_only = true;
		sculpt_alpha alpha = sculpt_alpha::none;
		float alpha_scale = 1.0f;
		const float* alpha_pixels = nullptr;
		int32_t alpha_width = 0;
		int32_t alpha_height = 0;
		sculpt_method method = sculpt_method::space;
		bool face_set_only = false;
		int32_t face_set_value = 1;

	};

	struct sculpt_surface {

		base::list < float > positions;
		base::list < float > normals;
		base::list < int32_t > weld;
		base::list < int32_t > members;
		base::list < int32_t > neighbor_start;
		base::list < int32_t > neighbors;
		base::list < int32_t > first_vertex;
		base::list < float > mask;
		base::list < int32_t > face_set;
		base::list < uint8_t > boundary;
		int32_t welds = 0;

	};

	struct sculpt_report {

		int32_t dabs = 0;
		int32_t touched = 0;
		float largest_move = 0.0f;

	};

	bool build_sculpt_surface ( const topology_mesh& mesh, sculpt_surface& out );

	void sculpt_normals ( const topology_mesh& mesh, sculpt_surface& surface );

	bool parse_sculpt_brush ( const wchar_t* name, sculpt_brush& out );

	int32_t parse_sculpt_name ( const wchar_t* name, const wchar_t* const* names, int32_t count );

	int32_t sculpt_symmetry ( const sculpt_settings& settings );

	void sculpt_mirror_copy ( const sculpt_settings& settings, int32_t axes, const float* center, sculpt_settings& out, float* moved_center );

	float sculpt_alpha_value ( sculpt_alpha alpha, float u, float v );

	float sculpt_alpha_image ( const float* pixels, int32_t width, int32_t height, float u, float v );

	void sculpt_stroke_dabs ( const base::list < float >& points, const sculpt_settings& settings, base::list < float >& dabs, base::list < float >& radii );

	void sculpt_dab ( sculpt_surface& surface, const base::list < float >& start, const sculpt_settings& settings, const float* center, base::list < uint8_t >& touched, const base::list < int32_t >* candidates = nullptr );

	bool sculpt_stroke ( const topology_mesh& mesh, const base::list < float >& points, const sculpt_settings& settings, base::list < float >& moved, base::list < uint8_t >& touched, sculpt_report& report, base::list < float >* mask = nullptr, base::list < int32_t >* sets = nullptr );

}