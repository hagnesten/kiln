#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t wav_rate_limit = 192000;

	struct wav_sound {

		int32_t rate = 0;
		int32_t channels = 0;
		base::list < float > samples;

	};

	bool read_wav ( const uint8_t* data, uint64_t size, wav_sound& out );

	void write_wav ( const wav_sound& sound, base::list < uint8_t >& out );

	float wav_sample ( const wav_sound& sound, double seconds, int32_t channel );

	double wav_seconds ( const wav_sound& sound );

}