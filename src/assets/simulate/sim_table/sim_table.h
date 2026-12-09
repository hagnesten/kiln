#pragma once

#include "assets/simulate/sim_types/sim_types.h"

namespace assets {

	extern const sim_info sim_infos [ sim_kind_count ];

	extern const wchar_t* const field_names [ 5 ];

	int32_t find_sim_kind ( const wchar_t* name );

	int32_t find_field_kind ( const wchar_t* name );

}