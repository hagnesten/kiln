#include "render/gpu_trace/gpu_trace.h"
#include "render/gpu/gpu.h"
#include "render/trace/light_paths/light_paths.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool render::gpu_trace_supports ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, const wchar_t*& reason ) {

	reason = nullptr;

	for ( const trace_volume& volume : scene.volumes )
		if ( volume.most < 0.0f || !math::finite ( volume.most ) )
			reason = L"a smoke volume that was not prepared";

	int64_t texel_total = 0;

	for ( const trace_texture& texture : scene.textures )
		texel_total += static_cast < int64_t > ( base::max ( texture.width, 0 ) ) * static_cast < int64_t > ( base::max ( texture.height, 0 ) );

	if ( settings.sky_image )
		texel_total += static_cast < int64_t > ( base::max ( settings.sky_image->width, 0 ) ) * static_cast < int64_t > ( base::max ( settings.sky_image->height, 0 ) );

	for ( const trace_volume& volume : scene.volumes )
		texel_total += static_cast < int64_t > ( base::max ( volume.size [ 0 ], 0 ) ) * base::max ( volume.size [ 1 ], 0 ) * base::max ( volume.size [ 2 ], 0 );

	for ( const assets::shader_program& program : scene.shaders )
		for ( const assets::shader_picture& picture : program.pictures )
			texel_total += static_cast < int64_t > ( base::max ( picture.width, 0 ) ) * static_cast < int64_t > ( base::max ( picture.height, 0 ) ) + 3;

	if ( !reason && texel_total > gpu_texel_limit )
		reason = L"more texture than the graphics card path holds";

	return reason == nullptr;

}

uint32_t render::gpu_sky_word ( const float* rgb ) {

	float most = base::max ( rgb [ 0 ], base::max ( rgb [ 1 ], rgb [ 2 ] ) );

	if ( !( most > 1e-30f ) || !math::finite ( most ) )
		return 0u;

	int32_t power = 0;
	float scaled = most;

	while ( scaled >= 1.0f && power < 100 ) {

		scaled *= 0.5f;
		power++;

	}

	while ( scaled < 0.5f && power > -100 ) {

		scaled *= 2.0f;
		power--;

	}

	float scale = 256.0f * scaled / most;
	uint32_t word = static_cast < uint32_t > ( base::clamp ( power + 128, 0, 255 ) ) << 24;

	for ( int32_t k = 0; k < 3; k++ )
		word |= static_cast < uint32_t > ( base::clamp ( base::max ( rgb [ k ], 0.0f ) * scale + 0.5f, 0.0f, 255.0f ) ) << ( k * 8 );

	return word;

}

void render::gpu_volume_pack ( const trace_scene& scene, base::list < gpu_volume >& volumes, base::list < uint32_t >& texels ) {

	volumes.clear ( );

	for ( const trace_volume& volume : scene.volumes ) {

		gpu_volume made;
		int64_t cells = static_cast < int64_t > ( base::max ( volume.size [ 0 ], 0 ) ) * base::max ( volume.size [ 1 ], 0 ) * base::max ( volume.size [ 2 ], 0 );

		if ( cells < 1 || volume.density.count ( ) < cells )
			continue;

		bool warm = volume.heat.count ( ) >= cells;

		for ( int64_t i = 0; i < cells; i++ ) {

			made.density_top = base::max ( made.density_top, volume.density [ static_cast < size_t > ( i ) ] );

			if ( warm )
				made.heat_top = base::max ( made.heat_top, volume.heat [ static_cast < size_t > ( i ) ] );

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			made.low [ k ] = volume.low [ k ];
			made.high [ k ] = volume.high [ k ];
			made.color [ k ] = volume.color [ k ];
			made.size [ k ] = volume.size [ k ];

		}

		made.scale = volume.scale;
		made.fire = volume.fire;
		made.most = volume.most;
		made.at = texels.count ( );

		for ( int64_t i = 0; i < cells; i++ ) {

			float dense = made.density_top > 0.0f ? base::clamp ( volume.density [ static_cast < size_t > ( i ) ] / made.density_top, 0.0f, 1.0f ) : 0.0f;
			float hot = warm && made.heat_top > 0.0f ? base::clamp ( volume.heat [ static_cast < size_t > ( i ) ] / made.heat_top, 0.0f, 1.0f ) : 0.0f;

			texels.push ( static_cast < uint32_t > ( dense * 65535.0f + 0.5f ) | ( static_cast < uint32_t > ( hot * 65535.0f + 0.5f ) << 16 ) );

		}

		volumes.push ( made );

	}

}

uint64_t render::gpu_volume_key ( const trace_scene& scene ) {

	if ( scene.volumes.empty ( ) )
		return 0;

	uint64_t key = 0x9E3779B97F4A7C15ull;

	for ( const trace_volume& volume : scene.volumes ) {

		int32_t count = volume.density.count ( );
		int32_t stride = base::max ( count / 509, 1 );
		const float parts [ 10 ] = { volume.low [ 0 ], volume.low [ 1 ], volume.low [ 2 ], volume.high [ 0 ], volume.high [ 1 ], volume.high [ 2 ], volume.scale, volume.fire, volume.most, static_cast < float > ( count ) };

		for ( float value : parts ) {

			uint32_t bits = 0;

			__builtin_memcpy ( &bits, &value, 4 );
			key = ( key ^ bits ) * 0x100000001B3ull;

		}

		for ( int32_t i = 0; i < count; i += stride ) {

			uint32_t bits = 0;
			float value = volume.density [ static_cast < size_t > ( i ) ];

			__builtin_memcpy ( &bits, &value, 4 );
			key = ( key ^ bits ) * 0x100000001B3ull;

		}

	}

	return key | 1ull;

}

uint64_t render::gpu_sky_key ( const assets::hdr_image* sky ) {

	if ( !sky || sky->width <= 0 || sky->height <= 0 )
		return 0;

	uint64_t key = 0xCBF29CE484222325ull ^ ( static_cast < uint64_t > ( sky->width ) << 32 ) ^ static_cast < uint64_t > ( sky->height );
	int32_t count = sky->rgb.count ( );
	int32_t stride = base::max ( count / 257, 1 );

	for ( int32_t i = 0; i < count; i += stride ) {

		uint32_t bits = 0;
		float value = sky->rgb [ static_cast < size_t > ( i ) ];

		__builtin_memcpy ( &bits, &value, 4 );
		key = ( key ^ bits ) * 0x100000001B3ull;

	}

	return key | 1ull;

}

