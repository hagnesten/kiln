#include "assets/pencil_fill/pencil_fill.h"
#include "render/trace/scene/scene.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const wchar_t* const assets::pencil_fill_style_names [ pencil_fill_style_count ] = { L"flat", L"linear", L"radial", L"picture" };

int32_t assets::find_pencil_fill_style ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < pencil_fill_style_count; k++ )
		if ( !base::compare_folded ( name, pencil_fill_style_names [ k ] ) )
			return k;

	return -1;

}

bool assets::make_pencil_fill_frame ( const base::list < float >& points, pencil_fill_frame& out ) {

	out = pencil_fill_frame ( );

	int32_t count = points.count ( ) / 3;

	if ( count < 3 )
		return false;

	float normal [ 3 ] = { };

	for ( int32_t i = 0; i < count; i++ ) {

		const float* a = points.data ( ) + static_cast < size_t > ( i ) * 3;
		const float* b = points.data ( ) + static_cast < size_t > ( ( i + 1 ) % count ) * 3;

		normal [ 0 ] += ( a [ 1 ] - b [ 1 ] ) * ( a [ 2 ] + b [ 2 ] );
		normal [ 1 ] += ( a [ 2 ] - b [ 2 ] ) * ( a [ 0 ] + b [ 0 ] );
		normal [ 2 ] += ( a [ 0 ] - b [ 0 ] ) * ( a [ 1 ] + b [ 1 ] );

	}

	float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

	if ( length < 1e-12f )
		return false;

	for ( float& value : normal )
		value /= length;

	int32_t least = 0;

	for ( int32_t k = 1; k < 3; k++ )
		if ( math::abs ( normal [ k ] ) < math::abs ( normal [ least ] ) )
			least = k;

	float helper [ 3 ] = { least == 0 ? 1.0f : 0.0f, least == 1 ? 1.0f : 0.0f, least == 2 ? 1.0f : 0.0f };
	float along = helper [ 0 ] * normal [ 0 ] + helper [ 1 ] * normal [ 1 ] + helper [ 2 ] * normal [ 2 ];
	float u_length = 0.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		out.axis_u [ k ] = helper [ k ] - normal [ k ] * along;
		u_length += out.axis_u [ k ] * out.axis_u [ k ];

	}

	u_length = math::sqrt ( u_length );

	for ( float& value : out.axis_u )
		value /= base::max ( u_length, 1e-12f );

	out.axis_v [ 0 ] = normal [ 1 ] * out.axis_u [ 2 ] - normal [ 2 ] * out.axis_u [ 1 ];
	out.axis_v [ 1 ] = normal [ 2 ] * out.axis_u [ 0 ] - normal [ 0 ] * out.axis_u [ 2 ];
	out.axis_v [ 2 ] = normal [ 0 ] * out.axis_u [ 1 ] - normal [ 1 ] * out.axis_u [ 0 ];

	for ( int32_t k = 0; k < 3; k++ )
		out.origin [ k ] = points [ static_cast < size_t > ( k ) ];

	out.low [ 0 ] = out.low [ 1 ] = 1e30f;
	out.high [ 0 ] = out.high [ 1 ] = -1e30f;

	for ( int32_t i = 0; i < count; i++ ) {

		const float* p = points.data ( ) + static_cast < size_t > ( i ) * 3;
		float d [ 3 ] = { p [ 0 ] - out.origin [ 0 ], p [ 1 ] - out.origin [ 1 ], p [ 2 ] - out.origin [ 2 ] };
		float u = d [ 0 ] * out.axis_u [ 0 ] + d [ 1 ] * out.axis_u [ 1 ] + d [ 2 ] * out.axis_u [ 2 ];
		float v = d [ 0 ] * out.axis_v [ 0 ] + d [ 1 ] * out.axis_v [ 1 ] + d [ 2 ] * out.axis_v [ 2 ];

		out.low [ 0 ] = base::min ( out.low [ 0 ], u );
		out.low [ 1 ] = base::min ( out.low [ 1 ], v );
		out.high [ 0 ] = base::max ( out.high [ 0 ], u );
		out.high [ 1 ] = base::max ( out.high [ 1 ], v );

	}

	return out.high [ 0 ] > out.low [ 0 ] && out.high [ 1 ] > out.low [ 1 ];

}

