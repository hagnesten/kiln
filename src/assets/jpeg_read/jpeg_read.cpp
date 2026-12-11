#include "assets/jpeg_read/jpeg_read.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

bool assets::is_jpeg ( const uint8_t* data, uint64_t size ) {

	return data && size > 4 && data [ 0 ] == 0xFF && data [ 1 ] == 0xD8 && data [ 2 ] == 0xFF;

}

void assets::jpeg_set_codes ( jpeg_codes& codes, const uint8_t* counts, const uint8_t* values, int32_t total ) {

	int32_t code = 0;
	int32_t index = 0;

	codes = jpeg_codes ( );

	for ( int32_t length = 1; length <= 16; length++ ) {

		codes.counts [ length ] = counts [ length - 1 ];
		codes.first [ length ] = code;
		codes.start [ length ] = index;
		code = ( code + counts [ length - 1 ] ) << 1;
		index += counts [ length - 1 ];

	}

	for ( int32_t i = 0; i < total && i < 256; i++ )
		codes.values [ i ] = values [ i ];

	codes.set = true;

}

void assets::jpeg_standard_codes ( jpeg_codes* dc, jpeg_codes* ac ) {

	const uint8_t dc_light [ 16 ] = { 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 };
	const uint8_t dc_color [ 16 ] = { 0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 };
	const uint8_t dc_values [ 12 ] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
	const uint8_t ac_light [ 16 ] = { 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7D };
	const uint8_t ac_color [ 16 ] = { 0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77 };
	const uint8_t ac_light_values [ 162 ] = {
		0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0,
		0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, 0x19, 0x1A, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
		0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0x89,
		0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3, 0xC4, 0xC5,
		0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
		0xF9, 0xFA };
	const uint8_t ac_color_values [ 162 ] = {
		0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0,
		0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25, 0xF1, 0x17, 0x18, 0x19, 0x1A, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48,
		0x49, 0x4A, 0x53, 0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A, 0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7A, 0x82, 0x83, 0x84, 0x85, 0x86, 0x87,
		0x88, 0x89, 0x8A, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6, 0xA7, 0xA8, 0xA9, 0xAA, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xC2, 0xC3,
		0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8,
		0xF9, 0xFA };

	jpeg_set_codes ( dc [ 0 ], dc_light, dc_values, 12 );
	jpeg_set_codes ( dc [ 1 ], dc_color, dc_values, 12 );
	jpeg_set_codes ( ac [ 0 ], ac_light, ac_light_values, 162 );
	jpeg_set_codes ( ac [ 1 ], ac_color, ac_color_values, 162 );

}

int32_t assets::jpeg_take ( jpeg_stream& stream, int32_t count ) {

	while ( stream.held < count ) {

		uint32_t next = 0;

		if ( !stream.ended && stream.at < stream.size ) {

			next = stream.data [ stream.at ];

			if ( next == 0xFF ) {

				if ( stream.at + 1 < stream.size && stream.data [ stream.at + 1 ] == 0x00 )
					stream.at += 2;
				else {

					stream.ended = true;
					next = 0;

				}

			} else
				stream.at++;

		}

		stream.bits = ( stream.bits << 8 ) | next;
		stream.held += 8;

	}

	stream.held -= count;

	return static_cast < int32_t > ( ( stream.bits >> stream.held ) & ( ( 1u << count ) - 1u ) );

}

int32_t assets::jpeg_symbol ( jpeg_stream& stream, const jpeg_codes& codes ) {

	int32_t code = 0;

	for ( int32_t length = 1; length <= 16; length++ ) {

		code = ( code << 1 ) | jpeg_take ( stream, 1 );

		int32_t offset = code - codes.first [ length ];

		if ( offset >= 0 && offset < codes.counts [ length ] )
			return codes.values [ ( codes.start [ length ] + offset ) & 255 ];

	}

	return -1;

}

int32_t assets::jpeg_extend ( int32_t value, int32_t size ) {

	return size > 0 && value < ( 1 << ( size - 1 ) ) ? value - ( 1 << size ) + 1 : value;

}

void assets::jpeg_inverse ( const float* block, uint8_t* out, int32_t stride ) {

	float waves [ 64 ];
	float rows [ 64 ];

	for ( int32_t x = 0; x < 8; x++ )
		for ( int32_t u = 0; u < 8; u++ )
			waves [ x * 8 + u ] = ( u == 0 ? 0.353553391f : 0.5f ) * math::cos ( static_cast < float > ( ( 2 * x + 1 ) * u ) * 0.196349541f );

	for ( int32_t v = 0; v < 8; v++ )
		for ( int32_t x = 0; x < 8; x++ ) {

			float sum = 0.0f;

			for ( int32_t u = 0; u < 8; u++ )
				sum += block [ v * 8 + u ] * waves [ x * 8 + u ];

			rows [ v * 8 + x ] = sum;

		}

	for ( int32_t y = 0; y < 8; y++ )
		for ( int32_t x = 0; x < 8; x++ ) {

			float sum = 0.0f;

			for ( int32_t v = 0; v < 8; v++ )
				sum += rows [ v * 8 + x ] * waves [ y * 8 + v ];

			out [ y * stride + x ] = static_cast < uint8_t > ( base::clamp ( sum + 128.5f, 0.0f, 255.0f ) );

		}

}

