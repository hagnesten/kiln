#pragma once

#include "base/types/types.h"
#include "base/list/list.h"

namespace render {

	constexpr int32_t tree_name_room = 48;

	constexpr int32_t tree_field_room = 64;

	constexpr int32_t tree_param_room = 20;

	enum class tree_kind : int32_t {

		NUMBER,
		NAME,
		UNARY,
		BINARY,
		ASSIGN,
		TERNARY,
		CALL,
		MEMBER,
		INDEX,
		STEP,
		BLOCK,
		DECLARE,
		EXPRESSION,
		IF,
		WHILE,
		FOR,
		RETURN,
		BREAK,
		CONTINUE,
		EMPTY,

	};

	enum class tree_base : int32_t {

		VOID,
		BOOL,
		INT,
		UINT,
		FLOAT,
		STRUCT,
		ARRAY,

	};

	enum class tree_place : int32_t {

		CONSTANT,
		UNIFORM,
		READ,
		WRITE,

	};

	struct tree_node {

		tree_kind kind = tree_kind::EMPTY;
		int32_t first = -1;
		int32_t next = -1;
		int32_t type = -1;
		int32_t count = 0;
		char text [ tree_name_room ] = { };

	};

	struct tree_type {

		tree_base base = tree_base::VOID;
		int32_t width = 1;
		int32_t record = -1;
		int32_t element = -1;
		int32_t length = 0;

	};

	struct tree_field {

		char name [ tree_name_room ] = { };
		int32_t type = -1;

	};

	struct tree_record {

		char name [ tree_name_room ] = { };
		tree_field fields [ tree_field_room ];
		int32_t count = 0;

	};

	struct tree_param {

		char name [ tree_name_room ] = { };
		int32_t type = -1;
		int32_t flow = 0;

	};

	struct tree_function {

		char name [ tree_name_room ] = { };
		int32_t result = -1;
		tree_param params [ tree_param_room ];
		int32_t param_count = 0;
		int32_t body = -1;
		bool entry = false;
		int32_t threads [ 3 ] = { 1, 1, 1 };

	};

	struct tree_global {

		char name [ tree_name_room ] = { };
		int32_t type = -1;
		tree_place place = tree_place::CONSTANT;
		int32_t slot = 0;
		int32_t member = 0;
		int32_t value = -1;

	};

	struct shader_tree {

		base::list < tree_node > nodes;
		base::list < tree_type > types;
		base::list < tree_record > records;
		base::list < tree_function > functions;
		base::list < tree_global > globals;
		const char* at = nullptr;
		const char* end = nullptr;
		char token [ tree_name_room ] = { };
		char kind = 0;
		const char* problem = nullptr;
		int32_t threads [ 3 ] = { 1, 1, 1 };
		bool threads_set = false;

	};

	bool tree_same ( const char* a, const char* b );

	void tree_copy ( char* out, const char* from );

	void tree_next ( shader_tree& tree );

	bool tree_is ( const shader_tree& tree, const char* text );

	bool tree_take ( shader_tree& tree, const char* text );

	bool tree_need ( shader_tree& tree, const char* text );

	int32_t tree_make ( shader_tree& tree, tree_kind kind, const char* text );

	void tree_adopt ( shader_tree& tree, int32_t parent, int32_t child );

	int32_t tree_plain ( shader_tree& tree, tree_base base, int32_t width );

	int32_t tree_array ( shader_tree& tree, int32_t element, int32_t length );

	int32_t tree_named ( shader_tree& tree, const char* name );

	int32_t tree_primary ( shader_tree& tree );

	int32_t tree_postfix ( shader_tree& tree );

	int32_t tree_unary ( shader_tree& tree );

	int32_t tree_binary ( shader_tree& tree, int32_t level );

	int32_t tree_expression ( shader_tree& tree );

	int32_t tree_declare ( shader_tree& tree, int32_t type );

	int32_t tree_statement ( shader_tree& tree );

	int32_t tree_block ( shader_tree& tree );

	bool tree_fields ( shader_tree& tree, tree_record& made );

	bool tree_slot ( shader_tree& tree, int32_t& slot );

	bool tree_top ( shader_tree& tree );

	bool tree_parse ( const char* source, int32_t size, shader_tree& tree );

}