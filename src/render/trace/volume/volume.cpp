#include "render/trace/volume/volume.h"
#include "base/math/math.h"

void render::volume_prepare ( trace_volume& volume ) {

	volume.most = 0.0f;

	for ( float value : volume.density )
		volume.most = base::max ( volume.most, value );

	volume.most *= volume.scale;

}

float render::volume_density ( const trace_volume& volume, const float* point, float* heat ) {

	float local [ 3 ];
	int32_t low [ 3 ];
	float part [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		float span = base::max ( volume.high [ k ] - volume.low [ k ], 1e-6f );

		local [ k ] = ( point [ k ] - volume.low [ k ] ) / span * static_cast < float > ( volume.size [ k ] ) - 0.5f;
		local [ k ] = base::clamp ( local [ k ], 0.0f, static_cast < float > ( volume.size [ k ] - 1 ) );
		low [ k ] = base::min ( static_cast < int32_t > ( local [ k ] ), base::max ( volume.size [ k ] - 2, 0 ) );
		part [ k ] = local [ k ] - static_cast < float > ( low [ k ] );

	}

	float density = 0.0f;
	float warm = 0.0f;

	for ( int32_t c = 0; c < 8; c++ ) {

		int32_t at [ 3 ];
		float weight = 1.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t step = ( c >> k ) & 1;

			at [ k ] = base::min ( low [ k ] + step, volume.size [ k ] - 1 );
			weight *= step ? part [ k ] : 1.0f - part [ k ];

		}

		size_t index = static_cast < size_t > ( ( at [ 2 ] * volume.size [ 1 ] + at [ 1 ] ) * volume.size [ 0 ] + at [ 0 ] );

		density += volume.density [ index ] * weight;

		if ( heat && !volume.heat.empty ( ) )
			warm += volume.heat [ index ] * weight;

	}

	if ( heat )
		*heat = warm;

	return density * volume.scale;

}

bool render::volume_span ( const trace_volume& volume, const trace_ray& ray, float limit, float& enter, float& leave ) {

	enter = 0.0f;
	leave = limit;

	for ( int32_t k = 0; k < 3; k++ ) {

		if ( math::abs ( ray.direction [ k ] ) < 1e-9f ) {

			if ( ray.origin [ k ] < volume.low [ k ] || ray.origin [ k ] > volume.high [ k ] )
				return false;

			continue;

		}

		float a = ( volume.low [ k ] - ray.origin [ k ] ) / ray.direction [ k ];
		float b = ( volume.high [ k ] - ray.origin [ k ] ) / ray.direction [ k ];

		enter = base::max ( enter, base::min ( a, b ) );
		leave = base::min ( leave, base::max ( a, b ) );

	}

	return enter < leave;

}

float render::volume_transmittance ( const trace_scene& scene, const float* origin, const float* direction, float distance, base::random& random ) {

	float carried = 1.0f;
	trace_ray ray;

	for ( int32_t k = 0; k < 3; k++ ) {

		ray.origin [ k ] = origin [ k ];
		ray.direction [ k ] = direction [ k ];

	}

	for ( const trace_volume& volume : scene.volumes ) {

		float enter = 0.0f;
		float leave = 0.0f;

		if ( volume.most <= 0.0f || !volume_span ( volume, ray, distance, enter, leave ) )
			continue;

		float t = enter;

		for ( int32_t step = 0; step < volume_step_limit && carried > 1e-3f; step++ ) {

			t -= math::log ( base::max ( 1.0f - random.unit ( ), 1e-7f ) ) / volume.most;

			if ( t >= leave )
				break;

			float point [ 3 ] = { origin [ 0 ] + direction [ 0 ] * t, origin [ 1 ] + direction [ 1 ] * t, origin [ 2 ] + direction [ 2 ] * t };

			carried *= 1.0f - volume_density ( volume, point, nullptr ) / volume.most;

		}

	}

	return carried;

}

void render::fire_color ( const trace_volume& volume, float heat, float* out ) {

	float glow = base::max ( heat - 0.15f, 0.0f );
	float strength = volume.fire * glow * glow * 6.0f;

	out [ 0 ] = strength;
	out [ 1 ] = strength * ( 0.18f + 0.3f * base::min ( glow, 1.0f ) );
	out [ 2 ] = strength * 0.03f * base::min ( glow, 1.0f );

}

bool render::volume_scatter ( const trace_scene& scene, const trace_ray& ray, float limit, base::random& random, float* throughput, float* radiance, trace_ray& next ) {

	for ( const trace_volume& volume : scene.volumes ) {

		float enter = 0.0f;
		float leave = 0.0f;

		if ( volume.most <= 0.0f || !volume_span ( volume, ray, limit, enter, leave ) )
			continue;

		float t = enter;

		for ( int32_t step = 0; step < volume_step_limit; step++ ) {

			t -= math::log ( base::max ( 1.0f - random.unit ( ), 1e-7f ) ) / volume.most;

			if ( t >= leave )
				break;

			float point [ 3 ] = { ray.origin [ 0 ] + ray.direction [ 0 ] * t, ray.origin [ 1 ] + ray.direction [ 1 ] * t, ray.origin [ 2 ] + ray.direction [ 2 ] * t };
			float heat = 0.0f;
			float density = volume_density ( volume, point, &heat );

			if ( volume.fire > 0.0f && heat > 0.15f ) {

				float glow [ 3 ];

				fire_color ( volume, heat, glow );

				for ( int32_t k = 0; k < 3; k++ )
					radiance [ k ] += throughput [ k ] * glow [ k ] * density / volume.most;

			}

			if ( random.unit ( ) * volume.most >= density )
				continue;

			for ( int32_t k = 0; k < 3; k++ )
				throughput [ k ] *= volume.color [ k ];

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

				float seen = volume_transmittance ( scene, point, wi, distance, random );

				for ( int32_t k = 0; k < 3; k++ )
					radiance [ k ] += throughput [ k ] * incoming [ k ] * seen * 0.0795774715f;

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

	}

	return false;

}