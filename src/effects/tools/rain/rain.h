#pragma once

#include "effects/core/core.h"

namespace particles {

	int32_t rain_module ( const assets::kv3_tree& tree, const wchar_t* type );

	bool rain_set ( assets::kv3_tree& tree, int32_t item, const wchar_t* key, const wchar_t* value );

	int32_t rain_system ( const assets::particle_effect& effect, const wchar_t* ending );

}