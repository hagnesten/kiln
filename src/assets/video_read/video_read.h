#pragma once

#include "loader/images/images.h"
#include "render/h264_decode/h264_decode.h"

namespace assets {

	constexpr int32_t video_frame_limit = 20000;

	constexpr int32_t video_side_limit = 8192;

	enum class video_kind : int32_t {

		NONE,
		AVI_JPEG,
		AVI_RAW,
		MP4_H264

	};

	struct video_file {

		video_kind kind = video_kind::NONE;
		base::list < char > bytes;
		base::list < uint64_t > offsets;
		base::list < uint32_t > sizes;
		int32_t width = 0;
		int32_t height = 0;
		int32_t bits = 24;
		bool top_down = false;
		int32_t length_bytes = 4;
		base::list < uint8_t > sequence_set;
		base::list < uint8_t > picture_set;
		render::h264_decoder* decoder = nullptr;
		int32_t decoded = -1;

	};

	bool video_open ( video_file& video, const wchar_t*& problem );

	bool video_frame ( video_file& video, int32_t index, loader::picture& out, const wchar_t*& problem );

	void video_close ( video_file& video );

	bool video_open_avi ( video_file& video, const wchar_t*& problem );

	bool video_open_mp4 ( video_file& video, const wchar_t*& problem );

	bool video_box ( const uint8_t* data, uint64_t size, uint64_t from, uint64_t end, const char* type, uint64_t& body, uint64_t& body_end );

	uint32_t video_big32 ( const uint8_t* at );

	uint32_t video_little32 ( const uint8_t* at );

	bool video_decode_h264 ( video_file& video, int32_t index, loader::picture& out, const wchar_t*& problem );

}