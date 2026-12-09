#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace assets {

	constexpr int32_t curve_shape_count = 6;

	constexpr int32_t curve_extend_count = 4;

	enum class curve_shape : int32_t {

		constant,
		linear,
		smooth,
		ease_in,
		ease_out,
		bounce

	};

	enum class curve_extend : int32_t {

		hold,
		cycle,
		cycle_offset,
		linear

	};

	struct curve_key {

		float frame = 0.0f;
		float value = 0.0f;
		curve_shape shape = curve_shape::smooth;
		float in_slope = 0.0f;
		float out_slope = 0.0f;
		bool free_handles = false;

	};

	struct anim_curve {

		base::list < curve_key > keys;
		curve_extend extend = curve_extend::hold;
		float noise_amount = 0.0f;
		float noise_scale = 10.0f;

	};

	extern const wchar_t* const curve_shape_names [ curve_shape_count ];

	extern const wchar_t* const curve_extend_names [ curve_extend_count ];

	int32_t parse_curve_name ( const wchar_t* name, const wchar_t* const* names, int32_t count );

	void curve_slopes ( anim_curve& curve );

	int32_t curve_set_key ( anim_curve& curve, float frame, float value, curve_shape shape );

	bool curve_remove_key ( anim_curve& curve, float frame );

	float curve_value ( const anim_curve& curve, float frame );

	float curve_segment ( const curve_key& a, const curve_key& b, float frame );

	float curve_noise ( float x );

}