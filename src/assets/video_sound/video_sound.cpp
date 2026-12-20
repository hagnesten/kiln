#include "assets/video_sound/video_sound.h"
#include "assets/video_read/video_read.h"
#include "base/utility/utility.h"

bool assets::video_pcm_append ( const uint8_t* bytes, uint64_t count, const video_pcm_format& format, wav_sound& out ) {

	uint64_t width = static_cast < uint64_t > ( format.bytes );
	uint64_t frame = width * static_cast < uint64_t > ( out.channels );

	if ( !width || !frame )
		return false;

	for ( uint64_t at = 0; at + frame <= count; at += frame ) {

		if ( static_cast < int64_t > ( out.samples.count ( ) ) / out.channels >= video_sound_frame_limit )
			return true;

		for ( int32_t c = 0; c < out.channels; c++ ) {

			const uint8_t* p = bytes + at + static_cast < uint64_t > ( c ) * width;
			uint64_t raw = 0;
			float value = 0.0f;

			for ( uint64_t b = 0; b < width; b++ )
				raw |= static_cast < uint64_t > ( p [ format.big ? width - 1 - b : b ] ) << ( b * 8 );

			if ( format.real && width == 4 ) {

				uint32_t bits = static_cast < uint32_t > ( raw );
				float real = 0.0f;

				for ( int32_t i = 0; i < 4; i++ )
					reinterpret_cast < uint8_t* > ( &real ) [ i ] = static_cast < uint8_t > ( bits >> ( i * 8 ) );

				value = real;

			} else if ( format.real && width == 8 ) {

				double real = 0.0;

				for ( int32_t i = 0; i < 8; i++ )
					reinterpret_cast < uint8_t* > ( &real ) [ i ] = static_cast < uint8_t > ( raw >> ( i * 8 ) );

				value = static_cast < float > ( real );

			} else if ( format.real )
				return false;
			else {

				uint64_t bits = width * 8;
				double full = static_cast < double > ( 1ull << ( bits - 1 ) );
				double number = 0.0;

				if ( format.signed_values ) {

					int64_t signed_raw = static_cast < int64_t > ( raw << ( 64 - bits ) ) >> ( 64 - bits );

					number = static_cast < double > ( signed_raw );

				} else
					number = static_cast < double > ( raw ) - full;

				value = static_cast < float > ( number / full );

			}

			out.samples.push ( base::clamp ( value, -1.0f, 1.0f ) );

		}

	}

	return true;

}

bool assets::video_sound_avi ( const uint8_t* data, uint64_t size, wav_sound& out, const wchar_t*& problem ) {

	base::list < uint64_t > ends;
	uint64_t at = 12;
	bool audio_stream = false;
	int32_t stream = -1;
	int32_t wanted = -1;
	video_pcm_format format;

	problem = L"the AVI file has no sound track";
	out = wav_sound ( );

	while ( at + 8 <= size ) {

		while ( !ends.empty ( ) && at >= ends.back ( ) )
			ends.pop ( );

		const uint8_t* head = data + at;
		uint64_t length = video_little32 ( head + 4 );
		uint64_t body = at + 8;

		if ( length > size - body )
			length = size - body;

		if ( head [ 0 ] == 'L' && head [ 1 ] == 'I' && head [ 2 ] == 'S' && head [ 3 ] == 'T' && length >= 4 ) {

			if ( data [ body ] == 's' && data [ body + 1 ] == 't' && data [ body + 2 ] == 'r' && data [ body + 3 ] == 'l' ) {

				stream++;
				audio_stream = false;

			}

			ends.push ( body + length );
			at = body + 4;

			continue;

		}

		if ( head [ 0 ] == 's' && head [ 1 ] == 't' && head [ 2 ] == 'r' && head [ 3 ] == 'h' && length >= 8 )
			audio_stream = data [ body ] == 'a' && data [ body + 1 ] == 'u' && data [ body + 2 ] == 'd' && data [ body + 3 ] == 's';

		if ( head [ 0 ] == 's' && head [ 1 ] == 't' && head [ 2 ] == 'r' && head [ 3 ] == 'f' && audio_stream && wanted < 0 && length >= 16 ) {

			uint32_t tag = data [ body ] | ( data [ body + 1 ] << 8 );
			int32_t bits = data [ body + 14 ] | ( data [ body + 15 ] << 8 );

			if ( tag == 0xFFFE && length >= 40 )
				tag = data [ body + 24 ] | ( data [ body + 25 ] << 8 );

			out.channels = data [ body + 2 ] | ( data [ body + 3 ] << 8 );
			out.rate = static_cast < int32_t > ( video_little32 ( data + body + 4 ) );
			format.bytes = bits / 8;
			format.real = tag == 3;
			format.signed_values = bits > 8;
			format.big = false;

			if ( ( tag != 1 && tag != 3 ) || bits % 8 || format.bytes < 1 || format.bytes > 8 ) {

				problem = L"the AVI's sound is compressed; Kiln reads plain PCM sound from AVI files";
				out = wav_sound ( );

				return false;

			}

			wanted = stream;

		}

		bool chunk = wanted >= 0 && head [ 0 ] == static_cast < uint8_t > ( '0' + wanted / 10 ) && head [ 1 ] == static_cast < uint8_t > ( '0' + wanted % 10 ) && head [ 2 ] == 'w' && head [ 3 ] == 'b';

		if ( chunk && out.channels >= 1 && out.channels <= 8 && !video_pcm_append ( data + body, length, format, out ) )
			break;

		at = body + length + ( length & 1 );

	}

	if ( wanted < 0 || out.channels < 1 || out.channels > 8 || out.rate < 1 || out.rate > wav_rate_limit || out.samples.empty ( ) ) {

		out = wav_sound ( );

		return false;

	}

	problem = nullptr;

	return true;

}

