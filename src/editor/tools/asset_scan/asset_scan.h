#pragma once

#include "editor/core/core.h"

namespace models {

	extern const wchar_t* const asset_kind_names [ asset_kind_count ];

	int32_t find_asset_kind ( const wchar_t* name );

	void asset_file_name ( const wchar_t* path, base::text& out );

}