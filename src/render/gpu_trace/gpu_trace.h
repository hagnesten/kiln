#pragma once

#include "render/trace/film/film.h"

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ID3D11ComputeShader;
struct ID3D11Buffer;
struct ID3D11ShaderResourceView;
struct ID3D11UnorderedAccessView;

namespace render {

	constexpr int32_t gpu_trace_resource = 112;

	constexpr int32_t gpu_trace_tile = 256;

	constexpr int32_t gpu_trace_inputs = 7;

	constexpr int32_t gpu_texel_limit = 1 << 26;

	constexpr int32_t gpu_trace_outputs = 4;

	struct gpu_extra {

		float normal_a [ 3 ] = { };
		int32_t material = -1;
		float normal_b [ 3 ] = { };
		int32_t original = 0;
		float normal_c [ 3 ] = { };
		float spare = 0.0f;
		float uv_a [ 2 ] = { };
		float uv_b [ 2 ] = { };
		float uv_c [ 2 ] = { };
		float uv_spare [ 2 ] = { };

	};

	struct gpu_material {

		float color [ 3 ] = { 0.8f, 0.8f, 0.8f };
		float roughness = 0.6f;
		float emission [ 3 ] = { };
		float metallic = 0.0f;
		float sheen = 0.0f;
		float transmission = 0.0f;
		float ior = 1.45f;
		float clearcoat = 0.0f;
		float clearcoat_roughness = 0.05f;
		float anisotropy = 0.0f;
		float subsurface = 0.0f;
		float spare_a = 0.0f;
		float subsurface_color [ 3 ] = { 1.0f, 0.4f, 0.3f };
		float spare_b = 0.0f;
		int32_t texture_at = 0;
		int32_t texture_width = 0;
		int32_t texture_height = 0;
		int32_t texture_flags = 0;
		int32_t normal_at = 0;
		int32_t normal_width = 0;
		int32_t normal_height = 0;
		int32_t normal_mode = 0;
		float volume_color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float volume_density = 0.0f;
		float subsurface_radius = 0.0f;
		float shader_at = 0.0f;
		float shader_count = 0.0f;
		float shader_out = 0.0f;
		float subsurface_scale [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float priority = 0.0f;

	};

	struct gpu_volume {

		float low [ 3 ] = { };
		float scale = 0.0f;
		float high [ 3 ] = { };
		float fire = 0.0f;
		float color [ 3 ] = { };
		float most = 0.0f;
		int32_t size [ 3 ] = { 1, 1, 1 };
		int32_t at = 0;
		float density_top = 0.0f;
		float heat_top = 0.0f;
		float spare [ 2 ] = { };

	};

	struct gpu_light {

		int32_t kind = 0;
		float corner [ 3 ] = { };
		float edge_u [ 3 ] = { };
		float radius = 0.0f;
		float edge_v [ 3 ] = { };
		float cone = 0.0f;
		float radiance [ 3 ] = { };
		float blend = 0.0f;
		float position [ 3 ] = { };
		float reach_at = -1.0f;
		float direction [ 3 ] = { };
		float reach_count = 0.0f;

	};

	struct gpu_frame {

		float eye [ 3 ] = { };
		float half_field = 0.0f;
		float forward [ 3 ] = { };
		float aspect = 1.0f;
		float right [ 3 ] = { };
		float aperture = 0.0f;
		float up [ 3 ] = { };
		float focus = 0.0f;
		int32_t width = 0;
		int32_t height = 0;
		int32_t bounces = 0;
		uint32_t seed = 0;
		int32_t light_count = 0;
		int32_t node_count = 0;
		int32_t ground = 0;
		float ground_height = 0.0f;
		float ground_center [ 2 ] = { };
		float ground_radius = 0.0f;
		float ground_roughness = 0.0f;
		float ground_color [ 3 ] = { };
		int32_t sample_index = 0;
		float sky_top [ 3 ] = { };
		int32_t tile_x = 0;
		float sky_horizon [ 3 ] = { };
		int32_t tile_y = 0;
		float background [ 3 ] = { };
		float fog_density = 0.0f;
		float fog_color [ 3 ] = { };
		float fog_height = 0.0f;
		float eye_end [ 3 ] = { };
		int32_t moving = 0;
		float aim_start [ 3 ] = { };
		int32_t focus_fixed = 0;
		float aim_end [ 3 ] = { };
		float see_through = 0.0f;
		float world_up [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float caustics_on = 0.0f;
		int32_t sky_at = 0;
		int32_t sky_width = 0;
		int32_t sky_height = 0;
		float sky_turn = 0.0f;
		float sky_strength = 1.0f;
		int32_t sky_shown = 1;
		float volume_total = 0.0f;
		float spare_i = 0.0f;

	};

