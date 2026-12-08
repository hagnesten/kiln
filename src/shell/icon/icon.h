#pragma once

#include "base/list/list.h"

namespace shell {

	constexpr int32_t icon_size_count = 7;

	constexpr int32_t icon_samples = 4;

	extern const int32_t icon_sizes [ icon_size_count ];

	void draw_icon_pixels ( int32_t size, base::list < uint8_t >& bgra );

	bool icon_mode ( );

}