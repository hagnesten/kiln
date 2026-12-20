#pragma once

#include "effects/core/core.h"
#include "editor/shared/local_archive/local_archive.h"

namespace harness {

	constexpr int32_t edit_line_room = 1024;

	bool edit_mode ( particles::editor& editor, plugin::host& owner );

	bool edit_all_mode ( particles::editor& editor, plugin::host& owner );

	bool edit_check ( particles::editor& editor, const wchar_t* rest, base::writer& result );

}