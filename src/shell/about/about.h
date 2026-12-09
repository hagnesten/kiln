#pragma once

#include "base/types/types.h"
#include "base/writer/writer.h"

namespace shell {

	constexpr const wchar_t* product_version = L"0.1";

	constexpr const wchar_t* product_author = L"Leo Hagnesten";

	constexpr int32_t about_row_count = 6;

	constexpr float about_column = 720.0f;

	constexpr float about_caption = 132.0f;

	extern const wchar_t* const about_captions [ about_row_count ];

	extern const wchar_t* const about_values [ about_row_count ];

	base::writer& build_date ( base::writer& out );

}