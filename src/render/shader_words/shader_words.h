#pragma once

#include "render/shader_tree/shader_tree.h"

namespace render {

	constexpr uint32_t words_magic = 0x07230203u;

	constexpr uint32_t words_version = 0x00010300u;

	constexpr uint32_t class_input = 1;

	constexpr uint32_t class_uniform = 2;

	constexpr uint32_t class_function = 7;

	constexpr uint32_t class_storage = 12;

	constexpr int32_t words_uniform_binding = 0;

	constexpr int32_t words_read_binding = 1;

	constexpr int32_t words_write_binding = 7;

	struct word_type {

		uint32_t value = 0;
		uint32_t pointers [ 4 ] = { };

	};

	struct word_value {

		uint32_t id = 0;
		int32_t type = -1;

	};

	struct word_place {

		uint32_t pointer = 0;
		int32_t type = -1;
		uint32_t storage = class_function;
		bool whole = false;

	};

	struct word_local {

		char name [ tree_name_room ] = { };
		int32_t type = -1;
		uint32_t pointer = 0;

	};

	struct word_constant {

		int32_t type = -1;
		uint32_t bits = 0;
		uint32_t id = 0;

	};

	struct word_signature {

		uint32_t ids [ tree_param_room + 1 ] = { };
		int32_t count = 0;
		uint32_t id = 0;

	};

	struct word_loop {

		uint32_t merge = 0;
		uint32_t next = 0;

	};

	struct shader_words {

		shader_tree* tree = nullptr;
		base::list < uint32_t > notes;
		base::list < uint32_t > kinds;
		base::list < uint32_t > bodies;
		base::list < uint32_t > locals;
		base::list < uint32_t > code;
		base::list < word_type > types;
		base::list < word_local > scope;
		base::list < word_constant > constants;
		base::list < word_signature > signatures;
		base::list < word_loop > loops;
		base::list < uint32_t > function_ids;
		base::list < uint32_t > global_ids;
		uint32_t bound = 1;
		uint32_t extended = 0;
		uint32_t uniform_block = 0;
		uint32_t read_kind = 0;
		uint32_t write_kind = 0;
		uint32_t invocation = 0;
		uint32_t entry = 0;
		int32_t entry_threads [ 3 ] = { 1, 1, 1 };
		int32_t result_type = -1;
		bool ended = false;
		const char* problem = nullptr;

	};

	void words_put ( base::list < uint32_t >& out, uint32_t op, const uint32_t* operands, int32_t count );

	void words_text ( base::list < uint32_t >& out, const char* text );

	uint32_t words_kind ( shader_words& w, int32_t type );

	uint32_t words_pointer ( shader_words& w, int32_t type, uint32_t storage );

	uint32_t words_constant ( shader_words& w, int32_t type, uint32_t bits );

	uint32_t words_count ( shader_words& w, int32_t value );

	float words_real ( const char* text );

	const tree_type& words_shape ( const shader_words& w, int32_t type );

	int32_t words_scalar ( shader_words& w, int32_t type );

	void words_live ( shader_words& w );

	uint32_t words_op ( shader_words& w, uint32_t op, int32_t type, const uint32_t* operands, int32_t count );

	uint32_t words_extended ( shader_words& w, uint32_t which, int32_t type, const uint32_t* operands, int32_t count );

	word_value words_convert ( shader_words& w, word_value value, int32_t type );

	int32_t words_common ( shader_words& w, int32_t a, int32_t b );

	word_place words_place ( shader_words& w, int32_t node );

	word_value words_load ( shader_words& w, word_place place );

	word_value words_read ( shader_words& w, int32_t global, word_value index );

	word_value words_member ( shader_words& w, int32_t node );

	word_value words_arithmetic ( shader_words& w, const char* op, word_value a, word_value b );

	word_value words_call ( shader_words& w, int32_t node );

	word_value words_value ( shader_words& w, int32_t node );

	void words_statement ( shader_words& w, int32_t node );

	void words_function ( shader_words& w, int32_t index );

	void words_globals ( shader_words& w );

	bool words_compile ( const char* source, int32_t size, base::list < uint32_t >& out, const char*& problem );

}