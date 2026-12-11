#pragma once

#include "assets/track_solve/track_solve.h"
#include "assets/video_read/video_read.h"
#include "base/text/text.h"

namespace assets {

	constexpr int32_t track_levels = 4;

	constexpr int32_t track_window = 7;

	constexpr int32_t track_steps = 20;

	constexpr float track_return_limit = 1.0f;

	struct track_image {

		int32_t width = 0;
		int32_t height = 0;
		base::list < float > gray;

	};

	struct track_pyramid {

		track_image levels [ track_levels ];
		int32_t count = 0;

	};

	struct track_mask {

		float low [ 2 ] = { };
		float high [ 2 ] = { };

	};

	struct track_corner {

		float x = 0.0f;
		float y = 0.0f;
		float score = 0.0f;

	};

	struct track_session {

		base::text pattern;
		int32_t frames = 0;
		int32_t width = 0;
		int32_t height = 0;
		base::list < track_path > paths;
		base::list < track_mask > masks;
		track_solution solution;
		video_file video;
		bool tracked = false;
		bool solved = false;
		bool view = false;
		int32_t frame = 0;
		int32_t shown = -1;
		double focal_mm = 35.0;
		double sensor_mm = 36.0;

	};

	void track_from_bgra ( const uint8_t* bgra, int32_t width, int32_t height, track_image& out );

	void track_build ( const track_image& image, track_pyramid& out );

	float track_sample ( const track_image& image, float x, float y );

	bool track_masked ( const base::list < track_mask >& masks, int32_t width, int32_t height, float x, float y );

	void track_corners ( const track_image& image, const base::list < track_mask >& masks, int32_t most, float spacing, base::list < track_corner >& out );

	bool track_flow ( const track_pyramid& from, const track_pyramid& to, float x, float y, float& out_x, float& out_y );

	bool track_step ( const track_pyramid& from, const track_pyramid& to, float x, float y, float& out_x, float& out_y );

}