#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t asset_tag_length = 48;

	bool next_tag ( const wchar_t*& at, wchar_t* out );

	bool tag_listed ( const wchar_t* tags, const wchar_t* tag );

	void tags_join ( base::text& tags, const wchar_t* adding );

	void tags_drop ( base::text& tags, const wchar_t* dropping );

	bool asset_matches ( const asset_entry& entry, const wchar_t* query );

}