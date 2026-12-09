#include "render/software_scene/software_scene.h"
#include "assets/bcn/bcn.h"
#include "assets/bc6h/bc6h.h"
#include "platform/parallel/parallel.h"
#include "base/math/math.h"
#include "assets/hdr/hdr.h"

bool render::decode_scene_texture ( const uint8_t* data, int32_t width, int32_t height, int32_t format, scene_image& out ) {

	out = scene_image ( );

	if ( !data || width <= 0 || height <= 0 )
		return false;

	out.width = width;
	out.height = height;
	out.rgba.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );

	if ( format == 8 || format == 9 ) {

		for ( int32_t i = 0; i < width * height; i++ ) {

			const uint8_t* from = data + static_cast < size_t > ( i ) * 4;
			uint8_t* to = out.rgba.data ( ) + static_cast < size_t > ( i ) * 4;

			to [ 0 ] = format == 9 ? from [ 2 ] : from [ 0 ];
			to [ 1 ] = from [ 1 ];
			to [ 2 ] = format == 9 ? from [ 0 ] : from [ 2 ];
			to [ 3 ] = from [ 3 ];

		}

		return true;

	}

	int32_t block_bytes = format == 1 || format == 4 ? 8 : 16;

	if ( format != 1 && format != 3 && format != 4 && format != 5 && format != 6 && format != 7 )
		return false;

	int32_t blocks_x = ( width + 3 ) / 4;
	int32_t blocks_y = ( height + 3 ) / 4;

	for ( int32_t by = 0; by < blocks_y; by++ )
		for ( int32_t bx = 0; bx < blocks_x; bx++ ) {

			const uint8_t* block = data + ( static_cast < size_t > ( by ) * static_cast < size_t > ( blocks_x ) + static_cast < size_t > ( bx ) ) * static_cast < size_t > ( block_bytes );
			uint8_t pixels [ 64 ] = { };

			if ( format == 1 )
				assets::decode_bc1_block ( block, pixels, true );
			else if ( format == 3 ) {

				assets::decode_bc1_block ( block + 8, pixels, false );
				assets::decode_bc3_alpha ( block, pixels, 3 );

			} else if ( format == 4 || format == 5 ) {

				uint8_t first [ 16 ] = { };
				uint8_t second [ 16 ] = { };

				assets::decode_bc4_block ( block, first, false );

				if ( format == 5 )
					assets::decode_bc4_block ( block + 8, second, false );

				for ( int32_t p = 0; p < 16; p++ ) {

					pixels [ p * 4 + 0 ] = first [ p ];
					pixels [ p * 4 + 1 ] = format == 5 ? second [ p ] : first [ p ];
					pixels [ p * 4 + 2 ] = format == 5 ? 0 : first [ p ];
					pixels [ p * 4 + 3 ] = 255;

				}

			} else if ( format == 6 ) {

				float values [ 64 ] = { };

				assets::decode_bc6h_block ( block, values, false );

				for ( int32_t p = 0; p < 16; p++ ) {

					for ( int32_t k = 0; k < 3; k++ )
						pixels [ p * 4 + k ] = static_cast < uint8_t > ( math::saturate ( values [ p * 4 + k ] ) * 255.0f + 0.5f );

					pixels [ p * 4 + 3 ] = 255;

				}

			} else
				assets::decode_bc7_block ( block, pixels );

			for ( int32_t py = 0; py < 4; py++ )
				for ( int32_t px = 0; px < 4; px++ ) {

					int32_t x = bx * 4 + px;
					int32_t y = by * 4 + py;

					if ( x >= width || y >= height )
						continue;

					uint8_t* to = out.rgba.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 4;

					for ( int32_t k = 0; k < 4; k++ )
						to [ k ] = pixels [ ( py * 4 + px ) * 4 + k ];

				}

		}

	return true;

}

void render::sample_scene ( const scene_image& image, float u, float v, float* out ) {

	if ( image.width <= 0 || image.height <= 0 ) {

		out [ 0 ] = out [ 1 ] = out [ 2 ] = out [ 3 ] = 1.0f;

		return;

	}

	float fx = ( u - math::floor ( u ) ) * static_cast < float > ( image.width ) - 0.5f;
	float fy = ( v - math::floor ( v ) ) * static_cast < float > ( image.height ) - 0.5f;
	int32_t x0 = static_cast < int32_t > ( math::floor ( fx ) );
	int32_t y0 = static_cast < int32_t > ( math::floor ( fy ) );
	float tx = fx - static_cast < float > ( x0 );
	float ty = fy - static_cast < float > ( y0 );
	int32_t xs [ 2 ] = { ( ( x0 % image.width ) + image.width ) % image.width, ( ( ( x0 + 1 ) % image.width ) + image.width ) % image.width };
	int32_t ys [ 2 ] = { ( ( y0 % image.height ) + image.height ) % image.height, ( ( ( y0 + 1 ) % image.height ) + image.height ) % image.height };
	float weights [ 4 ] = { ( 1.0f - tx ) * ( 1.0f - ty ), tx * ( 1.0f - ty ), ( 1.0f - tx ) * ty, tx * ty };

	for ( int32_t k = 0; k < 4; k++ )
		out [ k ] = 0.0f;

	for ( int32_t s = 0; s < 4; s++ ) {

		const uint8_t* texel = image.rgba.data ( ) + ( static_cast < size_t > ( ys [ s / 2 ] ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( xs [ s % 2 ] ) ) * 4;

		for ( int32_t k = 0; k < 4; k++ )
			out [ k ] += static_cast < float > ( texel [ k ] ) * weights [ s ] / 255.0f;

	}

}

void render::scene_sky ( const float* direction, float blur, float* out ) {

	float up = direction [ 1 ];
	float zenith [ 3 ] = { 0.42f, 0.52f, 0.68f };
	float horizon [ 3 ] = { 0.86f, 0.84f, 0.80f };
	float ground [ 3 ] = { 0.24f, 0.21f, 0.19f };
	float band = math::exp ( -math::abs ( up ) * ( 9.0f + ( 2.0f - 9.0f ) * blur ) );

	for ( int32_t k = 0; k < 3; k++ ) {

		float sky = up > 0.0f ? horizon [ k ] + ( zenith [ k ] - horizon [ k ] ) * math::saturate ( up * 1.4f ) : horizon [ k ] + ( ground [ k ] - horizon [ k ] ) * math::saturate ( -up * 3.0f );

		out [ k ] = sky + ( horizon [ k ] - sky ) * band * 0.35f;

	}

}

void render::scene_tone_map ( float* color ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		float c = color [ k ];

		c = math::saturate ( ( c * ( 2.51f * c + 0.03f ) ) / ( c * ( 2.43f * c + 0.59f ) + 0.14f ) );
		color [ k ] = math::pow ( c, 1.0f / 2.2f );

	}

}

