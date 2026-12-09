#pragma once

#include "base/types/types.h"

namespace platform {

	struct x11_key_pair {

		uint32_t keysym;
		uint32_t code;

	};

	constexpr int32_t x11_key_pair_count = 48;

	extern const x11_key_pair x11_key_pairs [ x11_key_pair_count ];

	uint32_t x11_virtual_key ( uint32_t keysym );

	uint32_t x11_character ( uint32_t keysym );

}