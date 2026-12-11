#pragma once

#include "base/text/text.h"
#include "loader/images/images.h"
#include "assets/wav/wav.h"
#include "assets/video_read/video_read.h"

namespace models {

	struct seq_cached {

		base::text path;
		loader::picture picture;
		bool loaded = false;

	};

	constexpr int32_t seq_video_room = 4;

	struct seq_video_cached {

		base::text path;
		assets::video_file video;
		loader::picture frame;
		bool opened = false;
		int32_t at = -1;

	};

	struct seq_sound_cached {

		base::text path;
		assets::wav_sound sound;
		bool loaded = false;

	};

}