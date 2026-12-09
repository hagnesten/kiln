#pragma once

#include "editor/core/core.h"

namespace models {

	struct model_starter {

		const wchar_t* kind;
		const wchar_t* shape;
		float size;
		const wchar_t* bones;
		const wchar_t* body;
		const wchar_t* scene;
		const wchar_t* about;

	};

	constexpr int32_t model_starter_count = 3;

	extern const model_starter model_starters [ model_starter_count ];

	const model_starter* find_starter ( const wchar_t* kind );

}