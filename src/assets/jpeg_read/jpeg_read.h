#pragma once

#include "loader/images/images.h"

namespace assets {

	constexpr int32_t jpeg_side_limit = 16384;

	struct jpeg_codes {

		uint8_t counts [ 17 ] = { };
		uint8_t values [ 256 ] = { };
		int32_t first [ 18 ] = { };
		int32_t start [ 18 ] = { };
		bool set = false;

	};

	struct jpeg_part {

		int32_t id = 0;
		int32_t wide = 1;
		int32_t tall = 1;
		int32_t quant = 0;
		int32_t dc = 0;
		int32_t ac = 0;
		int32_t previous = 0;
		int32_t width = 0;
		int32_t height = 0;
		base::list < uint8_t > plane;

	};

	struct jpeg_stream {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t at = 0;
		uint32_t bits = 0;
		int32_t held = 0;
		bool ended = false;

	};

	bool is_jpeg ( const uint8_t* data, uint64_t size );

	bool decode_jpeg ( const uint8_t* data, uint64_t size, loader::picture& out );

	void jpeg_set_codes ( jpeg_codes& codes, const uint8_t* counts, const uint8_t* values, int32_t total );

	void jpeg_standard_codes ( jpeg_codes* dc, jpeg_codes* ac );

	int32_t jpeg_take ( jpeg_stream& stream, int32_t count );

	int32_t jpeg_symbol ( jpeg_stream& stream, const jpeg_codes& codes );

	int32_t jpeg_extend ( int32_t value, int32_t size );

	void jpeg_inverse ( const float* block, uint8_t* out, int32_t stride );

}