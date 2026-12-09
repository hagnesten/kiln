#pragma once

#include "assets/vmdl/vmdl.h"
#include "assets/mesh_import/mesh_import.h"

namespace assets {

	constexpr int32_t collada_name_room = 160;

	constexpr int32_t collada_input_room = 8;

	struct collada_source {

		char id [ collada_name_room ] = { };
		int32_t first = 0;
		int32_t count = 0;
		int32_t stride = 1;

	};

	struct collada_input {

		char semantic [ 24 ] = { };
		char source [ collada_name_room ] = { };
		int32_t offset = 0;

	};

	bool read_collada ( const uint8_t* data, uint64_t size, import_mesh& out );

	void write_collada ( const model_mesh& mesh, base::list < uint8_t >& out );

}