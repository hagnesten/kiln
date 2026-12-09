#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace render {

	void exr_bytes ( int32_t width, int32_t height, const float* rgb, float scale, base::list < uint8_t >& out );

}