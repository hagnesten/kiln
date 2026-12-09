#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	enum class modifier_kind : int32_t {

		MIRROR,
		ARRAY,
		SOLIDIFY,
		BEVEL,
		BOOLEAN,
		SUBDIVISION,
		DECIMATE,
		REMESH,
		SHRINKWRAP,
		DISPLACE,
		SMOOTH,
		WELD,
		SCREW,
		SKIN,
		WIREFRAME,
		TRIANGULATE,
		CURVE,
		LATTICE,
		ARMATURE

	};

	constexpr int32_t modifier_kind_count = 19;

	constexpr int32_t modifier_value_count = 6;

	constexpr int32_t modifier_stack_limit = 32;

	constexpr int32_t modifier_vertex_limit = 4000000;

	struct mod_mesh {

		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint32_t > triangles;
		base::list < float > edge_marks;
		base::list < int32_t > face_slots;

	};

	struct modifier_spec {

		modifier_kind kind = modifier_kind::MIRROR;
		bool enabled = true;
		float values [ modifier_value_count ] = { };
		base::text target;

	};

	struct modifier_input {

		mod_mesh target;
		bool has_target = false;
		base::list < float > points;
		float matrix [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
		bool has_matrix = false;

	};

	struct modifier_info {

		const wchar_t* name;
		const wchar_t* about;
		const wchar_t* fields [ modifier_value_count ];
		float defaults [ modifier_value_count ];
		const wchar_t* target;

	};

}