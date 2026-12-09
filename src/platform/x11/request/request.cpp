#include "platform/x11/request/request.h"

void platform::x11_put8 ( x11_request& request, uint32_t value ) {

	request.bytes.push ( static_cast < uint8_t > ( value ) );

}

void platform::x11_put16 ( x11_request& request, uint32_t value ) {

	request.bytes.push ( static_cast < uint8_t > ( value ) );
	request.bytes.push ( static_cast < uint8_t > ( value >> 8 ) );

}

void platform::x11_put32 ( x11_request& request, uint32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		request.bytes.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void platform::x11_put_text ( x11_request& request, const char* text, int32_t length ) {

	for ( int32_t i = 0; i < length; i++ )
		request.bytes.push ( static_cast < uint8_t > ( text [ i ] ) );

}

void platform::x11_put_bytes ( x11_request& request, const uint8_t* data, int32_t length ) {

	for ( int32_t i = 0; i < length; i++ )
		request.bytes.push ( data [ i ] );

}

void platform::x11_pad ( x11_request& request ) {

	while ( request.bytes.count ( ) % 4 )
		request.bytes.push ( 0 );

}

void platform::x11_begin ( x11_request& request, uint32_t opcode, uint32_t detail ) {

	request.bytes.clear ( );
	x11_put8 ( request, opcode );
	x11_put8 ( request, detail );
	x11_put16 ( request, 0 );

}

void platform::x11_end ( x11_request& request ) {

	x11_pad ( request );

	uint32_t words = static_cast < uint32_t > ( request.bytes.count ( ) / 4 );

	request.bytes [ 2 ] = static_cast < uint8_t > ( words );
	request.bytes [ 3 ] = static_cast < uint8_t > ( words >> 8 );

}

uint32_t platform::x11_read16 ( const uint8_t* at ) {

	return static_cast < uint32_t > ( at [ 0 ] ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 );

}

uint32_t platform::x11_read32 ( const uint8_t* at ) {

	return static_cast < uint32_t > ( at [ 0 ] ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

}

int32_t platform::x11_text_length ( const char* text ) {

	int32_t length = 0;

	while ( text && text [ length ] )
		length++;

	return length;

}