#include "render/trace/light_paths/light_paths.h"
#include "render/trace/shade/shade.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool render::light_reaches ( const trace_scene& scene, const trace_light& light, int32_t material ) {

	if ( light.linked.empty ( ) )
		return true;

	int32_t owner = material >= 0 && material < scene.material_owner.count ( ) ? scene.material_owner [ static_cast < size_t > ( material ) ] : ( material == -2 ? -2 : -1 );
	bool member = false;

	for ( int32_t item : light.linked )
		member = member || item == owner;

	return light.exclude ? !member : member;

}

bool render::specular_surface ( const trace_surface& surface ) {

	return surface.transmission > 0.05f || ( surface.roughness < 0.2f && surface.metallic > 0.5f );

}

bool render::light_hit ( const trace_light& light, const trace_ray& ray, float limit, float* radiance ) {

	math::vec3 origin ( ray.origin [ 0 ], ray.origin [ 1 ], ray.origin [ 2 ] );
	math::vec3 direction ( ray.direction [ 0 ], ray.direction [ 1 ], ray.direction [ 2 ] );
	math::vec3 aim ( light.direction [ 0 ], light.direction [ 1 ], light.direction [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ )
		radiance [ k ] = 0.0f;

	if ( light.kind == light_kind::SUN ) {

		if ( light.radius <= 0.0f || limit < trace_far * 0.5f )
			return false;

		math::vec3 toward = math::normalize ( aim * -1.0f );
		float cosine = math::dot ( toward, direction );
		float outer = math::cos ( light.radius );

		if ( cosine < outer )
			return false;

		float solid = 3.14159265f * light.radius * light.radius;

		for ( int32_t k = 0; k < 3; k++ )
			radiance [ k ] = light.radiance [ k ] / base::max ( solid, 1e-6f );

		return true;

	}

	if ( light.kind == light_kind::AREA || light.kind == light_kind::DISK ) {

		math::vec3 corner;
		math::vec3 u;
		math::vec3 v;
		math::vec3 facing;
		float area = 0.0f;

		if ( light.kind == light_kind::AREA ) {

			u = math::vec3 ( light.edge_u [ 0 ], light.edge_u [ 1 ], light.edge_u [ 2 ] );
			v = math::vec3 ( light.edge_v [ 0 ], light.edge_v [ 1 ], light.edge_v [ 2 ] );
			corner = math::vec3 ( light.corner [ 0 ], light.corner [ 1 ], light.corner [ 2 ] );

			math::vec3 across = math::cross ( u, v );

			area = math::sqrt ( math::dot ( across, across ) );

			if ( area <= 0.0f )
				return false;

			facing = across * ( 1.0f / area );

		} else {

			facing = math::normalize ( aim );
			corner = math::vec3 ( light.position [ 0 ], light.position [ 1 ], light.position [ 2 ] );

		}

		float facing_ray = math::dot ( facing, direction );

		if ( facing_ray >= -1e-6f )
			return false;

		float t = math::dot ( corner - origin, facing ) / facing_ray;

		if ( t <= 1e-4f || t >= limit )
			return false;

		math::vec3 point = origin + direction * t;

		if ( light.kind == light_kind::AREA ) {

			math::vec3 local = point - corner;
			float a = math::dot ( local, u ) / math::dot ( u, u );
			float b = math::dot ( local, v ) / math::dot ( v, v );

			if ( a < 0.0f || a > 1.0f || b < 0.0f || b > 1.0f )
				return false;

		} else {

			math::vec3 local = point - corner;

			if ( math::dot ( local, local ) > light.radius * light.radius )
				return false;

		}

		for ( int32_t k = 0; k < 3; k++ )
			radiance [ k ] = light.radiance [ k ];

		return true;

	}

	if ( light.radius <= 0.0f )
		return false;

	math::vec3 center ( light.position [ 0 ], light.position [ 1 ], light.position [ 2 ] );
	math::vec3 offset = origin - center;
	float b = math::dot ( offset, direction );
	float c = math::dot ( offset, offset ) - light.radius * light.radius;
	float disc = b * b - c;

	if ( disc < 0.0f )
		return false;

	float t = -b - math::sqrt ( disc );

	if ( t <= 1e-4f || t >= limit )
		return false;

	float scale = 1.0f / ( 3.14159265f * light.radius * light.radius );

	if ( light.kind == light_kind::SPOT ) {

		math::vec3 out = math::normalize ( ( origin + direction * t ) - center ) * -1.0f;
		float along = math::dot ( out * -1.0f, math::normalize ( aim ) );
		float outer = math::cos ( light.cone * 0.5f );

		if ( along < outer )
			return false;

	}

	for ( int32_t k = 0; k < 3; k++ )
		radiance [ k ] = light.radiance [ k ] * scale;

	return true;

}

float render::catcher_shadow ( const trace_scene& scene, const trace_surface& surface, base::random& random ) {

	float total = 0.0f;
	float lit = 0.0f;

	for ( int32_t s = 0; s < catcher_samples; s++ )
		for ( const trace_light& light : scene.lights ) {

			float wi [ 3 ];
			float distance = 0.0f;
			float incoming [ 3 ];

			if ( !light_reaches ( scene, light, surface.material ) || !light_sample ( light, surface.point, random, wi, distance, incoming ) )
				continue;

			float facing = wi [ 0 ] * surface.normal [ 0 ] + wi [ 1 ] * surface.normal [ 1 ] + wi [ 2 ] * surface.normal [ 2 ];

			if ( facing <= 0.0f )
				continue;

			float amount = ( incoming [ 0 ] * 0.2126f + incoming [ 1 ] * 0.7152f + incoming [ 2 ] * 0.0722f ) * facing;
			trace_ray shadow;

			for ( int32_t k = 0; k < 3; k++ ) {

				shadow.origin [ k ] = surface.point [ k ] + surface.geometric [ k ] * trace_offset;
				shadow.direction [ k ] = wi [ k ];

			}

			shadow.limit = distance - trace_offset * 2.0f;
			prepare_ray ( shadow );
			total += amount;

			if ( !trace_any ( scene, shadow ) )
				lit += amount;

		}

	return total > 1e-8f ? base::clamp ( 1.0f - lit / total, 0.0f, 1.0f ) : 0.0f;

}