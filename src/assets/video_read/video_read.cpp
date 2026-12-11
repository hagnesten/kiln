#include "assets/video_read/video_read.h"
#include "assets/jpeg_read/jpeg_read.h"
#include "base/utility/utility.h"

uint32_t assets::video_big32 ( const uint8_t* at ) {

	return ( static_cast < uint32_t > ( at [ 0 ] ) << 24 ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 8 ) | at [ 3 ];

}

uint32_t assets::video_little32 ( const uint8_t* at ) {

	return static_cast < uint32_t > ( at [ 0 ] ) | ( static_cast < uint32_t > ( at [ 1 ] ) << 8 ) | ( static_cast < uint32_t > ( at [ 2 ] ) << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 );

}

void assets::video_close ( video_file& video ) {

	delete video.decoder;
	video = video_file ( );

}

bool assets::video_open_avi ( video_file& video, const wchar_t*& problem ) {

	const uint8_t* data = reinterpret_cast < const uint8_t* > ( video.bytes.data ( ) );
	uint64_t size = static_cast < uint64_t > ( video.bytes.count ( ) );
	base::list < uint64_t > ends;
	uint64_t at = 12;
	bool video_stream = false;
	bool have_format = false;
	int32_t stream = -1;
	int32_t wanted = -1;
	uint32_t codec = 0;

	problem = L"not a readable AVI file";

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
				video_stream = false;

			}

			ends.push ( body + length );
			at = body + 4;

			continue;

		}

		if ( head [ 0 ] == 's' && head [ 1 ] == 't' && head [ 2 ] == 'r' && head [ 3 ] == 'h' && length >= 8 )
			video_stream = data [ body ] == 'v' && data [ body + 1 ] == 'i' && data [ body + 2 ] == 'd' && data [ body + 3 ] == 's';

		if ( head [ 0 ] == 's' && head [ 1 ] == 't' && head [ 2 ] == 'r' && head [ 3 ] == 'f' && video_stream && !have_format && length >= 40 ) {

			int32_t tall = static_cast < int32_t > ( video_little32 ( data + body + 8 ) );

			video.width = static_cast < int32_t > ( video_little32 ( data + body + 4 ) );
			video.height = tall < 0 ? -tall : tall;
			video.top_down = tall < 0;
			video.bits = data [ body + 14 ] | ( data [ body + 15 ] << 8 );
			codec = video_little32 ( data + body + 16 );
			wanted = stream;
			have_format = true;

		}

		bool frame = have_format && head [ 0 ] == static_cast < uint8_t > ( '0' + wanted / 10 ) && head [ 1 ] == static_cast < uint8_t > ( '0' + wanted % 10 ) && head [ 2 ] == 'd' && ( head [ 3 ] == 'c' || head [ 3 ] == 'b' );

		if ( frame && length > 0 && video.offsets.count ( ) < video_frame_limit ) {

			video.offsets.push ( body );
			video.sizes.push ( static_cast < uint32_t > ( length ) );

		}

		at = body + length + ( length & 1 );

	}

	if ( !have_format || video.offsets.empty ( ) || video.width < 1 || video.height < 1 || video.width > video_side_limit || video.height > video_side_limit )
		return false;

	bool jpeg = codec == 0x47504A4Du || codec == 0x67706A6Du || codec == 0x4745504Au;
	bool raw = codec == 0 && ( video.bits == 24 || video.bits == 32 );

	if ( !jpeg && !raw ) {

		problem = L"this AVI uses a codec Kiln does not decode; export it as Motion-JPEG, uncompressed, or a PNG sequence";

		return false;

	}

	video.kind = jpeg ? video_kind::AVI_JPEG : video_kind::AVI_RAW;
	problem = nullptr;

	return true;

}

bool assets::video_box ( const uint8_t* data, uint64_t size, uint64_t from, uint64_t end, const char* type, uint64_t& body, uint64_t& body_end ) {

	uint64_t at = from;

	while ( at + 8 <= end && end <= size ) {

		uint64_t length = video_big32 ( data + at );
		uint64_t head = 8;

		if ( length == 1 && at + 16 <= end ) {

			length = ( static_cast < uint64_t > ( video_big32 ( data + at + 8 ) ) << 32 ) | video_big32 ( data + at + 12 );
			head = 16;

		} else if ( length == 0 )
			length = end - at;

		if ( length < head || length > end - at )
			return false;

		if ( data [ at + 4 ] == static_cast < uint8_t > ( type [ 0 ] ) && data [ at + 5 ] == static_cast < uint8_t > ( type [ 1 ] ) && data [ at + 6 ] == static_cast < uint8_t > ( type [ 2 ] ) && data [ at + 7 ] == static_cast < uint8_t > ( type [ 3 ] ) ) {

			body = at + head;
			body_end = at + length;

			return true;

		}

		at += length;

	}

	return false;

}

