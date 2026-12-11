#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t render_queue_limit = 64;

	constexpr int32_t render_log_limit = 12;

	constexpr int32_t render_blur_steps = 12;

	constexpr int32_t realtime_render_frames = 16;

	void render_task_trace ( render_task& task );

	void blend_poses ( const base::list < float >& from, const base::list < float >& to, float along, base::list < float >& out );

	uint32_t render_task_worker ( void* argument );

	void render_target_name ( const render_task& task, base::writer& out );

}