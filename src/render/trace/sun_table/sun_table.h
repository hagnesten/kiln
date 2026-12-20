#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "assets/hdr/hdr.h"

namespace render {

	constexpr float sun_share_floor = 16.0f;

	constexpr int32_t sun_pixel_room = 1 << 16;

	struct sun_table {

		int32_t width = 0;
		int32_t height = 0;
		const float* source = nullptr;
		float threshold = 0.0f;
		float total = 0.0f;
		float share = 0.0f;
		base::list < int32_t > pixels;
		base::list < float > cumulative;

	};

	float sky_luminance ( const float* rgb );

	bool build_sun_table ( const assets::hdr_image& image, sun_table& out );

	bool sun_bright ( const sun_table& table, const assets::hdr_image& image, const float* direction, float turn );

	bool sample_sun ( const sun_table& table, const assets::hdr_image& image, float turn, float pick, float across, float down, float* direction, float* radiance, float& pdf );

}