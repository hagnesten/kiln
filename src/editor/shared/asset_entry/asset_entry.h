#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace models {

	enum class asset_kind : int32_t {

		OBJECT,
		LIGHT,
		CAMERA,
		EMPTY,
		MATERIAL

	};

	constexpr int32_t asset_kind_count = 5;

	struct asset_entry {

		base::text file;
		base::text file_name;
		base::text name;
		base::text detail;
		asset_kind kind = asset_kind::OBJECT;
		bool linkable = false;
		float color [ 3 ] = { 0.7f, 0.7f, 0.7f };
		base::list < uint8_t > shades;

	};

}