#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/modifiers/modifier_types/modifier_types.h"
#include "assets/simulate/sim_types/sim_types.h"

namespace models {

	constexpr int32_t scene_item_limit = 64;

	constexpr int32_t scene_depth_limit = 32;

	constexpr int32_t scene_field_room = 10;

	enum class scene_kind : int32_t {

		NONE,
		OBJECT,
		CAMERA,
		LIGHT,
		EMPTY

	};

	struct scene_ref {

		scene_kind kind = scene_kind::NONE;
		int32_t index = -1;

	};

	struct scene_row {

		scene_ref ref;
		int32_t depth = 0;

	};

	struct scene_matrix {

		float m [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };

	};

	struct scene_links {

		base::text parent;
		base::text collection;
		bool hidden = false;
		bool locked = false;

	};

	struct scene_empty {

		base::text name;
		float position [ 3 ] = { };
		float turn [ 3 ] = { };
		float scale = 1.0f;
		scene_links links;
		assets::sim_field field;

	};

	struct pbr_material {

		base::text match;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float roughness = 0.55f;
		float metallic = 0.0f;
		float sheen = 0.0f;
		float emission [ 3 ] = { };
		float transmission = 0.0f;
		float ior = 1.45f;
		float clearcoat = 0.0f;
		float clearcoat_roughness = 0.05f;
		float anisotropy = 0.0f;
		float subsurface = 0.0f;
		float subsurface_color [ 3 ] = { 1.0f, 0.4f, 0.3f };

	};

	struct scene_camera {

		base::text name;
		float eye [ 3 ] = { };
		float target [ 3 ] = { };
		float field = 30.0f;
		scene_links links;

	};

	struct scene_light {

		base::text name;
		float position [ 3 ] = { };
		float target [ 3 ] = { };
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float power = 3.0f;
		float size = 10.0f;
		int32_t kind = 0;
		float cone = 45.0f;
		float blend = 0.2f;
		scene_links links;

	};

	struct scene_object {

		base::text name;
		base::text path;
		float position [ 3 ] = { };
		float turn [ 3 ] = { };
		float scale = 1.0f;
		float color [ 3 ] = { 0.7f, 0.7f, 0.7f };
		float roughness = 0.6f;
		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint32_t > triangles;
		base::text source;
		scene_links links;
		base::list < assets::modifier_spec > modifiers;
		assets::sim_settings sim;
		assets::sim_cache baked;

	};

	struct object_cache {

		uint64_t key = 0;
		bool valid = false;
		assets::mod_mesh mesh;
		base::text problem;

	};

}