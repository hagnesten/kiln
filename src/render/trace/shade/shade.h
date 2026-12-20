#pragma once

#include "render/trace/bvh/bvh.h"
#include "base/random/random.h"

namespace render {

	constexpr float trace_offset = 0.01f;

	constexpr float trace_firefly = 24.0f;

	struct trace_sample_out {

		float radiance [ 3 ] = { };
		float albedo [ 3 ] = { };
		float normal [ 3 ] = { };
		float depth = 0.0f;
		float facet [ 3 ] = { };
		int32_t material = -1;
		float alpha = 1.0f;
		bool background = true;

	};

	bool surface_at ( const trace_scene& scene, const trace_settings& settings, const trace_ray& ray, trace_surface& out );

	void environment ( const trace_settings& settings, const float* direction, float* out );

	float lobe_luminance ( const float* c );

	void bsdf_frame ( const float* n, float* tangent, float* bitangent );

	float ggx_d ( const float* h, float ax, float ay );

	float ggx_lambda ( const float* w, float ax, float ay );

	void ggx_sample ( const float* wo, float ax, float ay, float u1, float u2, float* m );

	void bsdf_lobes ( const trace_surface& surface, float cos_o, float& spec, float& coat );

	void evaluate_bsdf ( const trace_surface& surface, const float* wo, const float* wi, float* value, float& pdf );

	bool sample_bsdf ( const trace_surface& surface, const float* wo, base::random& random, float* wi, float* weight );

	void direct_light ( const trace_scene& scene, const trace_surface& surface, const float* wo, base::random& random, float* out );

	void camera_ray ( const trace_camera& camera, const trace_settings& settings, float x, float y, base::random& random, trace_ray& ray );

	bool light_sample ( const trace_light& light, const float* point, base::random& random, float* wi, float& distance, float* incoming );

	bool fog_scatter ( const trace_scene& scene, const trace_settings& settings, const trace_ray& ray, float limit, base::random& random, float* throughput, float* radiance, trace_ray& next );

	constexpr int32_t subsurface_steps = 256;

	constexpr int32_t trace_media_limit = 8;

	bool subsurface_walk ( const trace_scene& scene, const trace_settings& settings, base::random& random, trace_surface& surface, float* tint );

	int32_t nested_medium ( const trace_scene& scene, const int32_t* media, int32_t media_count, int32_t self );

	void trace_path ( const trace_scene& scene, const trace_settings& settings, trace_ray ray, base::random& random, trace_sample_out& out );

}