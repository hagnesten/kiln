#pragma once

#include "editor/core/core.h"
#include "assets/abc_io/abc_io.h"

namespace models {

	constexpr int32_t alembic_frame_limit = 2000;

	constexpr float alembic_camera_reach = 100.0f;

	constexpr float alembic_film_tall = 2.4f;

	void alembic_to_file ( const float* source, float* out );

	void alembic_to_source ( const float* file, float* out );

}