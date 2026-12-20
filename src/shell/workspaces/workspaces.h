#pragma once

#include "base/types/types.h"

namespace shell {

	enum class workspace : int32_t {

		LAYOUT,
		MODEL,
		SCULPT,
		WEIGHTS,
		RIG,
		ANIMATE,
		PHYSICS,
		SHIP,
		EFFECTS,
		COUNT,

	};

	constexpr int32_t workspace_count = static_cast < int32_t > ( workspace::COUNT );

	extern const wchar_t* const workspace_names [ workspace_count ];

	extern const wchar_t* const workspace_tips [ workspace_count ];

	extern const wchar_t* const workspace_hints [ workspace_count ];

	int32_t find_workspace ( const wchar_t* name );

}