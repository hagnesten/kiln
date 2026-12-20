#pragma once

#include "effects/core/core.h"

namespace particles {

	constexpr float snow_size_limit = 60.0f;

	constexpr float snow_drift_limit = 300.0f;

	constexpr float snow_amount_limit = 5000.0f;

	bool snow_effect ( const assets::particle_effect& effect );

}