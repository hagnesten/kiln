#pragma once

#include "base/list/list.h"
#include "base/types/types.h"

namespace assets {

	constexpr uint64_t ogawa_data_bit = 0x8000000000000000ull;

	constexpr uint64_t ogawa_header_size = 16;

	struct ogawa_view {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		uint64_t root = 0;

	};

	struct ogawa_writer {

		base::list < uint8_t > bytes;

	};

	bool ogawa_open ( const uint8_t* data, uint64_t size, ogawa_view& out );

	bool ogawa_is_data ( uint64_t child );

	bool ogawa_children ( const ogawa_view& file, uint64_t group, base::list < uint64_t >& out );

	bool ogawa_data ( const ogawa_view& file, uint64_t child, const uint8_t*& bytes, uint64_t& size );

	void ogawa_begin ( ogawa_writer& writer );

	uint64_t ogawa_add_data ( ogawa_writer& writer, const uint8_t* bytes, uint64_t size );

	uint64_t ogawa_add_group ( ogawa_writer& writer, const base::list < uint64_t >& children );

	void ogawa_finish ( ogawa_writer& writer, uint64_t root );

	void ogawa_put64 ( base::list < uint8_t >& out, uint64_t value );

	uint64_t ogawa_get64 ( const uint8_t* at );

}