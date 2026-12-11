#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t tracking_frame_limit = 2000;

	constexpr int32_t tracking_feature_count = 160;

	constexpr int32_t tracking_marker_limit = 24;

	constexpr float tracking_scene_size = 100.0f;

	constexpr const wchar_t* tracking_camera_name = L"tracked_camera";

	constexpr const wchar_t* tracking_collection = L"tracking";

	bool tracking_frame_path ( const wchar_t* pattern, int32_t index, base::writer& out );

}