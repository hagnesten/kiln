#pragma once

#include "assets/vmdl/vmdl.h"
#include "assets/mesh_import/mesh_import.h"

namespace assets {

	constexpr int32_t ply_property_room = 24;

	constexpr int32_t ply_face_room = 64;

	struct ply_property {

		char name [ 32 ] = { };
		int32_t type = 0;
		int32_t count_type = 0;
		bool list = false;

	};

	struct ply_element {

		char name [ 32 ] = { };
		int64_t count = 0;
		ply_property properties [ ply_property_room ];
		int32_t property_count = 0;

	};

	int32_t ply_type ( const char* name );

	int32_t ply_type_size ( int32_t type );

	bool read_ply ( const uint8_t* data, uint64_t size, import_mesh& out );

	void write_ply ( const model_mesh& mesh, base::list < uint8_t >& out );

}