bool assets::video_open_mp4 ( video_file& video, const wchar_t*& problem ) {

	const uint8_t* data = reinterpret_cast < const uint8_t* > ( video.bytes.data ( ) );
	uint64_t size = static_cast < uint64_t > ( video.bytes.count ( ) );
	uint64_t moov = 0;
	uint64_t moov_end = 0;
	uint64_t table = 0;
	uint64_t table_end = 0;
	bool found = false;

	problem = L"not a readable MP4 or MOV file";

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

		if ( data [ handler + 8 ] != 'v' || data [ handler + 9 ] != 'i' || data [ handler + 10 ] != 'd' || data [ handler + 11 ] != 'e' )
			continue;

		found = video_box ( data, size, media, media_end, "minf", info, info_end ) && video_box ( data, size, info, info_end, "stbl", table, table_end );

	}

	if ( !found ) {

		problem = L"the file has no video track";

		return false;

	}

	uint64_t body = 0;
	uint64_t body_end = 0;
	uint64_t entry = 0;
	uint64_t entry_end = 0;
	uint64_t setup = 0;
	uint64_t setup_end = 0;

	if ( !video_box ( data, size, table, table_end, "stsd", body, body_end ) || body + 8 > body_end )
		return false;

	if ( !video_box ( data, size, body + 8, body_end, "avc1", entry, entry_end ) || entry + 78 > entry_end || !video_box ( data, size, entry + 78, entry_end, "avcC", setup, setup_end ) || setup + 7 > setup_end ) {

		problem = L"this video is not H.264; export it as Motion-JPEG AVI or a PNG sequence";

		return false;

	}

	video.width = ( data [ entry + 24 ] << 8 ) | data [ entry + 25 ];
	video.height = ( data [ entry + 26 ] << 8 ) | data [ entry + 27 ];
	video.length_bytes = ( data [ setup + 4 ] & 3 ) + 1;

	uint64_t at = setup + 5;
	int32_t sets = data [ at++ ] & 31;

	for ( int32_t i = 0; i < sets && at + 2 <= setup_end; i++ ) {

		uint64_t length = ( static_cast < uint64_t > ( data [ at ] ) << 8 ) | data [ at + 1 ];

		at += 2;

		if ( at + length > setup_end )
			return false;

		if ( i == 0 )
			for ( uint64_t k = 0; k < length; k++ )
				video.sequence_set.push ( data [ at + k ] );

		at += length;

	}

	if ( at + 1 > setup_end )
		return false;

	sets = data [ at++ ];

	for ( int32_t i = 0; i < sets && at + 2 <= setup_end; i++ ) {

		uint64_t length = ( static_cast < uint64_t > ( data [ at ] ) << 8 ) | data [ at + 1 ];

		at += 2;

		if ( at + length > setup_end )
			return false;

		if ( i == 0 )
			for ( uint64_t k = 0; k < length; k++ )
				video.picture_set.push ( data [ at + k ] );

		at += length;

	}

	uint64_t sizes = 0;
	uint64_t sizes_end = 0;
	uint64_t chunks = 0;
	uint64_t chunks_end = 0;
	uint64_t runs = 0;
	uint64_t runs_end = 0;
	bool wide = false;

	if ( !video_box ( data, size, table, table_end, "stsz", sizes, sizes_end ) || sizes + 12 > sizes_end || !video_box ( data, size, table, table_end, "stsc", runs, runs_end ) || runs + 8 > runs_end )
		return false;

	if ( !video_box ( data, size, table, table_end, "stco", chunks, chunks_end ) ) {

		wide = true;

		if ( !video_box ( data, size, table, table_end, "co64", chunks, chunks_end ) )
			return false;

	}

	if ( chunks + 8 > chunks_end )
		return false;

	uint64_t fixed = video_big32 ( data + sizes + 4 );
	uint64_t samples = video_big32 ( data + sizes + 8 );
	uint64_t chunk_count = video_big32 ( data + chunks + 4 );
	uint64_t run_count = video_big32 ( data + runs + 4 );
	uint64_t sample = 0;

	if ( samples > static_cast < uint64_t > ( video_frame_limit ) )
		samples = static_cast < uint64_t > ( video_frame_limit );

	if ( ( fixed == 0 && sizes + 12 + samples * 4 > sizes_end ) || chunks + 8 + chunk_count * ( wide ? 8 : 4 ) > chunks_end || runs + 8 + run_count * 12 > runs_end )
		return false;

	for ( uint64_t chunk = 0; chunk < chunk_count && sample < samples; chunk++ ) {

		uint64_t per_chunk = 1;

		for ( uint64_t r = 0; r < run_count; r++ )
			if ( video_big32 ( data + runs + 8 + r * 12 ) <= chunk + 1 )
				per_chunk = video_big32 ( data + runs + 8 + r * 12 + 4 );

		uint64_t offset = wide ? ( static_cast < uint64_t > ( video_big32 ( data + chunks + 8 + chunk * 8 ) ) << 32 ) | video_big32 ( data + chunks + 8 + chunk * 8 + 4 ) : video_big32 ( data + chunks + 8 + chunk * 4 );

		for ( uint64_t k = 0; k < per_chunk && sample < samples; k++ ) {

			uint64_t length = fixed ? fixed : video_big32 ( data + sizes + 12 + sample * 4 );

			if ( offset > size || length > size - offset )
				return false;

			video.offsets.push ( offset );
			video.sizes.push ( static_cast < uint32_t > ( length ) );
			offset += length;
			sample++;

		}

	}

	if ( video.offsets.empty ( ) || video.sequence_set.empty ( ) || video.picture_set.empty ( ) || video.width < 1 || video.height < 1 || video.width > video_side_limit || video.height > video_side_limit )
		return false;

	video.kind = video_kind::MP4_H264;
	problem = nullptr;

	return true;

}