void render::paint_scene_sky ( scene_store& store, const float* matrix ) {

	float inverse [ 16 ];

	if ( store.sky [ 0 ] <= 0.0f || store.sky [ 2 ] < 0.5f || store.sky_levels.empty ( ) || !math::invert_matrix ( matrix, inverse ) )
		return;

	auto rows = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t y = begin; y < end; y++ )
			for ( int32_t x = 0; x < store.width; x++ ) {

				float ndc [ 2 ] = { ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( store.width ) * 2.0f - 1.0f, 1.0f - ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( store.height ) * 2.0f };
				float ends [ 2 ] [ 4 ];

				for ( int32_t e = 0; e < 2; e++ )
					for ( int32_t j = 0; j < 4; j++ )
						ends [ e ] [ j ] = ndc [ 0 ] * inverse [ j ] + ndc [ 1 ] * inverse [ 4 + j ] + static_cast < float > ( e ) * inverse [ 8 + j ] + inverse [ 12 + j ];

				float direction [ 3 ];
				float length = 0.0f;

				for ( int32_t k = 0; k < 3; k++ ) {

					direction [ k ] = ends [ 1 ] [ k ] / ends [ 1 ] [ 3 ] - ends [ 0 ] [ k ] / ends [ 0 ] [ 3 ];
					length += direction [ k ] * direction [ k ];

				}

				length = math::sqrt ( length );

				if ( length < 1e-12f )
					continue;

				for ( int32_t k = 0; k < 3; k++ )
					direction [ k ] /= length;

				float seen [ 3 ];
				float up [ 3 ] = { direction [ 0 ], -direction [ 2 ], direction [ 1 ] };

				assets::hdr_level_sample ( store.sky_levels, up, store.sky [ 1 ], 1.0f, seen );

				for ( int32_t k = 0; k < 3; k++ )
					seen [ k ] *= store.sky [ 0 ];

				scene_tone_map ( seen );

				uint8_t* pixel = store.bgra.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( store.width ) + static_cast < size_t > ( x ) ) * 4;

				for ( int32_t k = 0; k < 3; k++ )
					pixel [ 2 - k ] = static_cast < uint8_t > ( math::saturate ( seen [ k ] ) * 255.0f + 0.5f );

			}

	};

	platform::parallel_for ( store.height, 8, rows );

}

void render::project_scene_vertex ( const float* matrix, const float* position, float* clip ) {

	for ( int32_t j = 0; j < 4; j++ )
		clip [ j ] = position [ 0 ] * matrix [ j ] + position [ 1 ] * matrix [ 4 + j ] + position [ 2 ] * matrix [ 8 + j ] + matrix [ 12 + j ];

}

