#include "assets/hdr/hdr.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool assets::read_hdr ( const uint8_t* data, uint64_t size, hdr_image& out ) {

	out = hdr_image ( );

	if ( !data || size < 16 || data [ 0 ] != '#' || data [ 1 ] != '?' )
		return false;

	uint64_t at = 0;
	bool blank = false;

	while ( at < size && !blank ) {

		uint64_t start = at;

		while ( at < size && data [ at ] != '\n' )
			at++;

		blank = at == start;
		at++;

	}

	if ( at >= size )
		return false;

	int32_t numbers [ 2 ] = { };
	bool flipped = false;
	bool rotated = false;

	for ( int32_t n = 0; n < 2; n++ ) {

		while ( at < size && data [ at ] != 'Y' && data [ at ] != 'X' )
			at++;

		if ( at + 2 >= size )
			return false;

		if ( n == 0 ) {

			rotated = data [ at ] == 'X';
			flipped = at > 0 && data [ at - 1 ] == '+';

		}

		at++;

		while ( at < size && data [ at ] == ' ' )
			at++;

		while ( at < size && data [ at ] >= '0' && data [ at ] <= '9' )
			numbers [ n ] = numbers [ n ] * 10 + ( data [ at++ ] - '0' );

	}

	while ( at < size && data [ at ] != '\n' )
		at++;

	at++;

	if ( rotated || numbers [ 0 ] <= 0 || numbers [ 1 ] <= 0 || numbers [ 0 ] > hdr_size_limit || numbers [ 1 ] > hdr_size_limit )
		return false;

	int32_t height = numbers [ 0 ];
	int32_t width = numbers [ 1 ];
	base::list < uint8_t > row;

	row.resize ( static_cast < size_t > ( width ) * 4 );
	out.rgb.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 3 );

	for ( int32_t y = 0; y < height; y++ ) {

		if ( at + 4 <= size && data [ at ] == 2 && data [ at + 1 ] == 2 && ( ( data [ at + 2 ] << 8 ) | data [ at + 3 ] ) == width && width >= 8 && width < 32768 ) {

			at += 4;

			for ( int32_t channel = 0; channel < 4; channel++ ) {

				int32_t x = 0;

				while ( x < width ) {

					if ( at >= size )
						return false;

					int32_t count = data [ at++ ];

					if ( count > 128 ) {

						count -= 128;

						if ( at >= size || x + count > width )
							return false;

						uint8_t value = data [ at++ ];

						for ( int32_t k = 0; k < count; k++ )
							row [ static_cast < size_t > ( ( x++ ) * 4 + channel ) ] = value;

					} else {

						if ( count == 0 || at + static_cast < uint64_t > ( count ) > size || x + count > width )
							return false;

						for ( int32_t k = 0; k < count; k++ )
							row [ static_cast < size_t > ( ( x++ ) * 4 + channel ) ] = data [ at++ ];

					}

				}

			}

		} else {

			if ( at + static_cast < uint64_t > ( width ) * 4 > size )
				return false;

			for ( int32_t i = 0; i < width * 4; i++ )
				row [ static_cast < size_t > ( i ) ] = data [ at++ ];

		}

		int32_t target = flipped ? height - 1 - y : y;

		for ( int32_t x = 0; x < width; x++ ) {

			const uint8_t* texel = row.data ( ) + static_cast < size_t > ( x ) * 4;
			float scale = texel [ 3 ] ? math::pow ( 2.0f, static_cast < float > ( texel [ 3 ] ) - 136.0f ) : 0.0f;
			float* pixel = out.rgb.data ( ) + ( static_cast < size_t > ( target ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 3;

			for ( int32_t k = 0; k < 3; k++ )
				pixel [ k ] = ( static_cast < float > ( texel [ k ] ) + 0.5f ) * scale;

		}

	}

	out.width = width;
	out.height = height;

	return true;

}

void assets::write_hdr ( const hdr_image& image, base::list < uint8_t >& out ) {

	out.clear ( );

	const char* head = "#?RADIANCE\nFORMAT=32-bit_rle_rgbe\n\n-Y ";

	for ( const char* at = head; *at; at++ )
		out.push ( static_cast < uint8_t > ( *at ) );

	auto number = [ & ] ( int32_t value ) {

		char digits [ 12 ];
		int32_t n = 0;

		do {

			digits [ n++ ] = static_cast < char > ( '0' + value % 10 );
			value /= 10;

		} while ( value > 0 );

		while ( n > 0 )
			out.push ( static_cast < uint8_t > ( digits [ --n ] ) );

	};

	number ( image.height );

	const char* middle = " +X ";

	for ( const char* at = middle; *at; at++ )
		out.push ( static_cast < uint8_t > ( *at ) );

	number ( image.width );
	out.push ( '\n' );

	for ( int32_t i = 0; i + 2 < image.rgb.count ( ); i += 3 ) {

		float most = base::max ( image.rgb [ static_cast < size_t > ( i ) ], base::max ( image.rgb [ static_cast < size_t > ( i + 1 ) ], image.rgb [ static_cast < size_t > ( i + 2 ) ] ) );

		if ( most < 1e-32f ) {

			for ( int32_t k = 0; k < 4; k++ )
				out.push ( 0 );

			continue;

		}

		int32_t exponent = static_cast < int32_t > ( math::ceil ( math::log ( most ) / 0.69314718f + 1e-6f ) );
		float scale = math::pow ( 2.0f, static_cast < float > ( 8 - exponent ) );

		for ( int32_t k = 0; k < 3; k++ )
			out.push ( static_cast < uint8_t > ( base::clamp ( static_cast < int32_t > ( image.rgb [ static_cast < size_t > ( i + k ) ] * scale ), 0, 255 ) ) );

		out.push ( static_cast < uint8_t > ( base::clamp ( exponent + 128, 0, 255 ) ) );

	}

}

void assets::hdr_sample ( const hdr_image& image, const float* direction, float turn, float* out ) {

	out [ 0 ] = out [ 1 ] = out [ 2 ] = 0.0f;

	if ( image.width <= 0 || image.height <= 0 )
		return;

	float u = 0.5f + ( math::atan2 ( direction [ 1 ], direction [ 0 ] ) + turn ) / 6.2831853f;
	float v = math::acos ( base::max ( -1.0f, base::min ( 1.0f, direction [ 2 ] ) ) ) / 3.14159265f;

	u -= math::floor ( u );

	int32_t x = base::min ( static_cast < int32_t > ( u * static_cast < float > ( image.width ) ), image.width - 1 );
	int32_t y = base::min ( static_cast < int32_t > ( v * static_cast < float > ( image.height ) ), image.height - 1 );
	const float* pixel = image.rgb.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( x ) ) * 3;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = pixel [ k ];

}

void assets::hdr_average ( const hdr_image& image, float low, float high, float* out ) {

	double sum [ 3 ] = { };
	double weight = 0.0;

	out [ 0 ] = out [ 1 ] = out [ 2 ] = 0.0f;

	for ( int32_t y = 0; y < image.height; y++ ) {

		float z = math::cos ( ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( image.height ) * 3.14159265f );

		if ( z < low || z > high )
			continue;

		float area = math::sqrt ( base::max ( 0.0f, 1.0f - z * z ) );

		for ( int32_t x = 0; x < image.width; x++ ) {

			const float* pixel = image.rgb.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( x ) ) * 3;

			for ( int32_t k = 0; k < 3; k++ )
				sum [ k ] += static_cast < double > ( pixel [ k ] ) * area;

			weight += area;

		}

	}

	for ( int32_t k = 0; weight > 0.0 && k < 3; k++ )
		out [ k ] = static_cast < float > ( sum [ k ] / weight );

}