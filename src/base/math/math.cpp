#include "base/math/math.h"
#include "base/sort/sort.h"

uint32_t math::float_bits ( float value ) {

	uint32_t bits;

	__builtin_memcpy ( &bits, &value, 4 );

	return bits;

}

float math::bits_float ( uint32_t bits ) {

	float value;

	__builtin_memcpy ( &value, &bits, 4 );

	return value;

}

bool math::invert_matrix ( const float* m, float* out ) {

	double a [ 4 ] [ 8 ] = { };

	for ( int32_t r = 0; r < 4; r++ ) {

		for ( int32_t c = 0; c < 4; c++ )
			a [ r ] [ c ] = m [ r * 4 + c ];

		a [ r ] [ 4 + r ] = 1.0;

	}

	for ( int32_t c = 0; c < 4; c++ ) {

		int32_t pivot = c;

		for ( int32_t r = c + 1; r < 4; r++ )
			if ( __builtin_fabs ( a [ r ] [ c ] ) > __builtin_fabs ( a [ pivot ] [ c ] ) )
				pivot = r;

		if ( __builtin_fabs ( a [ pivot ] [ c ] ) < 1e-20 )
			return false;

		for ( int32_t k = 0; k < 8; k++ ) {

			double held = a [ c ] [ k ];

			a [ c ] [ k ] = a [ pivot ] [ k ];
			a [ pivot ] [ k ] = held;

		}

		double scale = 1.0 / a [ c ] [ c ];

		for ( int32_t k = 0; k < 8; k++ )
			a [ c ] [ k ] *= scale;

		for ( int32_t r = 0; r < 4; r++ ) {

			if ( r == c )
				continue;

			double factor = a [ r ] [ c ];

			for ( int32_t k = 0; k < 8; k++ )
				a [ r ] [ k ] -= factor * a [ c ] [ k ];

		}

	}

	for ( int32_t r = 0; r < 4; r++ )
		for ( int32_t c = 0; c < 4; c++ )
			out [ r * 4 + c ] = static_cast < float > ( a [ r ] [ 4 + c ] );

	return true;

}

void math::sin_cos ( float angle, float& sine, float& cosine ) {

	float quadrant = round ( angle * 0.63661977236758134f );
	int32_t index = static_cast < int32_t > ( quadrant );
	float reduced = ( ( angle - quadrant * 1.5703125f ) - quadrant * 4.837512969970703125e-4f ) - quadrant * 7.54978995489188216e-8f;
	float z = reduced * reduced;
	float s = ( ( ( -1.9515295891e-4f * z + 8.3321608736e-3f ) * z - 1.6666654611e-1f ) * z * reduced ) + reduced;
	float c = ( ( ( 2.443315711809948e-5f * z - 1.388731625493765e-3f ) * z + 4.166664568298827e-2f ) * z * z ) - 0.5f * z + 1.0f;

	switch ( index & 3 ) {

		case 0:
			sine = s;
			cosine = c;
			break;

		case 1:
			sine = c;
			cosine = -s;
			break;

		case 2:
			sine = -s;
			cosine = -c;
			break;

		default:
			sine = -c;
			cosine = s;
			break;

	}

}

float math::sin ( float angle ) {

	float sine;
	float cosine;

	sin_cos ( angle, sine, cosine );

	return sine;

}

float math::cos ( float angle ) {

	float sine;
	float cosine;

	sin_cos ( angle, sine, cosine );

	return cosine;

}

float math::atan ( float value ) {

	float x = abs ( value );
	float offset = 0.0f;

	if ( x > 2.414213562373095f ) {

		offset = half_pi;
		x = -1.0f / x;

	} else if ( x > 0.4142135623730950f ) {

		offset = pi * 0.25f;
		x = ( x - 1.0f ) / ( x + 1.0f );

	}

	float z = x * x;
	float result = offset + ( ( ( ( 8.05374449538e-2f * z - 1.38776856032e-1f ) * z + 1.99777106478e-1f ) * z - 3.33329491539e-1f ) * z * x + x );

	return value < 0.0f ? -result : result;

}