void render::gpu_sky_frame ( const gpu_tracer& tracer, const trace_settings& settings, gpu_frame& frame ) {

	frame.sky_at = tracer.sky_at;
	frame.sky_width = tracer.sky ? tracer.sky->width : 0;
	frame.sky_height = tracer.sky ? tracer.sky->height : 0;
	frame.sky_turn = settings.sky_turn;
	frame.sky_strength = settings.sky_strength;
	frame.sky_shown = settings.sky_shown ? 1 : 0;
	frame.volume_total = static_cast < float > ( tracer.volume_count );

}

void render::gpu_trace_pack ( const trace_scene& scene, base::list < gpu_extra >& extras, base::list < gpu_material >& materials, base::list < gpu_light >& lights, base::list < uint32_t >& texels, const assets::hdr_image* sky, int32_t* sky_at ) {

	int32_t triangles = scene.order.count ( );
	int32_t points = scene.normals.count ( ) / 3;
	int32_t uv_points = scene.uvs.count ( ) / 2;
	base::list < int32_t > texture_at;
	base::list < int32_t > texture_straight;

	extras.clear ( );
	materials.clear ( );
	lights.clear ( );
	texels.clear ( );

	for ( const trace_light& light : scene.lights ) {

		gpu_light made;

		made.kind = static_cast < int32_t > ( light.kind );
		made.radius = light.radius;
		made.cone = light.cone;
		made.blend = light.blend;

		for ( int32_t k = 0; k < 3; k++ ) {

			made.corner [ k ] = light.corner [ k ];
			made.edge_u [ k ] = light.edge_u [ k ];
			made.edge_v [ k ] = light.edge_v [ k ];
			made.radiance [ k ] = light.radiance [ k ];
			made.position [ k ] = light.position [ k ];
			made.direction [ k ] = light.direction [ k ];

		}

		if ( !light.linked.empty ( ) ) {

			int32_t count = scene.materials.count ( );

			made.reach_at = static_cast < float > ( texels.count ( ) );
			made.reach_count = static_cast < float > ( count );

			for ( int32_t m = 0; m < count + 2; m++ )
				texels.push ( light_reaches ( scene, light, m < count ? m : m == count ? -2 : -1 ) ? 1u : 0u );

		}

		lights.push ( made );

	}

	base::list < int32_t > program_at;

	for ( const assets::shader_program& program : scene.shaders ) {

		int32_t count = program.steps.count ( );

		if ( program.output < 0 || program.output >= count || count > assets::shader_program_limit ) {

			program_at.push ( -1 );

			continue;

		}

		int32_t head = texels.count ( );
		int32_t picture_count = base::min ( program.pictures.count ( ), assets::shader_picture_limit );

		program_at.push ( head );
		texels.push ( 0u );
		texels.push ( static_cast < uint32_t > ( picture_count ) );
		texels.push ( 0u );

		for ( const assets::shader_step& step : program.steps ) {

			texels.push ( static_cast < uint32_t > ( step.kind ) );

			for ( int32_t input : step.inputs )
				texels.push ( static_cast < uint32_t > ( input ) );

			for ( float value : step.values ) {

				uint32_t bits = 0;

				__builtin_memcpy ( &bits, &value, 4 );
				texels.push ( bits );

			}

		}

		int32_t table = texels.count ( );

		texels [ static_cast < size_t > ( head ) ] = static_cast < uint32_t > ( table );

		for ( int32_t p = 0; p < picture_count * 3; p++ )
			texels.push ( 0u );

		for ( int32_t p = 0; p < picture_count; p++ ) {

			const assets::shader_picture& picture = program.pictures [ static_cast < size_t > ( p ) ];
			bool pictured = picture.width > 0 && picture.height > 0 && picture.colors.count ( ) >= picture.width * picture.height * 3;

			texels [ static_cast < size_t > ( table + p * 3 ) ] = static_cast < uint32_t > ( texels.count ( ) );
			texels [ static_cast < size_t > ( table + p * 3 + 1 ) ] = pictured ? static_cast < uint32_t > ( picture.width ) : 0u;
			texels [ static_cast < size_t > ( table + p * 3 + 2 ) ] = pictured ? static_cast < uint32_t > ( picture.height ) : 0u;

			for ( int32_t i = 0; pictured && i < picture.width * picture.height; i++ ) {

				uint32_t word = 0xFF000000u;

				for ( size_t k = 0; k < 3; k++ )
					word |= static_cast < uint32_t > ( math::sqrt ( base::clamp ( picture.colors [ static_cast < size_t > ( i ) * 3 + k ], 0.0f, 1.0f ) ) * 255.0f + 0.5f ) << ( k * 8 );

				texels.push ( word );

			}

		}

	}

	for ( const trace_texture& texture : scene.textures ) {

		bool used = false;
		bool straight = false;
		int32_t mine = texture_at.count ( );

		for ( const trace_material& material : scene.materials ) {

			used = used || material.texture == mine || material.normal == mine;
			straight = straight || material.normal == mine;

		}

		texture_straight.push ( straight ? 1 : 0 );

		size_t count = static_cast < size_t > ( base::max ( texture.width, 0 ) ) * static_cast < size_t > ( base::max ( texture.height, 0 ) );

		if ( !used || !count || texture.texels.count ( ) < static_cast < int32_t > ( count * 4 ) ) {

			texture_at.push ( -1 );

			continue;

		}

		texture_at.push ( texels.count ( ) );

		for ( size_t i = 0; i < count; i++ ) {

			uint32_t word = 0;

			for ( size_t k = 0; k < 4; k++ ) {

				float value = base::clamp ( texture.texels [ i * 4 + k ], 0.0f, 1.0f );
				uint32_t part = static_cast < uint32_t > ( ( k < 3 && !straight ? math::sqrt ( value ) : value ) * 255.0f + 0.5f );

				word |= part << ( k * 8 );

			}

			texels.push ( word );

		}

	}

	for ( int32_t i = 0; i < triangles; i++ ) {

		gpu_extra made;
		int32_t t = scene.order [ static_cast < size_t > ( i ) ];
		float* into [ 3 ] = { made.normal_a, made.normal_b, made.normal_c };

		for ( int32_t corner = 0; corner < 3; corner++ ) {

			uint32_t index = scene.indices [ static_cast < size_t > ( t * 3 + corner ) ];

			for ( int32_t k = 0; k < 3 && index < static_cast < uint32_t > ( points ); k++ )
				into [ corner ] [ k ] = scene.normals [ static_cast < size_t > ( index ) * 3 + static_cast < size_t > ( k ) ];

			float* uv = corner == 0 ? made.uv_a : corner == 1 ? made.uv_b : made.uv_c;

			for ( int32_t k = 0; k < 2 && index < static_cast < uint32_t > ( uv_points ); k++ )
				uv [ k ] = scene.uvs [ static_cast < size_t > ( index ) * 2 + static_cast < size_t > ( k ) ];

		}

		made.material = t < scene.triangle_materials.count ( ) ? scene.triangle_materials [ static_cast < size_t > ( t ) ] : -1;

		if ( made.material >= scene.materials.count ( ) )
			made.material = -1;

		made.original = t;
		extras.push ( made );

	}

	for ( const trace_material& material : scene.materials ) {

		gpu_material made;

		for ( int32_t k = 0; k < 3; k++ ) {

			made.color [ k ] = material.color [ k ];
			made.emission [ k ] = material.emission [ k ];
			made.subsurface_color [ k ] = material.subsurface_color [ k ];
			made.volume_color [ k ] = material.volume_color [ k ];
			made.subsurface_scale [ k ] = base::max ( material.subsurface_scale [ k ], 0.0f );

		}

		made.volume_density = material.volume_density;
		made.subsurface_radius = material.subsurface_radius;
		made.priority = material.priority;

		if ( material.shader >= 0 && material.shader < program_at.count ( ) && program_at [ static_cast < size_t > ( material.shader ) ] >= 0 ) {

			const assets::shader_program& program = scene.shaders [ static_cast < size_t > ( material.shader ) ];

			made.shader_at = static_cast < float > ( program_at [ static_cast < size_t > ( material.shader ) ] );
			made.shader_count = static_cast < float > ( program.steps.count ( ) );
			made.shader_out = static_cast < float > ( program.output );

		}
		made.texture_flags = ( material.holdout ? 4 : 0 ) + ( material.catcher ? 8 : 0 );

		made.roughness = material.roughness;
		made.metallic = material.metallic;
		made.sheen = material.sheen;
		made.transmission = material.transmission;
		made.ior = material.ior;
		made.clearcoat = material.clearcoat;
		made.clearcoat_roughness = material.clearcoat_roughness;
		made.anisotropy = material.anisotropy;
		made.subsurface = material.subsurface;

		if ( material.texture >= 0 && material.texture < texture_at.count ( ) && texture_at [ static_cast < size_t > ( material.texture ) ] >= 0 ) {

			const trace_texture& texture = scene.textures [ static_cast < size_t > ( material.texture ) ];

			made.texture_at = texture_at [ static_cast < size_t > ( material.texture ) ];
			made.texture_width = texture.width;
			made.texture_height = texture.height;
			made.texture_flags += texture_straight [ static_cast < size_t > ( material.texture ) ] + ( material.cutout ? 2 : 0 );

		}

		if ( material.normal >= 0 && material.normal < texture_at.count ( ) && texture_at [ static_cast < size_t > ( material.normal ) ] >= 0 ) {

			const trace_texture& texture = scene.textures [ static_cast < size_t > ( material.normal ) ];

			made.normal_at = texture_at [ static_cast < size_t > ( material.normal ) ];
			made.normal_width = texture.width;
			made.normal_height = texture.height;
			made.normal_mode = material.normal_mode;

		}

		materials.push ( made );

	}

	if ( extras.empty ( ) )
		extras.push ( gpu_extra ( ) );

	if ( materials.empty ( ) )
		materials.push ( gpu_material ( ) );

	if ( lights.empty ( ) )
		lights.push ( gpu_light ( ) );

	if ( sky_at )
		*sky_at = texels.count ( );

	if ( sky && sky->width > 0 && sky->height > 0 && sky->rgb.count ( ) >= sky->width * sky->height * 3 )
		for ( int32_t i = 0; i < sky->width * sky->height; i++ )
			texels.push ( gpu_sky_word ( sky->rgb.data ( ) + static_cast < size_t > ( i ) * 3 ) );

	if ( texels.empty ( ) )
		texels.push ( 0xFFFFFFFFu );

}