	struct gpu_tracer {

		ID3D11Device* device = nullptr;
		ID3D11DeviceContext* context = nullptr;
		ID3D11ComputeShader* shader = nullptr;
		ID3D11Buffer* constants = nullptr;
		ID3D11Buffer* inputs [ gpu_trace_inputs ] = { };
		ID3D11ShaderResourceView* input_views [ gpu_trace_inputs ] = { };
		ID3D11Buffer* outputs [ gpu_trace_outputs ] = { };
		ID3D11UnorderedAccessView* output_views [ gpu_trace_outputs ] = { };
		ID3D11Buffer* staging = nullptr;
		uint64_t scene_key = 0;
		int32_t pixels = 0;
		int32_t node_count = 0;
		int32_t light_count = 0;
		bool tried = false;
		bool software = false;
		wchar_t adapter [ 128 ] = { };
		int32_t helper = 0;
		int32_t helper_in = -1;
		int32_t helper_out = -1;
		bool shader_sent = false;
		bool scene_sent = false;
		char request_path [ 128 ] = { };
		char reply_path [ 128 ] = { };
		wchar_t problem_text [ 256 ] = { };
		const assets::hdr_image* sky = nullptr;
		int32_t sky_at = 0;
		int32_t volume_count = 0;

	};

#if defined ( _WIN32 )

	constexpr const wchar_t* gpu_trace_backend = L"Direct3D 11";

#else

	constexpr const wchar_t* gpu_trace_backend = L"Vulkan or OpenGL compute";

#endif

	void gpu_trace_sized ( trace_buffers& buffers, const trace_settings& settings );

	void gpu_trace_store ( trace_buffers& buffers, int32_t which, const float* from, size_t count, float share );

	void gpu_trace_finish ( trace_buffers& buffers, const trace_settings& settings );

	bool gpu_trace_supports ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, const wchar_t*& reason );

	bool gpu_trace_start ( gpu_tracer& tracer, const wchar_t*& problem );

	bool gpu_trace_upload ( gpu_tracer& tracer, const trace_scene& scene, uint64_t scene_key );

	bool gpu_trace_targets ( gpu_tracer& tracer, int32_t pixels );

	bool gpu_trace_image ( gpu_tracer& tracer, const trace_scene& scene, uint64_t scene_key, const trace_settings& settings, const trace_camera& camera, trace_buffers& buffers, const wchar_t*& problem );

	void gpu_trace_release ( gpu_tracer& tracer );

	void gpu_trace_pack ( const trace_scene& scene, base::list < gpu_extra >& extras, base::list < gpu_material >& materials, base::list < gpu_light >& lights, base::list < uint32_t >& texels, const assets::hdr_image* sky = nullptr, int32_t* sky_at = nullptr );

	void gpu_volume_pack ( const trace_scene& scene, base::list < gpu_volume >& volumes, base::list < uint32_t >& texels );

	uint64_t gpu_volume_key ( const trace_scene& scene );

	uint32_t gpu_sky_word ( const float* rgb );

	uint64_t gpu_sky_key ( const assets::hdr_image* sky );

	void gpu_sky_frame ( const gpu_tracer& tracer, const trace_settings& settings, gpu_frame& frame );

	void gpu_trace_frame ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, gpu_frame& out );

}