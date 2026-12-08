#pragma once

#include "base/types/types.h"

namespace shell {

	const wchar_t* command_argument ( const wchar_t* name );

	bool command_flag ( const wchar_t* name );

}