void render::gpu_trace_frame ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, gpu_frame& out ) {

	math::vec3 eye ( camera.eye [ 0 ], camera.eye [ 1 ], camera.eye [ 2 ] );
	math::vec3 aim ( camera.target [ 0 ], camera.target [ 1 ], camera.target [ 2 ] );
	math::vec3 forward = math::normalize ( aim - eye );
	math::vec3 right = math::normalize ( math::cross ( forward, math::vec3 ( camera.up [ 0 ], camera.up [ 1 ], camera.up [ 2 ] ) ) );
	math::vec3 up = math::cross ( right, forward );
	math::vec3 to_aim = aim - eye;
	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( camera.field * 0.5f, sine, cosine );
	out = gpu_frame ( );
	out.half_field = sine / base::max ( cosine, 1e-4f );
	out.aspect = static_cast < float > ( settings.width ) / static_cast < float > ( base::max ( settings.height, 1 ) );
	out.aperture = camera.aperture;
	out.focus = camera.focus > 0.0f ? camera.focus : math::sqrt ( math::dot ( to_aim, to_aim ) );
	out.width = settings.width;
	out.height = settings.height;
	out.bounces = base::clamp ( settings.bounces, 0, 32 );
	out.light_count = scene.lights.count ( );
	out.node_count = scene.nodes.count ( );
	out.ground = settings.ground ? 1 : 0;
	out.ground_height = settings.ground_height;
	out.ground_center [ 0 ] = settings.ground_center [ 0 ];
	out.ground_center [ 1 ] = settings.ground_center [ 1 ];
	out.ground_radius = settings.ground_radius;
	out.ground_roughness = settings.ground_roughness;
	out.see_through = settings.transparent ? 1.0f : 0.0f;
	out.caustics_on = settings.caustics ? 1.0f : 0.0f;
	out.moving = camera.moving ? 1 : 0;
	out.focus_fixed = camera.focus > 0.0f ? 1 : 0;

	for ( int32_t k = 0; k < 3; k++ ) {

		out.eye_end [ k ] = camera.moving ? camera.eye_end [ k ] : camera.eye [ k ];
		out.aim_start [ k ] = camera.target [ k ] - camera.eye [ k ];
		out.aim_end [ k ] = camera.moving ? camera.target_end [ k ] - camera.eye_end [ k ] : out.aim_start [ k ];
		out.world_up [ k ] = camera.up [ k ];

	}

	out.fog_density = settings.fog_density;
	out.fog_height = settings.fog_height;

	for ( int32_t k = 0; k < 3; k++ )
		out.fog_color [ k ] = settings.fog_color [ k ];

	const float basis [ 4 ] [ 3 ] = { { eye.x, eye.y, eye.z }, { forward.x, forward.y, forward.z }, { right.x, right.y, right.z }, { up.x, up.y, up.z } };

	for ( int32_t k = 0; k < 3; k++ ) {

		out.eye [ k ] = basis [ 0 ] [ k ];
		out.forward [ k ] = basis [ 1 ] [ k ];
		out.right [ k ] = basis [ 2 ] [ k ];
		out.up [ k ] = basis [ 3 ] [ k ];
		out.ground_color [ k ] = settings.ground_color [ k ];
		out.sky_top [ k ] = settings.sky_top [ k ];
		out.sky_horizon [ k ] = settings.sky_horizon [ k ];
		out.background [ k ] = settings.background [ k ];

	}

}

