#pragma once

namespace models {

#if defined ( _WIN32 )

	constexpr const wchar_t* sample_render_path = L"C:\\renders\\shot.png, .jpg, .exr, .mp4 or a folder";

	constexpr const wchar_t* sample_cache_path = L"C:\\shots\\scene.abc";

	constexpr const wchar_t* sample_font_path = L"C:\\Windows\\Fonts\\georgia.ttf";

	constexpr const wchar_t* sample_tile_path = L"C:\\art\\body.<UDIM>.png";

	constexpr const wchar_t* sample_plate_path = L"C:\\shots\\plate.0001.png";

#else

	constexpr const wchar_t* sample_render_path = L"/tmp/shot.png, .jpg, .exr, .mp4 or a folder";

	constexpr const wchar_t* sample_cache_path = L"/tmp/scene.abc";

	constexpr const wchar_t* sample_font_path = L"/usr/share/fonts/serif.ttf";

	constexpr const wchar_t* sample_tile_path = L"/tmp/body.<UDIM>.png";

	constexpr const wchar_t* sample_plate_path = L"/tmp/plate.0001.png";

#endif

}