void render::shade_scene_pixel ( const scene_store& store, const scene_frame& frame, int32_t material, const float* world, const float* normal, const float* uv, bool front, const float* tangent, const float* bitangent, float* out, const float* tint ) {

	int32_t mode = store.mode;
	bool has_material = material >= 0 && material < scene_material_slots;
	const scene_image* maps = has_material ? store.maps + material * scene_map_count : nullptr;
	int32_t flags = has_material ? store.flags [ material ] : 0;
	bool textured = maps && maps [ 0 ].width > 0 && mode != static_cast < int32_t > ( scene_view::CLAY ) && mode != static_cast < int32_t > ( scene_view::WIREFRAME );

	if ( !maps || maps [ 1 ].width <= 0 )
		flags &= ~scene_flag_normal;

	if ( !maps || maps [ 2 ].width <= 0 )
		flags &= ~scene_flag_material;

	if ( !maps || maps [ 3 ].width <= 0 )
		flags &= ~scene_flag_occlusion;

	if ( mode == static_cast < int32_t > ( scene_view::OVERDRAW ) ) {

		out [ 0 ] = 0.09f;
		out [ 1 ] = 0.055f;
		out [ 2 ] = 0.02f;

		return;

	}

	float n [ 3 ] = { normal [ 0 ], normal [ 1 ], normal [ 2 ] };
	float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );
	float side = front ? 1.0f : -1.0f;

	for ( int32_t k = 0; k < 3; k++ )
		n [ k ] = length > 1e-12f ? n [ k ] / length * side : 0.0f;

	if ( ( flags & scene_flag_normal ) && mode != static_cast < int32_t > ( scene_view::CLAY ) && mode != static_cast < int32_t > ( scene_view::WIREFRAME ) ) {

		float texel [ 4 ];
		float local [ 3 ];

		sample_scene ( maps [ 1 ], uv [ 0 ], uv [ 1 ], texel );

		if ( flags & scene_flag_hemi ) {

			float tx = texel [ 0 ] * 2.0f - 1.0f;
			float ty = texel [ 1 ] * 2.0f - 1.0f;
			float px = ( tx + ty ) * 0.5f;
			float py = ( tx - ty ) * 0.5f;

			local [ 0 ] = px;
			local [ 1 ] = py;
			local [ 2 ] = 1.0f - math::abs ( px ) - math::abs ( py );

		} else if ( flags & scene_flag_two_channel ) {

			local [ 0 ] = texel [ 0 ] * 2.0f - 1.0f;
			local [ 1 ] = texel [ 1 ] * 2.0f - 1.0f;
			local [ 2 ] = math::sqrt ( math::saturate ( 1.0f - local [ 0 ] * local [ 0 ] - local [ 1 ] * local [ 1 ] ) );

		} else
			for ( int32_t k = 0; k < 3; k++ )
				local [ k ] = texel [ k ] * 2.0f - 1.0f;

		float mapped [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			mapped [ k ] = tangent [ k ] * local [ 0 ] - bitangent [ k ] * local [ 1 ] + n [ k ] * local [ 2 ];

		float mapped_length = math::sqrt ( mapped [ 0 ] * mapped [ 0 ] + mapped [ 1 ] * mapped [ 1 ] + mapped [ 2 ] * mapped [ 2 ] );

		if ( mapped_length > 1e-12f )
			for ( int32_t k = 0; k < 3; k++ )
				n [ k ] = mapped [ k ] / mapped_length;

	}

	if ( mode == static_cast < int32_t > ( scene_view::NORMALS ) ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = n [ k ] * 0.5f + 0.5f;

		return;

	}

	if ( mode == static_cast < int32_t > ( scene_view::UV ) ) {

		float cell = math::floor ( uv [ 0 ] * 8.0f ) + math::floor ( uv [ 1 ] * 8.0f );
		float checker = math::abs ( cell ) - 2.0f * math::floor ( math::abs ( cell ) * 0.5f ) < 1.0f ? 1.0f : 0.82f;

		out [ 0 ] = ( uv [ 0 ] - math::floor ( uv [ 0 ] ) ) * checker;
		out [ 1 ] = ( uv [ 1 ] - math::floor ( uv [ 1 ] ) ) * checker;
		out [ 2 ] = 0.25f * checker;

		return;

	}

	float base [ 4 ] = { 0.62f, 0.63f, 0.66f, 1.0f };
	float roughness = 0.62f;
	float metalness = 0.0f;
	float occlusion = 1.0f;

	if ( textured )
		sample_scene ( maps [ 0 ], uv [ 0 ], uv [ 1 ], base );

	if ( tint && mode != static_cast < int32_t > ( scene_view::CLAY ) )
		for ( int32_t k = 0; k < 3; k++ )
			base [ k ] *= math::pow ( math::saturate ( tint [ k ] ), 1.0f / 2.2f );

	if ( mode == static_cast < int32_t > ( scene_view::ALBEDO ) ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = base [ k ];

		return;

	}

	if ( textured && ( flags & scene_flag_material ) ) {

		float packed [ 4 ];

		sample_scene ( maps [ 2 ], uv [ 0 ], uv [ 1 ], packed );
		roughness = packed [ 0 ];
		metalness = ( flags & scene_flag_rough_only ) ? 0.0f : packed [ 1 ];

	}

	if ( textured && ( flags & scene_flag_occlusion ) ) {

		float packed [ 4 ];

		sample_scene ( maps [ 3 ], uv [ 0 ], uv [ 1 ], packed );
		occlusion = packed [ 0 ];

	}

	if ( mode == static_cast < int32_t > ( scene_view::ROUGHNESS ) || mode == static_cast < int32_t > ( scene_view::METALNESS ) ) {

		float value = mode == static_cast < int32_t > ( scene_view::ROUGHNESS ) ? roughness : metalness;

		out [ 0 ] = out [ 1 ] = out [ 2 ] = value;

		return;

	}

	roughness = base::clamp ( roughness, 0.04f, 1.0f );

	float albedo [ 3 ];
	float view [ 3 ] = { frame.eye [ 0 ] - world [ 0 ], frame.eye [ 1 ] - world [ 1 ], frame.eye [ 2 ] - world [ 2 ] };
	float view_length = math::sqrt ( view [ 0 ] * view [ 0 ] + view [ 1 ] * view [ 1 ] + view [ 2 ] * view [ 2 ] );
	float f0 [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		albedo [ k ] = math::pow ( math::saturate ( base [ k ] ), 2.2f );
		view [ k ] = view_length > 1e-12f ? view [ k ] / view_length : 0.0f;
		f0 [ k ] = 0.04f + ( albedo [ k ] - 0.04f ) * metalness;

	}

	float nv = math::saturate ( n [ 0 ] * view [ 0 ] + n [ 1 ] * view [ 1 ] + n [ 2 ] * view [ 2 ] ) + 1e-4f;
	float alpha = roughness * roughness;
	float alpha2 = alpha * alpha;
	float k_term = ( roughness + 1.0f ) * ( roughness + 1.0f ) / 8.0f;
	float key_length = math::sqrt ( frame.light [ 0 ] * frame.light [ 0 ] + frame.light [ 1 ] * frame.light [ 1 ] + frame.light [ 2 ] * frame.light [ 2 ] );
	float key [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		key [ k ] = key_length > 1e-12f ? frame.light [ k ] / key_length : 0.0f;

	float fill [ 3 ] = { -key [ 0 ], 0.45f, -key [ 2 ] };
	float fill_length = math::sqrt ( fill [ 0 ] * fill [ 0 ] + fill [ 1 ] * fill [ 1 ] + fill [ 2 ] * fill [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ )
		fill [ k ] /= fill_length;

	const float* lights [ 2 ] = { key, fill };
	float strengths [ 2 ] = { 3.2f, 0.7f };
	float color [ 3 ] = { };

	for ( int32_t i = 0; i < 2; i++ ) {

		const float* l = lights [ i ];
		float h [ 3 ] = { l [ 0 ] + view [ 0 ], l [ 1 ] + view [ 1 ], l [ 2 ] + view [ 2 ] };
		float h_length = math::sqrt ( h [ 0 ] * h [ 0 ] + h [ 1 ] * h [ 1 ] + h [ 2 ] * h [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			h [ k ] = h_length > 1e-12f ? h [ k ] / h_length : 0.0f;

		float nl = math::saturate ( n [ 0 ] * l [ 0 ] + n [ 1 ] * l [ 1 ] + n [ 2 ] * l [ 2 ] );
		float nh = math::saturate ( n [ 0 ] * h [ 0 ] + n [ 1 ] * h [ 1 ] + n [ 2 ] * h [ 2 ] );
		float vh = math::saturate ( view [ 0 ] * h [ 0 ] + view [ 1 ] * h [ 1 ] + view [ 2 ] * h [ 2 ] );
		float lobe = nh * nh * ( alpha2 - 1.0f ) + 1.0f;
		float d = alpha2 / ( 3.14159265f * lobe * lobe );
		float g = ( nv / ( nv * ( 1.0f - k_term ) + k_term ) ) * ( nl / ( nl * ( 1.0f - k_term ) + k_term ) );
		float fresnel = math::pow ( 1.0f - vh, 5.0f );

		for ( int32_t k = 0; k < 3; k++ ) {

			float f = f0 [ k ] + ( 1.0f - f0 [ k ] ) * fresnel;
			float specular = d * g * f / ( 4.0f * nv * nl + 1e-4f );
			float diffuse = ( 1.0f - f ) * ( 1.0f - metalness ) * albedo [ k ] / 3.14159265f;

			color [ k ] += ( diffuse + specular ) * strengths [ i ] * nl;

		}

	}

	float c0 [ 4 ] = { -1.0f, -0.0275f, -0.572f, 0.022f };
	float c1 [ 4 ] = { 1.0f, 0.0425f, 1.04f, -0.04f };
	float r [ 4 ];

	for ( int32_t k = 0; k < 4; k++ )
		r [ k ] = roughness * c0 [ k ] + c1 [ k ];

	float a004 = base::min ( r [ 0 ] * r [ 0 ], math::pow ( 2.0f, -9.28f * nv ) ) * r [ 0 ] + r [ 1 ];
	float scale = -1.04f * a004 + r [ 2 ];
	float bias = 1.04f * a004 + r [ 3 ];
	float along = 2.0f * ( n [ 0 ] * view [ 0 ] + n [ 1 ] * view [ 1 ] + n [ 2 ] * view [ 2 ] );
	float reflected [ 3 ] = { along * n [ 0 ] - view [ 0 ], along * n [ 1 ] - view [ 1 ], along * n [ 2 ] - view [ 2 ] };
	float sky_diffuse [ 3 ];
	float sky_specular [ 3 ];
	float diffuse_weight = 0.55f;
	float specular_weight = 0.8f;

	if ( store.sky [ 0 ] > 0.0f && !store.sky_levels.empty ( ) ) {

		float n_up [ 3 ] = { n [ 0 ], -n [ 2 ], n [ 1 ] };
		float reflected_up [ 3 ] = { reflected [ 0 ], -reflected [ 2 ], reflected [ 1 ] };

		assets::hdr_level_sample ( store.sky_levels, n_up, store.sky [ 1 ], static_cast < float > ( assets::hdr_level_count - 2 ), sky_diffuse );
		assets::hdr_level_sample ( store.sky_levels, reflected_up, store.sky [ 1 ], roughness * static_cast < float > ( assets::hdr_level_count - 2 ), sky_specular );

		for ( int32_t k = 0; k < 3; k++ ) {

			sky_diffuse [ k ] *= store.sky [ 0 ];
			sky_specular [ k ] *= store.sky [ 0 ];

			if ( store.sky [ 3 ] < 0.5f )
				color [ k ] = 0.0f;

		}

		diffuse_weight = 1.0f;
		specular_weight = 1.0f;

	} else {

		scene_sky ( n, 1.0f, sky_diffuse );
		scene_sky ( reflected, roughness, sky_specular );

	}

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = color [ k ] + ( sky_diffuse [ k ] * albedo [ k ] * ( 1.0f - metalness ) * diffuse_weight + sky_specular [ k ] * ( f0 [ k ] * scale + bias ) * specular_weight ) * occlusion;

	scene_tone_map ( out );

}

void render::prepare_scene_triangles ( scene_store& store, const float* matrix ) {

	int32_t vertex_count = store.vertices.count ( ) / scene_vertex_floats;
	base::list < float > clips;
	float width = static_cast < float > ( store.width );
	float height = static_cast < float > ( store.height );

	bool tinted = store.tints.count ( ) == vertex_count * 4;
	const float white [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	store.corners.resize ( static_cast < size_t > ( vertex_count ) );
	store.extra.clear ( );
	store.extra_tints.clear ( );
	store.triangles.clear ( );
	store.triangle_material.clear ( );
	clips.resize ( static_cast < size_t > ( vertex_count ) * 4 );

	auto place = [ & ] ( const float* clip, scene_corner& corner ) {

		float inverse = clip [ 3 ] > scene_near_clip ? 1.0f / clip [ 3 ] : 0.0f;

		corner.x = ( clip [ 0 ] * inverse * 0.5f + 0.5f ) * width;
		corner.y = ( -clip [ 1 ] * inverse * 0.5f + 0.5f ) * height;
		corner.z = clip [ 2 ] * inverse;
		corner.inverse_w = inverse;

	};

	auto transform = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t v = begin; v < end; v++ ) {

			project_scene_vertex ( matrix, store.vertices.data ( ) + static_cast < size_t > ( v ) * scene_vertex_floats, clips.data ( ) + static_cast < size_t > ( v ) * 4 );
			place ( clips.data ( ) + static_cast < size_t > ( v ) * 4, store.corners [ static_cast < size_t > ( v ) ] );

		}

	};

	platform::parallel_for ( vertex_count, 4096, transform );

	auto attributes = [ & ] ( uint32_t index ) -> const float* {

		return index < static_cast < uint32_t > ( vertex_count ) ? store.vertices.data ( ) + static_cast < size_t > ( index ) * scene_vertex_floats : store.extra.data ( ) + static_cast < size_t > ( index - static_cast < uint32_t > ( vertex_count ) ) * scene_vertex_floats;

	};

	auto tint_of = [ & ] ( uint32_t index ) -> const float* {

		if ( !tinted )
			return white;

		return index < static_cast < uint32_t > ( vertex_count ) ? store.tints.data ( ) + static_cast < size_t > ( index ) * 4 : store.extra_tints.data ( ) + static_cast < size_t > ( index - static_cast < uint32_t > ( vertex_count ) ) * 4;

	};

	auto add_range = [ & ] ( int32_t first, int32_t count, int32_t material ) {

		for ( int32_t i = first; i + 2 < first + count; i += 3 ) {

			uint32_t index [ 3 ] = { store.indices [ static_cast < size_t > ( i ) ], store.indices [ static_cast < size_t > ( i + 1 ) ], store.indices [ static_cast < size_t > ( i + 2 ) ] };

			if ( index [ 0 ] >= static_cast < uint32_t > ( vertex_count ) || index [ 1 ] >= static_cast < uint32_t > ( vertex_count ) || index [ 2 ] >= static_cast < uint32_t > ( vertex_count ) )
				continue;

			int32_t inside = 0;

			for ( int32_t k = 0; k < 3; k++ )
				inside += clips [ static_cast < size_t > ( index [ k ] ) * 4 + 2 ] >= 0.0f && clips [ static_cast < size_t > ( index [ k ] ) * 4 + 3 ] > scene_near_clip ? 1 : 0;

			if ( inside == 0 )
				continue;

			if ( inside == 3 ) {

				for ( uint32_t value : index )
					store.triangles.push ( value );

				store.triangle_material.push ( material );

				continue;

			}

			float polygon_clip [ 4 ] [ 4 ];
			float polygon_attr [ 4 ] [ scene_vertex_floats ];
			float polygon_tint [ 4 ] [ 4 ];
			int32_t made = 0;

			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t a = index [ k ];
				uint32_t b = index [ ( k + 1 ) % 3 ];
				const float* ca = clips.data ( ) + static_cast < size_t > ( a ) * 4;
				const float* cb = clips.data ( ) + static_cast < size_t > ( b ) * 4;
				bool a_in = ca [ 2 ] >= 0.0f && ca [ 3 ] > scene_near_clip;
				bool b_in = cb [ 2 ] >= 0.0f && cb [ 3 ] > scene_near_clip;

				if ( a_in && made < 4 ) {

					for ( int32_t j = 0; j < 4; j++ )
						polygon_clip [ made ] [ j ] = ca [ j ];

					for ( int32_t j = 0; j < scene_vertex_floats; j++ )
						polygon_attr [ made ] [ j ] = attributes ( a ) [ j ];

					for ( int32_t j = 0; j < 4; j++ )
						polygon_tint [ made ] [ j ] = tint_of ( a ) [ j ];

					made++;

				}

				if ( a_in != b_in && made < 4 ) {

					float t = ca [ 2 ] / ( ca [ 2 ] - cb [ 2 ] );

					for ( int32_t j = 0; j < 4; j++ )
						polygon_clip [ made ] [ j ] = ca [ j ] + ( cb [ j ] - ca [ j ] ) * t;

					for ( int32_t j = 0; j < scene_vertex_floats; j++ )
						polygon_attr [ made ] [ j ] = attributes ( a ) [ j ] + ( attributes ( b ) [ j ] - attributes ( a ) [ j ] ) * t;

					for ( int32_t j = 0; j < 4; j++ )
						polygon_tint [ made ] [ j ] = tint_of ( a ) [ j ] + ( tint_of ( b ) [ j ] - tint_of ( a ) [ j ] ) * t;

					made++;

				}

			}

			uint32_t first_new = static_cast < uint32_t > ( vertex_count + store.extra.count ( ) / scene_vertex_floats );

			for ( int32_t p = 0; p < made; p++ ) {

				scene_corner& corner = store.corners.emplace ( );

				place ( polygon_clip [ p ], corner );

				for ( int32_t j = 0; j < scene_vertex_floats; j++ )
					store.extra.push ( polygon_attr [ p ] [ j ] );

				for ( int32_t j = 0; tinted && j < 4; j++ )
					store.extra_tints.push ( polygon_tint [ p ] [ j ] );

			}

			for ( int32_t p = 1; p + 1 < made; p++ ) {

				store.triangles.push ( first_new );
				store.triangles.push ( first_new + static_cast < uint32_t > ( p ) );
				store.triangles.push ( first_new + static_cast < uint32_t > ( p + 1 ) );
				store.triangle_material.push ( material );

			}

		}

	};

	if ( store.parts.empty ( ) )
		add_range ( 0, store.indices.count ( ), 0 );

	for ( int32_t p = 0; p + 2 < store.parts.count ( ); p += 3 ) {

		int32_t first = store.parts [ static_cast < size_t > ( p ) ];
		int32_t count = store.parts [ static_cast < size_t > ( p + 1 ) ];

		if ( first >= 0 && count > 0 && first + count <= store.indices.count ( ) )
			add_range ( first, count, store.parts [ static_cast < size_t > ( p + 2 ) ] );

	}

}

void render::raster_scene_band ( scene_store& store, const scene_frame& frame, int32_t first_row, int32_t last_row ) {

	int32_t vertex_count = store.vertices.count ( ) / scene_vertex_floats;
	bool overdraw = store.mode == static_cast < int32_t > ( scene_view::OVERDRAW );
	bool tinted = store.tints.count ( ) == vertex_count * 4;

	auto attributes = [ & ] ( uint32_t index ) -> const float* {

		return index < static_cast < uint32_t > ( vertex_count ) ? store.vertices.data ( ) + static_cast < size_t > ( index ) * scene_vertex_floats : store.extra.data ( ) + static_cast < size_t > ( index - static_cast < uint32_t > ( vertex_count ) ) * scene_vertex_floats;

	};

	auto tint_of = [ & ] ( uint32_t index ) -> const float* {

		return index < static_cast < uint32_t > ( vertex_count ) ? store.tints.data ( ) + static_cast < size_t > ( index ) * 4 : store.extra_tints.data ( ) + static_cast < size_t > ( index - static_cast < uint32_t > ( vertex_count ) ) * 4;

	};

	for ( int32_t t = 0; t < store.triangle_material.count ( ); t++ ) {

		uint32_t ia = store.triangles [ static_cast < size_t > ( t ) * 3 ];
		uint32_t ib = store.triangles [ static_cast < size_t > ( t ) * 3 + 1 ];
		uint32_t ic = store.triangles [ static_cast < size_t > ( t ) * 3 + 2 ];
		const scene_corner& a = store.corners [ ia ];
		const scene_corner& b = store.corners [ ib ];
		const scene_corner& c = store.corners [ ic ];
		float min_y = base::min ( a.y, base::min ( b.y, c.y ) );
		float max_y = base::max ( a.y, base::max ( b.y, c.y ) );

		if ( max_y < static_cast < float > ( first_row ) || min_y > static_cast < float > ( last_row ) )
			continue;

		float area = ( b.x - a.x ) * ( c.y - a.y ) - ( c.x - a.x ) * ( b.y - a.y );

		if ( math::abs ( area ) < 1e-9f )
			continue;

		int32_t x0 = base::max ( static_cast < int32_t > ( math::floor ( base::min ( a.x, base::min ( b.x, c.x ) ) ) ), 0 );
		int32_t x1 = base::min ( static_cast < int32_t > ( math::ceil ( base::max ( a.x, base::max ( b.x, c.x ) ) ) ), store.width - 1 );
		int32_t y0 = base::max ( static_cast < int32_t > ( math::floor ( min_y ) ), first_row );
		int32_t y1 = base::min ( static_cast < int32_t > ( math::ceil ( max_y ) ), last_row - 1 );

		if ( x0 > x1 || y0 > y1 )
			continue;

		bool front = area > 0.0f;
		float inverse_area = 1.0f / area;
		const float* va = attributes ( ia );
		const float* vb = attributes ( ib );
		const float* vc = attributes ( ic );
		int32_t material = store.triangle_material [ static_cast < size_t > ( t ) ];
		float tangent [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float bitangent [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float e1 [ 3 ] = { vb [ 0 ] - va [ 0 ], vb [ 1 ] - va [ 1 ], vb [ 2 ] - va [ 2 ] };
		float e2 [ 3 ] = { vc [ 0 ] - va [ 0 ], vc [ 1 ] - va [ 1 ], vc [ 2 ] - va [ 2 ] };
		float du1 = vb [ 6 ] - va [ 6 ];
		float dv1 = vb [ 7 ] - va [ 7 ];
		float du2 = vc [ 6 ] - va [ 6 ];
		float dv2 = vc [ 7 ] - va [ 7 ];
		float determinant = du1 * dv2 - du2 * dv1;

		if ( math::abs ( determinant ) > 1e-12f ) {

			float inverse = 1.0f / determinant;
			float tangent_length = 0.0f;
			float bitangent_length = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				tangent [ k ] = ( e1 [ k ] * dv2 - e2 [ k ] * dv1 ) * inverse;
				bitangent [ k ] = ( e2 [ k ] * du1 - e1 [ k ] * du2 ) * inverse;
				tangent_length += tangent [ k ] * tangent [ k ];
				bitangent_length += bitangent [ k ] * bitangent [ k ];

			}

			tangent_length = math::sqrt ( tangent_length );
			bitangent_length = math::sqrt ( bitangent_length );

			for ( int32_t k = 0; k < 3; k++ ) {

				tangent [ k ] = tangent_length > 1e-12f ? tangent [ k ] / tangent_length : tangent [ k ];
				bitangent [ k ] = bitangent_length > 1e-12f ? bitangent [ k ] / bitangent_length : bitangent [ k ];

			}

		}

		for ( int32_t y = y0; y <= y1; y++ ) {

			float py = static_cast < float > ( y ) + 0.5f;

			for ( int32_t x = x0; x <= x1; x++ ) {

				float px = static_cast < float > ( x ) + 0.5f;
				float w0 = ( ( c.x - b.x ) * ( py - b.y ) - ( c.y - b.y ) * ( px - b.x ) ) * inverse_area;
				float w1 = ( ( a.x - c.x ) * ( py - c.y ) - ( a.y - c.y ) * ( px - c.x ) ) * inverse_area;
				float w2 = 1.0f - w0 - w1;

				if ( w0 < 0.0f || w1 < 0.0f || w2 < 0.0f )
					continue;

				float z = w0 * a.z + w1 * b.z + w2 * c.z;

				if ( z < 0.0f || z > 1.0f )
					continue;

				size_t pixel = static_cast < size_t > ( y ) * static_cast < size_t > ( store.width ) + static_cast < size_t > ( x );

				if ( !overdraw && z >= store.depth [ pixel ] )
					continue;

				uint8_t* target = store.bgra.data ( ) + pixel * 4;

				if ( overdraw ) {

					target [ 0 ] = static_cast < uint8_t > ( base::min ( static_cast < int32_t > ( target [ 0 ] ) + 5, 255 ) );
					target [ 1 ] = static_cast < uint8_t > ( base::min ( static_cast < int32_t > ( target [ 1 ] ) + 14, 255 ) );
					target [ 2 ] = static_cast < uint8_t > ( base::min ( static_cast < int32_t > ( target [ 2 ] ) + 23, 255 ) );

					continue;

				}

				store.depth [ pixel ] = z;

				float l0 = w0 * a.inverse_w;
				float l1 = w1 * b.inverse_w;
				float l2 = w2 * c.inverse_w;
				float sum = l0 + l1 + l2;

				if ( sum <= 0.0f )
					continue;

				l0 /= sum;
				l1 /= sum;
				l2 /= sum;

				float values [ scene_vertex_floats ];

				for ( int32_t k = 0; k < scene_vertex_floats; k++ )
					values [ k ] = va [ k ] * l0 + vb [ k ] * l1 + vc [ k ] * l2;

				float shaded [ 3 ];
				float tint [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

				if ( tinted ) {

					const float* ta = tint_of ( ia );
					const float* tb = tint_of ( ib );
					const float* tc = tint_of ( ic );

					for ( int32_t k = 0; k < 4; k++ )
						tint [ k ] = ta [ k ] * l0 + tb [ k ] * l1 + tc [ k ] * l2;

				}

				shade_scene_pixel ( store, frame, material, values, values + 3, values + 6, front, tangent, bitangent, shaded, tinted ? tint : nullptr );
				target [ 0 ] = static_cast < uint8_t > ( math::saturate ( shaded [ 2 ] ) * 255.0f + 0.5f );
				target [ 1 ] = static_cast < uint8_t > ( math::saturate ( shaded [ 1 ] ) * 255.0f + 0.5f );
				target [ 2 ] = static_cast < uint8_t > ( math::saturate ( shaded [ 0 ] ) * 255.0f + 0.5f );
				target [ 3 ] = 255;

			}

		}

	}

}

void render::raster_scene_line ( scene_store& store, const scene_frame& frame, const float* a, const float* b, const float* tint, bool depth_tested ) {

	float ca [ 4 ];
	float cb [ 4 ];

	project_scene_vertex ( frame.matrix, a, ca );
	project_scene_vertex ( frame.matrix, b, cb );

	if ( ca [ 3 ] <= scene_near_clip && cb [ 3 ] <= scene_near_clip )
		return;

	if ( ca [ 3 ] <= scene_near_clip || cb [ 3 ] <= scene_near_clip ) {

		float* behind = ca [ 3 ] <= scene_near_clip ? ca : cb;
		const float* ahead = ca [ 3 ] <= scene_near_clip ? cb : ca;
		float t = ( ahead [ 3 ] - scene_near_clip * 2.0f ) / ( ahead [ 3 ] - behind [ 3 ] );

		for ( int32_t k = 0; k < 4; k++ )
			behind [ k ] = ahead [ k ] + ( behind [ k ] - ahead [ k ] ) * t;

	}

	float ax = ( ca [ 0 ] / ca [ 3 ] * 0.5f + 0.5f ) * static_cast < float > ( store.width );
	float ay = ( -ca [ 1 ] / ca [ 3 ] * 0.5f + 0.5f ) * static_cast < float > ( store.height );
	float bx = ( cb [ 0 ] / cb [ 3 ] * 0.5f + 0.5f ) * static_cast < float > ( store.width );
	float by = ( -cb [ 1 ] / cb [ 3 ] * 0.5f + 0.5f ) * static_cast < float > ( store.height );
	float az = ca [ 2 ] / ca [ 3 ];
	float bz = cb [ 2 ] / cb [ 3 ];
	float steps = base::max ( math::abs ( bx - ax ), math::abs ( by - ay ) );
	int32_t count = static_cast < int32_t > ( base::min ( math::ceil ( steps ), 16384.0f ) );
	uint8_t color [ 3 ] = { static_cast < uint8_t > ( math::saturate ( tint [ 2 ] ) * 255.0f + 0.5f ), static_cast < uint8_t > ( math::saturate ( tint [ 1 ] ) * 255.0f + 0.5f ), static_cast < uint8_t > ( math::saturate ( tint [ 0 ] ) * 255.0f + 0.5f ) };

	for ( int32_t i = 0; i <= count; i++ ) {

		float t = count > 0 ? static_cast < float > ( i ) / static_cast < float > ( count ) : 0.0f;
		int32_t x = static_cast < int32_t > ( math::floor ( ax + ( bx - ax ) * t ) );
		int32_t y = static_cast < int32_t > ( math::floor ( ay + ( by - ay ) * t ) );
		float z = az + ( bz - az ) * t;

		if ( x < 0 || y < 0 || x >= store.width || y >= store.height )
			continue;

		size_t pixel = static_cast < size_t > ( y ) * static_cast < size_t > ( store.width ) + static_cast < size_t > ( x );

		if ( depth_tested && z > store.depth [ pixel ] + 1e-4f )
			continue;

		uint8_t* target = store.bgra.data ( ) + pixel * 4;

		target [ 0 ] = color [ 0 ];
		target [ 1 ] = color [ 1 ];
		target [ 2 ] = color [ 2 ];
		target [ 3 ] = 255;

	}

}

bool render::render_software_scene ( scene_store& store, const float* matrix, const float* light, const float* eye, int32_t width, int32_t height, color background ) {

	if ( width <= 0 || height <= 0 || !matrix )
		return false;

	store.width = width;
	store.height = height;
	store.bgra.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );
	store.depth.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) );

	uint8_t clear [ 4 ] = { static_cast < uint8_t > ( math::saturate ( background.b ) * 255.0f + 0.5f ), static_cast < uint8_t > ( math::saturate ( background.g ) * 255.0f + 0.5f ), static_cast < uint8_t > ( math::saturate ( background.r ) * 255.0f + 0.5f ), 255 };

	for ( int32_t i = 0; i < width * height; i++ ) {

		for ( int32_t k = 0; k < 4; k++ )
			store.bgra [ static_cast < size_t > ( i ) * 4 + k ] = clear [ k ];

		store.depth [ static_cast < size_t > ( i ) ] = 1.0f;

	}

	paint_scene_sky ( store, matrix );

	scene_frame frame;

	frame.matrix = matrix;
	frame.background = background;

	for ( int32_t k = 0; k < 3; k++ ) {

		frame.light [ k ] = light [ k ];
		frame.eye [ k ] = eye [ k ];

	}

	bool wire = store.mode == static_cast < int32_t > ( scene_view::WIREFRAME );
	int32_t under = 0;

	while ( under + 1 < store.lines.count ( ) / scene_vertex_floats && store.lines [ static_cast < size_t > ( under ) * scene_vertex_floats + 6 ] > 0.5f ) {

		const float* a = store.lines.data ( ) + static_cast < size_t > ( under ) * scene_vertex_floats;

		raster_scene_line ( store, frame, a, a + scene_vertex_floats, a + 3, false );
		under += 2;

	}

	if ( store.mesh_shown && store.vertices.count ( ) >= scene_vertex_floats && store.indices.count ( ) >= 3 ) {

		prepare_scene_triangles ( store, matrix );

		if ( wire ) {

			int32_t vertex_count = store.vertices.count ( ) / scene_vertex_floats;

			for ( int32_t t = 0; t < store.triangle_material.count ( ); t++ ) {

				const float* corners [ 3 ];

				for ( int32_t k = 0; k < 3; k++ ) {

					uint32_t index = store.triangles [ static_cast < size_t > ( t ) * 3 + k ];

					corners [ k ] = index < static_cast < uint32_t > ( vertex_count ) ? store.vertices.data ( ) + static_cast < size_t > ( index ) * scene_vertex_floats : store.extra.data ( ) + static_cast < size_t > ( index - static_cast < uint32_t > ( vertex_count ) ) * scene_vertex_floats;

				}

				float shaded [ 3 ];
				float tangent [ 3 ] = { 1.0f, 0.0f, 0.0f };
				float bitangent [ 3 ] = { 0.0f, 1.0f, 0.0f };

				shade_scene_pixel ( store, frame, store.triangle_material [ static_cast < size_t > ( t ) ], corners [ 0 ], corners [ 0 ] + 3, corners [ 0 ] + 6, true, tangent, bitangent, shaded );

				for ( int32_t k = 0; k < 3; k++ )
					raster_scene_line ( store, frame, corners [ k ], corners [ ( k + 1 ) % 3 ], shaded, false );

			}

		} else {

			int32_t bands = ( height + scene_band_rows - 1 ) / scene_band_rows;
			auto band = [ & ] ( int32_t begin, int32_t end ) {

				for ( int32_t b = begin; b < end; b++ )
					raster_scene_band ( store, frame, b * scene_band_rows, base::min ( ( b + 1 ) * scene_band_rows, height ) );

			};

			platform::parallel_for ( bands, 1, band );

		}

	}

	for ( int32_t i = under; i + 1 < store.lines.count ( ) / scene_vertex_floats; i += 2 ) {

		const float* a = store.lines.data ( ) + static_cast < size_t > ( i ) * scene_vertex_floats;
		const float* b = a + scene_vertex_floats;

		raster_scene_line ( store, frame, a, b, a + 3, false );

	}

	return true;

}