bool assets::video_open ( video_file& video, const wchar_t*& problem ) {

	const uint8_t* data = reinterpret_cast < const uint8_t* > ( video.bytes.data ( ) );
	uint64_t size = static_cast < uint64_t > ( video.bytes.count ( ) );

	problem = L"not a video file Kiln reads; use an AVI, MP4 or MOV file";

	if ( size < 16 )
		return false;

	if ( data [ 0 ] == 'R' && data [ 1 ] == 'I' && data [ 2 ] == 'F' && data [ 3 ] == 'F' && data [ 8 ] == 'A' && data [ 9 ] == 'V' && data [ 10 ] == 'I' )
		return video_open_avi ( video, problem );

	if ( data [ 4 ] == 'f' && data [ 5 ] == 't' && data [ 6 ] == 'y' && data [ 7 ] == 'p' )
		return video_open_mp4 ( video, problem );

	uint64_t body = 0;
	uint64_t body_end = 0;

	if ( video_box ( data, size, 0, size, "moov", body, body_end ) )
		return video_open_mp4 ( video, problem );

	return false;

}

bool assets::video_decode_h264 ( video_file& video, int32_t index, loader::picture& out, const wchar_t*& problem ) {

	const uint8_t* data = reinterpret_cast < const uint8_t* > ( video.bytes.data ( ) );
	bool picture = false;

	problem = L"this video uses H.264 features Kiln does not decode yet (such as CABAC or B-frames); export it as Motion-JPEG AVI or a PNG sequence";

	if ( !video.decoder || index < video.decoded ) {

		delete video.decoder;
		video.decoder = new render::h264_decoder ( );
		video.decoded = -1;

		if ( !render::h264_decode_prepare ( *video.decoder ) || !render::h264_decode_nal ( *video.decoder, video.sequence_set.data ( ), video.sequence_set.count ( ), picture ) || !render::h264_decode_nal ( *video.decoder, video.picture_set.data ( ), video.picture_set.count ( ), picture ) )
			return false;

	}

	render::h264_decoder& decoder = *video.decoder;

	while ( video.decoded < index ) {

		int32_t next = video.decoded + 1;
		uint64_t at = video.offsets [ static_cast < size_t > ( next ) ];
		uint64_t end = at + video.sizes [ static_cast < size_t > ( next ) ];

		while ( at + static_cast < uint64_t > ( video.length_bytes ) <= end ) {

			uint64_t length = 0;

			for ( int32_t k = 0; k < video.length_bytes; k++ )
				length = ( length << 8 ) | data [ at + static_cast < uint64_t > ( k ) ];

			at += static_cast < uint64_t > ( video.length_bytes );

			if ( length == 0 || length > end - at )
				return false;

			int32_t kind = data [ at ] & 31;

			if ( ( kind == 1 || kind == 5 || kind == 7 || kind == 8 ) && !render::h264_decode_nal ( decoder, data + at, static_cast < int32_t > ( length ), picture ) )
				return false;

			at += length;

		}

		video.decoded = next;

	}

	int32_t stride = decoder.columns * 16;
	int32_t width = stride - decoder.crop_left - decoder.crop_right;
	int32_t height = decoder.rows * 16 - decoder.crop_top - decoder.crop_bottom;

	if ( width < 1 || height < 1 || decoder.luma.count ( ) < stride * decoder.rows * 16 || decoder.blue.count ( ) < ( stride / 2 ) * decoder.rows * 8 || decoder.red.count ( ) < ( stride / 2 ) * decoder.rows * 8 )
		return false;

	out.width = width;
	out.height = height;
	out.bgra.resize_raw ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 4 );

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ ) {

			int32_t sx = x + decoder.crop_left;
			int32_t sy = y + decoder.crop_top;
			int32_t light = 298 * ( static_cast < int32_t > ( decoder.luma [ static_cast < size_t > ( sy * stride + sx ) ] ) - 16 );
			int32_t u = static_cast < int32_t > ( decoder.blue [ static_cast < size_t > ( ( sy / 2 ) * ( stride / 2 ) + sx / 2 ) ] ) - 128;
			int32_t v = static_cast < int32_t > ( decoder.red [ static_cast < size_t > ( ( sy / 2 ) * ( stride / 2 ) + sx / 2 ) ] ) - 128;
			uint8_t* pixel = out.bgra.data ( ) + ( static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ) * 4;

			pixel [ 0 ] = static_cast < uint8_t > ( base::clamp ( ( light + 516 * u + 128 ) >> 8, 0, 255 ) );
			pixel [ 1 ] = static_cast < uint8_t > ( base::clamp ( ( light - 100 * u - 208 * v + 128 ) >> 8, 0, 255 ) );
			pixel [ 2 ] = static_cast < uint8_t > ( base::clamp ( ( light + 409 * v + 128 ) >> 8, 0, 255 ) );
			pixel [ 3 ] = 255;

		}

	problem = nullptr;

	return true;

}

