#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t seq_cache_limit = 48;

	constexpr int32_t seq_preview_width = 96;

	constexpr int32_t seq_preview_height = 54;

	bool seq_fetch_image ( void* context, const wchar_t* path, assets::seq_image& out );

	const assets::wav_sound* seq_fetch_sound_file ( void* context, const wchar_t* path );

	const render::typeface* seq_fetch_font_file ( void* context, const wchar_t* path );

}