float math::atan2 ( float y, float x ) {

	if ( x == 0.0f ) {

		if ( y > 0.0f )
			return half_pi;

		if ( y < 0.0f )
			return -half_pi;

		return 0.0f;

	}

	float result = atan ( y / x );

	if ( x < 0.0f )
		result += y >= 0.0f ? pi : -pi;

	return result;

}

float math::asin ( float value ) {

	value = value < -1.0f ? -1.0f : ( value > 1.0f ? 1.0f : value );

	return atan2 ( value, sqrt ( 1.0f - value * value ) );

}

float math::acos ( float value ) {

	value = value < -1.0f ? -1.0f : ( value > 1.0f ? 1.0f : value );

	return atan2 ( sqrt ( 1.0f - value * value ), value );

}

float math::exp ( float value ) {

	if ( value > 88.0f )
		return infinity;

	if ( value < -87.0f )
		return 0.0f;

	float n = round ( value * 1.44269504088896341f );
	float x = value - n * 0.693359375f + n * 2.12194440e-4f;
	float z = x * x;
	float p = ( ( ( ( ( 1.9875691500e-4f * x + 1.3981999507e-3f ) * x + 8.3334519073e-3f ) * x + 4.1665795894e-2f ) * x + 1.6666665459e-1f ) * x + 5.0000001201e-1f ) * z + x + 1.0f;
	int32_t exponent = static_cast < int32_t > ( n ) + 127;

	return p * bits_float ( static_cast < uint32_t > ( exponent ) << 23 );

}

float math::log ( float value ) {

	if ( value <= 0.0f )
		return value == 0.0f ? -infinity : bits_float ( 0x7FC00000u );

	uint32_t bits = float_bits ( value );
	int32_t exponent = static_cast < int32_t > ( ( bits >> 23 ) & 0xFF ) - 126;
	float x = bits_float ( ( bits & 0x807FFFFFu ) | 0x3F000000u );

	if ( x < 0.707106781186547524f ) {

		exponent -= 1;
		x = x + x - 1.0f;

	} else
		x = x - 1.0f;

	float z = x * x;
	float y = ( ( ( ( ( ( ( ( 7.0376836292e-2f * x - 1.1514610310e-1f ) * x + 1.1676998740e-1f ) * x - 1.2420140846e-1f ) * x + 1.4249322787e-1f ) * x - 1.6668057665e-1f ) * x + 2.0000714765e-1f ) * x - 2.4999993993e-1f ) * x + 3.3333331174e-1f ) * x * z;
	float e = static_cast < float > ( exponent );

	y += -2.12194440e-4f * e;
	y += -0.5f * z;

	return x + y + 0.693359375f * e;

}

float math::pow ( float base, float exponent ) {

	if ( base <= 0.0f )
		return 0.0f;

	return exp ( exponent * log ( base ) );

}

float math::wrap_angle ( float radians ) {

	while ( radians > pi )
		radians -= tau;

	while ( radians < -pi )
		radians += tau;

	return radians;

}

float math::ease_out ( float t ) {

	float u = 1.0f - saturate ( t );

	return 1.0f - u * u * u;

}

float math::ease_in_out ( float t ) {

	t = saturate ( t );

	if ( t < 0.5f )
		return 4.0f * t * t * t;

	float u = -2.0f * t + 2.0f;

	return 1.0f - u * u * u * 0.5f;

}

float math::ease_out_back ( float t ) {

	t = saturate ( t );

	float c = 1.70158f;
	float u = t - 1.0f;

	return 1.0f + ( c + 1.0f ) * u * u * u + c * u * u;

}

float math::ease_out_quint ( float t ) {

	float u = 1.0f - saturate ( t );

	return 1.0f - u * u * u * u * u;

}

float math::spring ( float t ) {

	t = saturate ( t );

	return 1.0f - exp ( -6.0f * t ) * cos ( 7.0f * t );

}

float math::angle_at ( vec2 a, vec2 vertex, vec2 b ) {

	vec2 u = normalize ( a - vertex );
	vec2 v = normalize ( b - vertex );

	return degrees ( acos ( dot ( u, v ) ) );

}

float math::angle_between ( vec2 a0, vec2 a1, vec2 b0, vec2 b1 ) {

	vec2 u = normalize ( a1 - a0 );
	vec2 v = normalize ( b1 - b0 );

	return degrees ( acos ( dot ( u, v ) ) );

}

