#pragma once

#include "base/types/types.h"

namespace shell {

	struct script_reader {

		const wchar_t* cursor = nullptr;

		bool word ( wchar_t* out, int32_t room );

		void rest ( wchar_t* out, int32_t room );

		float number ( );

	};

	uint32_t key_code ( const wchar_t* name, bool& control, bool& shift, bool& alt );

	bool harness_mode ( );

	bool capture_mode ( );

}