void render::gpu_trace_sized ( trace_buffers& buffers, const trace_settings& settings ) {

	size_t count = static_cast < size_t > ( settings.width ) * static_cast < size_t > ( settings.height );

	buffers.width = settings.width;
	buffers.height = settings.height;
	buffers.color.resize ( count * 3 );
	buffers.albedo.resize ( count * 3 );
	buffers.normal.resize ( count * 3 );
	buffers.depth.resize ( count );
	buffers.ids.resize ( count );
	buffers.facets.resize ( count * 3 );
	buffers.alpha.resize ( count );

}

void render::gpu_trace_store ( trace_buffers& buffers, int32_t which, const float* from, size_t count, float share ) {

	for ( size_t i = 0; i < count; i++ ) {

		const float* texel = from + i * 4;

		if ( which == 0 ) {

			for ( size_t k = 0; k < 3; k++ )
				buffers.color [ i * 3 + k ] = math::finite ( texel [ k ] ) ? texel [ k ] * share : 0.0f;

			buffers.alpha [ i ] = math::finite ( texel [ 3 ] ) ? texel [ 3 ] * share : 1.0f;

		} else if ( which == 1 ) {

			for ( size_t k = 0; k < 3; k++ )
				buffers.albedo [ i * 3 + k ] = texel [ k ] * share;

			buffers.depth [ i ] = texel [ 3 ] * share;

		} else if ( which == 2 ) {

			for ( size_t k = 0; k < 3; k++ )
				buffers.normal [ i * 3 + k ] = texel [ k ] * share;

		} else {

			for ( size_t k = 0; k < 3; k++ )
				buffers.facets [ i * 3 + k ] = texel [ k ];

			buffers.ids [ i ] = static_cast < int32_t > ( texel [ 3 ] );

		}

	}

}

void render::gpu_trace_finish ( trace_buffers& buffers, const trace_settings& settings ) {

	int32_t low_x = static_cast < int32_t > ( base::clamp ( settings.region.low [ 0 ], 0.0f, 1.0f ) * static_cast < float > ( settings.width ) );
	int32_t high_x = static_cast < int32_t > ( base::clamp ( settings.region.high [ 0 ], 0.0f, 1.0f ) * static_cast < float > ( settings.width ) + 0.999f );
	int32_t low_y = static_cast < int32_t > ( base::clamp ( settings.region.low [ 1 ], 0.0f, 1.0f ) * static_cast < float > ( settings.height ) );
	int32_t high_y = static_cast < int32_t > ( base::clamp ( settings.region.high [ 1 ], 0.0f, 1.0f ) * static_cast < float > ( settings.height ) + 0.999f );

	for ( int32_t y = 0; y < settings.height; y++ )
		for ( int32_t x = 0; x < settings.width; x++ ) {

			if ( x >= low_x && x < high_x && y >= low_y && y < high_y )
				continue;

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( settings.width ) + static_cast < size_t > ( x );

			for ( size_t k = 0; k < 3; k++ ) {

				buffers.color [ at * 3 + k ] = settings.background [ k ];
				buffers.albedo [ at * 3 + k ] = settings.background [ k ];
				buffers.normal [ at * 3 + k ] = 0.0f;
				buffers.facets [ at * 3 + k ] = 0.0f;

			}

			buffers.depth [ at ] = 0.0f;
			buffers.ids [ at ] = -1;

		}

	if ( settings.denoise )
		denoise_trace ( buffers );

}

#if defined ( _WIN32 )

#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>

void render::gpu_trace_release ( gpu_tracer& tracer ) {

	for ( int32_t i = 0; i < gpu_trace_inputs; i++ ) {

		drop ( tracer.input_views [ i ] );
		drop ( tracer.inputs [ i ] );

	}

	for ( int32_t i = 0; i < gpu_trace_outputs; i++ ) {

		drop ( tracer.output_views [ i ] );
		drop ( tracer.outputs [ i ] );

	}

	drop ( tracer.staging );
	drop ( tracer.constants );
	drop ( tracer.shader );
	drop ( tracer.context );
	drop ( tracer.device );
	tracer = gpu_tracer ( );

}

