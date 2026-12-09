#pragma once

#include "render/trace/shade/shade.h"

namespace render {

	constexpr int32_t volume_step_limit = 512;

	void volume_prepare ( trace_volume& volume );

	float volume_density ( const trace_volume& volume, const float* point, float* heat );

	bool volume_span ( const trace_volume& volume, const trace_ray& ray, float limit, float& enter, float& leave );

	float volume_transmittance ( const trace_scene& scene, const float* origin, const float* direction, float distance, base::random& random );

	void fire_color ( const trace_volume& volume, float heat, float* out );

	bool volume_scatter ( const trace_scene& scene, const trace_ray& ray, float limit, base::random& random, float* throughput, float* radiance, trace_ray& next );

}