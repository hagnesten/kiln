#include "render/jpeg/jpeg.h"
#include "base/math/math.h"

const uint8_t render::jpeg_zigzag [ 64 ] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };

const float render::jpeg_cosines [ 64 ] = {
	1.0f, 0.98078528f, 0.92387953f, 0.83146961f, 0.70710678f, 0.55557023f, 0.38268343f, 0.19509032f,
	1.0f, 0.83146961f, 0.38268343f, -0.19509032f, -0.70710678f, -0.98078528f, -0.92387953f, -0.55557023f,
	1.0f, 0.55557023f, -0.38268343f, -0.98078528f, -0.70710678f, 0.19509032f, 0.92387953f, 0.83146961f,
	1.0f, 0.19509032f, -0.92387953f, -0.55557023f, 0.70710678f, 0.83146961f, -0.38268343f, -0.98078528f,
	1.0f, -0.19509032f, -0.92387953f, 0.55557023f, 0.70710678f, -0.83146961f, -0.38268343f, 0.98078528f,
	1.0f, -0.55557023f, -0.38268343f, 0.98078528f, -0.70710678f, -0.19509032f, 0.92387953f, -0.83146961f,
	1.0f, -0.83146961f, 0.38268343f, 0.19509032f, -0.70710678f, 0.98078528f, -0.92387953f, 0.55557023f,
	1.0f, -0.98078528f, 0.92387953f, -0.83146961f, 0.70710678f, -0.55557023f, 0.38268343f, -0.19509032f
};

void render::jpeg_put ( jpeg_bits& bits, uint32_t value, int32_t length ) {

	for ( int32_t i = length - 1; i >= 0; i-- ) {

		bits.buffer = ( bits.buffer << 1 ) | ( ( value >> i ) & 1u );
		bits.count++;

		if ( bits.count == 8 ) {

			uint8_t byte = static_cast < uint8_t > ( bits.buffer & 0xFFu );

			bits.out->push ( byte );

			if ( byte == 0xFF )
				bits.out->push ( 0 );

			bits.buffer = 0;
			bits.count = 0;

		}

	}

}

void render::jpeg_flush ( jpeg_bits& bits ) {

	while ( bits.count )
		jpeg_put ( bits, 1, 1 );

}

void render::jpeg_build ( const uint8_t* counts, const uint8_t* values, jpeg_table& out ) {

	uint16_t code = 0;
	int32_t at = 0;

	for ( int32_t length = 1; length <= 16; length++ ) {

		for ( int32_t i = 0; i < counts [ length - 1 ]; i++ ) {

			out.codes [ values [ at ] ] = code++;
			out.lengths [ values [ at ] ] = static_cast < uint8_t > ( length );
			at++;

		}

		code = static_cast < uint16_t > ( code << 1 );

	}

}

