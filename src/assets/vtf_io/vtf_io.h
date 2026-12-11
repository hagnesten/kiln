#pragma once

#include "base/list/list.h"
#include "base/types/types.h"

namespace assets {

	constexpr int32_t vtf_header_size = 80;

	constexpr uint32_t vtf_format_rgb888 = 2;

	constexpr uint32_t vtf_flags_no_mips = 0x300;

	void write_vtf ( int32_t width, int32_t height, const uint8_t* rgb, base::list < uint8_t >& out );

	bool read_vtf_size ( const uint8_t* data, uint64_t size, int32_t& width, int32_t& height );

}