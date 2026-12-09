#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t hdr_size_limit = 16384;

	struct hdr_image {

		int32_t width = 0;
		int32_t height = 0;
		base::list < float > rgb;

	};

	bool read_hdr ( const uint8_t* data, uint64_t size, hdr_image& out );

	void write_hdr ( const hdr_image& image, base::list < uint8_t >& out );

	void hdr_sample ( const hdr_image& image, const float* direction, float turn, float* out );

	void hdr_average ( const hdr_image& image, float low, float high, float* out );

	constexpr int32_t hdr_level_width = 256;

	constexpr int32_t hdr_level_count = 7;

	void hdr_levels ( const hdr_image& image, base::list < float >& out );

	void hdr_level_sample ( const base::list < float >& levels, const float* direction, float turn, float level, float* out );

}