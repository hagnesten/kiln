#pragma once

#include "editor/core/core.h"

namespace models {

	struct generator_info {

		const wchar_t* name;
		const wchar_t* about;
		const wchar_t* fields [ generator_value_count ];
		float defaults [ generator_value_count ];

	};

	extern const generator_info generator_infos [ generator_kind_count ];

	int32_t find_generator_kind ( const wchar_t* name );

	void generator_defaults ( generator_kind kind, base::list < float >& points );

	void flatten_contour ( const render::outline& shape, int32_t first, int32_t last, int32_t steps, float scale, float shift, base::list < float >& out );

}