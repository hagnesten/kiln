#include "render/trace/shade/shade.h"
#include "render/trace/volume/volume.h"
#include "render/trace/light_paths/light_paths.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool render::surface_at ( const trace_scene& scene, const trace_settings& settings, const trace_ray& ray, trace_surface& out ) {

	trace_ray walk = ray;

	for ( int32_t pass = 0; pass < 8; pass++ ) {

		trace_hit hit;
		bool found = trace_closest ( scene, walk, hit );
		float floor_distance = trace_far;

		if ( settings.ground && walk.direction [ 2 ] < -1e-6f ) {

			float t = ( settings.ground_height - walk.origin [ 2 ] ) / walk.direction [ 2 ];

			if ( t > 1e-4f && t < walk.limit )
				floor_distance = t;

		}

		if ( !found && floor_distance == trace_far )
			return false;

		out = trace_surface ( );

		if ( !found || floor_distance < hit.distance ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				out.point [ k ] = walk.origin [ k ] + walk.direction [ k ] * floor_distance;
				out.albedo [ k ] = settings.ground_color [ k ];

			}

			float dx = out.point [ 0 ] - settings.ground_center [ 0 ];
			float dy = out.point [ 1 ] - settings.ground_center [ 1 ];

			out.point [ 2 ] = settings.ground_height;
			out.normal [ 2 ] = 1.0f;
			out.geometric [ 2 ] = 1.0f;
			out.roughness = settings.ground_roughness;
			out.floor = true;
			out.material = -2;
			out.fade = math::smoothstep ( settings.ground_radius * 0.2f, settings.ground_radius, math::sqrt ( dx * dx + dy * dy ) );

			return out.fade < 0.999f;

		}

		int32_t t = hit.triangle;
		uint32_t corner [ 3 ] = { scene.indices [ static_cast < size_t > ( t * 3 ) ], scene.indices [ static_cast < size_t > ( t * 3 + 1 ) ], scene.indices [ static_cast < size_t > ( t * 3 + 2 ) ] };
		float w [ 3 ] = { 1.0f - hit.u - hit.v, hit.u, hit.v };
		const float* p0 = scene.positions.data ( ) + static_cast < size_t > ( corner [ 0 ] ) * 3;
		const float* p1 = scene.positions.data ( ) + static_cast < size_t > ( corner [ 1 ] ) * 3;
		const float* p2 = scene.positions.data ( ) + static_cast < size_t > ( corner [ 2 ] ) * 3;
		math::vec3 geometric = math::normalize ( math::cross ( math::vec3 ( p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] ), math::vec3 ( p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] ) ) );
		math::vec3 direction ( walk.direction [ 0 ], walk.direction [ 1 ], walk.direction [ 2 ] );
		math::vec3 shading ( 0.0f, 0.0f, 0.0f );
		float uv [ 2 ] = { };

		for ( int32_t c = 0; c < 3; c++ ) {

			if ( !scene.normals.empty ( ) ) {

				const float* n = scene.normals.data ( ) + static_cast < size_t > ( corner [ c ] ) * 3;

				shading = shading + math::vec3 ( n [ 0 ], n [ 1 ], n [ 2 ] ) * w [ c ];

			}

			if ( !scene.uvs.empty ( ) ) {

				uv [ 0 ] += scene.uvs [ static_cast < size_t > ( corner [ c ] ) * 2 ] * w [ c ];
				uv [ 1 ] += scene.uvs [ static_cast < size_t > ( corner [ c ] ) * 2 + 1 ] * w [ c ];

			}

		}

		shading = math::normalize ( shading );

		bool inside = math::dot ( geometric, direction ) > 0.0f;

		if ( inside )
			geometric = geometric * -1.0f;

		if ( math::dot ( shading, shading ) < 0.5f )
			shading = geometric;
		else if ( math::dot ( shading, geometric ) < 0.0f )
			shading = shading * -1.0f;

		int32_t material_index = t < scene.triangle_materials.count ( ) ? scene.triangle_materials [ static_cast < size_t > ( t ) ] : -1;

		out.material = material_index;
		trace_material fallback;
		const trace_material& material = material_index >= 0 && material_index < scene.materials.count ( ) ? scene.materials [ static_cast < size_t > ( material_index ) ] : fallback;

		out.holdout = material.holdout;
		out.catcher = material.catcher;
		float texel [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

		if ( material.texture >= 0 && material.texture < scene.textures.count ( ) )
			sample_trace_texture ( scene.textures [ static_cast < size_t > ( material.texture ) ], uv [ 0 ], uv [ 1 ], texel );

		if ( material.cutout && texel [ 3 ] < 0.35f ) {

			for ( int32_t k = 0; k < 3; k++ )
				walk.origin [ k ] += walk.direction [ k ] * ( hit.distance + 1e-3f );

			walk.limit -= hit.distance + 1e-3f;

			continue;

		}

		if ( material.normal >= 0 && material.normal < scene.textures.count ( ) && !scene.uvs.empty ( ) ) {

			float encoded [ 4 ];
			float local [ 3 ];
			const float* uv0 = scene.uvs.data ( ) + static_cast < size_t > ( corner [ 0 ] ) * 2;
			const float* uv1 = scene.uvs.data ( ) + static_cast < size_t > ( corner [ 1 ] ) * 2;
			const float* uv2 = scene.uvs.data ( ) + static_cast < size_t > ( corner [ 2 ] ) * 2;
			math::vec3 dp1 ( p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] );
			math::vec3 dp2 ( p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] );
			float du1 = uv1 [ 0 ] - uv0 [ 0 ];
			float dv1 = uv1 [ 1 ] - uv0 [ 1 ];
			float du2 = uv2 [ 0 ] - uv0 [ 0 ];
			float dv2 = uv2 [ 1 ] - uv0 [ 1 ];
			math::vec3 dp2perp = math::cross ( dp2, shading );
			math::vec3 dp1perp = math::cross ( shading, dp1 );
			math::vec3 tangent = dp2perp * du1 + dp1perp * du2;
			math::vec3 bitangent = dp2perp * dv1 + dp1perp * dv2;
			float scale = math::dot ( tangent, tangent ) > math::dot ( bitangent, bitangent ) ? math::dot ( tangent, tangent ) : math::dot ( bitangent, bitangent );

			sample_trace_texture ( scene.textures [ static_cast < size_t > ( material.normal ) ], uv [ 0 ], uv [ 1 ], encoded );
			decode_trace_normal ( encoded, material.normal_mode, local );

			if ( scale > 1e-20f ) {

				float inverse = 1.0f / math::sqrt ( scale );
				math::vec3 bent = math::normalize ( tangent * ( inverse * local [ 0 ] ) - bitangent * ( inverse * local [ 1 ] ) + shading * local [ 2 ] );

				if ( math::dot ( bent, geometric ) > 0.05f )
					shading = bent;

			}

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			out.point [ k ] = walk.origin [ k ] + walk.direction [ k ] * hit.distance;
			out.albedo [ k ] = material.color [ k ] * texel [ k ];
			out.emission [ k ] = material.emission [ k ];

		}

		out.normal [ 0 ] = shading.x;
		out.normal [ 1 ] = shading.y;
		out.normal [ 2 ] = shading.z;
		out.geometric [ 0 ] = geometric.x;
		out.geometric [ 1 ] = geometric.y;
		out.geometric [ 2 ] = geometric.z;
		out.roughness = material.roughness;
		out.metallic = material.metallic;
		out.sheen = material.sheen;
		out.inside = inside;
		out.transmission = material.transmission;
		out.ior = material.ior;
		out.clearcoat = material.clearcoat;
		out.clearcoat_roughness = material.clearcoat_roughness;
		out.anisotropy = material.anisotropy;
		out.subsurface = material.subsurface;
		out.subsurface_radius = material.subsurface_radius;
		out.priority = material.priority;

		for ( int32_t k = 0; k < 3; k++ ) {

			out.subsurface_color [ k ] = material.subsurface_color [ k ];
			out.volume_color [ k ] = material.volume_color [ k ];
			out.subsurface_scale [ k ] = base::max ( material.subsurface_scale [ k ], 0.0f );

		}

		out.volume_density = material.volume_density;

		if ( material.shader >= 0 && material.shader < scene.shaders.count ( ) ) {

			assets::shader_point point;
			assets::shader_result result;

			for ( int32_t k = 0; k < 3; k++ ) {

				point.position [ k ] = out.point [ k ];
				point.normal [ k ] = out.normal [ k ];
				point.view [ k ] = walk.direction [ k ];

			}

			point.uv [ 0 ] = uv [ 0 ];
			point.uv [ 1 ] = uv [ 1 ];

			if ( assets::shader_run ( scene.shaders [ static_cast < size_t > ( material.shader ) ], point, result ) ) {

				for ( int32_t k = 0; k < 3; k++ ) {

					if ( result.has [ 0 ] )
						out.albedo [ k ] = result.color [ k ] * texel [ k ];

					if ( result.has [ 3 ] )
						out.emission [ k ] = result.emission [ k ];

				}

				if ( result.has [ 1 ] )
					out.roughness = result.roughness;

				if ( result.has [ 2 ] )
					out.metallic = result.metallic;

				if ( result.has [ assets::shader_output_normal ] && result.normal [ 0 ] * out.geometric [ 0 ] + result.normal [ 1 ] * out.geometric [ 1 ] + result.normal [ 2 ] * out.geometric [ 2 ] > 0.05f )
					for ( int32_t k = 0; k < 3; k++ )
						out.normal [ k ] = result.normal [ k ];

			}

		}

		return true;

	}

	return false;

}

