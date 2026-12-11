#pragma once

#include "editor/core/core.h"

namespace models {

	struct generator_info {

		const wchar_t* name;
		const wchar_t* about;
		const wchar_t* fields [ generator_value_count ];
		float defaults [ generator_value_count ];

	};

	constexpr int32_t font_slot_limit = 9;

	extern const generator_info generator_infos [ generator_kind_count ];

	void place_letters ( const base::list < text_letter >& letters, float depth, const base::list < float >& path, assets::mod_mesh& out );

	int32_t find_generator_kind ( const wchar_t* name );

	void generator_defaults ( generator_kind kind, base::list < float >& points );

	void flatten_contour ( const render::outline& shape, int32_t first, int32_t last, int32_t steps, float scale, float shift, base::list < float >& out );

}