float math::signed_distance ( vec2 p, vec2 a, vec2 b ) {

	vec2 d = b - a;
	float size = length ( d );

	return size > 1e-9f ? cross ( d, p - a ) / size : 0.0f;

}

math::vec2 math::project ( vec2 p, vec2 a, vec2 b ) {

	vec2 d = b - a;
	float size = dot ( d, d );
	float t = size > 1e-9f ? dot ( p - a, d ) / size : 0.0f;

	return a + d * t;

}

bool math::intersect ( vec2 a0, vec2 a1, vec2 b0, vec2 b1, vec2& result ) {

	vec2 r = a1 - a0;
	vec2 s = b1 - b0;
	float denominator = cross ( r, s );

	if ( abs ( denominator ) < 1e-9f )
		return false;

	float t = cross ( b0 - a0, s ) / denominator;

	result = a0 + r * t;

	return true;

}

bool math::fit_line ( const vec2* points, int32_t count, vec2& center, vec2& direction ) {

	if ( count < 2 )
		return false;

	float mx = 0.0f;
	float my = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		mx += points [ i ].x;
		my += points [ i ].y;

	}

	mx /= static_cast < float > ( count );
	my /= static_cast < float > ( count );

	float xx = 0.0f;
	float xy = 0.0f;
	float yy = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		float dx = points [ i ].x - mx;
		float dy = points [ i ].y - my;

		xx += dx * dx;
		xy += dx * dy;
		yy += dy * dy;

	}

	float angle = 0.5f * atan2 ( 2.0f * xy, xx - yy );

	center = vec2 ( mx, my );
	direction = vec2 ( cos ( angle ), sin ( angle ) );

	return true;

}

math::rect math::bounds ( const vec2* points, int32_t count ) {

	if ( count <= 0 )
		return rect ( );

	float x0 = points [ 0 ].x;
	float y0 = points [ 0 ].y;
	float x1 = x0;
	float y1 = y0;

	for ( int32_t i = 1; i < count; i++ ) {

		x0 = points [ i ].x < x0 ? points [ i ].x : x0;
		y0 = points [ i ].y < y0 ? points [ i ].y : y0;
		x1 = points [ i ].x > x1 ? points [ i ].x : x1;
		y1 = points [ i ].y > y1 ? points [ i ].y : y1;

	}

	return rect ( x0, y0, x1 - x0, y1 - y0 );

}

float math::median ( float* values, int32_t count ) {

	if ( count <= 0 )
		return 0.0f;

	base::sort ( values, count, [ ] ( float a, float b ) { return a < b; } );

	return count % 2 ? values [ count / 2 ] : 0.5f * ( values [ count / 2 - 1 ] + values [ count / 2 ] );

}

