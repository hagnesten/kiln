#pragma once

#include "assets/node_graph/node_graph.h"
#include "base/text/text.h"

namespace assets {

	enum class shader_kind : int32_t {

		COORDINATES,
		VALUE,
		COLOR,
		CHECKER,
		NOISE,
		WAVE,
		GRADIENT,
		VORONOI,
		RAMP,
		MIX,
		MATH,
		FACING,
		MAPPING,
		BUMP,
		OUTPUT,
		IMAGE

	};

	constexpr int32_t shader_kind_count = 16;

	constexpr int32_t shader_output_normal = 4;

	constexpr int32_t shader_program_limit = 64;

	extern const node_kind_info shader_kinds [ shader_kind_count ];

	struct shader_step {

		int32_t kind = 0;
		int32_t inputs [ node_input_limit ] = { -1, -1, -1, -1, -1 };
		float values [ node_value_count ] = { };

	};

	struct shader_picture {

		int32_t width = 0;
		int32_t height = 0;
		base::list < float > colors;

	};

	struct shader_program {

		base::list < shader_step > steps;
		int32_t output = -1;
		base::list < shader_picture > pictures;

	};

	constexpr int32_t shader_picture_limit = 8;

	int32_t shader_picture_slot ( float value, int32_t count );

	int32_t split_pictures ( const wchar_t* paths, base::list < base::text >& out );

	void join_pictures ( const base::list < base::text >& paths, base::text& out );

	struct shader_point {

		float position [ 3 ] = { };
		float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float view [ 3 ] = { 0.0f, 0.0f, -1.0f };
		float uv [ 2 ] = { };

	};

	struct shader_result {

		float color [ 3 ] = { };
		float roughness = 0.0f;
		float metallic = 0.0f;
		float emission [ 3 ] = { };
		float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };
		bool has [ node_input_limit ] = { };

	};

	void shader_default_graph ( node_graph& graph );

	bool shader_compile ( const node_graph& graph, shader_program& out );

	void shader_picture_from ( const uint8_t* bgra, int32_t width, int32_t height, shader_picture& out );

	void shader_sample ( const shader_picture& picture, float u, float v, float* out );

	bool shader_values ( const shader_program& program, const shader_point& point, float ( *values ) [ 3 ] );

	bool shader_run ( const shader_program& program, const shader_point& point, shader_result& out );

	uint32_t shader_hash ( int32_t x, int32_t y, int32_t z, uint32_t seed );

	float shader_unit ( uint32_t h );

	float shader_noise ( float x, float y, float z );

	float shader_fractal ( const float* p, float scale, float detail, float roughness );

	float shader_gray ( const float* value );

}