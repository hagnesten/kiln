#pragma once

#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	struct obj_material {

		base::text name;
		float diffuse [ 3 ] = { 0.8f, 0.8f, 0.8f };
		float specular [ 3 ] = { 0.5f, 0.5f, 0.5f };
		float emission [ 3 ] = { };
		float shininess = 250.0f;
		float opacity = 1.0f;
		float roughness = -1.0f;
		float metallic = -1.0f;
		float ior = 1.45f;
		base::text color_map;

	};

	float mtl_roughness ( const obj_material& material );

	void write_mtl ( const base::list < obj_material >& materials, base::list < char >& out );

	bool read_mtl ( const uint8_t* data, uint64_t size, base::list < obj_material >& out );

	int32_t find_obj_material ( const base::list < obj_material >& materials, const wchar_t* name );

}