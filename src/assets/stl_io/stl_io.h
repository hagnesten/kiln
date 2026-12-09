#pragma once

#include "assets/vmdl/vmdl.h"
#include "assets/mesh_import/mesh_import.h"

namespace assets {

	constexpr int32_t stl_header_bytes = 80;

	constexpr int32_t stl_triangle_bytes = 50;

	bool read_stl ( const uint8_t* data, uint64_t size, import_mesh& out );

	void write_stl ( const model_mesh& mesh, base::list < uint8_t >& out );

	void weld_import ( import_mesh& mesh );

	int32_t lod_triangles ( const model_mesh& mesh, base::list < uint32_t >& out );

}