bool assets::decode_jpeg ( const uint8_t* data, uint64_t size, loader::picture& out ) {

	const uint8_t zigzag [ 64 ] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
	float quants [ 4 ] [ 64 ] = { };
	jpeg_codes dc [ 4 ];
	jpeg_codes ac [ 4 ];
	jpeg_part parts [ 3 ];
	int32_t part_count = 0;
	int32_t width = 0;
	int32_t height = 0;
	int32_t most_wide = 1;
	int32_t most_tall = 1;
	int32_t restart = 0;
	uint64_t at = 2;

	out = loader::picture ( );

	if ( !is_jpeg ( data, size ) )
		return false;

	jpeg_standard_codes ( dc, ac );

	while ( at + 4 <= size ) {

		if ( data [ at ] != 0xFF ) {

			at++;

			continue;

		}

		uint8_t marker = data [ at + 1 ];

		if ( marker == 0xFF || marker == 0x00 || ( marker >= 0xD0 && marker <= 0xD8 ) ) {

			at += marker == 0xFF ? 1 : 2;

			continue;

		}

		if ( marker == 0xD9 )
			return false;

		uint64_t length = ( static_cast < uint64_t > ( data [ at + 2 ] ) << 8 ) | data [ at + 3 ];
		const uint8_t* body = data + at + 4;

		if ( length < 2 || at + 2 + length > size )
			return false;

		uint64_t body_size = length - 2;

		if ( marker == 0xDB ) {

			for ( uint64_t p = 0; p < body_size; ) {

				int32_t precise = body [ p ] >> 4;
				int32_t slot = body [ p ] & 15;
				uint64_t need = precise ? 128 : 64;

				p++;

				if ( slot > 3 || p + need > body_size )
					return false;

				for ( int32_t i = 0; i < 64; i++ )
					quants [ slot ] [ zigzag [ i ] ] = precise ? static_cast < float > ( ( body [ p + static_cast < uint64_t > ( i ) * 2 ] << 8 ) | body [ p + static_cast < uint64_t > ( i ) * 2 + 1 ] ) : static_cast < float > ( body [ p + static_cast < uint64_t > ( i ) ] );

				p += need;

			}

		} else if ( marker == 0xC4 ) {

			for ( uint64_t p = 0; p + 17 <= body_size; ) {

				int32_t kind = body [ p ] >> 4;
				int32_t slot = body [ p ] & 15;
				int32_t total = 0;

				for ( int32_t i = 0; i < 16; i++ )
					total += body [ p + 1 + static_cast < uint64_t > ( i ) ];

				if ( slot > 3 || kind > 1 || total > 256 || p + 17 + static_cast < uint64_t > ( total ) > body_size )
					return false;

				jpeg_set_codes ( kind == 0 ? dc [ slot ] : ac [ slot ], body + p + 1, body + p + 17, total );
				p += 17 + static_cast < uint64_t > ( total );

			}

		} else if ( marker == 0xC0 || marker == 0xC1 ) {

			if ( body_size < 6 || body [ 0 ] != 8 )
				return false;

			height = ( body [ 1 ] << 8 ) | body [ 2 ];
			width = ( body [ 3 ] << 8 ) | body [ 4 ];
			part_count = body [ 5 ];

			if ( width < 1 || height < 1 || width > jpeg_side_limit || height > jpeg_side_limit || ( part_count != 1 && part_count != 3 ) || body_size < 6 + static_cast < uint64_t > ( part_count ) * 3 )
				return false;

			for ( int32_t c = 0; c < part_count; c++ ) {

				jpeg_part& part = parts [ c ];

				part.id = body [ 6 + c * 3 ];
				part.wide = body [ 7 + c * 3 ] >> 4;
				part.tall = body [ 7 + c * 3 ] & 15;
				part.quant = body [ 8 + c * 3 ] & 3;

				if ( part.wide < 1 || part.wide > 4 || part.tall < 1 || part.tall > 4 )
					return false;

				most_wide = base::max ( most_wide, part.wide );
				most_tall = base::max ( most_tall, part.tall );

			}

		} else if ( marker >= 0xC2 && marker <= 0xCF && marker != 0xC8 && marker != 0xCC )
			return false;
		else if ( marker == 0xDD && body_size >= 2 )
			restart = ( body [ 0 ] << 8 ) | body [ 1 ];
		else if ( marker == 0xDA ) {

			if ( part_count == 0 || body_size < 1 || body [ 0 ] != part_count || body_size < 1 + static_cast < uint64_t > ( part_count ) * 2 )
				return false;

			for ( int32_t c = 0; c < part_count; c++ ) {

				parts [ c ].dc = ( body [ 2 + c * 2 ] >> 4 ) & 3;
				parts [ c ].ac = body [ 2 + c * 2 ] & 3;

			}

			at += 2 + length;

			break;

		}

		at += 2 + length;

	}

	if ( part_count == 0 || at >= size )
		return false;

	int32_t columns = ( width + most_wide * 8 - 1 ) / ( most_wide * 8 );
	int32_t rows = ( height + most_tall * 8 - 1 ) / ( most_tall * 8 );

	for ( int32_t c = 0; c < part_count; c++ ) {

		parts [ c ].width = columns * parts [ c ].wide * 8;
		parts [ c ].height = rows * parts [ c ].tall * 8;
		parts [ c ].plane.fill ( static_cast < size_t > ( parts [ c ].width ) * static_cast < size_t > ( parts [ c ].height ), 128 );

	}

	jpeg_stream stream;
	int32_t until_restart = restart;

	stream.data = data;
	stream.size = size;
	stream.at = at;

	for ( int32_t row = 0; row < rows; row++ )
		for ( int32_t column = 0; column < columns; column++ ) {

			if ( restart > 0 && until_restart == 0 ) {

				stream.held = 0;
				stream.bits = 0;
				stream.ended = false;

				while ( stream.at + 1 < size && !( data [ stream.at ] == 0xFF && data [ stream.at + 1 ] >= 0xD0 && data [ stream.at + 1 ] <= 0xD7 ) )
					stream.at++;

				stream.at += 2;
				until_restart = restart;

				for ( int32_t c = 0; c < part_count; c++ )
					parts [ c ].previous = 0;

			}

			until_restart--;

			for ( int32_t c = 0; c < part_count; c++ ) {

				jpeg_part& part = parts [ c ];

				for ( int32_t by = 0; by < part.tall; by++ )
					for ( int32_t bx = 0; bx < part.wide; bx++ ) {

						float block [ 64 ] = { };
						int32_t size_class = jpeg_symbol ( stream, dc [ part.dc ] );

						if ( size_class < 0 || size_class > 16 )
							return false;

						part.previous += size_class ? jpeg_extend ( jpeg_take ( stream, size_class ), size_class ) : 0;
						block [ 0 ] = static_cast < float > ( part.previous ) * quants [ part.quant ] [ 0 ];

						for ( int32_t k = 1; k < 64; ) {

							int32_t symbol = jpeg_symbol ( stream, ac [ part.ac ] );

							if ( symbol < 0 )
								return false;

							int32_t run = symbol >> 4;
							int32_t bits = symbol & 15;

							if ( bits == 0 ) {

								if ( run != 15 )
									break;

								k += 16;

								continue;

							}

							k += run;

							if ( k > 63 )
								return false;

							block [ zigzag [ k ] ] = static_cast < float > ( jpeg_extend ( jpeg_take ( stream, bits ), bits ) ) * quants [ part.quant ] [ zigzag [ k ] ];
							k++;

						}

						jpeg_inverse ( block, part.plane.data ( ) + static_cast < size_t > ( ( row * part.tall + by ) * 8 ) * static_cast < size_t > ( part.width ) + static_cast < size_t > ( ( column * part.wide + bx ) * 8 ), part.width );

					}

			}

		}

	out.width = width;
	out.height = height;
	out.bgra.resize_raw ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ ) {

			float value [ 3 ] = { 0.0f, 128.0f, 128.0f };
			uint8_t* pixel = out.bgra.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 4;

			for ( int32_t c = 0; c < part_count; c++ ) {

				const jpeg_part& part = parts [ c ];
				int32_t sx = x * part.wide / most_wide;
				int32_t sy = y * part.tall / most_tall;

				value [ c ] = static_cast < float > ( part.plane [ static_cast < size_t > ( sy ) * static_cast < size_t > ( part.width ) + static_cast < size_t > ( sx ) ] );

			}

			float red = value [ 0 ] + 1.402f * ( value [ 2 ] - 128.0f );
			float green = value [ 0 ] - 0.344136f * ( value [ 1 ] - 128.0f ) - 0.714136f * ( value [ 2 ] - 128.0f );
			float blue = value [ 0 ] + 1.772f * ( value [ 1 ] - 128.0f );

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( blue + 0.5f, 0.0f, 255.0f ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( green + 0.5f, 0.0f, 255.0f ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( red + 0.5f, 0.0f, 255.0f ) );
			pixel [ 3 ] = 255;

		}

	return true;

}