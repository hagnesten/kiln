#include "render/exr/exr.h"

void render::exr_bytes ( int32_t width, int32_t height, const float* rgb, float scale, base::list < uint8_t >& out ) {

	out.clear ( );

	auto bytes = [ & ] ( const void* data, int32_t count ) {

		const uint8_t* p = static_cast < const uint8_t* > ( data );

		for ( int32_t i = 0; i < count; i++ )
			out.push ( p [ i ] );

	};
	auto text = [ & ] ( const char* value ) {

		for ( const char* p = value; *p; p++ )
			out.push ( static_cast < uint8_t > ( *p ) );

		out.push ( 0 );

	};
	auto whole = [ & ] ( int32_t value ) {

		bytes ( &value, 4 );

	};
	auto real = [ & ] ( float value ) {

		bytes ( &value, 4 );

	};

	const uint8_t magic [ 4 ] = { 0x76, 0x2F, 0x31, 0x01 };

	bytes ( magic, 4 );
	whole ( 2 );
	text ( "channels" );
	text ( "chlist" );
	whole ( 3 * 18 + 1 );

	const char* names [ 3 ] = { "B", "G", "R" };

	for ( const char* name : names ) {

		const uint8_t flags [ 4 ] = { 0, 0, 0, 0 };

		text ( name );
		whole ( 2 );
		bytes ( flags, 4 );
		whole ( 1 );
		whole ( 1 );

	}

	out.push ( 0 );
	text ( "compression" );
	text ( "compression" );
	whole ( 1 );
	out.push ( 0 );

	for ( int32_t window = 0; window < 2; window++ ) {

		text ( window ? "displayWindow" : "dataWindow" );
		text ( "box2i" );
		whole ( 16 );
		whole ( 0 );
		whole ( 0 );
		whole ( width - 1 );
		whole ( height - 1 );

	}

	text ( "lineOrder" );
	text ( "lineOrder" );
	whole ( 1 );
	out.push ( 0 );
	text ( "pixelAspectRatio" );
	text ( "float" );
	whole ( 4 );
	real ( 1.0f );
	text ( "screenWindowCenter" );
	text ( "v2f" );
	whole ( 8 );
	real ( 0.0f );
	real ( 0.0f );
	text ( "screenWindowWidth" );
	text ( "float" );
	whole ( 4 );
	real ( 1.0f );
	out.push ( 0 );

	uint64_t table_at = static_cast < uint64_t > ( out.count ( ) );
	int32_t line_bytes = width * 3 * 4;
	uint64_t first_chunk = table_at + static_cast < uint64_t > ( height ) * 8;

	for ( int32_t y = 0; y < height; y++ ) {

		uint64_t offset = first_chunk + static_cast < uint64_t > ( y ) * static_cast < uint64_t > ( 8 + line_bytes );

		bytes ( &offset, 8 );

	}

	for ( int32_t y = 0; y < height; y++ ) {

		whole ( y );
		whole ( line_bytes );

		for ( int32_t channel = 2; channel >= 0; channel-- )
			for ( int32_t x = 0; x < width; x++ )
				real ( rgb [ ( static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 3 + static_cast < size_t > ( channel ) ] * scale );

	}

}