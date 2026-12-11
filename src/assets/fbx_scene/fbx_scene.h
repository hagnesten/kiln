#pragma once

#include "assets/fbx_io/fbx_io.h"
#include "assets/mtl_io/mtl_io.h"

namespace assets {

	bool fbx_bytes_are ( const base::list < uint8_t >& bytes, const char* text );

	int32_t fbx_object ( const fbx_document& document, int64_t id );

	void fbx_children_of ( const fbx_document& document, int64_t parent, const char* kind, base::list < int32_t >& out );

	void fbx_object_name ( const fbx_node& node, base::text& out );

	void fbx_material_values ( const fbx_document& document, int32_t material, obj_material& out );

	int32_t fbx_polygon_material ( const fbx_document& document, int32_t geometry, int32_t polygon );

}