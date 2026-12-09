#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace platform {

	struct x11_request {

		base::list < uint8_t > bytes;

	};

	void x11_put8 ( x11_request& request, uint32_t value );

	void x11_put16 ( x11_request& request, uint32_t value );

	void x11_put32 ( x11_request& request, uint32_t value );

	void x11_put_text ( x11_request& request, const char* text, int32_t length );

	void x11_put_bytes ( x11_request& request, const uint8_t* data, int32_t length );

	void x11_pad ( x11_request& request );

	void x11_begin ( x11_request& request, uint32_t opcode, uint32_t detail );

	void x11_end ( x11_request& request );

	uint32_t x11_read16 ( const uint8_t* at );

	uint32_t x11_read32 ( const uint8_t* at );

	int32_t x11_text_length ( const char* text );

}