void render::environment ( const trace_settings& settings, const float* direction, float* out ) {

	if ( settings.sky_image && settings.sky_image->width > 0 ) {

		assets::hdr_sample ( *settings.sky_image, direction, settings.sky_turn, out );

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] *= settings.sky_strength;

		return;

	}

	float t = math::saturate ( direction [ 2 ] * 0.5f + 0.5f );

	t = t * t;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = settings.sky_horizon [ k ] + ( settings.sky_top [ k ] - settings.sky_horizon [ k ] ) * t;

}

float render::lobe_luminance ( const float* c ) {

	return c [ 0 ] * 0.2126f + c [ 1 ] * 0.7152f + c [ 2 ] * 0.0722f;

}

void render::bsdf_frame ( const float* n, float* tangent, float* bitangent ) {

	math::vec3 normal ( n [ 0 ], n [ 1 ], n [ 2 ] );
	math::vec3 helper = math::abs ( normal.z ) < 0.999f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
	math::vec3 t = math::normalize ( math::cross ( helper, normal ) );
	math::vec3 b = math::cross ( normal, t );

	tangent [ 0 ] = t.x;
	tangent [ 1 ] = t.y;
	tangent [ 2 ] = t.z;
	bitangent [ 0 ] = b.x;
	bitangent [ 1 ] = b.y;
	bitangent [ 2 ] = b.z;

}

float render::ggx_d ( const float* h, float ax, float ay ) {

	if ( h [ 2 ] <= 0.0f )
		return 0.0f;

	float x = h [ 0 ] / ax;
	float y = h [ 1 ] / ay;
	float e = x * x + y * y + h [ 2 ] * h [ 2 ];

	return 1.0f / ( 3.14159265f * ax * ay * e * e );

}

float render::ggx_lambda ( const float* w, float ax, float ay ) {

	float z2 = w [ 2 ] * w [ 2 ];

	if ( z2 <= 1e-12f )
		return 1e6f;

	float tan2 = ( ax * ax * w [ 0 ] * w [ 0 ] + ay * ay * w [ 1 ] * w [ 1 ] ) / z2;

	return ( -1.0f + math::sqrt ( 1.0f + tan2 ) ) * 0.5f;

}

