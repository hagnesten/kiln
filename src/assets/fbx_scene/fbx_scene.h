#pragma once

#include "assets/fbx_io/fbx_io.h"
#include "assets/mtl_io/mtl_io.h"
#include "assets/mesh_import/mesh_import.h"

namespace assets {

	bool fbx_bytes_are ( const base::list < uint8_t >& bytes, const char* text );

	int32_t fbx_object ( const fbx_document& document, int64_t id );

	void fbx_children_of ( const fbx_document& document, int64_t parent, const char* kind, base::list < int32_t >& out );

	void fbx_object_name ( const fbx_node& node, base::text& out );

	void fbx_material_values ( const fbx_document& document, int32_t material, obj_material& out );

	int32_t fbx_polygon_material ( const fbx_document& document, int32_t geometry, int32_t polygon );

	constexpr int64_t fbx_bone_base = 3000000;

	constexpr int64_t fbx_attribute_base = 4000000;

	constexpr int64_t fbx_skin_id = 5000000;

	constexpr int64_t fbx_cluster_base = 6000000;

	constexpr int64_t fbx_geometry_id = 1000001;

	void fbx_euler_degrees ( const float* q, double* out );

	void fbx_named_object ( fbx_document& document, int32_t node, const wchar_t* name, const char* type );

	void fbx_skeleton ( const model_mesh& mesh, fbx_document& out, int32_t objects, int32_t links );

	bool fbx_read_skin ( const fbx_document& document, int64_t geometry_id, int32_t up_axis, int32_t up_sign, float scale, import_mesh& out, base::list < float >& control_weights, base::list < int32_t >& control_joints );

}