bool assets::video_sound_mp4 ( const uint8_t* data, uint64_t size, wav_sound& out, const wchar_t*& problem ) {

	uint64_t moov = 0;
	uint64_t moov_end = 0;
	uint64_t table = 0;
	uint64_t table_end = 0;
	bool found = false;

	problem = L"the file has no sound track";
	out = wav_sound ( );

	if ( !video_box ( data, size, 0, size, "moov", moov, moov_end ) )
		return false;

	for ( uint64_t at = moov; !found; ) {

		uint64_t track = 0;
		uint64_t track_end = 0;
		uint64_t media = 0;
		uint64_t media_end = 0;
		uint64_t handler = 0;
		uint64_t handler_end = 0;
		uint64_t info = 0;
		uint64_t info_end = 0;

		if ( !video_box ( data, size, at, moov_end, "trak", track, track_end ) )
			break;

		at = track_end;

		if ( !video_box ( data, size, track, track_end, "mdia", media, media_end ) || !video_box ( data, size, media, media_end, "hdlr", handler, handler_end ) || handler + 12 > handler_end )
			continue;

		if ( data [ handler + 8 ] != 's' || data [ handler + 9 ] != 'o' || data [ handler + 10 ] != 'u' || data [ handler + 11 ] != 'n' )
			continue;

		found = video_box ( data, size, media, media_end, "minf", info, info_end ) && video_box ( data, size, info, info_end, "stbl", table, table_end );

	}

	if ( !found )
		return false;

	uint64_t body = 0;
	uint64_t body_end = 0;

	if ( !video_box ( data, size, table, table_end, "stsd", body, body_end ) || body + 16 > body_end )
		return false;

	uint64_t entry = body + 8;
	uint64_t f = entry + 8;
	const uint8_t* type = data + entry + 4;
	video_pcm_format format;

	if ( f + 28 > body_end )
		return false;

	auto is = [ & ] ( const char* tag ) { return type [ 0 ] == static_cast < uint8_t > ( tag [ 0 ] ) && type [ 1 ] == static_cast < uint8_t > ( tag [ 1 ] ) && type [ 2 ] == static_cast < uint8_t > ( tag [ 2 ] ) && type [ 3 ] == static_cast < uint8_t > ( tag [ 3 ] ); };

	uint32_t version = ( data [ f + 8 ] << 8 ) | data [ f + 9 ];

	if ( is ( "mp4a" ) ) {

		problem = L"the sound track is AAC, which Kiln does not decode yet; export the sound as PCM or a .wav file";

		return false;

	}

	if ( version == 2 ) {

		if ( f + 64 > body_end || !is ( "lpcm" ) ) {

			problem = L"the sound track uses a codec Kiln does not decode";

			return false;

		}

		uint64_t rate_bits = ( static_cast < uint64_t > ( video_big32 ( data + f + 32 ) ) << 32 ) | video_big32 ( data + f + 36 );
		double rate = 0.0;
		uint32_t flags = video_big32 ( data + f + 52 );

		for ( int32_t i = 0; i < 8; i++ )
			reinterpret_cast < uint8_t* > ( &rate ) [ i ] = static_cast < uint8_t > ( rate_bits >> ( i * 8 ) );

		out.rate = static_cast < int32_t > ( rate + 0.5 );
		out.channels = static_cast < int32_t > ( video_big32 ( data + f + 40 ) );
		format.bytes = static_cast < int32_t > ( video_big32 ( data + f + 48 ) ) / 8;
		format.real = ( flags & 1 ) != 0;
		format.big = ( flags & 2 ) != 0;
		format.signed_values = ( flags & 4 ) != 0;

	} else {

		int32_t bits = ( data [ f + 18 ] << 8 ) | data [ f + 19 ];

		out.channels = ( data [ f + 16 ] << 8 ) | data [ f + 17 ];
		out.rate = static_cast < int32_t > ( video_big32 ( data + f + 24 ) >> 16 );
		format.bytes = bits / 8;
		format.signed_values = true;

		if ( is ( "sowt" ) )
			format.big = false;
		else if ( is ( "twos" ) )
			format.big = true;
		else if ( is ( "raw " ) ) {

			format.bytes = 1;
			format.signed_values = false;

		} else if ( is ( "in24" ) ) {

			format.bytes = 3;
			format.big = true;

		} else if ( is ( "in32" ) ) {

			format.bytes = 4;
			format.big = true;

		} else if ( is ( "fl32" ) || is ( "fl64" ) ) {

			format.bytes = is ( "fl32" ) ? 4 : 8;
			format.real = true;
			format.big = true;

		} else {

			problem = L"the sound track uses a codec Kiln does not decode";

			return false;

		}

	}

	if ( out.channels < 1 || out.channels > 8 || out.rate < 1 || out.rate > wav_rate_limit || format.bytes < 1 || format.bytes > 8 ) {

		out = wav_sound ( );

		return false;

	}

	uint64_t chunks = 0;
	uint64_t chunks_end = 0;
	uint64_t runs = 0;
	uint64_t runs_end = 0;
	bool wide = false;

	if ( !video_box ( data, size, table, table_end, "stsc", runs, runs_end ) || runs + 8 > runs_end )
		return false;

	if ( !video_box ( data, size, table, table_end, "stco", chunks, chunks_end ) ) {

		wide = true;

		if ( !video_box ( data, size, table, table_end, "co64", chunks, chunks_end ) )
			return false;

	}

	uint64_t chunk_count = chunks + 8 <= chunks_end ? video_big32 ( data + chunks + 4 ) : 0;
	uint64_t run_count = video_big32 ( data + runs + 4 );
	uint64_t frame_bytes = static_cast < uint64_t > ( format.bytes ) * static_cast < uint64_t > ( out.channels );

	if ( chunks + 8 + chunk_count * ( wide ? 8 : 4 ) > chunks_end || runs + 8 + run_count * 12 > runs_end )
		return false;

	for ( uint64_t chunk = 0; chunk < chunk_count; chunk++ ) {

		uint64_t per_chunk = 0;

		for ( uint64_t r = 0; r < run_count; r++ )
			if ( video_big32 ( data + runs + 8 + r * 12 ) <= chunk + 1 )
				per_chunk = video_big32 ( data + runs + 8 + r * 12 + 4 );

		uint64_t offset = wide ? ( static_cast < uint64_t > ( video_big32 ( data + chunks + 8 + chunk * 8 ) ) << 32 ) | video_big32 ( data + chunks + 8 + chunk * 8 + 4 ) : video_big32 ( data + chunks + 8 + chunk * 4 );
		uint64_t length = per_chunk * frame_bytes;

		if ( offset > size || length > size - offset )
			return false;

		if ( !video_pcm_append ( data + offset, length, format, out ) )
			return false;

	}

	if ( out.samples.empty ( ) ) {

		out = wav_sound ( );

		return false;

	}

	problem = nullptr;

	return true;

}

bool assets::video_sound ( const uint8_t* data, uint64_t size, wav_sound& out, const wchar_t*& problem ) {

	problem = L"not a video file Kiln reads";

	if ( !data || size < 12 )
		return false;

	if ( data [ 0 ] == 'R' && data [ 1 ] == 'I' && data [ 2 ] == 'F' && data [ 3 ] == 'F' && data [ 8 ] == 'A' && data [ 9 ] == 'V' && data [ 10 ] == 'I' )
		return video_sound_avi ( data, size, out, problem );

	return video_sound_mp4 ( data, size, out, problem );

}