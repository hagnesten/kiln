#pragma once

#include "editor/core/core.h"

namespace models {

	float clamp_key_shift ( const assets::anim_curve& curve, const base::list < int32_t >& picked, const base::list < float >& start, float frames );

}