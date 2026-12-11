#pragma once

#include "render/trace/scene/scene.h"
#include "render/trace/bvh/bvh.h"
#include "base/random/random.h"

namespace render {

	constexpr int32_t catcher_samples = 2;

	bool light_reaches ( const trace_scene& scene, const trace_light& light, int32_t material );

	bool light_hit ( const trace_light& light, const trace_ray& ray, float limit, float* radiance );

	float catcher_shadow ( const trace_scene& scene, const trace_surface& surface, base::random& random );

	bool specular_surface ( const trace_surface& surface );

}