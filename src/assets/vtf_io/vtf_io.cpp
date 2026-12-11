#include "assets/vtf_io/vtf_io.h"

void assets::write_vtf ( int32_t width, int32_t height, const uint8_t* rgb, base::list < uint8_t >& out ) {

	float one = 1.0f;
	float half = 0.5f;

	auto put = [ & ] ( uint32_t value, int32_t bytes ) {

		for ( int32_t i = 0; i < bytes; i++ )
			out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

	};

	auto real = [ & ] ( const float& value ) {

		for ( int32_t i = 0; i < 4; i++ )
			out.push ( reinterpret_cast < const uint8_t* > ( &value ) [ i ] );

	};

	out.clear ( );
	out.push ( 'V' );
	out.push ( 'T' );
	out.push ( 'F' );
	out.push ( 0 );
	put ( 7, 4 );
	put ( 2, 4 );
	put ( vtf_header_size, 4 );
	put ( static_cast < uint32_t > ( width ), 2 );
	put ( static_cast < uint32_t > ( height ), 2 );
	put ( vtf_flags_no_mips, 4 );
	put ( 1, 2 );
	put ( 0, 2 );
	put ( 0, 4 );
	real ( half );
	real ( half );
	real ( half );
	put ( 0, 4 );
	real ( one );
	put ( vtf_format_rgb888, 4 );
	put ( 1, 1 );
	put ( 0xFFFFFFFFu, 4 );
	put ( 0, 1 );
	put ( 0, 1 );
	put ( 1, 2 );

	while ( out.count ( ) < vtf_header_size )
		out.push ( 0 );

	for ( int64_t i = 0; i < static_cast < int64_t > ( width ) * height * 3; i++ )
		out.push ( rgb [ i ] );

}

bool assets::read_vtf_size ( const uint8_t* data, uint64_t size, int32_t& width, int32_t& height ) {

	if ( !data || size < static_cast < uint64_t > ( vtf_header_size ) || data [ 0 ] != 'V' || data [ 1 ] != 'T' || data [ 2 ] != 'F' || data [ 3 ] != 0 )
		return false;

	width = data [ 16 ] | ( data [ 17 ] << 8 );
	height = data [ 18 ] | ( data [ 19 ] << 8 );

	return width > 0 && height > 0 && size >= static_cast < uint64_t > ( vtf_header_size ) + static_cast < uint64_t > ( width ) * static_cast < uint64_t > ( height ) * 3;

}