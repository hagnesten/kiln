#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t pose_thumb_size = 56;

	constexpr int32_t pose_thumb_columns = 8;

	constexpr int32_t pose_thumb_atlas = pose_thumb_size * pose_thumb_columns;

	constexpr int32_t pose_thumb_owner = 4;

	void pose_world_list ( const assets::model_mesh& mesh, const pose_entry& pose, base::list < float >& out );

	int32_t render_pose_thumb ( const assets::model_mesh& mesh, const base::list < float >& world, uint8_t* atlas, int32_t stride, int32_t left, int32_t top, int32_t size );

}