void render::ggx_sample ( const float* wo, float ax, float ay, float u1, float u2, float* m ) {

	math::vec3 vh = math::normalize ( math::vec3 ( ax * wo [ 0 ], ay * wo [ 1 ], base::max ( wo [ 2 ], 1e-4f ) ) );
	float length_squared = vh.x * vh.x + vh.y * vh.y;
	math::vec3 t1 = length_squared > 1e-12f ? math::vec3 ( -vh.y, vh.x, 0.0f ) * ( 1.0f / math::sqrt ( length_squared ) ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
	math::vec3 t2 = math::cross ( vh, t1 );
	float r = math::sqrt ( u1 );
	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( 6.2831853f * u2, sine, cosine );

	float p1 = r * cosine;
	float p2 = r * sine;
	float s = 0.5f * ( 1.0f + vh.z );

	p2 = ( 1.0f - s ) * math::sqrt ( base::max ( 1.0f - p1 * p1, 0.0f ) ) + s * p2;

	math::vec3 nh = t1 * p1 + t2 * p2 + vh * math::sqrt ( base::max ( 1.0f - p1 * p1 - p2 * p2, 0.0f ) );
	math::vec3 ne = math::normalize ( math::vec3 ( ax * nh.x, ay * nh.y, base::max ( nh.z, 1e-6f ) ) );

	m [ 0 ] = ne.x;
	m [ 1 ] = ne.y;
	m [ 2 ] = ne.z;

}

void render::bsdf_lobes ( const trace_surface& surface, float cos_o, float& spec, float& coat ) {

	float edge = math::pow ( 1.0f - cos_o, 5.0f );
	float f0 [ 3 ];
	float diffuse [ 3 ];
	float keep = 1.0f - surface.transmission * ( 1.0f - surface.metallic );

	for ( int32_t k = 0; k < 3; k++ ) {

		f0 [ k ] = 0.04f + ( surface.albedo [ k ] - 0.04f ) * surface.metallic;
		f0 [ k ] = f0 [ k ] + ( 1.0f - f0 [ k ] ) * edge;
		diffuse [ k ] = surface.albedo [ k ] * ( 1.0f - surface.metallic ) * keep;

	}

	float spec_weight = base::max ( lobe_luminance ( f0 ), 0.05f );
	float coat_weight = surface.clearcoat > 0.0f ? base::max ( surface.clearcoat * ( 0.04f + 0.96f * edge ), 0.05f ) : 0.0f;
	float diffuse_weight = lobe_luminance ( diffuse );
	float total = spec_weight + coat_weight + diffuse_weight;

	spec = spec_weight / total;
	coat = coat_weight / total;

	if ( diffuse_weight > 0.0f && 1.0f - spec - coat < 0.1f ) {

		float squeeze = 0.9f / base::max ( spec + coat, 1e-6f );

		spec *= squeeze;
		coat *= squeeze;

	}

}

void render::evaluate_bsdf ( const trace_surface& surface, const float* wo, const float* wi, float* value, float& pdf ) {

	for ( int32_t k = 0; k < 3; k++ )
		value [ k ] = 0.0f;

	pdf = 0.0f;

	const float* n = surface.normal;
	float cos_i = n [ 0 ] * wi [ 0 ] + n [ 1 ] * wi [ 1 ] + n [ 2 ] * wi [ 2 ];
	float cos_o = base::max ( n [ 0 ] * wo [ 0 ] + n [ 1 ] * wo [ 1 ] + n [ 2 ] * wo [ 2 ], 1e-4f );
	float geometric_i = surface.geometric [ 0 ] * wi [ 0 ] + surface.geometric [ 1 ] * wi [ 1 ] + surface.geometric [ 2 ] * wi [ 2 ];

	if ( cos_i <= 0.0f || geometric_i <= 0.0f )
		return;

	float t [ 3 ];
	float b [ 3 ];

	bsdf_frame ( n, t, b );

	float o_local [ 3 ] = { wo [ 0 ] * t [ 0 ] + wo [ 1 ] * t [ 1 ] + wo [ 2 ] * t [ 2 ], wo [ 0 ] * b [ 0 ] + wo [ 1 ] * b [ 1 ] + wo [ 2 ] * b [ 2 ], cos_o };
	float i_local [ 3 ] = { wi [ 0 ] * t [ 0 ] + wi [ 1 ] * t [ 1 ] + wi [ 2 ] * t [ 2 ], wi [ 0 ] * b [ 0 ] + wi [ 1 ] * b [ 1 ] + wi [ 2 ] * b [ 2 ], cos_i };
	math::vec3 half = math::normalize ( math::vec3 ( o_local [ 0 ] + i_local [ 0 ], o_local [ 1 ] + i_local [ 1 ], o_local [ 2 ] + i_local [ 2 ] ) );
	float h [ 3 ] = { half.x, half.y, half.z };
	float alpha = base::max ( surface.roughness * surface.roughness, 0.002f );
	float aniso = base::clamp ( surface.anisotropy, -0.95f, 0.95f );
	float ax = base::max ( alpha * ( 1.0f + aniso ), 0.002f );
	float ay = base::max ( alpha * ( 1.0f - aniso ), 0.002f );
	float d = ggx_d ( h, ax, ay );
	float lambda_o = ggx_lambda ( o_local, ax, ay );
	float g = 1.0f / ( 1.0f + lambda_o + ggx_lambda ( i_local, ax, ay ) );
	float g1 = 1.0f / ( 1.0f + lambda_o );
	float cos_d = math::saturate ( h [ 0 ] * i_local [ 0 ] + h [ 1 ] * i_local [ 1 ] + h [ 2 ] * i_local [ 2 ] );
	float schlick = math::pow ( 1.0f - cos_d, 5.0f );
	float alpha_coat = base::max ( surface.clearcoat_roughness * surface.clearcoat_roughness, 0.002f );
	float d_coat = surface.clearcoat > 0.0f ? ggx_d ( h, alpha_coat, alpha_coat ) : 0.0f;
	float lambda_coat = ggx_lambda ( o_local, alpha_coat, alpha_coat );
	float g_coat = 1.0f / ( 1.0f + lambda_coat + ggx_lambda ( i_local, alpha_coat, alpha_coat ) );
	float g1_coat = 1.0f / ( 1.0f + lambda_coat );
	float fresnel_coat = 0.04f + 0.96f * schlick;
	float coat = surface.clearcoat * d_coat * g_coat * fresnel_coat / ( 4.0f * cos_o * cos_i );
	float under = 1.0f - surface.clearcoat * fresnel_coat;
	float keep = 1.0f - surface.transmission * ( 1.0f - surface.metallic );
	float wrap = surface.subsurface * 0.5f;
	float diffuse_cos = ( cos_i + wrap ) / ( 1.0f + wrap );
	float luminance = base::max ( lobe_luminance ( surface.albedo ), 1e-4f );

	for ( int32_t k = 0; k < 3; k++ ) {

		float f0 = 0.04f + ( surface.albedo [ k ] - 0.04f ) * surface.metallic;
		float fresnel = f0 + ( 1.0f - f0 ) * schlick;
		float base_color = surface.albedo [ k ] + ( surface.subsurface_color [ k ] * luminance - surface.albedo [ k ] ) * surface.subsurface * 0.5f;
		float diffuse = base_color * ( 1.0f - surface.metallic ) * keep;
		float tint = 0.5f + 0.5f * surface.albedo [ k ] / luminance;
		float specular = d * g * fresnel / ( 4.0f * cos_o * cos_i );
		float lambert = diffuse * ( 1.0f - fresnel ) / 3.14159265f;
		float sheen = surface.sheen * tint * schlick * ( 1.0f - surface.metallic ) * 0.25f;

		value [ k ] = ( ( specular * keep + sheen ) * cos_i + lambert * diffuse_cos ) * under + coat * cos_i;

	}

	float p_spec = 0.0f;
	float p_coat = 0.0f;

	bsdf_lobes ( surface, cos_o, p_spec, p_coat );

	float pdf_spec = d * g1 / ( 4.0f * cos_o );
	float pdf_coat = d_coat * g1_coat / ( 4.0f * cos_o );
	float pdf_diffuse = cos_i / 3.14159265f;

	pdf = p_spec * pdf_spec + p_coat * pdf_coat + ( 1.0f - p_spec - p_coat ) * pdf_diffuse;

}

bool render::sample_bsdf ( const trace_surface& surface, const float* wo, base::random& random, float* wi, float* weight ) {

	math::vec3 n ( surface.normal [ 0 ], surface.normal [ 1 ], surface.normal [ 2 ] );
	float t [ 3 ];
	float b [ 3 ];

	bsdf_frame ( surface.normal, t, b );

	math::vec3 tangent ( t [ 0 ], t [ 1 ], t [ 2 ] );
	math::vec3 bitangent ( b [ 0 ], b [ 1 ], b [ 2 ] );
	math::vec3 out ( wo [ 0 ], wo [ 1 ], wo [ 2 ] );
	float cos_o = base::max ( math::dot ( n, out ), 1e-4f );
	float o_local [ 3 ] = { math::dot ( out, tangent ), math::dot ( out, bitangent ), cos_o };
	float alpha = base::max ( surface.roughness * surface.roughness, 0.002f );
	float aniso = base::clamp ( surface.anisotropy, -0.95f, 0.95f );
	float ax = base::max ( alpha * ( 1.0f + aniso ), 0.002f );
	float ay = base::max ( alpha * ( 1.0f - aniso ), 0.002f );
	float glass = surface.transmission * ( 1.0f - surface.metallic );
	math::vec3 direction;

	if ( glass > 0.0f && random.unit ( ) < glass ) {

		float m_local [ 3 ];

		ggx_sample ( o_local, ax, ay, random.unit ( ), random.unit ( ), m_local );

		math::vec3 m = tangent * m_local [ 0 ] + bitangent * m_local [ 1 ] + n * m_local [ 2 ];
		float cos_om = math::dot ( out, m );

		if ( cos_om <= 0.0f )
			return false;

		float outer = base::max ( surface.ior_other, 1e-3f );
		float relative = surface.ior / outer;
		float eta = surface.inside ? relative : 1.0f / base::max ( relative, 1e-3f );
		float f0 = ( relative - 1.0f ) / ( relative + 1.0f );
		float k = 1.0f - eta * eta * ( 1.0f - cos_om * cos_om );
		float cos_fresnel = eta > 1.0f && k > 0.0f ? math::sqrt ( k ) : cos_om;
		float fresnel = k <= 0.0f ? 1.0f : f0 * f0 + ( 1.0f - f0 * f0 ) * math::pow ( 1.0f - cos_fresnel, 5.0f );

		if ( random.unit ( ) < fresnel ) {

			direction = m * ( 2.0f * cos_om ) - out;

			for ( int32_t c = 0; c < 3; c++ )
				weight [ c ] = 1.0f;

		} else {

			direction = out * -eta + m * ( eta * cos_om - math::sqrt ( k ) );

			for ( int32_t c = 0; c < 3; c++ )
				weight [ c ] = surface.albedo [ c ];

		}

		direction = math::normalize ( direction );
		wi [ 0 ] = direction.x;
		wi [ 1 ] = direction.y;
		wi [ 2 ] = direction.z;

		return true;

	}

	float p_spec = 0.0f;
	float p_coat = 0.0f;
	float pick = random.unit ( );
	float u1 = random.unit ( );
	float u2 = random.unit ( );

	bsdf_lobes ( surface, cos_o, p_spec, p_coat );

	if ( pick < p_spec + p_coat ) {

		float m_local [ 3 ];
		float alpha_coat = base::max ( surface.clearcoat_roughness * surface.clearcoat_roughness, 0.002f );

		if ( pick < p_spec )
			ggx_sample ( o_local, ax, ay, u1, u2, m_local );
		else
			ggx_sample ( o_local, alpha_coat, alpha_coat, u1, u2, m_local );

		math::vec3 m = tangent * m_local [ 0 ] + bitangent * m_local [ 1 ] + n * m_local [ 2 ];

		direction = m * ( 2.0f * math::dot ( out, m ) ) - out;

	} else {

		float r = math::sqrt ( u1 );
		float sine = 0.0f;
		float cosine = 1.0f;

		math::sin_cos ( 6.2831853f * u2, sine, cosine );
		direction = tangent * ( r * cosine ) + bitangent * ( r * sine ) + n * math::sqrt ( base::max ( 1.0f - u1, 0.0f ) );

	}

	direction = math::normalize ( direction );
	wi [ 0 ] = direction.x;
	wi [ 1 ] = direction.y;
	wi [ 2 ] = direction.z;

	float value [ 3 ];
	float pdf = 0.0f;

	evaluate_bsdf ( surface, wo, wi, value, pdf );

	if ( pdf <= 1e-8f )
		return false;

	float rest = base::max ( 1.0f - glass, 1e-4f );

	for ( int32_t k = 0; k < 3; k++ )
		weight [ k ] = value [ k ] / pdf / rest;

	return true;

}

void render::direct_light ( const trace_scene& scene, const trace_surface& surface, const float* wo, base::random& random, float* out ) {

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = 0.0f;

	for ( const trace_light& light : scene.lights ) {

		float wi [ 3 ];
		float distance = 0.0f;
		float incoming [ 3 ];

		if ( !light_reaches ( scene, light, surface.material ) || !light_sample ( light, surface.point, random, wi, distance, incoming ) )
			continue;

		float value [ 3 ];
		float pdf = 0.0f;

		evaluate_bsdf ( surface, wo, wi, value, pdf );

		if ( value [ 0 ] + value [ 1 ] + value [ 2 ] <= 0.0f )
			continue;

		trace_ray shadow;

		for ( int32_t k = 0; k < 3; k++ ) {

			shadow.origin [ k ] = surface.point [ k ] + surface.geometric [ k ] * trace_offset;
			shadow.direction [ k ] = wi [ k ];

		}

		shadow.limit = distance - trace_offset * 2.0f;
		prepare_ray ( shadow );

		if ( trace_any ( scene, shadow ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] += incoming [ k ] * value [ k ];

	}

}

bool render::light_sample ( const trace_light& light, const float* point, base::random& random, float* wi, float& distance, float* incoming ) {

	math::vec3 from ( point [ 0 ], point [ 1 ], point [ 2 ] );
	math::vec3 aim ( light.direction [ 0 ], light.direction [ 1 ], light.direction [ 2 ] );

	if ( light.kind == light_kind::SUN ) {

		math::vec3 toward = math::normalize ( aim * -1.0f );

		if ( light.radius > 0.0f ) {

			math::vec3 helper = math::abs ( toward.z ) < 0.9f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
			math::vec3 side = math::normalize ( math::cross ( toward, helper ) );
			math::vec3 up = math::cross ( side, toward );
			float spread = light.radius * math::sqrt ( random.unit ( ) );
			float sine = 0.0f;
			float cosine = 1.0f;

			math::sin_cos ( 6.28318531f * random.unit ( ), sine, cosine );
			toward = math::normalize ( toward + side * ( cosine * spread ) + up * ( sine * spread ) );

		}

		wi [ 0 ] = toward.x;
		wi [ 1 ] = toward.y;
		wi [ 2 ] = toward.z;
		distance = trace_far;

		for ( int32_t k = 0; k < 3; k++ )
			incoming [ k ] = light.radiance [ k ];

		return true;

	}

	math::vec3 target;
	float scale = 1.0f;

	if ( light.kind == light_kind::AREA || light.kind == light_kind::DISK ) {

		math::vec3 facing;
		float area = 0.0f;

		if ( light.kind == light_kind::AREA ) {

			float a = random.unit ( );
			float b = random.unit ( );
			math::vec3 across = math::cross ( math::vec3 ( light.edge_u [ 0 ], light.edge_u [ 1 ], light.edge_u [ 2 ] ), math::vec3 ( light.edge_v [ 0 ], light.edge_v [ 1 ], light.edge_v [ 2 ] ) );

			area = math::sqrt ( math::dot ( across, across ) );

			if ( area <= 0.0f )
				return false;

			facing = across * ( 1.0f / area );
			target = math::vec3 ( light.corner [ 0 ] + light.edge_u [ 0 ] * a + light.edge_v [ 0 ] * b, light.corner [ 1 ] + light.edge_u [ 1 ] * a + light.edge_v [ 1 ] * b, light.corner [ 2 ] + light.edge_u [ 2 ] * a + light.edge_v [ 2 ] * b );

		} else {

			facing = math::normalize ( aim );

			math::vec3 helper = math::abs ( facing.z ) < 0.9f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
			math::vec3 side = math::normalize ( math::cross ( facing, helper ) );
			math::vec3 up = math::cross ( side, facing );
			float r = light.radius * math::sqrt ( random.unit ( ) );
			float sine = 0.0f;
			float cosine = 1.0f;

			math::sin_cos ( 6.28318531f * random.unit ( ), sine, cosine );
			target = math::vec3 ( light.position [ 0 ], light.position [ 1 ], light.position [ 2 ] ) + side * ( cosine * r ) + up * ( sine * r );
			area = 3.14159265f * light.radius * light.radius;

			if ( area <= 0.0f )
				return false;

		}

		math::vec3 toward = target - from;
		float distance_squared = math::dot ( toward, toward );

		distance = math::sqrt ( distance_squared );

		if ( distance < 1e-4f )
			return false;

		toward = toward * ( 1.0f / distance );

		float cos_light = -math::dot ( facing, toward );

		if ( cos_light <= 0.0f )
			return false;

		wi [ 0 ] = toward.x;
		wi [ 1 ] = toward.y;
		wi [ 2 ] = toward.z;
		scale = cos_light * area / distance_squared;

		for ( int32_t k = 0; k < 3; k++ )
			incoming [ k ] = light.radiance [ k ] * scale;

		return true;

	}

	math::vec3 jitter ( 0.0f, 0.0f, 0.0f );

	if ( light.radius > 0.0f ) {

		for ( int32_t tries = 0; tries < 8; tries++ ) {

			jitter = math::vec3 ( random.unit ( ) * 2.0f - 1.0f, random.unit ( ) * 2.0f - 1.0f, random.unit ( ) * 2.0f - 1.0f );

			if ( math::dot ( jitter, jitter ) <= 1.0f )
				break;

		}

		jitter = jitter * light.radius;

	}

	target = math::vec3 ( light.position [ 0 ], light.position [ 1 ], light.position [ 2 ] ) + jitter;

	math::vec3 toward = target - from;
	float distance_squared = math::dot ( toward, toward );

	distance = math::sqrt ( distance_squared );

	if ( distance < 1e-4f )
		return false;

	toward = toward * ( 1.0f / distance );
	scale = 1.0f / distance_squared;

	if ( light.kind == light_kind::SPOT ) {

		float along = -math::dot ( toward, math::normalize ( aim ) );
		float outer = math::cos ( light.cone * 0.5f );
		float inner = math::cos ( light.cone * 0.5f * ( 1.0f - base::clamp ( light.blend, 0.0f, 1.0f ) ) );
		float t = inner > outer ? base::clamp ( ( along - outer ) / ( inner - outer ), 0.0f, 1.0f ) : ( along >= outer ? 1.0f : 0.0f );

		scale *= t * t * ( 3.0f - 2.0f * t );

		if ( scale <= 0.0f )
			return false;

	}

	wi [ 0 ] = toward.x;
	wi [ 1 ] = toward.y;
	wi [ 2 ] = toward.z;

	for ( int32_t k = 0; k < 3; k++ )
		incoming [ k ] = light.radiance [ k ] * scale;

	return true;

}

bool render::fog_scatter ( const trace_scene& scene, const trace_settings& settings, const trace_ray& ray, float limit, base::random& random, float* throughput, float* radiance, trace_ray& next ) {

	if ( settings.fog_density <= 0.0f )
		return false;

	float travel = -math::log ( base::max ( 1.0f - random.unit ( ), 1e-7f ) ) / settings.fog_density;

	if ( travel >= limit )
		return false;

	float point [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		point [ k ] = ray.origin [ k ] + ray.direction [ k ] * travel;

	if ( point [ 2 ] > settings.fog_height )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		throughput [ k ] *= settings.fog_color [ k ];

	for ( const trace_light& light : scene.lights ) {

		float wi [ 3 ];
		float distance = 0.0f;
		float incoming [ 3 ];

		if ( !light_sample ( light, point, random, wi, distance, incoming ) )
			continue;

		trace_ray shadow;

		for ( int32_t k = 0; k < 3; k++ ) {

			shadow.origin [ k ] = point [ k ];
			shadow.direction [ k ] = wi [ k ];

		}

		shadow.limit = distance - trace_offset * 2.0f;
		prepare_ray ( shadow );

		if ( trace_any ( scene, shadow ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			radiance [ k ] += throughput [ k ] * incoming [ k ] * 0.0795774715f;

	}

	float z = random.unit ( ) * 2.0f - 1.0f;
	float r = math::sqrt ( base::max ( 1.0f - z * z, 0.0f ) );
	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( 6.28318531f * random.unit ( ), sine, cosine );
	next = trace_ray ( );

	for ( int32_t k = 0; k < 3; k++ )
		next.origin [ k ] = point [ k ];

	next.direction [ 0 ] = r * cosine;
	next.direction [ 1 ] = r * sine;
	next.direction [ 2 ] = z;
	prepare_ray ( next );

	return true;

}

void render::camera_ray ( const trace_camera& camera, const trace_settings& settings, float x, float y, base::random& random, trace_ray& ray ) {

	float time = camera.moving ? random.unit ( ) : 0.0f;
	math::vec3 eye ( camera.eye [ 0 ] + ( camera.eye_end [ 0 ] - camera.eye [ 0 ] ) * time, camera.eye [ 1 ] + ( camera.eye_end [ 1 ] - camera.eye [ 1 ] ) * time, camera.eye [ 2 ] + ( camera.eye_end [ 2 ] - camera.eye [ 2 ] ) * time );
	math::vec3 aim ( camera.target [ 0 ] + ( camera.target_end [ 0 ] - camera.target [ 0 ] ) * time, camera.target [ 1 ] + ( camera.target_end [ 1 ] - camera.target [ 1 ] ) * time, camera.target [ 2 ] + ( camera.target_end [ 2 ] - camera.target [ 2 ] ) * time );

	if ( !camera.moving )
		aim = math::vec3 ( camera.target [ 0 ], camera.target [ 1 ], camera.target [ 2 ] );

	math::vec3 forward = math::normalize ( aim - eye );
	math::vec3 right = math::normalize ( math::cross ( forward, math::vec3 ( camera.up [ 0 ], camera.up [ 1 ], camera.up [ 2 ] ) ) );
	math::vec3 up = math::cross ( right, forward );
	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( camera.field * 0.5f, sine, cosine );

	float half = sine / base::max ( cosine, 1e-4f );
	float aspect = static_cast < float > ( settings.width ) / static_cast < float > ( base::max ( settings.height, 1 ) );
	float px = ( 2.0f * x / static_cast < float > ( settings.width ) - 1.0f ) * half * aspect;
	float py = ( 1.0f - 2.0f * y / static_cast < float > ( settings.height ) ) * half;
	math::vec3 direction = math::normalize ( forward + right * px + up * py );
	math::vec3 origin = eye;

	if ( camera.aperture > 0.0f ) {

		math::vec3 to_aim = aim - eye;
		float focus = camera.focus > 0.0f ? camera.focus : math::sqrt ( math::dot ( to_aim, to_aim ) );
		float along = math::dot ( direction, forward );
		math::vec3 focal = eye + direction * ( focus / base::max ( along, 1e-4f ) );
		float radius = camera.aperture * math::sqrt ( random.unit ( ) );
		float sine = 0.0f;
		float cosine = 1.0f;

		math::sin_cos ( 6.28318531f * random.unit ( ), sine, cosine );
		origin = eye + right * ( cosine * radius ) + up * ( sine * radius );
		direction = math::normalize ( focal - origin );

	}

	ray = trace_ray ( );
	ray.origin [ 0 ] = origin.x;
	ray.origin [ 1 ] = origin.y;
	ray.origin [ 2 ] = origin.z;
	ray.direction [ 0 ] = direction.x;
	ray.direction [ 1 ] = direction.y;
	ray.direction [ 2 ] = direction.z;
	prepare_ray ( ray );

}

bool render::subsurface_walk ( const trace_scene& scene, const trace_settings& settings, base::random& random, trace_surface& surface, float* tint ) {

	trace_settings inner = settings;

	inner.ground = false;

	float tangent [ 3 ];
	float bitangent [ 3 ];
	float inward [ 3 ] = { -surface.geometric [ 0 ], -surface.geometric [ 1 ], -surface.geometric [ 2 ] };

	bsdf_frame ( inward, tangent, bitangent );

	float sine = 0.0f;
	float cosine = 1.0f;
	float spread = math::sqrt ( random.unit ( ) );
	float along = math::sqrt ( base::max ( 0.0f, 1.0f - spread * spread ) );

	math::sin_cos ( 6.28318531f * random.unit ( ), sine, cosine );

	trace_ray ray;

	for ( int32_t k = 0; k < 3; k++ ) {

		ray.origin [ k ] = surface.point [ k ] + inward [ k ] * trace_offset;
		ray.direction [ k ] = tangent [ k ] * spread * cosine + bitangent [ k ] * spread * sine + inward [ k ] * along;

	}

	int32_t owner = surface.material;
	float single [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		float wanted = base::clamp ( surface.subsurface_color [ k ], 0.0f, 1.0f );
		float s = 4.09712f + 4.20863f * wanted - math::sqrt ( 9.59217f + 41.6808f * wanted + 17.7126f * wanted * wanted );

		single [ k ] = base::clamp ( 1.0f - s * s, 0.0f, 1.0f );

	}

	float sigma [ 3 ];
	float scales [ 3 ] = { surface.subsurface_scale [ 0 ], surface.subsurface_scale [ 1 ], surface.subsurface_scale [ 2 ] };

	bool alike = scales [ 0 ] == scales [ 1 ] && scales [ 1 ] == scales [ 2 ];

	for ( int32_t k = 0; k < 3; k++ )
		sigma [ k ] = 1.0f / base::max ( surface.subsurface_radius * scales [ alike ? 0 : k ], 1e-6f );

	if ( alike )
		sigma [ 1 ] = sigma [ 2 ] = sigma [ 0 ];

	for ( int32_t step = 0; step < subsurface_steps; step++ ) {

		prepare_ray ( ray );

		trace_surface wall;

		if ( !surface_at ( scene, inner, ray, wall ) || !wall.inside )
			return false;

		float dx = wall.point [ 0 ] - ray.origin [ 0 ];
		float dy = wall.point [ 1 ] - ray.origin [ 1 ];
		float dz = wall.point [ 2 ] - ray.origin [ 2 ];
		float limit = math::sqrt ( dx * dx + dy * dy + dz * dz );
		int32_t channel = alike ? 0 : base::min ( static_cast < int32_t > ( random.unit ( ) * 3.0f ), 2 );
		float travel = -math::log ( base::max ( 1.0f - random.unit ( ), 1e-7f ) ) / sigma [ channel ];
		float chance [ 3 ];
		float spread_pdf = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float reach = travel >= limit ? limit : travel;

			chance [ k ] = math::exp ( -sigma [ k ] * reach ) * ( travel >= limit ? 1.0f : sigma [ k ] );
			spread_pdf += chance [ k ] / 3.0f;

		}

		for ( int32_t k = 0; k < 3 && !alike; k++ )
			tint [ k ] *= spread_pdf > 1e-30f ? chance [ k ] / spread_pdf : 0.0f;

		if ( travel >= limit ) {

			float radius = surface.subsurface_radius;
			float color [ 3 ] = { surface.subsurface_color [ 0 ], surface.subsurface_color [ 1 ], surface.subsurface_color [ 2 ] };
			float strength = surface.subsurface;

			if ( wall.material != owner )
				return false;

			surface = wall;
			surface.inside = false;
			surface.subsurface = 0.0f;
			surface.subsurface_radius = radius;
			surface.transmission = 0.0f;
			surface.metallic = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				surface.normal [ k ] = -wall.normal [ k ];
				surface.geometric [ k ] = -wall.geometric [ k ];
				surface.subsurface_color [ k ] = color [ k ];
				surface.albedo [ k ] = 1.0f;
				surface.emission [ k ] = 0.0f;

			}

			surface.roughness = 1.0f;
			surface.clearcoat = 0.0f;
			surface.sheen = 0.0f;

			return strength > 0.0f;

		}

		float z = 1.0f - 2.0f * random.unit ( );
		float r = math::sqrt ( base::max ( 0.0f, 1.0f - z * z ) );

		math::sin_cos ( 6.28318531f * random.unit ( ), sine, cosine );

		for ( int32_t k = 0; k < 3; k++ ) {

			ray.origin [ k ] += ray.direction [ k ] * travel;
			tint [ k ] *= single [ k ];

		}

		ray.direction [ 0 ] = r * cosine;
		ray.direction [ 1 ] = r * sine;
		ray.direction [ 2 ] = z;

	}

	return false;

}

int32_t render::nested_medium ( const trace_scene& scene, const int32_t* media, int32_t media_count, int32_t self ) {

	int32_t best = -1;

	for ( int32_t m = 0; m < media_count; m++ ) {

		if ( media [ m ] == self || media [ m ] < 0 || media [ m ] >= scene.materials.count ( ) )
			continue;

		const trace_material& held = scene.materials [ static_cast < size_t > ( media [ m ] ) ];

		if ( held.transmission > 0.0f && ( best < 0 || held.priority >= scene.materials [ static_cast < size_t > ( best ) ].priority ) )
			best = media [ m ];

	}

	return best;

}

void render::trace_path ( const trace_scene& scene, const trace_settings& settings, trace_ray ray, base::random& random, trace_sample_out& out ) {

	out = trace_sample_out ( );

	float throughput [ 3 ] = { 1.0f, 1.0f, 1.0f };
	float fade = 0.0f;
	bool seek_lights = false;
	bool diffuse_seen = false;
	int32_t media [ trace_media_limit ];
	int32_t media_count = 0;
	int32_t passed = 0;
	bool sun_counted = false;
	bool sun_ready = settings.sky_sun && settings.sky_image && !settings.sky_sun->pixels.empty ( );

	for ( int32_t bounce = 0; bounce <= settings.bounces; bounce++ ) {

		trace_surface surface;
		bool hit = surface_at ( scene, settings, ray, surface );

		if ( hit && !surface.floor && surface.material >= 0 && surface.material < scene.materials.count ( ) && scene.materials [ static_cast < size_t > ( surface.material ) ].transmission > 0.0f ) {

			int32_t around = nested_medium ( scene, media, media_count, surface.material );

			if ( around >= 0 && scene.materials [ static_cast < size_t > ( around ) ].priority > surface.priority && passed < trace_media_limit * 4 ) {

				if ( surface.inside ) {

					for ( int32_t m = media_count - 1; m >= 0; m-- )
						if ( media [ m ] == surface.material ) {

							for ( int32_t later = m; later + 1 < media_count; later++ )
								media [ later ] = media [ later + 1 ];

							media_count--;

							break;

						}

				} else if ( media_count < trace_media_limit )
					media [ media_count++ ] = surface.material;

				for ( int32_t k = 0; k < 3; k++ )
					ray.origin [ k ] = surface.point [ k ] + ray.direction [ k ] * trace_offset;

				ray.limit = 1e30f;
				prepare_ray ( ray );
				passed++;
				bounce--;

				continue;

			}

			surface.ior_other = around >= 0 ? scene.materials [ static_cast < size_t > ( around ) ].ior : 1.0f;

		}

		if ( seek_lights ) {

			float reach = trace_far;

			if ( hit )
				reach = math::sqrt ( ( surface.point [ 0 ] - ray.origin [ 0 ] ) * ( surface.point [ 0 ] - ray.origin [ 0 ] ) + ( surface.point [ 1 ] - ray.origin [ 1 ] ) * ( surface.point [ 1 ] - ray.origin [ 1 ] ) + ( surface.point [ 2 ] - ray.origin [ 2 ] ) * ( surface.point [ 2 ] - ray.origin [ 2 ] ) );

			for ( const trace_light& light : scene.lights ) {

				float shine [ 3 ];

				if ( !light_hit ( light, ray, reach, shine ) )
					continue;

				float added [ 3 ] = { throughput [ 0 ] * shine [ 0 ], throughput [ 1 ] * shine [ 1 ], throughput [ 2 ] * shine [ 2 ] };
				float peak = base::max ( added [ 0 ], base::max ( added [ 1 ], added [ 2 ] ) );

				if ( peak > trace_firefly )
					for ( int32_t k = 0; k < 3; k++ )
						added [ k ] *= trace_firefly / peak;

				for ( int32_t k = 0; k < 3; k++ )
					out.radiance [ k ] += added [ k ];

			}

			seek_lights = false;

		}

		if ( !scene.volumes.empty ( ) ) {

			float limit = trace_far;

			if ( hit )
				limit = math::sqrt ( ( surface.point [ 0 ] - ray.origin [ 0 ] ) * ( surface.point [ 0 ] - ray.origin [ 0 ] ) + ( surface.point [ 1 ] - ray.origin [ 1 ] ) * ( surface.point [ 1 ] - ray.origin [ 1 ] ) + ( surface.point [ 2 ] - ray.origin [ 2 ] ) * ( surface.point [ 2 ] - ray.origin [ 2 ] ) );

			trace_ray next;

			if ( volume_scatter ( scene, ray, limit, random, throughput, out.radiance, next ) ) {

				if ( bounce == 0 ) {

					out.background = false;

					for ( int32_t k = 0; k < 3; k++ )
						out.albedo [ k ] = scene.volumes [ 0 ].color [ k ];

				}

				ray = next;
				sun_counted = false;

				continue;

			}

		}

		float medium_density = hit && surface.inside ? surface.volume_density : 0.0f;
		float medium_color [ 3 ] = { surface.volume_color [ 0 ], surface.volume_color [ 1 ], surface.volume_color [ 2 ] };

		if ( media_count > 0 ) {

			const trace_material& around = scene.materials [ static_cast < size_t > ( media [ media_count - 1 ] ) ];

			medium_density = around.volume_density;

			for ( int32_t k = 0; k < 3; k++ )
				medium_color [ k ] = around.volume_color [ k ];

		}

		if ( hit && medium_density > 0.0f ) {

			float dx = surface.point [ 0 ] - ray.origin [ 0 ];
			float dy = surface.point [ 1 ] - ray.origin [ 1 ];
			float dz = surface.point [ 2 ] - ray.origin [ 2 ];
			float limit = math::sqrt ( dx * dx + dy * dy + dz * dz );
			float travel = -math::log ( base::max ( 1.0f - random.unit ( ), 1e-7f ) ) / medium_density;

			if ( travel < limit ) {

				trace_ray next;
				float z = 1.0f - 2.0f * random.unit ( );
				float r = math::sqrt ( base::max ( 0.0f, 1.0f - z * z ) );
				float sine = 0.0f;
				float cosine = 1.0f;

				math::sin_cos ( random.unit ( ) * 6.2831853f, sine, cosine );

				for ( int32_t k = 0; k < 3; k++ ) {

					throughput [ k ] *= medium_color [ k ];
					next.origin [ k ] = ray.origin [ k ] + ray.direction [ k ] * travel;

				}

				next.direction [ 0 ] = r * cosine;
				next.direction [ 1 ] = r * sine;
				next.direction [ 2 ] = z;
				prepare_ray ( next );

				if ( bounce == 0 ) {

					out.background = false;

					for ( int32_t k = 0; k < 3; k++ )
						out.albedo [ k ] = medium_color [ k ];

				}

				ray = next;
				sun_counted = false;

				continue;

			}

		}
		if ( settings.fog_density > 0.0f ) {

			float limit = trace_far;

			if ( hit )
				limit = math::sqrt ( ( surface.point [ 0 ] - ray.origin [ 0 ] ) * ( surface.point [ 0 ] - ray.origin [ 0 ] ) + ( surface.point [ 1 ] - ray.origin [ 1 ] ) * ( surface.point [ 1 ] - ray.origin [ 1 ] ) + ( surface.point [ 2 ] - ray.origin [ 2 ] ) * ( surface.point [ 2 ] - ray.origin [ 2 ] ) );

			trace_ray next;

			if ( fog_scatter ( scene, settings, ray, limit, random, throughput, out.radiance, next ) ) {

				if ( bounce == 0 ) {

					out.background = false;

					for ( int32_t k = 0; k < 3; k++ )
						out.albedo [ k ] = settings.fog_color [ k ];

				}

				ray = next;
				sun_counted = false;

				continue;

			}

		}

		if ( !hit ) {

			float sky [ 3 ];

			if ( bounce == 0 && settings.sky_image && settings.sky_shown && !settings.transparent ) {

				environment ( settings, ray.direction, sky );

				for ( int32_t k = 0; k < 3; k++ ) {

					out.radiance [ k ] = sky [ k ];
					out.albedo [ k ] = sky [ k ];

				}

				return;

			}

			if ( bounce == 0 ) {

				for ( int32_t k = 0; k < 3; k++ ) {

					out.radiance [ k ] = settings.transparent ? 0.0f : settings.background [ k ];
					out.albedo [ k ] = settings.background [ k ];

				}

				out.alpha = settings.transparent ? 0.0f : 1.0f;

				return;

			}

			environment ( settings, ray.direction, sky );

			if ( sun_counted && sun_bright ( *settings.sky_sun, *settings.sky_image, ray.direction, settings.sky_turn ) )
				sky [ 0 ] = sky [ 1 ] = sky [ 2 ] = 0.0f;

			for ( int32_t k = 0; k < 3; k++ )
				out.radiance [ k ] += throughput [ k ] * sky [ k ];

			break;

		}

		float wo [ 3 ] = { -ray.direction [ 0 ], -ray.direction [ 1 ], -ray.direction [ 2 ] };

		if ( bounce == 0 ) {

			out.background = false;
			fade = surface.floor ? surface.fade : 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				out.albedo [ k ] = surface.albedo [ k ];
				out.normal [ k ] = surface.normal [ k ];

			}

			out.material = surface.material;

			for ( int32_t k = 0; k < 3; k++ )
				out.facet [ k ] = surface.geometric [ k ];

			out.depth = math::sqrt ( ( surface.point [ 0 ] - ray.origin [ 0 ] ) * ( surface.point [ 0 ] - ray.origin [ 0 ] ) + ( surface.point [ 1 ] - ray.origin [ 1 ] ) * ( surface.point [ 1 ] - ray.origin [ 1 ] ) + ( surface.point [ 2 ] - ray.origin [ 2 ] ) * ( surface.point [ 2 ] - ray.origin [ 2 ] ) );

			if ( surface.holdout || surface.catcher || ( surface.floor && settings.transparent ) ) {

				float shadow = surface.catcher || surface.floor ? catcher_shadow ( scene, surface, random ) : 0.0f;

				if ( surface.floor )
					shadow *= 1.0f - surface.fade;

				for ( int32_t k = 0; k < 3; k++ )
					out.radiance [ k ] = settings.transparent || surface.holdout ? 0.0f : settings.background [ k ] * ( 1.0f - shadow );

				out.alpha = settings.transparent || surface.holdout ? shadow : 1.0f;

				return;

			}

		}

		if ( surface.subsurface > 0.0f && surface.subsurface_radius > 0.0f && !surface.inside && !surface.floor && random.unit ( ) < surface.subsurface * ( 1.0f - surface.metallic ) ) {

			float tint [ 3 ] = { 1.0f, 1.0f, 1.0f };

			if ( !subsurface_walk ( scene, settings, random, surface, tint ) )
				break;

			for ( int32_t k = 0; k < 3; k++ ) {

				throughput [ k ] *= tint [ k ];
				wo [ k ] = surface.normal [ k ];

			}

		}

		float direct [ 3 ];

		direct_light ( scene, surface, wo, random, direct );
		sun_counted = sun_ready && !specular_surface ( surface ) && surface.transmission <= 0.0f;

		if ( sun_counted ) {

			float toward [ 3 ];
			float shine [ 3 ];
			float chance = 0.0f;
			float value [ 3 ];
			float pdf = 0.0f;

			if ( sample_sun ( *settings.sky_sun, *settings.sky_image, settings.sky_turn, random.unit ( ), random.unit ( ), random.unit ( ), toward, shine, chance ) ) {

				evaluate_bsdf ( surface, wo, toward, value, pdf );

				if ( value [ 0 ] + value [ 1 ] + value [ 2 ] > 0.0f ) {

					trace_ray shadow;
					float side = toward [ 0 ] * surface.geometric [ 0 ] + toward [ 1 ] * surface.geometric [ 1 ] + toward [ 2 ] * surface.geometric [ 2 ] >= 0.0f ? 1.0f : -1.0f;

					for ( int32_t k = 0; k < 3; k++ ) {

						shadow.origin [ k ] = surface.point [ k ] + surface.geometric [ k ] * trace_offset * side;
						shadow.direction [ k ] = toward [ k ];

					}

					shadow.limit = trace_far;
					prepare_ray ( shadow );

					if ( !trace_any ( scene, shadow ) )
						for ( int32_t k = 0; k < 3; k++ )
							direct [ k ] += value [ k ] * shine [ k ] * settings.sky_strength / chance;

				}

			}

		}

		float added [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			added [ k ] = throughput [ k ] * ( direct [ k ] + surface.emission [ k ] );

		if ( bounce > 0 ) {

			float peak = base::max ( added [ 0 ], base::max ( added [ 1 ], added [ 2 ] ) );

			if ( peak > trace_firefly )
				for ( int32_t k = 0; k < 3; k++ )
					added [ k ] *= trace_firefly / peak;

		}

		for ( int32_t k = 0; k < 3; k++ )
			out.radiance [ k ] += added [ k ];

		if ( bounce == settings.bounces )
			break;

		float wi [ 3 ];
		float weight [ 3 ];

		if ( !sample_bsdf ( surface, wo, random, wi, weight ) )
			break;

		for ( int32_t k = 0; k < 3; k++ )
			throughput [ k ] *= weight [ k ];

		bool mirror = specular_surface ( surface );

		seek_lights = settings.caustics && diffuse_seen && mirror;
		diffuse_seen = diffuse_seen || !mirror;

		if ( bounce >= 2 ) {

			float keep = base::clamp ( base::max ( throughput [ 0 ], base::max ( throughput [ 1 ], throughput [ 2 ] ) ), 0.05f, 0.95f );

			if ( random.unit ( ) > keep )
				break;

			for ( int32_t k = 0; k < 3; k++ )
				throughput [ k ] /= keep;

		}

		float side = wi [ 0 ] * surface.geometric [ 0 ] + wi [ 1 ] * surface.geometric [ 1 ] + wi [ 2 ] * surface.geometric [ 2 ] >= 0.0f ? 1.0f : -1.0f;

		if ( side < 0.0f && !surface.floor && surface.material >= 0 && surface.material < scene.materials.count ( ) ) {

			if ( surface.inside ) {

				for ( int32_t m = media_count - 1; m >= 0; m-- )
					if ( media [ m ] == surface.material ) {

						for ( int32_t later = m; later + 1 < media_count; later++ )
							media [ later ] = media [ later + 1 ];

						media_count--;

						break;

					}

			} else if ( media_count < trace_media_limit )
				media [ media_count++ ] = surface.material;

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			ray.origin [ k ] = surface.point [ k ] + surface.geometric [ k ] * trace_offset * side;
			ray.direction [ k ] = wi [ k ];

		}

		ray.limit = 1e30f;
		prepare_ray ( ray );

	}

	if ( fade > 0.0f ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			out.radiance [ k ] = out.radiance [ k ] * ( 1.0f - fade ) + settings.background [ k ] * fade;
			out.albedo [ k ] = out.albedo [ k ] * ( 1.0f - fade ) + settings.background [ k ] * fade;

		}

	}

}