float math::ray_triangle ( const float* origin, const float* direction, const float* a, const float* b, const float* c ) {

	float e1 [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float e2 [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float h [ 3 ] = { direction [ 1 ] * e2 [ 2 ] - direction [ 2 ] * e2 [ 1 ], direction [ 2 ] * e2 [ 0 ] - direction [ 0 ] * e2 [ 2 ], direction [ 0 ] * e2 [ 1 ] - direction [ 1 ] * e2 [ 0 ] };
	float det = e1 [ 0 ] * h [ 0 ] + e1 [ 1 ] * h [ 1 ] + e1 [ 2 ] * h [ 2 ];

	if ( abs ( det ) < 1e-12f )
		return -1.0f;

	float f = 1.0f / det;
	float s [ 3 ] = { origin [ 0 ] - a [ 0 ], origin [ 1 ] - a [ 1 ], origin [ 2 ] - a [ 2 ] };
	float u = f * ( s [ 0 ] * h [ 0 ] + s [ 1 ] * h [ 1 ] + s [ 2 ] * h [ 2 ] );

	if ( u < 0.0f || u > 1.0f )
		return -1.0f;

	float q [ 3 ] = { s [ 1 ] * e1 [ 2 ] - s [ 2 ] * e1 [ 1 ], s [ 2 ] * e1 [ 0 ] - s [ 0 ] * e1 [ 2 ], s [ 0 ] * e1 [ 1 ] - s [ 1 ] * e1 [ 0 ] };
	float v = f * ( direction [ 0 ] * q [ 0 ] + direction [ 1 ] * q [ 1 ] + direction [ 2 ] * q [ 2 ] );

	if ( v < 0.0f || u + v > 1.0f )
		return -1.0f;

	float t = f * ( e2 [ 0 ] * q [ 0 ] + e2 [ 1 ] * q [ 1 ] + e2 [ 2 ] * q [ 2 ] );

	return t > 1e-6f ? t : -1.0f;

}

float math::triangle_distance ( const float* p, const float* a, const float* b, const float* c ) {

	float closest [ 3 ];
	float weights [ 3 ];

	triangle_closest ( p, a, b, c, closest, weights );

	float d [ 3 ] = { p [ 0 ] - closest [ 0 ], p [ 1 ] - closest [ 1 ], p [ 2 ] - closest [ 2 ] };

	return sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

}

void math::triangle_closest ( const float* p, const float* a, const float* b, const float* c, float* closest, float* weights ) {

	float ab [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float ac [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float ap [ 3 ] = { p [ 0 ] - a [ 0 ], p [ 1 ] - a [ 1 ], p [ 2 ] - a [ 2 ] };

	auto dot = [ ] ( const float* x, const float* y ) { return x [ 0 ] * y [ 0 ] + x [ 1 ] * y [ 1 ] + x [ 2 ] * y [ 2 ]; };

	auto at = [ & ] ( float v, float w ) {

		for ( int32_t k = 0; k < 3; k++ )
			closest [ k ] = a [ k ] + ab [ k ] * v + ac [ k ] * w;

		weights [ 0 ] = 1.0f - v - w;
		weights [ 1 ] = v;
		weights [ 2 ] = w;

	};

	float d1 = dot ( ab, ap );
	float d2 = dot ( ac, ap );
	float bp [ 3 ] = { p [ 0 ] - b [ 0 ], p [ 1 ] - b [ 1 ], p [ 2 ] - b [ 2 ] };
	float d3 = dot ( ab, bp );
	float d4 = dot ( ac, bp );
	float cp [ 3 ] = { p [ 0 ] - c [ 0 ], p [ 1 ] - c [ 1 ], p [ 2 ] - c [ 2 ] };
	float d5 = dot ( ab, cp );
	float d6 = dot ( ac, cp );
	float vc = d1 * d4 - d3 * d2;
	float vb = d5 * d2 - d1 * d6;
	float va = d3 * d6 - d5 * d4;

	if ( d1 <= 0.0f && d2 <= 0.0f )
		at ( 0.0f, 0.0f );
	else if ( d3 >= 0.0f && d4 <= d3 )
		at ( 1.0f, 0.0f );
	else if ( d6 >= 0.0f && d5 <= d6 )
		at ( 0.0f, 1.0f );
	else if ( vc <= 0.0f && d1 >= 0.0f && d3 <= 0.0f )
		at ( d1 / ( d1 - d3 ), 0.0f );
	else if ( vb <= 0.0f && d2 >= 0.0f && d6 <= 0.0f )
		at ( 0.0f, d2 / ( d2 - d6 ) );
	else if ( va <= 0.0f && ( d4 - d3 ) >= 0.0f && ( d5 - d6 ) >= 0.0f ) {

		float w = ( d4 - d3 ) / ( ( d4 - d3 ) + ( d5 - d6 ) );

		at ( 1.0f - w, w );

	} else {

		float total = va + vb + vc;
		float scale = abs ( total ) > 1e-30f ? 1.0f / total : 0.0f;

		at ( vb * scale, vc * scale );

	}

}

float math::segment_distance ( vec2 p, vec2 a, vec2 b ) {

	float dx = b.x - a.x;
	float dy = b.y - a.y;
	float length = dx * dx + dy * dy;
	float t = length > 1e-12f ? saturate ( ( ( p.x - a.x ) * dx + ( p.y - a.y ) * dy ) / length ) : 0.0f;
	float ex = a.x + dx * t - p.x;
	float ey = a.y + dy * t - p.y;

	return sqrt ( ex * ex + ey * ey );

}