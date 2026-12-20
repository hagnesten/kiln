#include "render/trace/sun_table/sun_table.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

float render::sky_luminance ( const float* rgb ) {

	return rgb [ 0 ] * 0.2126f + rgb [ 1 ] * 0.7152f + rgb [ 2 ] * 0.0722f;

}

bool render::build_sun_table ( const assets::hdr_image& image, sun_table& out ) {

	out = sun_table ( );

	if ( image.width < 2 || image.height < 2 || image.rgb.count ( ) < image.width * image.height * 3 )
		return false;

	double weighted = 0.0;
	double area = 0.0;
	base::list < float > solid;

	solid.resize ( static_cast < size_t > ( image.height ) );

	for ( int32_t y = 0; y < image.height; y++ ) {

		float top = math::cos ( 3.14159265f * static_cast < float > ( y ) / static_cast < float > ( image.height ) );
		float bottom = math::cos ( 3.14159265f * static_cast < float > ( y + 1 ) / static_cast < float > ( image.height ) );

		solid [ static_cast < size_t > ( y ) ] = 6.2831853f / static_cast < float > ( image.width ) * ( top - bottom );

		for ( int32_t x = 0; x < image.width; x++ ) {

			weighted += static_cast < double > ( sky_luminance ( image.rgb.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( x ) ) * 3 ) ) * solid [ static_cast < size_t > ( y ) ];
			area += solid [ static_cast < size_t > ( y ) ];

		}

	}

	if ( weighted <= 0.0 || area <= 0.0 )
		return false;

	float threshold = static_cast < float > ( weighted / area ) * sun_share_floor;

	for ( int32_t round = 0; round < 40; round++ ) {

		int32_t count = 0;

		for ( int32_t i = 0; i < image.width * image.height && count <= sun_pixel_room; i++ )
			count += sky_luminance ( image.rgb.data ( ) + static_cast < size_t > ( i ) * 3 ) > threshold ? 1 : 0;

		if ( count <= sun_pixel_room )
			break;

		threshold *= 2.0f;

	}

	double running = 0.0;

	for ( int32_t i = 0; i < image.width * image.height; i++ ) {

		float lum = sky_luminance ( image.rgb.data ( ) + static_cast < size_t > ( i ) * 3 );

		if ( lum <= threshold )
			continue;

		running += static_cast < double > ( lum ) * solid [ static_cast < size_t > ( i / image.width ) ];
		out.pixels.push ( i );
		out.cumulative.push ( static_cast < float > ( running ) );

	}

	if ( out.pixels.empty ( ) || running <= 0.0 )
		return false;

	out.width = image.width;
	out.height = image.height;
	out.source = image.rgb.data ( );
	out.threshold = threshold;
	out.total = static_cast < float > ( running );
	out.share = static_cast < float > ( running / weighted );

	return true;

}

bool render::sun_bright ( const sun_table& table, const assets::hdr_image& image, const float* direction, float turn ) {

	if ( table.pixels.empty ( ) || image.width != table.width || image.height != table.height )
		return false;

	float u = 0.5f + ( math::atan2 ( direction [ 1 ], direction [ 0 ] ) + turn ) / 6.2831853f;
	float v = math::acos ( base::max ( -1.0f, base::min ( 1.0f, direction [ 2 ] ) ) ) / 3.14159265f;

	u -= math::floor ( u );

	int32_t x = base::min ( static_cast < int32_t > ( u * static_cast < float > ( image.width ) ), image.width - 1 );
	int32_t y = base::min ( static_cast < int32_t > ( v * static_cast < float > ( image.height ) ), image.height - 1 );

	return sky_luminance ( image.rgb.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( x ) ) * 3 ) > table.threshold;

}

bool render::sample_sun ( const sun_table& table, const assets::hdr_image& image, float turn, float pick, float across, float down, float* direction, float* radiance, float& pdf ) {

	pdf = 0.0f;

	if ( table.pixels.empty ( ) || table.total <= 0.0f || image.width != table.width || image.height != table.height )
		return false;

	float wanted = pick * table.total;
	int32_t low = 0;
	int32_t high = table.pixels.count ( ) - 1;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( table.cumulative [ static_cast < size_t > ( middle ) ] < wanted )
			low = middle + 1;
		else
			high = middle;

	}

	int32_t pixel = table.pixels [ static_cast < size_t > ( low ) ];
	int32_t x = pixel % image.width;
	int32_t y = pixel / image.width;
	const float* rgb = image.rgb.data ( ) + static_cast < size_t > ( pixel ) * 3;
	float lum = sky_luminance ( rgb );
	float top = math::cos ( 3.14159265f * static_cast < float > ( y ) / static_cast < float > ( image.height ) );
	float bottom = math::cos ( 3.14159265f * static_cast < float > ( y + 1 ) / static_cast < float > ( image.height ) );
	float height = top + ( bottom - top ) * down;
	float ring = math::sqrt ( base::max ( 0.0f, 1.0f - height * height ) );
	float u = ( static_cast < float > ( x ) + across ) / static_cast < float > ( image.width );
	float phi = ( u - 0.5f ) * 6.2831853f - turn;
	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( phi, sine, cosine );
	direction [ 0 ] = ring * cosine;
	direction [ 1 ] = ring * sine;
	direction [ 2 ] = height;

	for ( int32_t k = 0; k < 3; k++ )
		radiance [ k ] = rgb [ k ];

	pdf = lum / table.total;

	return pdf > 0.0f;

}