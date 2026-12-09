#pragma once

#include "render/trace/scene/scene.h"

namespace render {

	constexpr int32_t bake_size_limit = 8192;

	constexpr int32_t bake_backface_skips = 6;

	struct bake_settings {

		int32_t size = 1024;
		float cage = 0.0f;
		int32_t ao_samples = 64;
		float ao_distance = 0.0f;
		int32_t padding = 4;
		int32_t threads = 0;
		uint64_t seed = 1;
		bool nearest = false;

	};

	struct bake_low {

		const float* positions = nullptr;
		const float* normals = nullptr;
		const float* uvs = nullptr;
		const uint32_t* indices = nullptr;
		int32_t vertex_count = 0;
		int32_t index_count = 0;

	};

	struct bake_result {

		int32_t size = 0;
		base::list < uint8_t > normal_rgba;
		base::list < uint8_t > ao_rgba;
		base::list < float > ao;
		base::list < uint8_t > covered;
		int32_t texels = 0;
		int32_t hits = 0;
		float cage = 0.0f;
		float ao_distance = 0.0f;

	};

	struct bake_texel {

		int32_t triangle = -1;
		float b1 = 0.0f;
		float b2 = 0.0f;

	};

	void bake_rasterize ( const bake_low& low, int32_t size, base::list < bake_texel >& out );

	void bake_frame ( const bake_low& low, int32_t triangle, float b1, float b2, float* point, float* normal, float* tangent, float* bitangent );

	void bake_hit_normal ( const trace_scene& high, const trace_hit& hit, const float* fallback, float* out );

	void bake_dilate ( int32_t size, int32_t passes, base::list < uint8_t >& covered, base::list < uint8_t >& rgba );

	bool bake_maps ( const trace_scene& high, const bake_low& low, const bake_settings& settings, bake_result& out );

}