bool render::gpu_trace_start ( gpu_tracer& tracer, const wchar_t*& problem ) {

	if ( tracer.device && tracer.shader )
		return true;

	if ( tracer.tried ) {

		problem = L"the graphics card could not run the tracer earlier in this session";

		return false;

	}

	tracer.tried = true;

	const D3D_FEATURE_LEVEL wanted [ 1 ] = { D3D_FEATURE_LEVEL_11_0 };
	D3D_FEATURE_LEVEL got = D3D_FEATURE_LEVEL_11_0;
	const void* code = nullptr;
	uint32_t size = 0;

	if ( FAILED ( D3D11CreateDevice ( nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, wanted, 1, D3D11_SDK_VERSION, &tracer.device, &got, &tracer.context ) ) ) {

		if ( FAILED ( D3D11CreateDevice ( nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, wanted, 1, D3D11_SDK_VERSION, &tracer.device, &got, &tracer.context ) ) ) {

			problem = L"no Direct3D 11 device could be made";

			return false;

		}

		tracer.software = true;

	}

	IDXGIDevice* dxgi = nullptr;

	if ( SUCCEEDED ( tracer.device->QueryInterface ( __uuidof ( IDXGIDevice ), reinterpret_cast < void** > ( &dxgi ) ) ) ) {

		IDXGIAdapter* adapter = nullptr;

		if ( SUCCEEDED ( dxgi->GetAdapter ( &adapter ) ) ) {

			DXGI_ADAPTER_DESC about = { };

			if ( SUCCEEDED ( adapter->GetDesc ( &about ) ) )
				for ( int32_t i = 0; i < 127 && about.Description [ i ]; i++ )
					tracer.adapter [ i ] = about.Description [ i ];

			adapter->Release ( );

		}

		dxgi->Release ( );

	}

	D3D11_BUFFER_DESC constants = { };

	constants.ByteWidth = ( sizeof ( gpu_frame ) + 15 ) & ~15u;
	constants.Usage = D3D11_USAGE_DYNAMIC;
	constants.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	constants.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	if ( !resource ( gpu_trace_resource, code, size ) || FAILED ( tracer.device->CreateComputeShader ( code, size, nullptr, &tracer.shader ) ) || FAILED ( tracer.device->CreateBuffer ( &constants, nullptr, &tracer.constants ) ) ) {

		problem = L"the tracing shader could not be loaded on the graphics card";
		drop ( tracer.shader );

		return false;

	}

	return true;

}

bool render::gpu_trace_upload ( gpu_tracer& tracer, const trace_scene& scene, uint64_t scene_key ) {

	if ( tracer.scene_key == scene_key && tracer.inputs [ 0 ] )
		return true;

	base::list < gpu_extra > extras;
	base::list < gpu_material > materials;
	base::list < gpu_light > lights;
	trace_node no_node;
	const float no_triangle [ 9 ] = { };

	base::list < uint32_t > texels;

	base::list < gpu_volume > volumes;

	gpu_trace_pack ( scene, extras, materials, lights, texels, tracer.sky, &tracer.sky_at );
	gpu_volume_pack ( scene, volumes, texels );
	tracer.volume_count = volumes.count ( );

	if ( volumes.empty ( ) )
		volumes.push ( gpu_volume ( ) );

	const void* data [ gpu_trace_inputs ] = { scene.nodes.empty ( ) ? static_cast < const void* > ( &no_node ) : scene.nodes.data ( ), scene.packed.empty ( ) ? static_cast < const void* > ( no_triangle ) : scene.packed.data ( ), extras.data ( ), materials.data ( ), lights.data ( ), texels.data ( ), volumes.data ( ) };
	const uint32_t strides [ gpu_trace_inputs ] = { sizeof ( trace_node ), 36, sizeof ( gpu_extra ), sizeof ( gpu_material ), sizeof ( gpu_light ), 4, sizeof ( gpu_volume ) };
	const uint32_t counts [ gpu_trace_inputs ] = { static_cast < uint32_t > ( base::max ( scene.nodes.count ( ), 1 ) ), static_cast < uint32_t > ( base::max ( scene.packed.count ( ) / 9, 1 ) ), static_cast < uint32_t > ( extras.count ( ) ), static_cast < uint32_t > ( materials.count ( ) ), static_cast < uint32_t > ( lights.count ( ) ), static_cast < uint32_t > ( texels.count ( ) ), static_cast < uint32_t > ( volumes.count ( ) ) };

	for ( int32_t i = 0; i < gpu_trace_inputs; i++ ) {

		D3D11_BUFFER_DESC about = { };
		D3D11_SUBRESOURCE_DATA start = { };

		drop ( tracer.input_views [ i ] );
		drop ( tracer.inputs [ i ] );
		about.ByteWidth = strides [ i ] * counts [ i ];
		about.Usage = D3D11_USAGE_IMMUTABLE;
		about.BindFlags = D3D11_BIND_SHADER_RESOURCE;
		about.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
		about.StructureByteStride = strides [ i ];
		start.pSysMem = data [ i ];

		if ( FAILED ( tracer.device->CreateBuffer ( &about, &start, &tracer.inputs [ i ] ) ) || FAILED ( tracer.device->CreateShaderResourceView ( tracer.inputs [ i ], nullptr, &tracer.input_views [ i ] ) ) )
			return false;

	}

	tracer.scene_key = scene_key;
	tracer.node_count = scene.nodes.count ( );
	tracer.light_count = scene.lights.count ( );

	return true;

}

bool render::gpu_trace_targets ( gpu_tracer& tracer, int32_t pixels ) {

	if ( tracer.pixels == pixels && tracer.outputs [ 0 ] && tracer.staging )
		return true;

	for ( int32_t i = 0; i < gpu_trace_outputs; i++ ) {

		D3D11_BUFFER_DESC about = { };

		drop ( tracer.output_views [ i ] );
		drop ( tracer.outputs [ i ] );
		about.ByteWidth = static_cast < uint32_t > ( pixels ) * 16;
		about.Usage = D3D11_USAGE_DEFAULT;
		about.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
		about.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
		about.StructureByteStride = 16;

		if ( FAILED ( tracer.device->CreateBuffer ( &about, nullptr, &tracer.outputs [ i ] ) ) || FAILED ( tracer.device->CreateUnorderedAccessView ( tracer.outputs [ i ], nullptr, &tracer.output_views [ i ] ) ) )
			return false;

	}

	D3D11_BUFFER_DESC copy = { };

	drop ( tracer.staging );
	copy.ByteWidth = static_cast < uint32_t > ( pixels ) * 16;
	copy.Usage = D3D11_USAGE_STAGING;
	copy.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
	copy.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
	copy.StructureByteStride = 16;

	if ( FAILED ( tracer.device->CreateBuffer ( &copy, nullptr, &tracer.staging ) ) )
		return false;

	tracer.pixels = pixels;

	return true;

}

