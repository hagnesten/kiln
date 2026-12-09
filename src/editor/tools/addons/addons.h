#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr int32_t addon_limit = 128;

	constexpr int32_t addon_line_limit = 4096;

	constexpr int32_t addon_index_base = 100000;

	constexpr int32_t addon_input_limit = 16;

	struct addon_scope {

		base::list < base::text > names;
		base::list < base::text > values;

	};

	bool addon_lookup ( void* context, const wchar_t* name, double& value );

	bool expand_addon_line ( const wchar_t* line, const addon_scope& scope, base::writer& out, base::text& problem );

	bool parse_addon ( const wchar_t* path, const base::list < uint8_t >& bytes, addon_entry& out );

}