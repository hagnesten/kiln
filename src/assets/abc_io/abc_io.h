#pragma once

#include "assets/ogawa/ogawa.h"
#include "assets/vmdl/vmdl.h"
#include "assets/mesh_import/mesh_import.h"

namespace assets {

	constexpr int32_t abc_library_version = 10705;

	constexpr int32_t abc_key_size = 16;

	constexpr int64_t abc_frame_room = 96000000;

	enum class abc_pod : int32_t {

		BOOLEAN,
		UINT8,
		INT8,
		UINT16,
		INT16,
		UINT32,
		INT32,
		UINT64,
		INT64,
		FLOAT16,
		FLOAT32,
		FLOAT64,
		STRING,
		WSTRING

	};

	enum class abc_scope : int32_t {

		VERTEX,
		FACE_VARYING,
		UNIFORM,
		CONSTANT

	};

	struct abc_mesh {

		base::text name;
		base::list < float > positions;
		base::list < int32_t > face_counts;
		base::list < int32_t > face_indices;
		base::list < float > uvs;
		base::list < uint32_t > uv_indices;
		abc_scope uv_scope = abc_scope::FACE_VARYING;
		base::list < float > normals;
		abc_scope normal_scope = abc_scope::FACE_VARYING;
		base::list < float > frames;
		int32_t samples = 1;
		base::list < double > matrices;
		int32_t matrix_samples = 1;

	};

	struct abc_camera {

		base::text name;
		base::list < double > matrices;
		int32_t matrix_samples = 1;
		double focal = 35.0;
		double aperture_wide = 3.6;
		double aperture_tall = 2.4;
		double near_clip = 0.1;
		double far_clip = 100000.0;

	};

	struct abc_scene {

		base::list < abc_mesh > meshes;
		base::list < abc_camera > cameras;
		double start = 0.0;
		double step = 1.0 / 24.0;

	};

	struct abc_property {

		base::text name;
		base::text meta;
		int32_t type = 0;
		int32_t pod = 0;
		int32_t extent = 1;
		uint32_t samples = 0;
		uint32_t first_changed = 0;
		uint32_t last_changed = 0;
		uint32_t time_index = 0;
		uint64_t child = 0;

	};

	struct abc_timing {

		double step = 1.0;
		double start = 0.0;
		bool uniform = false;

	};

	struct abc_reader {

		ogawa_view file;
		base::list < base::text > metas;
		base::list < abc_timing > timings;
		int32_t objects = 0;
		bool timed = false;

	};

	struct abc_built {

		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint32_t > triangles;
		base::list < int32_t > points;

	};

	struct abc_headers {

		base::list < uint8_t > bytes;
		base::list < uint64_t > children;

	};

	bool read_abc ( const uint8_t* data, uint64_t size, abc_scene& out, base::text& problem );

	void write_abc ( const abc_scene& scene, base::list < uint8_t >& out );

	void abc_from_model ( const model_mesh& mesh, const char* name, abc_scene& out );

	bool abc_to_import ( const abc_scene& scene, import_mesh& out );

	void abc_mesh_build ( const abc_mesh& mesh, abc_built& out );

	void abc_identity ( double* matrix );

	void abc_multiply ( const double* first, const double* then, double* out );

	void abc_rotation ( const double* axis, double degrees, double* matrix );

	bool abc_invert ( const double* matrix, double* out );

	void abc_transform ( const double* matrix, const float* point, float* out );

	void abc_look_at ( const float* eye, const float* target, double* matrix );

	bool abc_compound ( const abc_reader& reader, uint64_t group, base::list < abc_property >& out );

	int32_t abc_find ( const base::list < abc_property >& properties, const char* name );

	bool abc_sample ( const abc_reader& reader, const abc_property& property, uint32_t index, const uint8_t*& bytes, uint64_t& size );

	bool abc_floats ( const abc_reader& reader, const abc_property& property, uint32_t index, base::list < float >& out );

	bool abc_doubles ( const abc_reader& reader, const abc_property& property, uint32_t index, base::list < double >& out );

	bool abc_whole ( const abc_reader& reader, const abc_property& property, uint32_t index, base::list < int64_t >& out );

	abc_scope abc_scope_of ( const wchar_t* meta, abc_scope fallback );

	bool abc_meta_has ( const wchar_t* meta, const wchar_t* word );

	bool abc_object ( abc_reader& reader, uint64_t group, const wchar_t* name, const wchar_t* meta, const base::list < double >& parent, int32_t parent_samples, int32_t depth, abc_scene& out );

	void abc_local_matrix ( const abc_reader& reader, const base::list < abc_property >& properties, uint32_t index, double* matrix, bool& inherits );

	void abc_put32 ( base::list < uint8_t >& out, uint32_t value );

	void abc_put_text ( base::list < uint8_t >& out, const char* text );

	void abc_key ( const uint8_t* bytes, uint64_t size, uint8_t* key );

	uint64_t abc_write_sample ( ogawa_writer& writer, const uint8_t* bytes, uint64_t size );

	void abc_add_header ( base::list < uint8_t >& out, const char* name, int32_t type, abc_pod pod, int32_t extent, uint32_t samples, uint32_t time_index, const char* meta );

	void abc_add_scalar ( ogawa_writer& writer, abc_headers& parent, const char* name, abc_pod pod, int32_t extent, const uint8_t* bytes, uint64_t sample_size, uint32_t samples, uint32_t time_index, const char* meta );

	void abc_add_array ( ogawa_writer& writer, abc_headers& parent, const char* name, abc_pod pod, int32_t extent, const uint8_t* bytes, uint64_t sample_size, uint32_t samples, uint32_t time_index, const char* meta );

	void abc_add_compound ( ogawa_writer& writer, abc_headers& parent, const char* name, abc_headers& inner, const char* meta );

	uint64_t abc_close_compound ( ogawa_writer& writer, abc_headers& inner );

	void abc_add_child ( abc_headers& parent, const char* name, const char* meta, uint64_t group );

	uint64_t abc_close_object ( ogawa_writer& writer, uint64_t properties, abc_headers& children );

	uint64_t abc_write_xform ( ogawa_writer& writer, const base::list < double >& matrices, int32_t samples, abc_headers& children );

	int32_t abc_corner_slot ( abc_scope scope, const base::list < uint32_t >& indices, int32_t slot, int32_t point, int32_t face );

	base::text abc_wide ( const uint8_t* bytes, uint64_t length );

	void abc_narrow (const base::text& name, const char* fallback, int32_t index, base::list < char >& out );

}