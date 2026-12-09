#include "assets/wav/wav.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

bool assets::read_wav ( const uint8_t* data, uint64_t size, wav_sound& out ) {

	out = wav_sound ( );

	auto u16 = [ & ] ( uint64_t at ) {

		return static_cast < uint32_t > ( data [ at ] ) | static_cast < uint32_t > ( data [ at + 1 ] ) << 8;

	};

	auto u32 = [ & ] ( uint64_t at ) {

		return u16 ( at ) | u16 ( at + 2 ) << 16;

	};

	if ( !data || size < 44 || data [ 0 ] != 'R' || data [ 1 ] != 'I' || data [ 2 ] != 'F' || data [ 3 ] != 'F' || data [ 8 ] != 'W' || data [ 9 ] != 'A' || data [ 10 ] != 'V' || data [ 11 ] != 'E' )
		return false;

	uint32_t format = 0;
	uint32_t bits = 0;
	uint64_t at = 12;

	while ( at + 8 <= size ) {

		uint32_t length = u32 ( at + 4 );
		uint64_t body = at + 8;

		if ( body + length > size )
			length = static_cast < uint32_t > ( size - body );

		if ( data [ at ] == 'f' && data [ at + 1 ] == 'm' && data [ at + 2 ] == 't' && length >= 16 ) {

			format = u16 ( body );
			out.channels = static_cast < int32_t > ( u16 ( body + 2 ) );
			out.rate = static_cast < int32_t > ( u32 ( body + 4 ) );
			bits = u16 ( body + 14 );

			if ( format == 0xFFFE && length >= 26 )
				format = u16 ( body + 24 );

		} else if ( data [ at ] == 'd' && data [ at + 1 ] == 'a' && data [ at + 2 ] == 't' && data [ at + 3 ] == 'a' ) {

			if ( out.channels < 1 || out.channels > 8 || out.rate < 1 || out.rate > wav_rate_limit )
				return false;

			uint32_t width = bits / 8;

			if ( !( ( format == 1 && ( bits == 8 || bits == 16 || bits == 24 || bits == 32 ) ) || ( format == 3 && bits == 32 ) ) )
				return false;

			uint64_t count = length / width;

			out.samples.resize ( static_cast < size_t > ( count ) );

			for ( uint64_t i = 0; i < count; i++ ) {

				uint64_t p = body + i * width;
				float value = 0.0f;

				if ( format == 3 ) {

					value = __builtin_bit_cast ( float, static_cast < uint32_t > ( u32 ( p ) ) );

				} else if ( bits == 8 )
					value = ( static_cast < float > ( data [ p ] ) - 128.0f ) / 128.0f;
				else if ( bits == 16 )
					value = static_cast < float > ( static_cast < int16_t > ( u16 ( p ) ) ) / 32768.0f;
				else if ( bits == 24 )
					value = static_cast < float > ( static_cast < int32_t > ( ( u16 ( p ) | static_cast < uint32_t > ( data [ p + 2 ] ) << 16 ) << 8 ) >> 8 ) / 8388608.0f;
				else
					value = static_cast < float > ( static_cast < int32_t > ( u32 ( p ) ) ) / 2147483648.0f;

				out.samples [ static_cast < size_t > ( i ) ] = value;

			}

			return !out.samples.empty ( );

		}

		at = body + length + ( length & 1 );

	}

	return false;

}

void assets::write_wav ( const wav_sound& sound, base::list < uint8_t >& out ) {

	uint32_t data_size = static_cast < uint32_t > ( sound.samples.size ( ) ) * 2;

	out.clear ( );

	auto tag = [ & ] ( const char* text ) {

		for ( int32_t i = 0; i < 4; i++ )
			out.push ( static_cast < uint8_t > ( text [ i ] ) );

	};

	auto u16 = [ & ] ( uint32_t value ) {

		out.push ( static_cast < uint8_t > ( value ) );
		out.push ( static_cast < uint8_t > ( value >> 8 ) );

	};

	auto u32 = [ & ] ( uint32_t value ) {

		u16 ( value & 0xFFFF );
		u16 ( value >> 16 );

	};

	tag ( "RIFF" );
	u32 ( 36 + data_size );
	tag ( "WAVE" );
	tag ( "fmt " );
	u32 ( 16 );
	u16 ( 1 );
	u16 ( static_cast < uint32_t > ( sound.channels ) );
	u32 ( static_cast < uint32_t > ( sound.rate ) );
	u32 ( static_cast < uint32_t > ( sound.rate * sound.channels * 2 ) );
	u16 ( static_cast < uint32_t > ( sound.channels * 2 ) );
	u16 ( 16 );
	tag ( "data" );
	u32 ( data_size );

	for ( float value : sound.samples )
		u16 ( static_cast < uint32_t > ( static_cast < uint16_t > ( static_cast < int16_t > ( base::clamp ( math::round_int ( value * 32767.0f ), -32768, 32767 ) ) ) ) );

}

double assets::wav_seconds ( const wav_sound& sound ) {

	return sound.rate > 0 && sound.channels > 0 ? static_cast < double > ( sound.samples.count ( ) / sound.channels ) / static_cast < double > ( sound.rate ) : 0.0;

}

float assets::wav_sample ( const wav_sound& sound, double seconds, int32_t channel ) {

	if ( sound.rate <= 0 || sound.channels <= 0 || seconds < 0.0 )
		return 0.0f;

	int32_t frames = sound.samples.count ( ) / sound.channels;
	double position = seconds * static_cast < double > ( sound.rate );
	int32_t first = static_cast < int32_t > ( position );

	if ( first >= frames - 1 )
		return 0.0f;

	int32_t c = base::min ( channel, sound.channels - 1 );
	float share = static_cast < float > ( position - static_cast < double > ( first ) );
	float a = sound.samples [ static_cast < size_t > ( first * sound.channels + c ) ];
	float b = sound.samples [ static_cast < size_t > ( ( first + 1 ) * sound.channels + c ) ];

	return a + ( b - a ) * share;

}