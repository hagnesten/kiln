#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace render {

	constexpr int32_t port_name_room = 48;

	constexpr int32_t port_member_room = 64;

	constexpr int32_t port_struct_room = 16;

	constexpr int32_t port_reader_room = 8;

	constexpr int32_t port_bracket_room = 64;

	constexpr int32_t port_written_base = 6;

	constexpr int32_t port_shader_resource = 113;

	constexpr int32_t port_type_count = 34;

	extern const char* const port_types [ port_type_count ] [ 2 ];

	extern const char* const port_prelude;

	bool port_same ( const char* a, const char* b );

	struct port_member {

		char type [ port_name_room ] = { };
		char name [ port_name_room ] = { };

	};

	struct port_struct {

		char name [ port_name_room ] = { };
		port_member members [ port_member_room ];
		int32_t count = 0;

	};

	struct port_state {

		const char* at = nullptr;
		const char* end = nullptr;
		base::list < char >* out = nullptr;
		port_struct structs [ port_struct_room ];
		int32_t struct_count = 0;
		char readers [ port_reader_room ] [ port_name_room ] = { };
		int32_t reader_count = 0;
		bool closes_call [ port_bracket_room ] = { };
		int32_t bracket_depth = 0;
		char last = 0;
		const char* problem = nullptr;

	};

	void port_add ( port_state& state, const char* text );

	void port_number ( port_state& state, int32_t value );

	void port_space ( port_state& state, bool keep );

	bool port_word ( port_state& state, char out [ port_name_room ] );

	bool port_expect ( port_state& state, char wanted );

	const char* port_type ( const char* name );

	int32_t port_words ( const char* type );

	bool port_members ( port_state& state, port_struct& made );

	bool port_register ( port_state& state, int32_t& slot );

	bool port_reader ( port_state& state, bool written );

	bool port_entry ( port_state& state );

	bool port_attribute ( port_state& state );

	bool port_compute ( const char* source, int32_t size, base::list < char >& out, const char*& problem );

	bool trace_shader_source ( const char*& text, int32_t& size );

}