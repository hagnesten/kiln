#include "assets/anim_curve/anim_curve.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

const wchar_t* const assets::curve_shape_names [ curve_shape_count ] = { L"constant", L"linear", L"smooth", L"ease_in", L"ease_out", L"bounce" };

const wchar_t* const assets::curve_extend_names [ curve_extend_count ] = { L"hold", L"cycle", L"cycle_offset", L"linear" };

int32_t assets::parse_curve_name ( const wchar_t* name, const wchar_t* const* names, int32_t count ) {

	for ( int32_t k = 0; name && k < count; k++ )
		if ( base::same_text ( name, names [ k ] ) )
			return k;

	return -1;

}

void assets::curve_slopes ( anim_curve& curve ) {

	int32_t count = curve.keys.count ( );

	for ( int32_t i = 0; i < count; i++ ) {

		curve_key& key = curve.keys [ static_cast < size_t > ( i ) ];

		if ( key.free_handles )
			continue;

		if ( count < 2 ) {

			key.in_slope = key.out_slope = 0.0f;

			continue;

		}

		const curve_key& before = curve.keys [ static_cast < size_t > ( base::max ( i - 1, 0 ) ) ];
		const curve_key& after = curve.keys [ static_cast < size_t > ( base::min ( i + 1, count - 1 ) ) ];
		float span = after.frame - before.frame;
		float slope = span > 1e-6f ? ( after.value - before.value ) / span : 0.0f;
		bool peak = i > 0 && i < count - 1 && ( key.value - before.value ) * ( after.value - key.value ) <= 0.0f;

		if ( peak || i == 0 || i == count - 1 )
			slope = i == 0 || i == count - 1 ? slope * 0.5f : 0.0f;

		key.in_slope = slope;
		key.out_slope = slope;

	}

}

int32_t assets::curve_set_key ( anim_curve& curve, float frame, float value, curve_shape shape ) {

	int32_t at = 0;

	while ( at < curve.keys.count ( ) && curve.keys [ static_cast < size_t > ( at ) ].frame < frame - 1e-4f )
		at++;

	if ( at < curve.keys.count ( ) && math::abs ( curve.keys [ static_cast < size_t > ( at ) ].frame - frame ) <= 1e-4f ) {

		curve.keys [ static_cast < size_t > ( at ) ].value = value;
		curve.keys [ static_cast < size_t > ( at ) ].shape = shape;

	} else {

		curve_key made;

		made.frame = frame;
		made.value = value;
		made.shape = shape;
		curve.keys.insert ( static_cast < size_t > ( at ), made );

	}

	curve_slopes ( curve );

	return at;

}

bool assets::curve_remove_key ( anim_curve& curve, float frame ) {

	for ( int32_t i = 0; i < curve.keys.count ( ); i++ )
		if ( math::abs ( curve.keys [ static_cast < size_t > ( i ) ].frame - frame ) <= 1e-4f ) {

			curve.keys.remove_at ( static_cast < size_t > ( i ) );
			curve_slopes ( curve );

			return true;

		}

	return false;

}

float assets::curve_segment ( const curve_key& a, const curve_key& b, float frame ) {

	float span = b.frame - a.frame;

	if ( span <= 1e-6f )
		return b.value;

	float t = base::clamp ( ( frame - a.frame ) / span, 0.0f, 1.0f );

	switch ( a.shape ) {

		case curve_shape::constant:
			return a.value;

		case curve_shape::linear:
			return a.value + ( b.value - a.value ) * t;

		case curve_shape::ease_in:
			return a.value + ( b.value - a.value ) * t * t;

		case curve_shape::ease_out:
			return a.value + ( b.value - a.value ) * ( 1.0f - ( 1.0f - t ) * ( 1.0f - t ) );

		case curve_shape::bounce: {

			float u = 1.0f - t;
			float drop = 0.0f;

			if ( u < 1.0f / 2.75f )
				drop = 7.5625f * u * u;
			else if ( u < 2.0f / 2.75f ) {

				u -= 1.5f / 2.75f;
				drop = 7.5625f * u * u + 0.75f;

			} else if ( u < 2.5f / 2.75f ) {

				u -= 2.25f / 2.75f;
				drop = 7.5625f * u * u + 0.9375f;

			} else {

				u -= 2.625f / 2.75f;
				drop = 7.5625f * u * u + 0.984375f;

			}

			return a.value + ( b.value - a.value ) * ( 1.0f - drop );

		}

		default: {

			float t2 = t * t;
			float t3 = t2 * t;

			return ( 2.0f * t3 - 3.0f * t2 + 1.0f ) * a.value + ( t3 - 2.0f * t2 + t ) * a.out_slope * span + ( -2.0f * t3 + 3.0f * t2 ) * b.value + ( t3 - t2 ) * b.in_slope * span;

		}

	}

}

float assets::curve_noise ( float x ) {

	int32_t i = static_cast < int32_t > ( math::floor ( x ) );
	float f = x - static_cast < float > ( i );

	auto hash = [ ] ( int32_t n ) {

		uint32_t h = static_cast < uint32_t > ( n ) * 2654435761u;

		h ^= h >> 15;
		h *= 2246822519u;
		h ^= h >> 13;

		return static_cast < float > ( h & 0xFFFFu ) / 32767.5f - 1.0f;

	};

	float s = f * f * ( 3.0f - 2.0f * f );

	return hash ( i ) + ( hash ( i + 1 ) - hash ( i ) ) * s;

}

float assets::curve_value ( const anim_curve& curve, float frame ) {

	int32_t count = curve.keys.count ( );
	float noise = curve.noise_amount != 0.0f ? curve_noise ( frame / base::max ( curve.noise_scale, 0.01f ) ) * curve.noise_amount : 0.0f;

	if ( !count )
		return noise;

	const curve_key& first = curve.keys [ 0 ];
	const curve_key& last = curve.keys [ static_cast < size_t > ( count - 1 ) ];
	float length = last.frame - first.frame;
	float offset = 0.0f;

	if ( count > 1 && length > 1e-6f && ( frame < first.frame || frame > last.frame ) ) {

		if ( curve.extend == curve_extend::cycle || curve.extend == curve_extend::cycle_offset ) {

			float cycles = math::floor ( ( frame - first.frame ) / length );

			frame -= cycles * length;

			if ( curve.extend == curve_extend::cycle_offset )
				offset = cycles * ( last.value - first.value );

		} else if ( curve.extend == curve_extend::linear ) {

			const curve_key& edge = frame < first.frame ? first : last;
			const curve_key& next = frame < first.frame ? curve.keys [ 1 ] : curve.keys [ static_cast < size_t > ( count - 2 ) ];
			float slope = ( edge.value - next.value ) / ( edge.frame - next.frame );

			return edge.value + slope * ( frame - edge.frame ) + noise;

		}

	}

	if ( frame <= first.frame )
		return first.value + offset + noise;

	if ( frame >= last.frame )
		return last.value + offset + noise;

	int32_t low = 0;
	int32_t high = count - 1;

	while ( high - low > 1 ) {

		int32_t middle = ( low + high ) / 2;

		if ( curve.keys [ static_cast < size_t > ( middle ) ].frame <= frame )
			low = middle;
		else
			high = middle;

	}

	return curve_segment ( curve.keys [ static_cast < size_t > ( low ) ], curve.keys [ static_cast < size_t > ( high ) ], frame ) + offset + noise;

}