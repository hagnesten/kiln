#pragma once

#include "editor/core/core.h"

namespace models {

	enum class send_format : int32_t {

		SOURCE2,
		GLB,
		FBX,
		SOURCE1

	};

	struct game_target {

		const wchar_t* name;
		const wchar_t* title;
		send_format format;
		float unit_scale;
		int32_t triangle_limit;
		const wchar_t* explain;

	};

	constexpr int32_t game_target_count = 7;

	constexpr float meters_per_unit = 0.0254f;

	extern const game_target game_targets [ game_target_count ];

	int32_t game_target_named ( const wchar_t* name );

	void join_path ( const wchar_t* folder, const wchar_t* tail, base::writer& out );

	bool path_is_folder ( const wchar_t* path );

	bool path_exists ( const wchar_t* path );

	bool folder_has_suffix ( const wchar_t* folder, const wchar_t* suffix );

	bool cs2_root_of ( const wchar_t* path, base::writer& out );

	bool target_project_ok ( int32_t target, const wchar_t* root, base::writer& problem );

	void model_short_name ( const wchar_t* game_path, base::writer& out );

}