bool assets::video_frame ( video_file& video, int32_t index, loader::picture& out, const wchar_t*& problem ) {

	const uint8_t* data = reinterpret_cast < const uint8_t* > ( video.bytes.data ( ) );

	problem = L"that frame is not in the video";

	if ( index < 0 || index >= video.offsets.count ( ) )
		return false;

	uint64_t at = video.offsets [ static_cast < size_t > ( index ) ];
	uint64_t length = video.sizes [ static_cast < size_t > ( index ) ];

	if ( video.kind == video_kind::AVI_JPEG ) {

		problem = L"a Motion-JPEG frame could not be decoded";

		if ( !decode_jpeg ( data + at, length, out ) )
			return false;

		problem = nullptr;

		return true;

	}

	if ( video.kind == video_kind::AVI_RAW ) {

		int32_t step = video.bits / 8;
		uint64_t row = ( static_cast < uint64_t > ( video.width ) * static_cast < uint64_t > ( step ) + 3 ) & ~3ull;

		problem = L"an uncompressed frame is cut short";

		if ( length < row * static_cast < uint64_t > ( video.height ) )
			return false;

		out.width = video.width;
		out.height = video.height;
		out.bgra.resize_raw ( static_cast < size_t > ( video.width ) * static_cast < size_t > ( video.height ) * 4 );

		for ( int32_t y = 0; y < video.height; y++ ) {

			const uint8_t* from = data + at + row * static_cast < uint64_t > ( video.top_down ? y : video.height - 1 - y );
			uint8_t* to = out.bgra.data ( ) + static_cast < size_t > ( y ) * static_cast < size_t > ( video.width ) * 4;

			for ( int32_t x = 0; x < video.width; x++ ) {

				to [ x * 4 ] = from [ x * step ];
				to [ x * 4 + 1 ] = from [ x * step + 1 ];
				to [ x * 4 + 2 ] = from [ x * step + 2 ];
				to [ x * 4 + 3 ] = 255;

			}

		}

		problem = nullptr;

		return true;

	}

	if ( video.kind == video_kind::MP4_H264 )
		return video_decode_h264 ( video, index, out, problem );

	return false;

}