#include "platform/x11/connection/connection.h"

#if defined ( __linux__ )

#include "platform/syscalls/syscalls.h"
#include "platform/files/files.h"

int32_t platform::x11_display_number ( ) {

	wchar_t value [ 64 ] = { };
	int32_t length = environment ( L"DISPLAY", value, 64 );
	int32_t at = 0;
	int32_t number = 0;

	while ( at < length && value [ at ] != L':' )
		at++;

	if ( at >= length )
		return 0;

	for ( at++; at < length && value [ at ] >= L'0' && value [ at ] <= L'9'; at++ )
		number = number * 10 + static_cast < int32_t > ( value [ at ] - L'0' );

	return number;

}

bool platform::x11_cookie ( int32_t display_number, base::list < uint8_t >& cookie ) {

	cookie.clear ( );

	wchar_t path [ 512 ] = { };
	int32_t length = environment ( L"XAUTHORITY", path, 400 );

	if ( length <= 0 ) {

		length = environment ( L"HOME", path, 400 );

		if ( length <= 0 )
			return false;

		const wchar_t* tail = L"/.Xauthority";

		for ( int32_t i = 0; tail [ i ] && length < 510; i++ )
			path [ length++ ] = tail [ i ];

		path [ length ] = 0;

	}

	int64_t file = open_read ( path );

	if ( file == no_file )
		return false;

	int64_t size = file_size ( file );
	base::list < uint8_t > data;

	data.resize ( static_cast < size_t > ( size > 0 && size < ( 1 << 20 ) ? size : 0 ) );

	bool read_ok = size > 0 && size < ( 1 << 20 ) && read ( file, data.data ( ), static_cast < uint64_t > ( size ) ) == size;

	close ( file );

	if ( !read_ok )
		return false;

	char wanted [ 16 ] = { };
	int32_t wanted_length = 0;
	int32_t value = display_number;
	char reversed [ 16 ] = { };
	int32_t digits = 0;

	do {

		reversed [ digits++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value > 0 && digits < 15 );

	while ( digits > 0 )
		wanted [ wanted_length++ ] = reversed [ --digits ];

	int32_t at = 0;
	int32_t total = data.count ( );

	auto field = [ & ] ( int32_t& start, int32_t& count ) {

		if ( at + 2 > total )
			return false;

		count = ( data [ static_cast < size_t > ( at ) ] << 8 ) | data [ static_cast < size_t > ( at + 1 ) ];
		start = at + 2;
		at = start + count;

		return at <= total;

	};

	while ( at + 2 <= total ) {

		at += 2;

		int32_t address_at = 0;
		int32_t address_count = 0;
		int32_t number_at = 0;
		int32_t number_count = 0;
		int32_t name_at = 0;
		int32_t name_count = 0;
		int32_t data_at = 0;
		int32_t data_count = 0;

		if ( !field ( address_at, address_count ) || !field ( number_at, number_count ) || !field ( name_at, name_count ) || !field ( data_at, data_count ) )
			return false;

		bool number_ok = number_count == 0 || number_count == wanted_length;

		for ( int32_t i = 0; number_ok && i < number_count; i++ )
			number_ok = data [ static_cast < size_t > ( number_at + i ) ] == static_cast < uint8_t > ( wanted [ i ] );

		const char* magic = "MIT-MAGIC-COOKIE-1";
		bool name_ok = name_count == 18;

		for ( int32_t i = 0; name_ok && i < 18; i++ )
			name_ok = data [ static_cast < size_t > ( name_at + i ) ] == static_cast < uint8_t > ( magic [ i ] );

		if ( number_ok && name_ok ) {

			for ( int32_t i = 0; i < data_count; i++ )
				cookie.push ( data [ static_cast < size_t > ( data_at + i ) ] );

			return true;

		}

	}

	return false;

}

bool platform::x11_open ( x11_display& display ) {

	int32_t number = x11_display_number ( );
	x11_socket_address address;
	const char* prefix = "/tmp/.X11-unix/X";
	int32_t at = 0;

	while ( prefix [ at ] ) {

		address.path [ at ] = prefix [ at ];
		at++;

	}

	char digits [ 16 ] = { };
	int32_t count = 0;
	int32_t value = number;

	do {

		digits [ count++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value > 0 && count < 15 );

	while ( count > 0 )
		address.path [ at++ ] = digits [ --count ];

	long file = kernel::call ( kernel::SOCKET, 1, 1 | kernel::CLOSE_ON_EXEC, 0 );

	if ( kernel::failed ( file ) )
		return false;

	if ( kernel::failed ( kernel::call ( kernel::CONNECT, file, reinterpret_cast < long > ( &address ), static_cast < long > ( 2 + at + 1 ) ) ) ) {

		x11_socket_address hidden;

		for ( int32_t i = 0; i < at && i + 1 < 108; i++ )
			hidden.path [ i + 1 ] = address.path [ i ];

		if ( kernel::failed ( kernel::call ( kernel::CONNECT, file, reinterpret_cast < long > ( &hidden ), static_cast < long > ( 2 + 1 + at ) ) ) ) {

			kernel::call ( kernel::CLOSE, file );

			return false;

		}

	}

	display.socket = file;

	base::list < uint8_t > cookie;
	x11_request setup;
	const char* auth_name = "MIT-MAGIC-COOKIE-1";
	bool with_cookie = x11_cookie ( number, cookie ) && cookie.count ( ) == 16;

	x11_put8 ( setup, 0x6C );
	x11_put8 ( setup, 0 );
	x11_put16 ( setup, 11 );
	x11_put16 ( setup, 0 );
	x11_put16 ( setup, with_cookie ? 18u : 0u );
	x11_put16 ( setup, with_cookie ? 16u : 0u );
	x11_put16 ( setup, 0 );

	if ( with_cookie ) {

		x11_put_text ( setup, auth_name, 18 );
		x11_pad ( setup );
		x11_put_bytes ( setup, cookie.data ( ), 16 );

	}

	x11_send ( display, setup );

	if ( !x11_flush ( display ) )
		return false;

	while ( display.inbox.count ( ) < 8 )
		if ( !x11_fill ( display, 5000 ) )
			return false;

	if ( display.inbox [ 0 ] != 1 )
		return false;

	uint32_t total = 8 + x11_read16 ( display.inbox.data ( ) + 6 ) * 4;

	while ( static_cast < uint32_t > ( display.inbox.count ( ) ) < total )
		if ( !x11_fill ( display, 5000 ) )
			return false;

	const uint8_t* reply = display.inbox.data ( );
	uint32_t vendor = x11_read16 ( reply + 24 );
	uint32_t formats = reply [ 29 ];

	display.id_base = x11_read32 ( reply + 12 );
	display.id_mask = x11_read32 ( reply + 16 );
	display.max_request = x11_read16 ( reply + 26 );
	display.min_key = reply [ 34 ];
	display.max_key = reply [ 35 ];

	uint32_t screen = 40 + ( ( vendor + 3 ) & ~3u ) + formats * 8;

	if ( screen + 40 > total )
		return false;

	display.root = x11_read32 ( reply + screen );
	display.white = x11_read32 ( reply + screen + 8 );
	display.black = x11_read32 ( reply + screen + 12 );
	display.screen_width = static_cast < int32_t > ( x11_read16 ( reply + screen + 20 ) );
	display.screen_height = static_cast < int32_t > ( x11_read16 ( reply + screen + 22 ) );
	display.visual = x11_read32 ( reply + screen + 32 );
	display.depth = reply [ screen + 38 ];

	base::list < uint8_t > rest;

	for ( int32_t i = static_cast < int32_t > ( total ); i < display.inbox.count ( ); i++ )
		rest.push ( display.inbox [ static_cast < size_t > ( i ) ] );

	display.inbox = static_cast < base::list < uint8_t >&& > ( rest );

	return x11_load_keymap ( display );

}

void platform::x11_close ( x11_display& display ) {

	if ( display.socket >= 0 )
		kernel::call ( kernel::CLOSE, display.socket );

	display.socket = -1;

}

uint32_t platform::x11_new_id ( x11_display& display ) {

	uint32_t step = display.id_mask & ( ~display.id_mask + 1 );

	return display.id_base | ( ( display.next_id++ * step ) & display.id_mask );

}

void platform::x11_send ( x11_display& display, const x11_request& request ) {

	for ( uint8_t value : request.bytes )
		display.outbox.push ( value );

}

bool platform::x11_flush ( x11_display& display ) {

	int64_t sent = 0;
	int64_t total = display.outbox.count ( );

	while ( sent < total ) {

		long wrote = kernel::call ( kernel::WRITE, display.socket, reinterpret_cast < long > ( display.outbox.data ( ) + sent ), static_cast < long > ( total - sent ) );

		if ( wrote == -4 || wrote == -11 )
			continue;

		if ( kernel::failed ( wrote ) || wrote == 0 )
			return false;

		sent += wrote;

	}

	display.outbox.clear ( );

	return true;

}

bool platform::x11_fill ( x11_display& display, int32_t timeout_ms ) {

	x11_poll_entry entry;

	entry.file = static_cast < int32_t > ( display.socket );

	long ready = kernel::call ( kernel::POLL, reinterpret_cast < long > ( &entry ), 1, timeout_ms );

	if ( ready == -4 || ready == 0 )
		return true;

	if ( kernel::failed ( ready ) || ( entry.got & 0x18 ) )
		return false;

	uint8_t buffer [ 65536 ];
	long got = kernel::call ( kernel::READ, display.socket, reinterpret_cast < long > ( buffer ), sizeof ( buffer ) );

	if ( got == -4 || got == -11 )
		return true;

	if ( got <= 0 )
		return false;

	for ( long i = 0; i < got; i++ )
		display.inbox.push ( buffer [ i ] );

	return true;

}

bool platform::x11_take_packet ( x11_display& display, base::list < uint8_t >& packet ) {

	packet.clear ( );

	if ( display.inbox.count ( ) < x11_packet_size )
		return false;

	uint8_t code = display.inbox [ 0 ] & 0x7F;
	uint32_t size = x11_packet_size;

	if ( code == x11_reply_code || code == x11_generic_code )
		size += x11_read32 ( display.inbox.data ( ) + 4 ) * 4;

	if ( static_cast < uint32_t > ( display.inbox.count ( ) ) < size )
		return false;

	base::list < uint8_t > rest;

	for ( uint32_t i = 0; i < size; i++ )
		packet.push ( display.inbox [ i ] );

	for ( int32_t i = static_cast < int32_t > ( size ); i < display.inbox.count ( ); i++ )
		rest.push ( display.inbox [ static_cast < size_t > ( i ) ] );

	display.inbox = static_cast < base::list < uint8_t >&& > ( rest );

	return true;

}

bool platform::x11_reply ( x11_display& display, base::list < uint8_t >& reply ) {

	if ( !x11_flush ( display ) )
		return false;

	while ( true ) {

		while ( x11_take_packet ( display, reply ) ) {

			uint8_t code = reply [ 0 ] & 0x7F;

			if ( code == x11_reply_code )
				return true;

			if ( code == 0 )
				return false;

			x11_event& event = display.events.emplace ( );

			for ( int32_t i = 0; i < x11_packet_size; i++ )
				event.bytes [ i ] = reply [ static_cast < size_t > ( i ) ];

		}

		if ( !x11_fill ( display, 5000 ) )
			return false;

	}

}

bool platform::x11_pump ( x11_display& display, int32_t timeout_ms ) {

	if ( !x11_flush ( display ) || !x11_fill ( display, timeout_ms ) )
		return false;

	base::list < uint8_t > packet;

	while ( x11_take_packet ( display, packet ) ) {

		uint8_t code = packet [ 0 ] & 0x7F;

		if ( code == x11_reply_code || code == 0 )
			continue;

		x11_event& event = display.events.emplace ( );

		for ( int32_t i = 0; i < x11_packet_size; i++ )
			event.bytes [ i ] = packet [ static_cast < size_t > ( i ) ];

	}

	return true;

}

uint32_t platform::x11_atom ( x11_display& display, const char* name ) {

	x11_request request;
	base::list < uint8_t > reply;
	int32_t length = x11_text_length ( name );

	x11_begin ( request, 16, 0 );
	x11_put16 ( request, static_cast < uint32_t > ( length ) );
	x11_put16 ( request, 0 );
	x11_put_text ( request, name, length );
	x11_end ( request );
	x11_send ( display, request );

	return x11_reply ( display, reply ) ? x11_read32 ( reply.data ( ) + 8 ) : 0;

}

bool platform::x11_load_keymap ( x11_display& display ) {

	x11_request request;
	base::list < uint8_t > reply;
	uint32_t count = display.max_key - display.min_key + 1;

	x11_begin ( request, 101, 0 );
	x11_put8 ( request, display.min_key );
	x11_put8 ( request, count );
	x11_put16 ( request, 0 );
	x11_end ( request );
	x11_send ( display, request );

	if ( !x11_reply ( display, reply ) )
		return false;

	display.keysyms_per = reply [ 1 ];
	display.keysyms.clear ( );

	uint32_t words = x11_read32 ( reply.data ( ) + 4 );

	for ( uint32_t i = 0; i < words && 32 + ( i + 1 ) * 4 <= static_cast < uint32_t > ( reply.count ( ) ); i++ )
		display.keysyms.push ( x11_read32 ( reply.data ( ) + 32 + i * 4 ) );

	return display.keysyms_per > 0;

}

uint32_t platform::x11_keysym ( const x11_display& display, uint32_t code, int32_t column ) {

	if ( code < display.min_key || code > display.max_key || display.keysyms_per <= 0 )
		return 0;

	int32_t base_at = static_cast < int32_t > ( code - display.min_key ) * display.keysyms_per;
	uint32_t lower = base_at < display.keysyms.count ( ) ? display.keysyms [ static_cast < size_t > ( base_at ) ] : 0;

	if ( column <= 0 )
		return lower;

	uint32_t upper = base_at + 1 < display.keysyms.count ( ) && display.keysyms_per > 1 ? display.keysyms [ static_cast < size_t > ( base_at + 1 ) ] : 0;

	if ( !upper && lower >= 'a' && lower <= 'z' )
		return lower - 32;

	return upper ? upper : lower;

}

#endif