void render::jpeg_block ( jpeg_bits& bits, const float* block, const float* quant, int32_t& previous, const jpeg_table& dc, const jpeg_table& ac ) {

	float coefficients [ 64 ];
	float rows [ 64 ];

	for ( int32_t y = 0; y < 8; y++ )
		for ( int32_t u = 0; u < 8; u++ ) {

			float sum = 0.0f;

			for ( int32_t x = 0; x < 8; x++ )
				sum += block [ y * 8 + x ] * jpeg_cosines [ x * 8 + u ];

			rows [ y * 8 + u ] = sum * ( u ? 0.5f : 0.35355339f );

		}

	for ( int32_t u = 0; u < 8; u++ )
		for ( int32_t v = 0; v < 8; v++ ) {

			float sum = 0.0f;

			for ( int32_t y = 0; y < 8; y++ )
				sum += rows [ y * 8 + u ] * jpeg_cosines [ y * 8 + v ];

			coefficients [ v * 8 + u ] = sum * ( v ? 0.5f : 0.35355339f );

		}

	int32_t quantized [ 64 ];

	for ( int32_t k = 0; k < 64; k++ ) {

		float value = coefficients [ jpeg_zigzag [ k ] ] / quant [ jpeg_zigzag [ k ] ];

		quantized [ k ] = static_cast < int32_t > ( value < 0.0f ? value - 0.5f : value + 0.5f );

	}

	auto category = [ ] ( int32_t value ) {

		int32_t magnitude = value < 0 ? -value : value;
		int32_t size = 0;

		while ( magnitude ) {

			size++;
			magnitude >>= 1;

		}

		return size;

	};
	auto amplitude = [ & ] ( int32_t value, int32_t size ) {

		jpeg_put ( bits, static_cast < uint32_t > ( value < 0 ? value + ( 1 << size ) - 1 : value ), size );

	};

	int32_t diff = quantized [ 0 ] - previous;
	int32_t size = category ( diff );

	previous = quantized [ 0 ];
	jpeg_put ( bits, dc.codes [ size ], dc.lengths [ size ] );

	if ( size )
		amplitude ( diff, size );

	int32_t run = 0;

	for ( int32_t k = 1; k < 64; k++ ) {

		if ( !quantized [ k ] ) {

			run++;

			continue;

		}

		while ( run > 15 ) {

			jpeg_put ( bits, ac.codes [ 0xF0 ], ac.lengths [ 0xF0 ] );
			run -= 16;

		}

		int32_t bits_needed = category ( quantized [ k ] );
		int32_t symbol = ( run << 4 ) | bits_needed;

		jpeg_put ( bits, ac.codes [ symbol ], ac.lengths [ symbol ] );
		amplitude ( quantized [ k ], bits_needed );
		run = 0;

	}

	if ( run )
		jpeg_put ( bits, ac.codes [ 0 ], ac.lengths [ 0 ] );

}