bool render::gpu_trace_image ( gpu_tracer& tracer, const trace_scene& scene, uint64_t scene_key, const trace_settings& settings, const trace_camera& camera, trace_buffers& buffers, const wchar_t*& problem ) {

	problem = nullptr;

	if ( settings.width < 1 || settings.height < 1 || static_cast < int64_t > ( settings.width ) * settings.height > 64000000 ) {

		problem = L"the picture size is out of range for the graphics card";

		return false;

	}

	if ( !gpu_trace_supports ( scene, settings, camera, problem ) || !gpu_trace_start ( tracer, problem ) )
		return false;

	tracer.sky = settings.sky_image && settings.sky_image->width > 0 ? settings.sky_image : nullptr;
	scene_key ^= gpu_sky_key ( tracer.sky ) ^ gpu_volume_key ( scene );

	int32_t pixels = settings.width * settings.height;

	if ( !gpu_trace_upload ( tracer, scene, scene_key ) || !gpu_trace_targets ( tracer, pixels ) ) {

		problem = L"the scene did not fit on the graphics card";

		return false;

	}

	gpu_frame frame;
	const uint32_t zero [ 4 ] = { };
	int32_t samples = base::max ( settings.samples, 1 );
	ID3D11UnorderedAccessView* no_outputs [ gpu_trace_outputs ] = { };
	ID3D11ShaderResourceView* no_inputs [ gpu_trace_inputs ] = { };

	gpu_trace_frame ( scene, settings, camera, frame );
	gpu_sky_frame ( tracer, settings, frame );
	frame.seed = static_cast < uint32_t > ( settings.seed ^ ( settings.seed >> 32 ) );

	for ( int32_t i = 0; i < gpu_trace_outputs; i++ )
		tracer.context->ClearUnorderedAccessViewUint ( tracer.output_views [ i ], zero );

	tracer.context->CSSetShader ( tracer.shader, nullptr, 0 );
	tracer.context->CSSetShaderResources ( 0, gpu_trace_inputs, tracer.input_views );
	tracer.context->CSSetUnorderedAccessViews ( 0, gpu_trace_outputs, tracer.output_views, nullptr );
	tracer.context->CSSetConstantBuffers ( 0, 1, &tracer.constants );

	for ( int32_t s = 0; s < samples; s++ ) {

		if ( settings.stop && *settings.stop )
			break;

		for ( int32_t ty = 0; ty < settings.height; ty += gpu_trace_tile )
			for ( int32_t tx = 0; tx < settings.width; tx += gpu_trace_tile ) {

				D3D11_MAPPED_SUBRESOURCE mapped = { };

				frame.sample_index = s;
				frame.tile_x = tx;
				frame.tile_y = ty;

				if ( FAILED ( tracer.context->Map ( tracer.constants, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped ) ) ) {

					problem = L"the graphics card stopped answering";

					return false;

				}

				for ( size_t i = 0; i < sizeof ( gpu_frame ); i++ )
					static_cast < uint8_t* > ( mapped.pData ) [ i ] = reinterpret_cast < const uint8_t* > ( &frame ) [ i ];

				tracer.context->Unmap ( tracer.constants, 0 );
				tracer.context->Dispatch ( gpu_trace_tile / 8, gpu_trace_tile / 8, 1 );

			}

		tracer.context->Flush ( );

		if ( settings.rows_done )
			__atomic_store_n ( settings.rows_done, settings.height * ( s + 1 ) / samples, __ATOMIC_RELAXED );

	}

	tracer.context->CSSetUnorderedAccessViews ( 0, gpu_trace_outputs, no_outputs, nullptr );
	tracer.context->CSSetShaderResources ( 0, gpu_trace_inputs, no_inputs );

	if ( settings.stop && *settings.stop )
		return false;

	size_t count = static_cast < size_t > ( pixels );
	float share = 1.0f / static_cast < float > ( samples );

	gpu_trace_sized ( buffers, settings );

	for ( int32_t which = 0; which < gpu_trace_outputs; which++ ) {

		D3D11_MAPPED_SUBRESOURCE mapped = { };

		tracer.context->CopyResource ( tracer.staging, tracer.outputs [ which ] );

		if ( FAILED ( tracer.context->Map ( tracer.staging, 0, D3D11_MAP_READ, 0, &mapped ) ) ) {

			problem = L"the picture could not be read back from the graphics card";
			tracer.tried = false;
			gpu_trace_release ( tracer );

			return false;

		}

		gpu_trace_store ( buffers, which, static_cast < const float* > ( mapped.pData ), count, share );
		tracer.context->Unmap ( tracer.staging, 0 );

	}

	gpu_trace_finish ( buffers, settings );

	return true;

}

#else

#include "render/gpu_wire/gpu_wire.h"
#include "render/shader_port/shader_port.h"
#include "render/shader_words/shader_words.h"
#include "platform/syscalls/syscalls.h"
#include "platform/process/process.h"
#include "platform/network/network.h"
#include "platform/files/files.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

static_assert ( sizeof ( render::gpu_frame ) == render::gpu_wire_frame && __builtin_offsetof ( render::gpu_frame, sample_index ) == render::gpu_wire_sample_at && __builtin_offsetof ( render::gpu_frame, tile_x ) == render::gpu_wire_tile_x_at && __builtin_offsetof ( render::gpu_frame, tile_y ) == render::gpu_wire_tile_y_at );

void render::gpu_trace_release ( gpu_tracer& tracer ) {

	using namespace platform::kernel;

	if ( tracer.helper > 0 ) {

		char quit = gpu_wire_quit;
		int32_t status = 0;

		call ( WRITE, tracer.helper_in, reinterpret_cast < long > ( &quit ), 1 );
		call ( CLOSE, tracer.helper_in );
		call ( CLOSE, tracer.helper_out );

		if ( call ( WAIT4, tracer.helper, reinterpret_cast < long > ( &status ), 1, 0 ) == 0 ) {

			call ( KILL, tracer.helper, 9 );
			call ( WAIT4, tracer.helper, reinterpret_cast < long > ( &status ), 0, 0 );

		}

		call ( UNLINKAT, HERE, reinterpret_cast < long > ( tracer.request_path ), 0 );
		call ( UNLINKAT, HERE, reinterpret_cast < long > ( tracer.reply_path ), 0 );

	}

	tracer = gpu_tracer ( );

}

