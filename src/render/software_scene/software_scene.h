#pragma once

#include "render/gpu/gpu.h"

namespace render {

	constexpr int32_t scene_vertex_floats = 8;

	constexpr int32_t scene_band_rows = 16;

	constexpr float scene_near_clip = 1e-5f;

	struct scene_image {

		base::list < uint8_t > rgba;
		int32_t width = 0;
		int32_t height = 0;

	};

	struct scene_corner {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float inverse_w = 0.0f;

	};

	struct scene_store {

		base::list < float > vertices;
		base::list < uint32_t > indices;
		base::list < int32_t > parts;
		base::list < float > lines;
		scene_image maps [ scene_texture_slots ];
		int32_t flags [ scene_material_slots ] = { };
		int32_t mode = 0;
		bool mesh_shown = true;
		base::list < uint8_t > bgra;
		base::list < float > depth;
		int32_t width = 0;
		int32_t height = 0;
		base::list < scene_corner > corners;
		base::list < float > extra;
		base::list < uint32_t > triangles;
		base::list < int32_t > triangle_material;
		base::list < float > sky_levels;
		float sky [ 4 ] = { };
		base::list < float > tints;
		base::list < float > extra_tints;

	};

	struct scene_frame {

		const float* matrix = nullptr;
		float light [ 3 ] = { };
		float eye [ 3 ] = { };
		color background;

	};

	bool decode_scene_texture ( const uint8_t* data, int32_t width, int32_t height, int32_t format, scene_image& out );

	void sample_scene ( const scene_image& image, float u, float v, float* out );

	void scene_sky ( const float* direction, float blur, float* out );

	void scene_tone_map ( float* color );

	void paint_scene_sky ( scene_store& store, const float* matrix );

	void project_scene_vertex ( const float* matrix, const float* position, float* clip );

	void shade_scene_pixel ( const scene_store& store, const scene_frame& frame, int32_t material, const float* world, const float* normal, const float* uv, bool front, const float* tangent, const float* bitangent, float* out, const float* tint = nullptr );

	void prepare_scene_triangles ( scene_store& store, const float* matrix );

	void raster_scene_band ( scene_store& store, const scene_frame& frame, int32_t first_row, int32_t last_row );

	void raster_scene_line ( scene_store& store, const scene_frame& frame, const float* a, const float* b, const float* tint, bool depth_tested );

	bool render_software_scene ( scene_store& store, const float* matrix, const float* light, const float* eye, int32_t width, int32_t height, color background );

}