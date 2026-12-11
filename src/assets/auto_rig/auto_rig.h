#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	enum class rig_body : int32_t {

		BIPED,
		QUADRUPED

	};

	constexpr int32_t rig_slices = 64;

	struct rig_joint {

		base::text name;
		int32_t parent = -1;
		float position [ 3 ] = { };
		bool deform = true;

	};

	struct rig_limb {

		base::text end;
		base::text pole_name;
		float pole [ 3 ] = { };

	};

	struct rig_plan {

		rig_body body = rig_body::BIPED;
		base::list < rig_joint > joints;
		base::list < rig_limb > limbs;
		float height = 0.0f;
		float crotch = 0.0f;

	};

	int32_t rig_add ( rig_plan& plan, const wchar_t* name, int32_t parent, float x, float y, float z );

	int32_t rig_find ( const rig_plan& plan, const wchar_t* name );

	bool rig_guess_body ( const base::list < float >& points, rig_body& body );

	bool plan_biped ( const base::list < float >& points, rig_plan& plan );

	bool plan_quadruped ( const base::list < float >& points, rig_plan& plan );

	void rig_bounds ( const base::list < float >& points, float* low, float* high );

	int32_t rig_clusters ( const base::list < float >& points, float z0, float z1, int32_t axis, float gap, float* first_low, float* first_high, float center, float* middle_low, float* middle_high );

}