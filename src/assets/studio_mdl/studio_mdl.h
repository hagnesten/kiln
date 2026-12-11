#pragma once

#include "assets/vmdl/vmdl.h"

namespace assets {

	constexpr int32_t studio_version = 48;

	constexpr int32_t studio_vvd_version = 4;

	constexpr int32_t studio_vtx_version = 7;

	constexpr int32_t studio_header_size = 408;

	constexpr int32_t studio_header2_size = 256;

	constexpr int32_t studio_bone_size = 216;

	constexpr int32_t studio_hitbox_set_size = 12;

	constexpr int32_t studio_hitbox_size = 68;

	constexpr int32_t studio_anim_size = 100;

	constexpr int32_t studio_sequence_size = 212;

	constexpr int32_t studio_texture_size = 64;

	constexpr int32_t studio_bodypart_size = 16;

	constexpr int32_t studio_model_size = 148;

	constexpr int32_t studio_mesh_size = 116;

	constexpr int32_t studio_vertex_size = 48;

	constexpr int32_t studio_vvd_header_size = 64;

	constexpr int32_t studio_vtx_header_size = 36;

	constexpr int32_t studio_strip_bones = 53;

	constexpr int32_t studio_mesh_vertices = 65535;

	constexpr int32_t studio_flag_static_prop = 0x10;

	constexpr int32_t studio_bone_used = 0x0007FD00;

	constexpr int32_t studio_anim_all_zeros = 0x1000;

	struct studio_vertex {

		float position [ 3 ] = { };
		float normal [ 3 ] = { };
		float uv [ 2 ] = { };
		int32_t bones [ 3 ] = { };
		float weights [ 3 ] = { 1.0f, 0.0f, 0.0f };
		int32_t count = 1;

	};

	struct studio_mesh {

		int32_t material = 0;
		base::list < studio_vertex > vertices;
		base::list < uint16_t > indices;
		base::list < int32_t > bones;

	};

	struct studio_bone {

		base::list < char > name;
		int32_t parent = -1;
		float position [ 3 ] = { };
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	};

	struct studio_model {

		base::list < char > name;
		base::list < char > material_folder;
		base::list < base::list < char > > materials;
		base::list < studio_bone > bones;
		base::list < studio_mesh > meshes;
		float low [ 3 ] = { };
		float high [ 3 ] = { };
		int32_t checksum = 0;

	};

	struct studio_files {

		base::list < uint8_t > mdl;
		base::list < uint8_t > vvd;
		base::list < uint8_t > vtx;

	};

	struct studio_patch {

		int32_t field = 0;
		int32_t base = 0;
		int32_t text = 0;

	};

	struct studio_back {

		base::list < float > positions;
		base::list < float > uvs;
		base::list < uint32_t > triangles;
		base::list < base::list < char > > bones;
		base::list < base::list < char > > materials;
		int32_t meshes = 0;

	};

	void studio_from_model ( const model_mesh& mesh, const char* name, const char* material_folder, studio_model& out );

	void studio_write ( const studio_model& model, studio_files& out );

	bool studio_read ( const studio_files& files, studio_back& out );

	void studio_put32 ( base::list < uint8_t >& out, int32_t value );

	void studio_put16 ( base::list < uint8_t >& out, int32_t value );

	void studio_put_float ( base::list < uint8_t >& out, float value );

	void studio_zeros ( base::list < uint8_t >& out, int32_t count );

	void studio_set32 ( base::list < uint8_t >& out, int32_t at, int32_t value );

	int32_t studio_get32 ( const base::list < uint8_t >& bytes, int64_t at );

	float studio_get_float ( const base::list < uint8_t >& bytes, int64_t at );

	void studio_text ( const char* text, base::list < char >& out );

	void studio_stem ( const wchar_t* path, base::list < char >& out );

	void studio_rotation ( const float* quaternion, float* matrix );

	void studio_tangents ( const studio_model& model, base::list < float >& out );

}