void render::jpeg_bytes ( const uint8_t* bgra, int32_t width, int32_t height, int32_t quality, base::list < uint8_t >& out ) {

	const uint8_t luma_quant [ 64 ] = { 16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99 };
	const uint8_t chroma_quant [ 64 ] = { 17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99 };
	const uint8_t dc_luma_counts [ 16 ] = { 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 };
	const uint8_t dc_chroma_counts [ 16 ] = { 0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 };
	const uint8_t dc_values [ 12 ] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
	const uint8_t ac_luma_counts [ 16 ] = { 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7D };
	const uint8_t ac_chroma_counts [ 16 ] = { 0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77 };
	const uint8_t ac_luma_values [ 162 ] = {
		0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0,
		0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
		0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
		0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5,
		0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
		0xF9, 0xFA };
	const uint8_t ac_chroma_values [ 162 ] = {
		0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0,
		0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
		0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
		0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3,
		0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
		0xF9, 0xFA };

	int32_t level = quality < 1 ? 1 : quality > 100 ? 100 : quality;
	int32_t factor = level < 50 ? 5000 / level : 200 - level * 2;
	uint8_t tables [ 2 ] [ 64 ];
	float quant [ 2 ] [ 64 ];

	for ( int32_t k = 0; k < 64; k++ ) {

		const uint8_t* sources [ 2 ] = { luma_quant, chroma_quant };

		for ( int32_t t = 0; t < 2; t++ ) {

			int32_t value = ( sources [ t ] [ k ] * factor + 50 ) / 100;

			value = value < 1 ? 1 : value > 255 ? 255 : value;
			tables [ t ] [ k ] = static_cast < uint8_t > ( value );
			quant [ t ] [ k ] = static_cast < float > ( value );

		}

	}

	jpeg_table dc [ 2 ];
	jpeg_table ac [ 2 ];

	jpeg_build ( dc_luma_counts, dc_values, dc [ 0 ] );
	jpeg_build ( dc_chroma_counts, dc_values, dc [ 1 ] );
	jpeg_build ( ac_luma_counts, ac_luma_values, ac [ 0 ] );
	jpeg_build ( ac_chroma_counts, ac_chroma_values, ac [ 1 ] );

	out.clear ( );

	auto marker = [ & ] ( uint8_t code ) {

		out.push ( 0xFF );
		out.push ( code );

	};
	auto word = [ & ] ( int32_t value ) {

		out.push ( static_cast < uint8_t > ( value >> 8 ) );
		out.push ( static_cast < uint8_t > ( value & 0xFF ) );

	};

	marker ( 0xD8 );
	marker ( 0xDB );
	word ( 2 + 65 * 2 );

	for ( int32_t t = 0; t < 2; t++ ) {

		out.push ( static_cast < uint8_t > ( t ) );

		for ( int32_t k = 0; k < 64; k++ )
			out.push ( tables [ t ] [ jpeg_zigzag [ k ] ] );

	}

	marker ( 0xC0 );
	word ( 17 );
	out.push ( 8 );
	word ( height );
	word ( width );
	out.push ( 3 );

	for ( int32_t c = 0; c < 3; c++ ) {

		out.push ( static_cast < uint8_t > ( c + 1 ) );
		out.push ( 0x11 );
		out.push ( static_cast < uint8_t > ( c ? 1 : 0 ) );

	}

	const uint8_t* counts [ 4 ] = { dc_luma_counts, ac_luma_counts, dc_chroma_counts, ac_chroma_counts };
	const uint8_t* values [ 4 ] = { dc_values, ac_luma_values, dc_values, ac_chroma_values };
	const uint8_t classes [ 4 ] = { 0x00, 0x10, 0x01, 0x11 };

	for ( int32_t t = 0; t < 4; t++ ) {

		int32_t total = 0;

		for ( int32_t i = 0; i < 16; i++ )
			total += counts [ t ] [ i ];

		marker ( 0xC4 );
		word ( 2 + 1 + 16 + total );
		out.push ( classes [ t ] );

		for ( int32_t i = 0; i < 16; i++ )
			out.push ( counts [ t ] [ i ] );

		for ( int32_t i = 0; i < total; i++ )
			out.push ( values [ t ] [ i ] );

	}

	marker ( 0xDA );
	word ( 12 );
	out.push ( 3 );

	for ( int32_t c = 0; c < 3; c++ ) {

		out.push ( static_cast < uint8_t > ( c + 1 ) );
		out.push ( static_cast < uint8_t > ( c ? 0x11 : 0x00 ) );

	}

	out.push ( 0 );
	out.push ( 63 );
	out.push ( 0 );

	jpeg_bits bits;
	int32_t previous [ 3 ] = { };

	bits.out = &out;

	for ( int32_t by = 0; by < height; by += 8 )
		for ( int32_t bx = 0; bx < width; bx += 8 ) {

			float blocks [ 3 ] [ 64 ];

			for ( int32_t y = 0; y < 8; y++ )
				for ( int32_t x = 0; x < 8; x++ ) {

					int32_t px = bx + x < width ? bx + x : width - 1;
					int32_t py = by + y < height ? by + y : height - 1;
					const uint8_t* p = bgra + ( static_cast < size_t > ( py ) * static_cast < size_t > ( width ) + static_cast < size_t > ( px ) ) * 4;
					float b = p [ 0 ];
					float g = p [ 1 ];
					float r = p [ 2 ];

					blocks [ 0 ] [ y * 8 + x ] = 0.299f * r + 0.587f * g + 0.114f * b - 128.0f;
					blocks [ 1 ] [ y * 8 + x ] = -0.168736f * r - 0.331264f * g + 0.5f * b;
					blocks [ 2 ] [ y * 8 + x ] = 0.5f * r - 0.418688f * g - 0.081312f * b;

				}

			for ( int32_t c = 0; c < 3; c++ )
				jpeg_block ( bits, blocks [ c ], quant [ c ? 1 : 0 ], previous [ c ], dc [ c ? 1 : 0 ], ac [ c ? 1 : 0 ] );

		}

	jpeg_flush ( bits );
	marker ( 0xD9 );

}