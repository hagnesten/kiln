#include "render/gpu_trace/gpu_trace.h"
#include "render/gpu/gpu.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool render::gpu_trace_supports ( const trace_scene& scene, const trace_settings& settings, const trace_camera& camera, const wchar_t*& reason ) {

	reason = nullptr;

	if ( !scene.volumes.empty ( ) )
		reason = L"smoke and fire volumes";
	else if ( settings.fog_density > 0.0f )
		reason = L"fog";
	else if ( settings.sky_image && settings.sky_image->width > 0 )
		reason = L"an HDR environment picture";
	else if ( settings.caustics )
		reason = L"caustics";
	else if ( settings.transparent )
		reason = L"a transparent background";
	else if ( camera.moving )
		reason = L"camera motion blur";

	for ( const trace_material& material : scene.materials ) {

		if ( reason )
			break;

		if ( material.texture >= 0 || material.normal >= 0 || material.cutout )
			reason = L"textured materials";
		else if ( material.shader >= 0 )
			reason = L"shader node materials";
		else if ( material.volume_density > 0.0f )
			reason = L"materials with a volume inside";
		else if ( material.holdout || material.catcher )
			reason = L"holdouts and shadow catchers";

	}

	for ( const trace_light& light : scene.lights )
		if ( !reason && ( !light.linked.empty ( ) || light.exclude ) )
			reason = L"light linking";

	return reason == nullptr;

}

void render::gpu_trace_pack ( const trace_scene& scene, base::list < gpu_extra >& extras, base::list < gpu_material >& materials, base::list < gpu_light >& lights ) {

	int32_t triangles = scene.order.count ( );
	int32_t points = scene.normals.count ( ) / 3;

	extras.clear ( );
	materials.clear ( );
	lights.clear ( );

	for ( int32_t i = 0; i < triangles; i++ ) {

		gpu_extra made;
		int32_t t = scene.order [ static_cast < size_t > ( i ) ];
		float* into [ 3 ] = { made.normal_a, made.normal_b, made.normal_c };

		for ( int32_t corner = 0; corner < 3; corner++ ) {

			uint32_t index = scene.indices [ static_cast < size_t > ( t * 3 + corner ) ];

			for ( int32_t k = 0; k < 3 && index < static_cast < uint32_t > ( points ); k++ )
				into [ corner ] [ k ] = scene.normals [ static_cast < size_t > ( index ) * 3 + static_cast < size_t > ( k ) ];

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

		}

		made.roughness = material.roughness;
		made.metallic = material.metallic;
		made.sheen = material.sheen;
		made.transmission = material.transmission;
		made.ior = material.ior;
		made.clearcoat = material.clearcoat;
		made.clearcoat_roughness = material.clearcoat_roughness;
		made.anisotropy = material.anisotropy;
		made.subsurface = material.subsurface;
		materials.push ( made );

	}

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

		lights.push ( made );

	}

	if ( extras.empty ( ) )
		extras.push ( gpu_extra ( ) );

	if ( materials.empty ( ) )
		materials.push ( gpu_material ( ) );

	if ( lights.empty ( ) )
		lights.push ( gpu_light ( ) );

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

	gpu_trace_pack ( scene, extras, materials, lights );

	const void* data [ gpu_trace_inputs ] = { scene.nodes.empty ( ) ? static_cast < const void* > ( &no_node ) : scene.nodes.data ( ), scene.packed.empty ( ) ? static_cast < const void* > ( no_triangle ) : scene.packed.data ( ), extras.data ( ), materials.data ( ), lights.data ( ) };
	const uint32_t strides [ gpu_trace_inputs ] = { sizeof ( trace_node ), 36, sizeof ( gpu_extra ), sizeof ( gpu_material ), sizeof ( gpu_light ) };
	const uint32_t counts [ gpu_trace_inputs ] = { static_cast < uint32_t > ( base::max ( scene.nodes.count ( ), 1 ) ), static_cast < uint32_t > ( base::max ( scene.packed.count ( ) / 9, 1 ) ), static_cast < uint32_t > ( extras.count ( ) ), static_cast < uint32_t > ( materials.count ( ) ), static_cast < uint32_t > ( lights.count ( ) ) };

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

	buffers.width = settings.width;
	buffers.height = settings.height;
	buffers.color.resize ( count * 3 );
	buffers.albedo.resize ( count * 3 );
	buffers.normal.resize ( count * 3 );
	buffers.depth.resize ( count );
	buffers.ids.resize ( count );
	buffers.facets.resize ( count * 3 );
	buffers.alpha.resize ( count );

	for ( int32_t which = 0; which < gpu_trace_outputs; which++ ) {

		D3D11_MAPPED_SUBRESOURCE mapped = { };

		tracer.context->CopyResource ( tracer.staging, tracer.outputs [ which ] );

		if ( FAILED ( tracer.context->Map ( tracer.staging, 0, D3D11_MAP_READ, 0, &mapped ) ) ) {

			problem = L"the picture could not be read back from the graphics card";
			tracer.tried = false;
			gpu_trace_release ( tracer );

			return false;

		}

		const float* from = static_cast < const float* > ( mapped.pData );

		for ( size_t i = 0; i < count; i++ ) {

			const float* texel = from + i * 4;

			if ( which == 0 ) {

				for ( size_t k = 0; k < 3; k++ )
					buffers.color [ i * 3 + k ] = math::finite ( texel [ k ] ) ? texel [ k ] * share : 0.0f;

				buffers.alpha [ i ] = 1.0f;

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

		tracer.context->Unmap ( tracer.staging, 0 );

	}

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

	return true;

}

#else

void render::gpu_trace_release ( gpu_tracer& tracer ) {

	tracer = gpu_tracer ( );

}

bool render::gpu_trace_start ( gpu_tracer& tracer, const wchar_t*& problem ) {

	tracer.tried = true;
	problem = L"on Linux Kiln is one static program and cannot load the system's Vulkan driver, so tracing runs on the processor";

	return false;

}

bool render::gpu_trace_upload ( gpu_tracer& tracer, const trace_scene& scene, uint64_t scene_key ) {

	return false;

}

bool render::gpu_trace_targets ( gpu_tracer& tracer, int32_t pixels ) {

	return false;

}

bool render::gpu_trace_image ( gpu_tracer& tracer, const trace_scene& scene, uint64_t scene_key, const trace_settings& settings, const trace_camera& camera, trace_buffers& buffers, const wchar_t*& problem ) {

	return gpu_trace_start ( tracer, problem );

}

#endif