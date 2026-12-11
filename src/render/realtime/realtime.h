#pragma once

#include "render/trace/film/film.h"

namespace render {

	constexpr int32_t realtime_probe_limit = 8;

	constexpr int32_t realtime_occlusion_taps = 10;

	constexpr int32_t realtime_reflection_steps = 28;

	constexpr int32_t realtime_bloom_levels = 4;

	constexpr float realtime_reflection_roughness = 0.4f;

	struct realtime_settings {

		bool reflections = true;
		bool occlusion = true;
		bool bloom = true;
		bool shadows = true;
		bool probes = true;
		int32_t shadow_samples = 3;
		float occlusion_radius = 0.0f;
		float occlusion_strength = 1.0f;
		float bloom_threshold = 1.0f;
		float bloom_strength = 0.18f;
		int32_t probe_grid = 4;
		int32_t probe_rays = 40;

	};

	struct realtime_probes {

		float low [ 3 ] = { };
		float high [ 3 ] = { };
		int32_t size [ 3 ] = { };
		base::list < float > light;
		uint64_t key = 0;

	};

	struct realtime_frame {

		base::list < float > point;
		base::list < float > direct;
		base::list < float > ambient;
		base::list < float > surface;
		base::list < float > shade;
		base::list < uint8_t > hit;

	};

	struct realtime_job {

		const trace_scene* scene = nullptr;
		const trace_settings* settings = nullptr;
		const trace_camera* camera = nullptr;
		const realtime_settings* look = nullptr;
		const realtime_probes* probes = nullptr;
		trace_buffers* buffers = nullptr;
		realtime_frame* frame = nullptr;
		int32_t pass = 0;
		float reach = 1.0f;
		long next_row = 0;

	};

	uint32_t realtime_worker ( void* argument );

	void realtime_rows ( realtime_job& job );

	void realtime_run ( realtime_job& job, int32_t pass );

	void realtime_bake_probes ( const trace_scene& scene, const trace_settings& settings, const realtime_settings& look, uint64_t key, realtime_probes& probes );

	void realtime_probe_light ( const realtime_probes& probes, const float* point, const float* normal, float* out );

	bool realtime_project ( const trace_camera& camera, const trace_settings& settings, const float* point, float& x, float& y, float& distance );

	void realtime_bloom ( trace_buffers& buffers, const realtime_settings& look );

	bool realtime_image ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, const realtime_settings& look, realtime_probes& probes, uint64_t scene_key, trace_buffers& buffers );

}