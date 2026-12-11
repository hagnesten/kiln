#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t ocean_grid_low = 16;

	constexpr int32_t ocean_grid_high = 256;

	constexpr float ocean_gravity = 9.81f * 39.37f;

	constexpr float ocean_units_per_meter = 39.37f;

	struct ocean_settings {

		float size = 400.0f;
		int32_t grid = 64;
		float wind = 12.0f;
		float choppiness = 1.0f;
		float height = 4.0f;
		uint32_t seed = 1;
		float seconds = 0.0f;
		float direction = 0.0f;

	};

	int32_t ocean_grid_size ( float wanted );

	void ocean_fft ( float* re, float* im, int32_t n, int32_t stride );

	void ocean_fft_2d ( base::list < float >& re, base::list < float >& im, int32_t n );

	float ocean_gauss ( uint32_t& state );

	void ocean_spectrum ( const ocean_settings& settings, base::list < float >& h0_re, base::list < float >& h0_im, float& scale );

	bool ocean_field ( const ocean_settings& settings, base::list < float >& heights, base::list < float >& shift_x, base::list < float >& shift_y );

	bool ocean_mesh ( const ocean_settings& settings, mod_mesh& out );

}