#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "assets/shader_nodes/shader_nodes.h"
#include "assets/hdr/hdr.h"
#include "render/trace/sun_table/sun_table.h"

namespace render {

	constexpr int32_t trace_leaf_limit = 4;

	constexpr int32_t trace_bins = 16;

	constexpr int32_t trace_stack_limit = 64;

	constexpr float trace_far = 1e30f;

	struct trace_texture {

		int32_t width = 0;
		int32_t height = 0;
		base::list < float > texels;

	};

	struct trace_material {

		float color [ 3 ] = { 0.8f, 0.8f, 0.8f };
		float emission [ 3 ] = { };
		float roughness = 0.6f;
		float metallic = 0.0f;
		float sheen = 0.0f;
		int32_t texture = -1;
		int32_t normal = -1;
		int32_t normal_mode = 0;
		bool cutout = false;
		float transmission = 0.0f;
		float ior = 1.45f;
		float clearcoat = 0.0f;
		float clearcoat_roughness = 0.05f;
		float anisotropy = 0.0f;
		float subsurface = 0.0f;
		float subsurface_color [ 3 ] = { 1.0f, 0.4f, 0.3f };
		float subsurface_radius = 0.0f;
		int32_t shader = -1;
		float volume_density = 0.0f;
		float volume_color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		bool holdout = false;
		bool catcher = false;
		float subsurface_scale [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float priority = 0.0f;

	};

	enum class light_kind : int32_t {

		AREA,
		POINT,
		SPOT,
		SUN,
		DISK

	};

	struct trace_light {

		light_kind kind = light_kind::AREA;
		float corner [ 3 ] = { };
		float edge_u [ 3 ] = { };
		float edge_v [ 3 ] = { };
		float radiance [ 3 ] = { };
		float position [ 3 ] = { };
		float direction [ 3 ] = { 0.0f, 0.0f, -1.0f };
		float radius = 0.0f;
		float cone = 0.0f;
		float blend = 0.0f;
		base::list < int32_t > linked;
		bool exclude = false;

	};

	struct trace_camera {

		float eye [ 3 ] = { };
		float target [ 3 ] = { };
		float up [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float field = 0.6f;
		float aperture = 0.0f;
		float focus = 0.0f;
		bool moving = false;
		float eye_end [ 3 ] = { };
		float target_end [ 3 ] = { };

	};

	struct trace_region {

		float low [ 2 ] = { 0.0f, 0.0f };
		float high [ 2 ] = { 1.0f, 1.0f };

	};

	struct trace_settings {

		int32_t width = 640;
		int32_t height = 360;
		int32_t samples = 64;
		int32_t bounces = 4;
		int32_t threads = 0;
		uint64_t seed = 1;
		float exposure = 1.0f;
		bool ground = true;
		float ground_height = 0.0f;
		float ground_center [ 2 ] = { };
		float ground_radius = 200.0f;
		float ground_color [ 3 ] = { 0.18f, 0.18f, 0.19f };
		float ground_roughness = 0.35f;
		float sky_top [ 3 ] = { 0.06f, 0.06f, 0.07f };
		float sky_horizon [ 3 ] = { 0.16f, 0.16f, 0.17f };
		float background [ 3 ] = { 0.11f, 0.11f, 0.12f };
		bool denoise = true;
		trace_region region;
		float adaptive = 0.0f;
		int32_t adaptive_least = 16;
		float fog_density = 0.0f;
		float fog_color [ 3 ] = { 0.8f, 0.8f, 0.85f };
		float fog_height = 1e30f;
		const assets::hdr_image* sky_image = nullptr;
		const sun_table* sky_sun = nullptr;
		float sky_turn = 0.0f;
		float sky_strength = 1.0f;
		bool sky_shown = true;
		bool caustics = false;
		bool transparent = false;
		const volatile int32_t* stop = nullptr;
		volatile int32_t* rows_done = nullptr;

	};

	struct trace_node {

		float low [ 3 ] = { };
		int32_t start = 0;
		float high [ 3 ] = { };
		int32_t count = 0;

	};

	struct trace_hit {

		float distance = 0.0f;
		int32_t triangle = -1;
		float u = 0.0f;
		float v = 0.0f;

	};

	struct trace_volume {

		float low [ 3 ] = { };
		float high [ 3 ] = { };
		int32_t size [ 3 ] = { };
		base::list < float > density;
		base::list < float > heat;
		float color [ 3 ] = { 0.75f, 0.75f, 0.78f };
		float scale = 0.2f;
		float fire = 0.0f;
		float most = 0.0f;

	};

	struct trace_scene {

		base::list < trace_volume > volumes;
		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint32_t > indices;
		base::list < int32_t > triangle_materials;
		base::list < trace_material > materials;
		base::list < int32_t > material_owner;
		base::list < trace_texture > textures;
		base::list < assets::shader_program > shaders;
		base::list < trace_light > lights;
		base::list < trace_node > nodes;
		base::list < int32_t > order;
		base::list < float > packed;

	};

	struct trace_surface {

		float point [ 3 ] = { };
		float normal [ 3 ] = { };
		float geometric [ 3 ] = { };
		float albedo [ 3 ] = { };
		float emission [ 3 ] = { };
		float roughness = 0.5f;
		float metallic = 0.0f;
		float sheen = 0.0f;
		float fade = 0.0f;
		bool floor = false;
		bool inside = false;
		float transmission = 0.0f;
		float ior = 1.45f;
		float clearcoat = 0.0f;
		float clearcoat_roughness = 0.05f;
		float anisotropy = 0.0f;
		float subsurface = 0.0f;
		float subsurface_color [ 3 ] = { 1.0f, 0.4f, 0.3f };
		float subsurface_radius = 0.0f;
		float volume_density = 0.0f;
		float volume_color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		int32_t material = -1;
		bool holdout = false;
		bool catcher = false;
		float subsurface_scale [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float priority = 0.0f;
		float ior_other = 1.0f;

	};

	int32_t add_trace_texture ( trace_scene& scene, const uint8_t* rgba, int32_t width, int32_t height, bool linear = false );

	void decode_trace_normal ( const float* texel, int32_t mode, float* out );

	void sample_trace_texture ( const trace_texture& texture, float u, float v, float* rgba );

	float srgb_to_linear ( float value );

	float linear_to_srgb ( float value );

	int32_t trace_triangle_count ( const trace_scene& scene );

	void trace_bounds ( const trace_scene& scene, float* low, float* high );

}