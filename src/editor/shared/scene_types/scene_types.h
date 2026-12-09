#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace models {

	constexpr int32_t scene_item_limit = 64;

	struct pbr_material {

		base::text match;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float roughness = 0.55f;
		float metallic = 0.0f;
		float sheen = 0.0f;
		float emission [ 3 ] = { };

	};

	struct scene_camera {

		base::text name;
		float eye [ 3 ] = { };
		float target [ 3 ] = { };
		float field = 30.0f;

	};

	struct scene_light {

		base::text name;
		float position [ 3 ] = { };
		float target [ 3 ] = { };
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float power = 3.0f;
		float size = 10.0f;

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

	};

}