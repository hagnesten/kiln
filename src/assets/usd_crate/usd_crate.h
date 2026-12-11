#pragma once

#include "base/list/list.h"
#include "base/types/types.h"

namespace assets {

	constexpr uint64_t crate_header_size = 88;

	constexpr uint64_t crate_array_bit = 1ull << 63;

	constexpr uint64_t crate_inline_bit = 1ull << 62;

	constexpr uint64_t crate_packed_bit = 1ull << 61;

	constexpr uint64_t crate_payload_mask = ( 1ull << 48 ) - 1;

	constexpr uint32_t crate_set_end = 0xFFFFFFFFu;

	constexpr uint64_t crate_small_array = 16;

	constexpr uint64_t crate_item_room = 400000000;

	enum class crate_type : int32_t {

		INVALID,
		BOOLEAN,
		UCHAR,
		INT,
		UINT,
		INT64,
		UINT64,
		HALF,
		FLOAT,
		DOUBLE,
		STRING,
		TOKEN,
		ASSET_PATH,
		MATRIX2D,
		MATRIX3D,
		MATRIX4D,
		QUATD,
		QUATF,
		QUATH,
		VEC2D,
		VEC2F,
		VEC2H,
		VEC2I,
		VEC3D,
		VEC3F,
		VEC3H,
		VEC3I,
		VEC4D,
		VEC4F,
		VEC4H,
		VEC4I,
		DICTIONARY,
		TOKEN_LIST_OP,
		STRING_LIST_OP,
		PATH_LIST_OP,
		REFERENCE_LIST_OP,
		INT_LIST_OP,
		INT64_LIST_OP,
		UINT_LIST_OP,
		UINT64_LIST_OP,
		PATH_VECTOR,
		TOKEN_VECTOR,
		SPECIFIER,
		PERMISSION,
		VARIABILITY,
		VARIANT_SELECTION_MAP,
		TIME_SAMPLES

	};

	enum class crate_spec_type : int32_t {

		UNKNOWN,
		ATTRIBUTE,
		CONNECTION,
		EXPRESSION,
		MAPPER,
		MAPPER_ARG,
		PRIM,
		PSEUDO_ROOT

	};

	struct crate_field {

		uint32_t token = 0;
		uint64_t rep = 0;

	};

	struct crate_spec {

		uint32_t path = 0;
		uint32_t fieldset = 0;
		uint32_t type = 0;

	};

	struct crate_path {

		int32_t parent = -1;
		int32_t token = 0;
		bool property = false;
		bool known = false;

	};

	struct crate_file {

		const uint8_t* data = nullptr;
		uint64_t size = 0;
		int32_t version = 0;
		base::list < char > token_text;
		base::list < uint32_t > token_at;
		base::list < uint32_t > strings;
		base::list < crate_field > fields;
		base::list < uint32_t > fieldsets;
		base::list < crate_path > paths;
		base::list < crate_spec > specs;

	};

	struct crate_section {

		char name [ 16 ] = { };
		uint64_t start = 0;
		uint64_t size = 0;

	};

	struct crate_node {

		int32_t parent = -1;
		uint32_t token = 0;
		bool property = false;

	};

	struct crate_writer {

		base::list < uint8_t > bytes;
		base::list < char > token_text;
		base::list < uint32_t > token_at;
		base::list < crate_field > fields;
		base::list < uint32_t > fieldsets;
		base::list < crate_node > nodes;
		base::list < crate_spec > specs;

	};

	bool crate_is ( const uint8_t* data, uint64_t size );

	bool crate_open ( const uint8_t* data, uint64_t size, crate_file& out, const wchar_t*& problem );

	bool crate_unpack ( const uint8_t* data, uint64_t size, uint8_t* out, uint64_t room, uint64_t& written );

	bool crate_ints ( const uint8_t* data, uint64_t size, uint64_t count, base::list < int32_t >& out );

	bool crate_read_ints ( const crate_file& file, uint64_t& at, uint64_t end, uint64_t count, base::list < int32_t >& out );

	const char* crate_token ( const crate_file& file, uint32_t index );

	bool crate_same ( const char* left, const char* right );

	bool crate_starts ( const char* text, const char* prefix );

	const crate_field* crate_find ( const crate_file& file, const crate_spec& spec, const char* name );

	crate_type crate_kind ( uint64_t rep );

	const char* crate_text ( const crate_file& file, uint64_t rep );

	bool crate_number ( const crate_file& file, uint64_t rep, double& out );

	bool crate_numbers ( const crate_file& file, uint64_t rep, base::list < double >& out, int32_t& width );

	bool crate_tokens ( const crate_file& file, uint64_t rep, base::list < uint32_t >& out );

	bool crate_first_sample ( const crate_file& file, uint64_t rep, uint64_t& out );

	float crate_half ( uint16_t bits );

	int32_t crate_width ( crate_type type, int32_t& bytes, bool& real );

	uint64_t crate_get64 ( const uint8_t* at );

	uint32_t crate_get32 ( const uint8_t* at );

	void crate_put64 ( base::list < uint8_t >& out, uint64_t value );

	void crate_put32 ( base::list < uint8_t >& out, uint32_t value );

	void crate_begin ( crate_writer& writer );

	uint32_t crate_add_token ( crate_writer& writer, const char* text );

	int32_t crate_add_path ( crate_writer& writer, int32_t parent, const char* name, bool property );

	uint64_t crate_rep_token ( crate_writer& writer, const char* text );

	uint64_t crate_rep_small ( crate_type type, uint32_t value );

	uint64_t crate_rep_double ( crate_writer& writer, double value );

	uint64_t crate_rep_ints ( crate_writer& writer, const int32_t* values, uint64_t count );

	uint64_t crate_rep_floats ( crate_writer& writer, crate_type type, const float* values, uint64_t count, int32_t width );

	uint64_t crate_rep_tokens ( crate_writer& writer, const uint32_t* tokens, uint64_t count );

	void crate_begin_spec ( crate_writer& writer, int32_t path, crate_spec_type type );

	void crate_add_field ( crate_writer& writer, const char* name, uint64_t rep );

	void crate_end_spec ( crate_writer& writer );

	void crate_pack_ints ( const base::list < int32_t >& values, base::list < uint8_t >& out );

	void crate_pack_bytes ( const uint8_t* data, uint64_t size, base::list < uint8_t >& out );

	void crate_finish ( crate_writer& writer );

}