bool render::gpu_trace_start ( gpu_tracer& tracer, const wchar_t*& problem ) {

	using namespace platform::kernel;

	if ( tracer.helper > 0 )
		return true;

	if ( tracer.tried ) {

		problem = tracer.problem_text [ 0 ] ? tracer.problem_text : L"the graphics card could not run the tracer earlier in this session";

		return false;

	}

	tracer.tried = true;

	wchar_t program [ 600 ] = { };
	char helper_path [ 700 ] = { };
	int32_t length = platform::executable_path ( program, 580 );
	int32_t cut = length;

	while ( cut > 0 && program [ cut - 1 ] != L'/' )
		cut--;

	base::copy_text ( L"kiln-gpu", program + cut, 600 - cut );

	if ( !platform::exists ( program ) || !path_bytes ( program, helper_path, 700 ) ) {

		base::copy_text ( L"the kiln-gpu helper that talks to the graphics driver is not beside the program", tracer.problem_text, 256 );
		problem = tracer.problem_text;

		return false;

	}

	int32_t to_helper [ 2 ] = { -1, -1 };
	int32_t from_helper [ 2 ] = { -1, -1 };
	long self = call ( GETPID );
	char in_text [ 16 ] = { };
	char out_text [ 16 ] = { };
	base::writer request_wide;
	base::writer reply_wide;

	request_wide.add ( L"/tmp/kiln-gpu-" ).number ( self ).add ( L"-" ).number ( static_cast < int64_t > ( reinterpret_cast < uintptr_t > ( &tracer ) & 0xFFFFFF ) ).add ( L".request" );
	reply_wide.add ( L"/tmp/kiln-gpu-" ).number ( self ).add ( L"-" ).number ( static_cast < int64_t > ( reinterpret_cast < uintptr_t > ( &tracer ) & 0xFFFFFF ) ).add ( L".reply" );
	path_bytes ( request_wide.text ( ), tracer.request_path, 128 );
	path_bytes ( reply_wide.text ( ), tracer.reply_path, 128 );

	if ( failed ( call ( PIPE2, reinterpret_cast < long > ( to_helper ), 0 ) ) || failed ( call ( PIPE2, reinterpret_cast < long > ( from_helper ), 0 ) ) ) {

		base::copy_text ( L"no pipe could be made to the graphics helper", tracer.problem_text, 256 );
		problem = tracer.problem_text;

		return false;

	}

	int32_t n = 0;

	for ( int32_t value = to_helper [ 0 ], digits = value >= 100 ? 3 : value >= 10 ? 2 : 1; n < digits; n++ ) {

		int32_t place = digits - 1 - n;
		int32_t scaled = place == 2 ? value / 100 : place == 1 ? value / 10 : value;

		in_text [ n ] = static_cast < char > ( '0' + scaled % 10 );

	}

	n = 0;

	for ( int32_t value = from_helper [ 1 ], digits = value >= 100 ? 3 : value >= 10 ? 2 : 1; n < digits; n++ ) {

		int32_t place = digits - 1 - n;
		int32_t scaled = place == 2 ? value / 100 : place == 1 ? value / 10 : value;

		out_text [ n ] = static_cast < char > ( '0' + scaled % 10 );

	}

	char* values [ 6 ] = { helper_path, tracer.request_path, tracer.reply_path, in_text, out_text, nullptr };
	char** environment = platform::environment_block ( );
	long child = call ( CLONE, 17, 0, 0, 0, 0 );

	if ( child == 0 ) {

		call ( CLOSE, to_helper [ 1 ] );
		call ( CLOSE, from_helper [ 0 ] );
		call ( EXECVE, reinterpret_cast < long > ( helper_path ), reinterpret_cast < long > ( values ), reinterpret_cast < long > ( environment ) );
		call ( EXIT_GROUP, 127 );

	}

	call ( CLOSE, to_helper [ 0 ] );
	call ( CLOSE, from_helper [ 1 ] );

	if ( failed ( child ) ) {

		call ( CLOSE, to_helper [ 1 ] );
		call ( CLOSE, from_helper [ 0 ] );
		base::copy_text ( L"the graphics helper could not be started", tracer.problem_text, 256 );
		problem = tracer.problem_text;

		return false;

	}

	tracer.helper = static_cast < int32_t > ( child );
	tracer.helper_in = to_helper [ 1 ];
	tracer.helper_out = from_helper [ 0 ];
	tracer.shader_sent = false;
	tracer.scene_key = 0;
	tracer.scene_sent = false;

	return true;

}

bool render::gpu_trace_upload ( gpu_tracer& tracer, const trace_scene& scene, uint64_t scene_key ) {

	return tracer.helper > 0;

}

bool render::gpu_trace_targets ( gpu_tracer& tracer, int32_t pixels ) {

	return tracer.helper > 0;

}

