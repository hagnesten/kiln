#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace render {

	struct jpeg_bits {

		base::list < uint8_t >* out = nullptr;
		uint32_t buffer = 0;
		int32_t count = 0;

	};

	struct jpeg_table {

		uint16_t codes [ 256 ] = { };
		uint8_t lengths [ 256 ] = { };

	};

	extern const uint8_t jpeg_zigzag [ 64 ];

	extern const float jpeg_cosines [ 64 ];

	void jpeg_put ( jpeg_bits& bits, uint32_t value, int32_t length );

	void jpeg_flush ( jpeg_bits& bits );

	void jpeg_build ( const uint8_t* counts, const uint8_t* values, jpeg_table& out );

	void jpeg_block ( jpeg_bits& bits, const float* block, const float* quant, int32_t& previous, const jpeg_table& dc, const jpeg_table& ac );

	void jpeg_bytes ( const uint8_t* bgra, int32_t width, int32_t height, int32_t quality, base::list < uint8_t >& out );

}