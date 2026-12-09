#pragma once

#include "assets/vmdl/vmdl.h"
#include "assets/mesh_import/mesh_import.h"

namespace assets {

	enum class usd_spread : int32_t {

		VERTEX,
		FACE_VARYING,
		UNIFORM,
		CONSTANT

	};

	bool read_usda ( const uint8_t* data, uint64_t size, import_mesh& out );

	void write_usda ( const model_mesh& mesh, base::list < uint8_t >& out );

	const char* usd_array ( const char* from, const char* end, const char* name, base::list < double >& out, usd_spread& spread );

}