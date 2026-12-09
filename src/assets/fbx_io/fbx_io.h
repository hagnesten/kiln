#pragma once

#include "assets/mesh_import/mesh_import.h"
#include "assets/vmdl/vmdl.h"

namespace assets {

	constexpr uint32_t fbx_write_version = 7400;

	constexpr float fbx_unit_scale = 2.54f;

	struct fbx_property {

		char type = 0;
		int64_t integer = 0;
		double real = 0.0;
		base::list < uint8_t > bytes;
		base::list < double > reals;
		base::list < int64_t > integers;

	};

	struct fbx_node {

		base::list < char > name;
		base::list < fbx_property > properties;
		base::list < int32_t > children;

	};

	struct fbx_document {

		uint32_t version = fbx_write_version;
		base::list < fbx_node > nodes;
		base::list < int32_t > roots;

	};

	bool read_fbx ( const uint8_t* data, uint64_t size, fbx_document& out, base::text& problem );

	void write_fbx ( const fbx_document& document, base::list < uint8_t >& out );

	int32_t fbx_add ( fbx_document& document, int32_t parent, const char* name );

	fbx_property& fbx_prop ( fbx_document& document, int32_t node, char type );

	void fbx_string ( fbx_document& document, int32_t node, const char* text, int32_t length = -1 );

	int32_t fbx_child ( const fbx_document& document, int32_t node, const char* name );

	bool fbx_named ( const fbx_node& node, const char* name );

	bool import_from_fbx ( const fbx_document& document, import_mesh& out );

	void model_to_fbx ( const model_mesh& mesh, const wchar_t* name, fbx_document& out );

}