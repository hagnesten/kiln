#pragma once

#include "editor/core/core.h"

namespace models {

	constexpr float sculpt_detail_least = 0.01f;

	constexpr float sculpt_collapse_share = 0.1f;

	bool sculpt_switch ( const wchar_t* value, bool current );

}