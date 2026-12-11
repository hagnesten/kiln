#pragma once

#include "assets/vmdl/vmdl.h"
#include "base/writer/writer.h"

namespace assets {

	struct obj_scene {

		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < int32_t > triangles;
		base::list < int32_t > triangle_normals;
		base::list < int32_t > triangle_uvs;
		base::list < base::text > groups;
		int32_t bad_lines = 0;
		base::list < float > colors;
		base::text library;
		base::list < base::text > material_names;
		base::list < int32_t > triangle_materials;

	};

	void write_real ( base::writer& out, float value );

	void narrow_text ( const wchar_t* text, base::list < char >& out );

	void write_obj ( const model_mesh& mesh, const wchar_t* name, base::list < char >& out, const wchar_t* library = nullptr );

	bool read_obj ( const uint8_t* data, uint64_t size, obj_scene& out );

}