void assets::pencil_fill_uv ( const pencil_fill_frame& frame, const float* point, float* uv ) {

	float d [ 3 ] = { point [ 0 ] - frame.origin [ 0 ], point [ 1 ] - frame.origin [ 1 ], point [ 2 ] - frame.origin [ 2 ] };
	float u = d [ 0 ] * frame.axis_u [ 0 ] + d [ 1 ] * frame.axis_u [ 1 ] + d [ 2 ] * frame.axis_u [ 2 ];
	float v = d [ 0 ] * frame.axis_v [ 0 ] + d [ 1 ] * frame.axis_v [ 1 ] + d [ 2 ] * frame.axis_v [ 2 ];

	uv [ 0 ] = ( u - frame.low [ 0 ] ) / base::max ( frame.high [ 0 ] - frame.low [ 0 ], 1e-9f );
	uv [ 1 ] = ( v - frame.low [ 1 ] ) / base::max ( frame.high [ 1 ] - frame.low [ 1 ], 1e-9f );

}

void assets::pencil_fill_shade ( const pencil_line& line, float u, float v, const loader::picture* picture, float* out ) {

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = line.color [ k ];

	float t = -1.0f;

	if ( line.fill_style == 1 ) {

		float s = 0.0f;
		float c = 1.0f;

		math::sin_cos ( math::radians ( line.fill_angle ), s, c );

		float span = 0.5f * ( math::abs ( c ) + math::abs ( s ) );

		t = ( ( u - 0.5f ) * c + ( v - 0.5f ) * s ) / base::max ( span, 1e-6f ) * 0.5f + 0.5f;

	} else if ( line.fill_style == 2 )
		t = math::sqrt ( ( u - 0.5f ) * ( u - 0.5f ) + ( v - 0.5f ) * ( v - 0.5f ) ) * 2.0f;
	else if ( line.fill_style == 3 && picture && picture->width > 0 && picture->height > 0 && picture->bgra.count ( ) >= picture->width * picture->height * 4 ) {

		float x = base::clamp ( u, 0.0f, 1.0f ) * static_cast < float > ( picture->width - 1 );
		float y = base::clamp ( 1.0f - v, 0.0f, 1.0f ) * static_cast < float > ( picture->height - 1 );
		int32_t x0 = static_cast < int32_t > ( x );
		int32_t y0 = static_cast < int32_t > ( y );
		int32_t x1 = base::min ( x0 + 1, picture->width - 1 );
		int32_t y1 = base::min ( y0 + 1, picture->height - 1 );
		float fx = x - static_cast < float > ( x0 );
		float fy = y - static_cast < float > ( y0 );

		for ( int32_t k = 0; k < 3; k++ ) {

			auto texel = [ & ] ( int32_t px, int32_t py ) { return static_cast < float > ( picture->bgra [ ( static_cast < size_t > ( py ) * static_cast < size_t > ( picture->width ) + static_cast < size_t > ( px ) ) * 4 + static_cast < size_t > ( 2 - k ) ] ) / 255.0f; };

			float top = texel ( x0, y0 ) + ( texel ( x1, y0 ) - texel ( x0, y0 ) ) * fx;
			float bottom = texel ( x0, y1 ) + ( texel ( x1, y1 ) - texel ( x0, y1 ) ) * fx;

			out [ k ] = top + ( bottom - top ) * fy;

		}

		return;

	}

	if ( t < 0.0f )
		return;

	t = base::clamp ( t, 0.0f, 1.0f );

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = line.color [ k ] + ( line.fill_second [ k ] - line.color [ k ] ) * t;

}

void assets::pencil_fill_rgba ( const pencil_line& line, const loader::picture* picture, int32_t size, base::list < uint8_t >& out ) {

	out.clear ( );
	out.reserve ( static_cast < size_t > ( size ) * static_cast < size_t > ( size ) * 4 );

	for ( int32_t y = 0; y < size; y++ )
		for ( int32_t x = 0; x < size; x++ ) {

			float rgb [ 3 ];

			pencil_fill_shade ( line, ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( size ), ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( size ), picture, rgb );

			for ( float value : rgb )
				out.push ( static_cast < uint8_t > ( render::linear_to_srgb ( base::clamp ( value, 0.0f, 1.0f ) ) * 255.0f + 0.5f ) );

			out.push ( 255 );

		}

}