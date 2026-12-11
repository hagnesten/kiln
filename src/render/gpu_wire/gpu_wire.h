#pragma once

#include "base/types/types.h"

namespace render {

	constexpr uint32_t gpu_wire_magic = 0x5550474Bu;

	constexpr int32_t gpu_wire_buffers = 6;

	constexpr int32_t gpu_wire_outputs = 4;

	constexpr int32_t gpu_wire_frame = 192;

	constexpr int32_t gpu_wire_sample_at = 124;

	constexpr int32_t gpu_wire_tile_x_at = 140;

	constexpr int32_t gpu_wire_tile_y_at = 156;

	constexpr char gpu_wire_go = 'g';

	constexpr char gpu_wire_quit = 'q';

	constexpr char gpu_wire_done = 'k';

	constexpr char gpu_wire_failed = 'x';

	struct gpu_wire_request {

		uint32_t magic = gpu_wire_magic;
		int32_t width = 0;
		int32_t height = 0;
		int32_t samples = 1;
		int32_t tile = 256;
		int32_t shader_bytes = 0;
		int32_t words_bytes = 0;
		int32_t scene_sent = 0;
		int32_t buffer_bytes [ gpu_wire_buffers ] = { };
		uint8_t frame [ gpu_wire_frame ] = { };

	};

	struct gpu_wire_reply {

		uint32_t magic = gpu_wire_magic;
		int32_t ok = 0;
		int32_t pixels = 0;
		int32_t software = 0;
		char adapter [ 128 ] = { };
		char problem [ 2048 ] = { };

	};

}