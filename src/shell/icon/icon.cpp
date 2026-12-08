#include "shell/icon/icon.h"
#include "shell/chrome/chrome.h"
#include "shell/bridge/bridge.h"
#include "render/png/png.h"
#include "base/files/files.h"
#include "base/math/math.h"

const int32_t shell::icon_sizes [ icon_size_count ] = { 16, 24, 32, 48, 64, 128, 256 };

void shell::draw_icon_pixels ( int32_t size, base::list < uint8_t >& bgra ) {

	float quads [ 3 ] [ 4 ] [ 2 ];

	logo_faces ( size <= 24 ? logo_gap * 0.7f : logo_gap, quads );

	auto inside = [ & ] ( int32_t q, float x, float y ) {

		bool positive = false;
		bool negative = false;

		for ( int32_t k = 0; k < 4; k++ ) {

			const float* a = quads [ q ] [ k ];
			const float* b = quads [ q ] [ ( k + 1 ) % 4 ];
			float cross = ( b [ 0 ] - a [ 0 ] ) * ( y - a [ 1 ] ) - ( b [ 1 ] - a [ 1 ] ) * ( x - a [ 0 ] );

			positive = positive || cross > 0.0f;
			negative = negative || cross < 0.0f;

		}

		return !( positive && negative );

	};

	bgra.fill ( static_cast < size_t > ( size ) * static_cast < size_t > ( size ) * 4, 0 );

	float scale = 24.0f / static_cast < float > ( size );
	float step = 1.0f / static_cast < float > ( icon_samples );

	for ( int32_t py = 0; py < size; py++ ) {

		for ( int32_t px = 0; px < size; px++ ) {

			float sum [ 4 ] = { };

			for ( int32_t sy = 0; sy < icon_samples; sy++ ) {

				for ( int32_t sx = 0; sx < icon_samples; sx++ ) {

					float x = ( static_cast < float > ( px ) + ( static_cast < float > ( sx ) + 0.5f ) * step ) * scale;
					float y = ( static_cast < float > ( py ) + ( static_cast < float > ( sy ) + 0.5f ) * step ) * scale;
					int32_t hit = -1;

					for ( int32_t q = 0; q < 3; q++ )
						if ( inside ( q, x, y ) )
							hit = q;

					if ( hit < 0 )
						continue;

					uint32_t tint = logo_tints [ hit ];

					sum [ 0 ] += static_cast < float > ( tint & 0xFF );
					sum [ 1 ] += static_cast < float > ( ( tint >> 8 ) & 0xFF );
					sum [ 2 ] += static_cast < float > ( ( tint >> 16 ) & 0xFF );
					sum [ 3 ] += 1.0f;

				}

			}

			size_t at = ( static_cast < size_t > ( py ) * static_cast < size_t > ( size ) + static_cast < size_t > ( px ) ) * 4;

			if ( sum [ 3 ] <= 0.0f )
				continue;

			for ( int32_t c = 0; c < 3; c++ )
				bgra [ at + static_cast < size_t > ( c ) ] = static_cast < uint8_t > ( sum [ c ] / sum [ 3 ] + 0.5f );

			bgra [ at + 3 ] = static_cast < uint8_t > ( sum [ 3 ] * 255.0f / static_cast < float > ( icon_samples * icon_samples ) + 0.5f );

		}

	}

}

bool shell::icon_mode ( ) {

	const wchar_t* path = command_argument ( L"--make-icon" );

	if ( !path )
		return false;

	base::list < base::list < uint8_t > > images;

	for ( int32_t i = 0; i < icon_size_count; i++ ) {

		base::list < uint8_t > pixels;

		draw_icon_pixels ( icon_sizes [ i ], pixels );
		render::encode_png ( pixels.data ( ), icon_sizes [ i ], icon_sizes [ i ], images.emplace ( ) );

	}

	base::list < char > out;

	auto put16 = [ & ] ( uint32_t value ) {

		out.push ( static_cast < char > ( value & 0xFF ) );
		out.push ( static_cast < char > ( ( value >> 8 ) & 0xFF ) );

	};

	auto put32 = [ & ] ( uint32_t value ) {

		put16 ( value & 0xFFFF );
		put16 ( value >> 16 );

	};

	put16 ( 0 );
	put16 ( 1 );
	put16 ( static_cast < uint32_t > ( icon_size_count ) );

	uint32_t offset = 6 + 16 * static_cast < uint32_t > ( icon_size_count );

	for ( int32_t i = 0; i < icon_size_count; i++ ) {

		out.push ( static_cast < char > ( icon_sizes [ i ] >= 256 ? 0 : icon_sizes [ i ] ) );
		out.push ( static_cast < char > ( icon_sizes [ i ] >= 256 ? 0 : icon_sizes [ i ] ) );
		out.push ( 0 );
		out.push ( 0 );
		put16 ( 1 );
		put16 ( 32 );
		put32 ( static_cast < uint32_t > ( images [ static_cast < size_t > ( i ) ].count ( ) ) );
		put32 ( offset );
		offset += static_cast < uint32_t > ( images [ static_cast < size_t > ( i ) ].count ( ) );

	}

	for ( const base::list < uint8_t >& image : images )
		for ( uint8_t value : image )
			out.push ( static_cast < char > ( value ) );

	files::write ( path, out.data ( ), out.count ( ) );

	const wchar_t* picture = command_argument ( L"--icon-png" );

	if ( picture ) {

		base::list < uint8_t > large;

		draw_icon_pixels ( 512, large );
		render::write_png ( picture, large.data ( ), 512, 512 );

	}

	return true;

}