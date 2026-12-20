#include "assets/exr_read/exr_read.h"
#include "base/inflate/inflate.h"

float assets::exr_half ( uint16_t value ) {

	uint32_t sign = static_cast < uint32_t > ( value & 0x8000 ) << 16;
	int32_t exponent = ( value >> 10 ) & 0x1F;
	uint32_t mantissa = value & 0x3FF;
	uint32_t bits = 0;

	if ( exponent == 0x1F )
		bits = sign | 0x7F800000 | ( mantissa << 13 );
	else if ( exponent )
		bits = sign | ( static_cast < uint32_t > ( exponent - 15 + 127 ) << 23 ) | ( mantissa << 13 );
	else if ( mantissa ) {

		int32_t shift = 0;

		while ( !( mantissa & 0x400 ) ) {

			mantissa <<= 1;
			shift++;

		}

		mantissa &= 0x3FF;
		bits = sign | ( static_cast < uint32_t > ( 127 - 15 + 1 - shift ) << 23 ) | ( mantissa << 13 );

	} else
		bits = sign;

	float out = 0.0f;

	for ( int32_t i = 0; i < 4; i++ )
		reinterpret_cast < uint8_t* > ( &out ) [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

	return out;

}

bool assets::exr_unpack_zip ( const uint8_t* data, uint64_t size, uint64_t expected, base::list < uint8_t >& out ) {

	base::list < uint8_t > packed;

	if ( !base::inflate_zlib ( data, size, packed, expected ) || static_cast < uint64_t > ( packed.count ( ) ) != expected )
		return false;

	for ( size_t i = 1; i < packed.count ( ); i++ )
		packed [ i ] = static_cast < uint8_t > ( packed [ i - 1 ] + packed [ i ] - 128 );

	size_t half = ( packed.count ( ) + 1 ) / 2;

	out.resize ( packed.count ( ) );

	for ( size_t i = 0; i < packed.count ( ); i++ )
		out [ i ] = i % 2 ? packed [ half + i / 2 ] : packed [ i / 2 ];

	return true;

}

bool assets::exr_unpack_rle ( const uint8_t* data, uint64_t size, uint64_t expected, base::list < uint8_t >& out ) {

	base::list < uint8_t > packed;
	uint64_t at = 0;

	while ( at < size && static_cast < uint64_t > ( packed.count ( ) ) < expected ) {

		int32_t count = static_cast < int8_t > ( data [ at++ ] );

		if ( count < 0 ) {

			if ( at + static_cast < uint64_t > ( -count ) > size )
				return false;

			for ( int32_t i = 0; i < -count; i++ )
				packed.push ( data [ at++ ] );

		} else {

			if ( at >= size )
				return false;

			for ( int32_t i = 0; i <= count; i++ )
				packed.push ( data [ at ] );

			at++;

		}

	}

	if ( static_cast < uint64_t > ( packed.count ( ) ) != expected )
		return false;

	for ( size_t i = 1; i < packed.count ( ); i++ )
		packed [ i ] = static_cast < uint8_t > ( packed [ i - 1 ] + packed [ i ] - 128 );

	size_t half = ( packed.count ( ) + 1 ) / 2;

	out.resize ( packed.count ( ) );

	for ( size_t i = 0; i < packed.count ( ); i++ )
		out [ i ] = i % 2 ? packed [ half + i / 2 ] : packed [ i / 2 ];

	return true;

}

bool assets::read_exr ( const uint8_t* data, uint64_t size, int32_t& width, int32_t& height, base::list < float >& rgb ) {

	width = 0;
	height = 0;
	rgb.clear ( );

	if ( !data || size < 8 || data [ 0 ] != 0x76 || data [ 1 ] != 0x2F || data [ 2 ] != 0x31 || data [ 3 ] != 0x01 )
		return false;

	uint64_t at = 4;

	auto u32 = [ & ] ( uint64_t from ) -> uint32_t {

		return static_cast < uint32_t > ( data [ from ] ) | static_cast < uint32_t > ( data [ from + 1 ] ) << 8 | static_cast < uint32_t > ( data [ from + 2 ] ) << 16 | static_cast < uint32_t > ( data [ from + 3 ] ) << 24;

	};

	uint32_t version = u32 ( at );

	at += 4;

	if ( ( version & 0xFF ) != 2 || ( version & 0x200 ) || ( version & 0x1000 ) || ( version & 0x800 ) )
		return false;

	const int32_t channel_limit = 32;
	char names [ channel_limit ] [ 32 ] = { };
	int32_t types [ channel_limit ] = { };
	int32_t channels = 0;
	int32_t compression = -1;
	int32_t box [ 4 ] = { 0, 0, -1, -1 };
	bool boxed = false;

	while ( at < size && data [ at ] ) {

		uint64_t name_at = at;

		while ( at < size && data [ at ] )
			at++;

		uint64_t type_at = ++at;

		while ( at < size && data [ at ] )
			at++;

		at++;

		if ( at + 4 > size )
			return false;

		uint32_t length = u32 ( at );

		at += 4;

		if ( at + length > size )
			return false;

		auto named = [ & ] ( uint64_t from, const char* text ) {

			for ( int32_t i = 0; ; i++ ) {

				if ( data [ from + static_cast < uint64_t > ( i ) ] != static_cast < uint8_t > ( text [ i ] ) )
					return false;

				if ( !text [ i ] )
					return true;

			}

		};

		if ( named ( name_at, "channels" ) && named ( type_at, "chlist" ) ) {

			uint64_t c = at;
			uint64_t end = at + length;

			while ( c < end && data [ c ] && channels < channel_limit ) {

				int32_t n = 0;

				while ( c < end && data [ c ] ) {

					if ( n < 31 )
						names [ channels ] [ n++ ] = static_cast < char > ( data [ c ] );

					c++;

				}

				c++;

				if ( c + 16 > end )
					return false;

				types [ channels ] = static_cast < int32_t > ( u32 ( c ) );

				if ( u32 ( c + 8 ) != 1 || u32 ( c + 12 ) != 1 || types [ channels ] < 0 || types [ channels ] > 2 )
					return false;

				c += 16;
				channels++;

			}

		} else if ( named ( name_at, "compression" ) && length >= 1 )
			compression = data [ at ];
		else if ( named ( name_at, "dataWindow" ) && length >= 16 ) {

			for ( int32_t k = 0; k < 4; k++ )
				box [ k ] = static_cast < int32_t > ( u32 ( at + static_cast < uint64_t > ( k ) * 4 ) );

			boxed = true;

		}

		at += length;

	}

	at++;

	width = box [ 2 ] - box [ 0 ] + 1;
	height = box [ 3 ] - box [ 1 ] + 1;

	if ( !boxed || !channels || width <= 0 || height <= 0 || width > exr_read_side_limit || height > exr_read_side_limit || ( compression != 0 && compression != 1 && compression != 2 && compression != 3 ) ) {

		width = height = 0;

		return false;

	}

	int32_t lines_per_chunk = compression == 3 ? 16 : 1;
	int32_t chunks = ( height + lines_per_chunk - 1 ) / lines_per_chunk;
	int32_t sizes [ channel_limit ] = { };
	int32_t roles [ channel_limit ] = { };
	uint64_t line_bytes = 0;
	bool any_color = false;

	for ( int32_t c = 0; c < channels; c++ ) {

		const char* last = names [ c ];

		for ( const char* p = names [ c ]; *p; p++ )
			if ( *p == '.' )
				last = p + 1;

		sizes [ c ] = types [ c ] == 1 ? 2 : 4;
		roles [ c ] = !last [ 1 ] && ( last [ 0 ] == 'R' || last [ 0 ] == 'r' ) ? 0 : !last [ 1 ] && ( last [ 0 ] == 'G' || last [ 0 ] == 'g' ) ? 1 : !last [ 1 ] && ( last [ 0 ] == 'B' || last [ 0 ] == 'b' ) ? 2 : !last [ 1 ] && ( last [ 0 ] == 'Y' || last [ 0 ] == 'y' ) ? 3 : -1;
		any_color = any_color || roles [ c ] >= 0;
		line_bytes += static_cast < uint64_t > ( sizes [ c ] ) * static_cast < uint64_t > ( width );

	}

	if ( !any_color || at + static_cast < uint64_t > ( chunks ) * 8 > size ) {

		width = height = 0;

		return false;

	}

	rgb.fill ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 3, 0.0f );

	base::list < uint8_t > unpacked;

	for ( int32_t chunk = 0; chunk < chunks; chunk++ ) {

		uint64_t offset = static_cast < uint64_t > ( u32 ( at + static_cast < uint64_t > ( chunk ) * 8 ) ) | static_cast < uint64_t > ( u32 ( at + static_cast < uint64_t > ( chunk ) * 8 + 4 ) ) << 32;

		if ( offset + 8 > size )
			return false;

		int32_t first = static_cast < int32_t > ( u32 ( offset ) ) - box [ 1 ];
		uint64_t packed = u32 ( offset + 4 );

		if ( first < 0 || first >= height || offset + 8 + packed > size )
			return false;

		int32_t lines = first + lines_per_chunk > height ? height - first : lines_per_chunk;
		uint64_t expected = line_bytes * static_cast < uint64_t > ( lines );
		const uint8_t* bytes = data + offset + 8;

		if ( packed != expected ) {

			bool opened = compression == 1 ? exr_unpack_rle ( bytes, packed, expected, unpacked ) : compression >= 2 ? exr_unpack_zip ( bytes, packed, expected, unpacked ) : false;

			if ( !opened )
				return false;

			bytes = unpacked.data ( );

		}

		uint64_t read = 0;

		for ( int32_t line = 0; line < lines; line++ ) {

			size_t row = static_cast < size_t > ( first + line ) * static_cast < size_t > ( width ) * 3;

			for ( int32_t c = 0; c < channels; c++ )
				for ( int32_t x = 0; x < width; x++ ) {

					const uint8_t* p = bytes + read;
					float value = 0.0f;

					if ( types [ c ] == 1 )
						value = exr_half (static_cast < uint16_t > ( p [ 0 ] | p [ 1 ] << 8 ) );
					else {

						uint32_t bits = static_cast < uint32_t > ( p [ 0 ] ) | static_cast < uint32_t > ( p [ 1 ] ) << 8 | static_cast < uint32_t > ( p [ 2 ] ) << 16 | static_cast < uint32_t > ( p [ 3 ] ) << 24;

						if ( types [ c ] == 0 )
							value = static_cast < float > ( bits );
						else
							for ( int32_t i = 0; i < 4; i++ )
								reinterpret_cast < uint8_t* > ( &value ) [ i ] = p [ i ];

					}

					read += static_cast < uint64_t > ( sizes [ c ] );

					size_t pixel = row + static_cast < size_t > ( x ) * 3;

					if ( roles [ c ] == 3 )
						rgb [ pixel ] = rgb [ pixel + 1 ] = rgb [ pixel + 2 ] = value;
					else if ( roles [ c ] >= 0 )
						rgb [ pixel + static_cast < size_t > ( roles [ c ] ) ] = value;

				}

		}

	}

	return true;

}