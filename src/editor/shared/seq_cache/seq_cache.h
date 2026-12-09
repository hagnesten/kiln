#pragma once

#include "base/text/text.h"
#include "loader/images/images.h"
#include "assets/wav/wav.h"

namespace models {

	struct seq_cached {

		base::text path;
		loader::picture picture;
		bool loaded = false;

	};

	struct seq_sound_cached {

		base::text path;
		assets::wav_sound sound;
		bool loaded = false;

	};

}