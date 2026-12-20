#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "render/fonts/fonts.h"

namespace shell {

	class app;

	struct script_reader {

		const wchar_t* cursor = nullptr;

		bool word ( wchar_t* out, int32_t room );

		void rest ( wchar_t* out, int32_t room );

		float number ( );

	};

	uint32_t key_code ( const wchar_t* name, bool& control, bool& shift, bool& alt );

	bool harness_mode ( );

	void append_effects_tests ( app& runner, const wchar_t* path );

	bool capture_mode ( );

	void write_clips ( const wchar_t* prefix, const wchar_t* name, const base::list < render::text_clip >& clipped );

}