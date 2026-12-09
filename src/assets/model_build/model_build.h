#pragma once

#include "assets/editable_doc/editable_doc.h"
#include "base/text/text.h"

namespace assets {

	constexpr int32_t build_vertex_stride = 24;

	constexpr int32_t build_attribute_count = 3;

	constexpr uint32_t build_index_wide = 65535;

	constexpr const wchar_t* build_default_material = L"materials/dev/graygrid.vmat";

	constexpr int32_t build_skinned_stride = 32;

	constexpr int32_t build_skinned_attribute_count = 5;

	constexpr int64_t build_bone_flag = 261504;

	constexpr int32_t build_bone_limit = 255;

	constexpr const wchar_t* build_root_bone = L"root";

	struct build_part {

		base::text material;
		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint32_t > triangles;
		base::list < uint8_t > joints;
		base::list < float > weights;

	};

	struct build_bone {

		base::text name;
		int32_t parent = -1;
		float position [ 3 ] = { };
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	};

	constexpr float build_density = 0.00215f;

	constexpr int32_t build_hull_points = 512;

	constexpr const wchar_t* build_surface = L"default";

	struct build_model {

		base::text path;
		base::list < build_part > parts;
		base::list < build_bone > bones;
		bool collision = true;

	};

	bool build_physics_hull ( editable_doc& doc, int32_t block, const build_model& model, base::text& problem );

	void quantize_weights ( const float* weights, uint8_t* out );

	void bind_to_root ( build_model& model );

	constexpr int32_t build_shape_count = 6;

	extern const wchar_t* const build_shape_names [ build_shape_count ];

	void build_box ( const float* half, const wchar_t* material, build_part& out );

	void build_sphere ( float radius, int32_t rings, int32_t segments, const wchar_t* material, build_part& out );

	void build_cylinder ( float radius, float height, int32_t segments, const wchar_t* material, build_part& out );

	void build_cone ( float radius, float height, int32_t segments, const wchar_t* material, build_part& out );

	void build_torus ( float major, float minor, int32_t rings, int32_t segments, const wchar_t* material, build_part& out );

	void build_plane ( float half, int32_t cuts, const wchar_t* material, build_part& out );

	bool build_shape ( const wchar_t* name, float size, const wchar_t* material, build_part& out );

	void build_normals ( build_part& part );

	void build_resource_refs ( const base::list < base::text >& paths, base::list < uint8_t >& out );

	bool build_vertex_block ( const build_model& model, base::list < uint8_t >& out, base::text& problem );

	bool build_model_doc ( const build_model& model, editable_doc& out, base::text& problem );

}