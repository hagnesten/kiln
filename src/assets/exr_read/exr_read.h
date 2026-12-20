#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t exr_read_side_limit = 16384;

	float exr_half ( uint16_t value );

	bool exr_unpack_zip ( const uint8_t* data, uint64_t size, uint64_t expected, base::list < uint8_t >& out );

	bool exr_unpack_rle ( const uint8_t* data, uint64_t size, uint64_t expected, base::list < uint8_t >& out );

	bool read_exr ( const uint8_t* data, uint64_t size, int32_t& width, int32_t& height, base::list < float >& rgb );

}