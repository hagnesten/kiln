#pragma once

#include "shell/keymap/keymap.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace shell {

	constexpr int32_t action_arg_room = 8;

	constexpr uint32_t keys_function_first = 0x70;

	constexpr uint32_t keys_function_last = 0x7B;

	void split_action_args ( const wchar_t* args, base::list < base::text >& names, base::list < base::text >& values );

}