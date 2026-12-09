#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	extern const modifier_info modifier_infos [ modifier_kind_count ];

	int32_t find_modifier_kind ( const wchar_t* name );

	bool modifier_needs_target ( modifier_kind kind );

	bool run_modifier ( mod_mesh& mesh, const modifier_spec& spec, const modifier_input& input, base::text& problem );

	int32_t evaluate_stack ( mod_mesh& mesh, const base::list < modifier_spec >& stack, const base::list < modifier_input >& inputs, base::text& problem );

}