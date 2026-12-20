#pragma once

#include "base/types/types.h"

namespace particles {

	constexpr int32_t bundled_schema_resource = 114;

	constexpr int32_t bundled_help_resource = 115;

	bool bundled_schema ( const uint8_t*& data, uint64_t& size );

	bool bundled_help ( const uint8_t*& data, uint64_t& size );

}