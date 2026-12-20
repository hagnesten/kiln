#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "assets/wav/wav.h"

namespace assets {

	constexpr int64_t video_sound_frame_limit = 48000ll * 60 * 60 * 3;

	struct video_pcm_format {

		int32_t bytes = 2;
		bool real = false;
		bool big = false;
		bool signed_values = true;

	};

	bool video_pcm_append ( const uint8_t* bytes, uint64_t count, const video_pcm_format& format, wav_sound& out );

	bool video_sound_avi ( const uint8_t* data, uint64_t size, wav_sound& out, const wchar_t*& problem );

	bool video_sound_mp4 ( const uint8_t* data, uint64_t size, wav_sound& out, const wchar_t*& problem );

	bool video_sound ( const uint8_t* data, uint64_t size, wav_sound& out, const wchar_t*& problem );

}