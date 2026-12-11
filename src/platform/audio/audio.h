#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace platform {

	struct audio_out {

		uint64_t device = 0;
		alignas ( 8 ) uint8_t header [ 64 ] = { };
		bool queued = false;
		int64_t start = 0;
		int64_t frames = 0;
		int32_t rate = 0;
		int64_t handle = -1;
		void* thread = nullptr;
		volatile int32_t halt = 0;
		volatile int32_t finished = 1;
		const int16_t* data = nullptr;
		int32_t channels = 0;
		int32_t device_rate = 0;
		int64_t device_frames = 0;
		uint64_t began = 0;
		base::list < int16_t > converted;

	};

	struct alsa_hw_params {

		alignas ( 8 ) uint8_t raw [ 608 ] = { };

	};

	struct alsa_transfer {

		int64_t result = 0;
		const void* buffer = nullptr;
		uint64_t frames = 0;

	};

	constexpr unsigned long alsa_hw_params_call = 0xC2604111ul;

	constexpr unsigned long alsa_prepare_call = 0x4140ul;

	constexpr unsigned long alsa_drop_call = 0x4143ul;

	constexpr unsigned long alsa_drain_call = 0x4144ul;

	constexpr unsigned long alsa_write_call = 0x40184150ul;

	constexpr int32_t alsa_chunk_frames = 2048;

	constexpr int32_t alsa_fallback_rate = 48000;

	void alsa_any ( alsa_hw_params& params );

	void alsa_mask ( alsa_hw_params& params, int32_t index, int32_t bit );

	void alsa_interval ( alsa_hw_params& params, int32_t index, uint32_t value );

	bool alsa_open ( audio_out& out, int32_t channels, int32_t rate );

	uint32_t alsa_feed ( void* argument );

	bool audio_play ( audio_out& out, const int16_t* samples, int64_t frames, int32_t channels, int32_t rate, int64_t start );

	void audio_stop ( audio_out& out );

	bool audio_playing ( const audio_out& out );

	int64_t audio_position ( const audio_out& out );

}