bool render::gpu_trace_image ( gpu_tracer& tracer, const trace_scene& scene, uint64_t scene_key, const trace_settings& settings, const trace_camera& camera, trace_buffers& buffers, const wchar_t*& problem ) {

	using namespace platform::kernel;

	problem = nullptr;

	if ( settings.width < 1 || settings.height < 1 || static_cast < int64_t > ( settings.width ) * settings.height > 64000000 ) {

		problem = L"the picture size is out of range for the graphics card";

		return false;

	}

	if ( !gpu_trace_supports ( scene, settings, camera, problem ) || !gpu_trace_start ( tracer, problem ) )
		return false;

	tracer.sky = settings.sky_image && settings.sky_image->width > 0 ? settings.sky_image : nullptr;
	scene_key ^= gpu_sky_key ( tracer.sky ) ^ gpu_volume_key ( scene );

	gpu_wire_request request;
	gpu_frame frame;
	base::list < char > shader;
	base::list < uint32_t > words;
	base::list < gpu_extra > extras;
	base::list < gpu_material > materials;
	base::list < gpu_light > lights;
	base::list < uint32_t > texels;
	base::list < gpu_volume > volumes;
	trace_node no_node;
	const float no_triangle [ 9 ] = { };
	int32_t samples = base::max ( settings.samples, 1 );
	bool fresh = !tracer.scene_sent || tracer.scene_key != scene_key;

	gpu_trace_frame ( scene, settings, camera, frame );
	frame.seed = static_cast < uint32_t > ( settings.seed ^ ( settings.seed >> 32 ) );
	request.width = settings.width;
	request.height = settings.height;
	request.samples = samples;
	request.tile = gpu_trace_tile;
	request.scene_sent = fresh ? 1 : 0;

	if ( !tracer.shader_sent ) {

		const char* source = nullptr;
		const char* trouble = nullptr;
		int32_t source_size = 0;

		if ( !trace_shader_source ( source, source_size ) || !port_compute ( source, source_size, shader, trouble ) ) {

			base::copy_text ( L"the tracing shader could not be turned into GLSL", tracer.problem_text, 256 );
			problem = tracer.problem_text;

			return false;

		}

		request.shader_bytes = shader.count ( );

		wchar_t wanted [ 16 ] = { };

		platform::environment ( L"KILN_GPU_BACKEND", wanted, 16 );

		if ( !base::same_text ( wanted, L"opengl" ) && words_compile ( source, source_size, words, trouble ) )
			request.words_bytes = words.count ( ) * 4;

	}

	const void* data [ gpu_trace_inputs ] = { };
	int64_t file = platform::open_write ( base::writer ( ).add ( tracer.request_path ).text ( ) );

	if ( fresh ) {

		gpu_trace_pack ( scene, extras, materials, lights, texels, tracer.sky, &tracer.sky_at );
		gpu_volume_pack ( scene, volumes, texels );
		tracer.volume_count = volumes.count ( );

		if ( volumes.empty ( ) )
			volumes.push ( gpu_volume ( ) );

		data [ 5 ] = texels.data ( );
		request.buffer_bytes [ 5 ] = 4 * texels.count ( );
		data [ 6 ] = volumes.data ( );
		request.buffer_bytes [ 6 ] = static_cast < int32_t > ( sizeof ( gpu_volume ) ) * volumes.count ( );
		data [ 0 ] = scene.nodes.empty ( ) ? static_cast < const void* > ( &no_node ) : scene.nodes.data ( );
		data [ 1 ] = scene.packed.empty ( ) ? static_cast < const void* > ( no_triangle ) : scene.packed.data ( );
		data [ 2 ] = extras.data ( );
		data [ 3 ] = materials.data ( );
		data [ 4 ] = lights.data ( );
		request.buffer_bytes [ 0 ] = static_cast < int32_t > ( sizeof ( trace_node ) ) * base::max ( scene.nodes.count ( ), 1 );
		request.buffer_bytes [ 1 ] = 36 * base::max ( scene.packed.count ( ) / 9, 1 );
		request.buffer_bytes [ 2 ] = static_cast < int32_t > ( sizeof ( gpu_extra ) ) * extras.count ( );
		request.buffer_bytes [ 3 ] = static_cast < int32_t > ( sizeof ( gpu_material ) ) * materials.count ( );
		request.buffer_bytes [ 4 ] = static_cast < int32_t > ( sizeof ( gpu_light ) ) * lights.count ( );

	}

	gpu_sky_frame ( tracer, settings, frame );

	for ( size_t i = 0; i < sizeof ( gpu_frame ); i++ )
		request.frame [ i ] = reinterpret_cast < const uint8_t* > ( &frame ) [ i ];

	bool wrote = file != platform::no_file && platform::write ( file, &request, sizeof ( request ) ) == static_cast < int64_t > ( sizeof ( request ) );

	if ( wrote && request.shader_bytes )
		wrote = platform::write ( file, shader.data ( ), static_cast < uint64_t > ( request.shader_bytes ) ) == request.shader_bytes;

	if ( wrote && request.words_bytes )
		wrote = platform::write ( file, words.data ( ), static_cast < uint64_t > ( request.words_bytes ) ) == request.words_bytes;

	for ( int32_t i = 0; wrote && fresh && i < gpu_trace_inputs; i++ )
		wrote = platform::write ( file, data [ i ], static_cast < uint64_t > ( request.buffer_bytes [ i ] ) ) == request.buffer_bytes [ i ];

	if ( file != platform::no_file )
		platform::close ( file );

	char go = gpu_wire_go;
	char answer = 0;

	if ( !wrote || call ( WRITE, tracer.helper_in, reinterpret_cast < long > ( &go ), 1 ) != 1 ) {

		problem = L"the request could not be handed to the graphics helper";

		return false;

	}

	for ( ; ; ) {

		long ready = platform::poll_socket ( tracer.helper_out, 1, 20 );

		if ( settings.stop && *settings.stop ) {

			tracer.tried = false;
			gpu_trace_release ( tracer );

			return false;

		}

		if ( ready == 0 || ready == -4 )
			continue;

		if ( failed ( ready ) || call ( READ, tracer.helper_out, reinterpret_cast < long > ( &answer ), 1 ) != 1 ) {

			gpu_trace_release ( tracer );
			tracer.tried = true;
			base::copy_text ( L"the graphics helper stopped while tracing", tracer.problem_text, 256 );
			problem = tracer.problem_text;

			return false;

		}

		break;

	}

	platform::mapping reply_file;
	bool mapped = platform::map_file ( base::writer ( ).add ( tracer.reply_path ).text ( ), false, reply_file );
	const gpu_wire_reply* reply = mapped && reply_file.size >= sizeof ( gpu_wire_reply ) ? reinterpret_cast < const gpu_wire_reply* > ( reply_file.data ) : nullptr;
	size_t count = static_cast < size_t > ( settings.width ) * static_cast < size_t > ( settings.height );
	bool fine = reply && reply->magic == gpu_wire_magic && reply->ok && answer == gpu_wire_done && reply_file.size >= sizeof ( gpu_wire_reply ) + count * 16 * gpu_trace_outputs;

	if ( reply ) {

		for ( int32_t i = 0; i < 127; i++ )
			tracer.adapter [ i ] = static_cast < wchar_t > ( static_cast < uint8_t > ( reply->adapter [ i ] ) );

		tracer.software = reply->software != 0;

	}

	if ( !fine ) {

		base::writer why;

		why.add ( L"the graphics driver refused the tracer" );

		if ( reply && reply->problem [ 0 ] ) {

			char brief [ 180 ] = { };

			for ( int32_t i = 0; i < 179 && reply->problem [ i ]; i++ )
				brief [ i ] = reply->problem [ i ] == '\n' ? ' ' : reply->problem [ i ];

			why.add ( L": " ).add ( brief );

		}

		base::copy_text ( why.text ( ), tracer.problem_text, 256 );
		problem = tracer.problem_text;

		if ( mapped )
			platform::unmap_file ( reply_file );

		gpu_trace_release ( tracer );
		tracer.tried = true;
		base::copy_text ( why.text ( ), tracer.problem_text, 256 );
		problem = tracer.problem_text;

		return false;

	}

	tracer.shader_sent = true;
	tracer.scene_sent = true;
	tracer.scene_key = scene_key;
	gpu_trace_sized ( buffers, settings );

	const float* planes = reinterpret_cast < const float* > ( reply_file.data + sizeof ( gpu_wire_reply ) );

	for ( int32_t which = 0; which < gpu_trace_outputs; which++ )
		gpu_trace_store ( buffers, which, planes + count * 4 * static_cast < size_t > ( which ), count, 1.0f / static_cast < float > ( samples ) );

	platform::unmap_file ( reply_file );

	if ( settings.rows_done )
		__atomic_store_n ( settings.rows_done, settings.height, __ATOMIC_RELAXED );

	gpu_trace_finish ( buffers, settings );

	return true;

}

#endif