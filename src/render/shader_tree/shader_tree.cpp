#include "render/shader_tree/shader_tree.h"

bool render::tree_same ( const char* a, const char* b ) {

	for ( ; *a && *b; a++, b++ )
		if ( *a != *b )
			return false;

	return *a == *b;

}

void render::tree_copy ( char* out, const char* from ) {

	int32_t n = 0;

	for ( ; from && from [ n ] && n < tree_name_room - 1; n++ )
		out [ n ] = from [ n ];

	out [ n ] = 0;

}

void render::tree_next ( shader_tree& tree ) {

	while ( tree.at < tree.end && ( *tree.at == ' ' || *tree.at == '\t' || *tree.at == '\n' || *tree.at == '\r' ) )
		tree.at++;

	int32_t n = 0;

	tree.token [ 0 ] = 0;
	tree.kind = 0;

	if ( tree.at >= tree.end )
		return;

	char c = *tree.at;
	bool letter = ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_';
	bool digit = c >= '0' && c <= '9';

	if ( letter ) {

		while ( tree.at < tree.end && n < tree_name_room - 1 ) {

			char d = *tree.at;

			if ( !( ( d >= 'a' && d <= 'z' ) || ( d >= 'A' && d <= 'Z' ) || d == '_' || ( d >= '0' && d <= '9' ) ) )
				break;

			tree.token [ n++ ] = d;
			tree.at++;

		}

		tree.kind = 'a';

	} else if ( digit ) {

		while ( tree.at < tree.end && n < tree_name_room - 1 ) {

			char d = *tree.at;
			bool part = ( d >= '0' && d <= '9' ) || ( d >= 'a' && d <= 'z' ) || ( d >= 'A' && d <= 'Z' ) || d == '.' || ( ( d == '-' || d == '+' ) && n > 0 && ( tree.token [ n - 1 ] == 'e' || tree.token [ n - 1 ] == 'E' ) );

			if ( !part )
				break;

			tree.token [ n++ ] = d;
			tree.at++;

		}

		tree.kind = 'n';

	} else {

		char d = tree.at + 1 < tree.end ? tree.at [ 1 ] : 0;
		bool pair = ( d == '=' && ( c == '=' || c == '!' || c == '<' || c == '>' || c == '+' || c == '-' || c == '*' || c == '/' ) ) || ( c == d && ( c == '&' || c == '|' || c == '+' || c == '-' || c == '<' || c == '>' ) );

		tree.token [ n++ ] = c;
		tree.at++;

		if ( pair ) {

			tree.token [ n++ ] = d;
			tree.at++;

		}

		tree.kind = 'p';

	}

	tree.token [ n ] = 0;

}

bool render::tree_is ( const shader_tree& tree, const char* text ) {

	return tree.kind != 0 && tree_same ( tree.token, text );

}

bool render::tree_take ( shader_tree& tree, const char* text ) {

	if ( !tree_is ( tree, text ) )
		return false;

	tree_next ( tree );

	return true;

}

bool render::tree_need ( shader_tree& tree, const char* text ) {

	if ( tree_take ( tree, text ) )
		return true;

	if ( !tree.problem )
		tree.problem = "the shader has a token where another was expected";

	return false;

}

int32_t render::tree_make ( shader_tree& tree, tree_kind kind, const char* text ) {

	tree_node made;

	made.kind = kind;
	tree_copy ( made.text, text );
	tree.nodes.push ( made );

	return tree.nodes.count ( ) - 1;

}

void render::tree_adopt ( shader_tree& tree, int32_t parent, int32_t child ) {

	if ( parent < 0 || child < 0 )
		return;

	int32_t last = tree.nodes [ static_cast < size_t > ( parent ) ].first;

	if ( last < 0 ) {

		tree.nodes [ static_cast < size_t > ( parent ) ].first = child;

		return;

	}

	while ( tree.nodes [ static_cast < size_t > ( last ) ].next >= 0 )
		last = tree.nodes [ static_cast < size_t > ( last ) ].next;

	tree.nodes [ static_cast < size_t > ( last ) ].next = child;

}

int32_t render::tree_plain ( shader_tree& tree, tree_base base, int32_t width ) {

	for ( int32_t i = 0; i < tree.types.count ( ); i++ ) {

		const tree_type& have = tree.types [ static_cast < size_t > ( i ) ];

		if ( have.base == base && have.width == width && have.base != tree_base::STRUCT && have.base != tree_base::ARRAY )
			return i;

	}

	tree_type made;

	made.base = base;
	made.width = width;
	tree.types.push ( made );

	return tree.types.count ( ) - 1;

}

int32_t render::tree_array ( shader_tree& tree, int32_t element, int32_t length ) {

	for ( int32_t i = 0; i < tree.types.count ( ); i++ ) {

		const tree_type& have = tree.types [ static_cast < size_t > ( i ) ];

		if ( have.base == tree_base::ARRAY && have.element == element && have.length == length )
			return i;

	}

	tree_type made;

	made.base = tree_base::ARRAY;
	made.element = element;
	made.length = length;
	tree.types.push ( made );

	return tree.types.count ( ) - 1;

}

int32_t render::tree_named ( shader_tree& tree, const char* name ) {

	const char* const words [ 5 ] = { "void", "bool", "int", "uint", "float" };

	for ( int32_t i = 0; i < 5; i++ ) {

		int32_t n = 0;

		while ( words [ i ] [ n ] && name [ n ] == words [ i ] [ n ] )
			n++;

		if ( words [ i ] [ n ] )
			continue;

		if ( !name [ n ] )
			return tree_plain ( tree, static_cast < tree_base > ( i ), 1 );

		if ( i > 0 && name [ n ] >= '2' && name [ n ] <= '4' && !name [ n + 1 ] )
			return tree_plain ( tree, static_cast < tree_base > ( i ), name [ n ] - '0' );

	}

	for ( int32_t r = 0; r < tree.records.count ( ); r++ ) {

		if ( !tree_same ( tree.records [ static_cast < size_t > ( r ) ].name, name ) )
			continue;

		for ( int32_t i = 0; i < tree.types.count ( ); i++ )
			if ( tree.types [ static_cast < size_t > ( i ) ].base == tree_base::STRUCT && tree.types [ static_cast < size_t > ( i ) ].record == r )
				return i;

		tree_type made;

		made.base = tree_base::STRUCT;
		made.record = r;
		tree.types.push ( made );

		return tree.types.count ( ) - 1;

	}

	return -1;

}

int32_t render::tree_primary ( shader_tree& tree ) {

	if ( tree.kind == 'n' ) {

		int32_t made = tree_make ( tree, tree_kind::NUMBER, tree.token );

		tree_next ( tree );

		return made;

	}

	if ( tree_take ( tree, "(" ) ) {

		int32_t inner = tree_expression ( tree );

		tree_need ( tree, ")" );

		return inner;

	}

	if ( tree.kind != 'a' ) {

		if ( !tree.problem )
			tree.problem = "the shader has an expression the compiler cannot read";

		tree_next ( tree );

		return tree_make ( tree, tree_kind::NUMBER, "0" );

	}

	char name [ tree_name_room ] = { };

	tree_copy ( name, tree.token );
	tree_next ( tree );

	if ( !tree_take ( tree, "(" ) )
		return tree_make ( tree, tree_kind::NAME, name );

	int32_t call = tree_make ( tree, tree_kind::CALL, name );

	while ( !tree_is ( tree, ")" ) && tree.kind && !tree.problem ) {

		tree_adopt ( tree, call, tree_expression ( tree ) );

		if ( !tree_take ( tree, "," ) )
			break;

	}

	tree_need ( tree, ")" );

	return call;

}

int32_t render::tree_postfix ( shader_tree& tree ) {

	int32_t left = tree_primary ( tree );

	while ( !tree.problem ) {

		if ( tree_take ( tree, "." ) ) {

			int32_t made = tree_make ( tree, tree_kind::MEMBER, tree.token );

			tree_next ( tree );
			tree_adopt ( tree, made, left );
			left = made;

		} else if ( tree_take ( tree, "[" ) ) {

			int32_t made = tree_make ( tree, tree_kind::INDEX, "" );

			tree_adopt ( tree, made, left );
			tree_adopt ( tree, made, tree_expression ( tree ) );
			tree_need ( tree, "]" );
			left = made;

		} else if ( tree_is ( tree, "++" ) || tree_is ( tree, "--" ) ) {

			int32_t made = tree_make ( tree, tree_kind::STEP, tree.token );

			tree_next ( tree );
			tree_adopt ( tree, made, left );
			left = made;

		} else
			break;

	}

	return left;

}

int32_t render::tree_unary ( shader_tree& tree ) {

	if ( tree_is ( tree, "-" ) || tree_is ( tree, "!" ) ) {

		int32_t made = tree_make ( tree, tree_kind::UNARY, tree.token );

		tree_next ( tree );
		tree_adopt ( tree, made, tree_unary ( tree ) );

		return made;

	}

	if ( tree_is ( tree, "++" ) || tree_is ( tree, "--" ) ) {

		int32_t made = tree_make ( tree, tree_kind::STEP, tree.token );

		tree_next ( tree );
		tree_adopt ( tree, made, tree_unary ( tree ) );

		return made;

	}

	tree_take ( tree, "+" );

	return tree_postfix ( tree );

}

int32_t render::tree_binary ( shader_tree& tree, int32_t level ) {

	const char* const levels [ 10 ] [ 5 ] = {
		{ "||", nullptr }, { "&&", nullptr }, { "|", nullptr }, { "^", nullptr }, { "&", nullptr }, { "==", "!=", nullptr }, { "<", ">", "<=", ">=", nullptr }, { "<<", ">>", nullptr }, { "+", "-", nullptr }, { "*", "/", "%", nullptr }
	};

	if ( level > 9 )
		return tree_unary ( tree );

	int32_t left = tree_binary ( tree, level + 1 );

	while ( !tree.problem ) {

		bool found = false;

		for ( int32_t i = 0; i < 5 && levels [ level ] [ i ]; i++ )
			found = found || ( tree.kind == 'p' && tree_same ( tree.token, levels [ level ] [ i ] ) );

		if ( !found )
			break;

		int32_t made = tree_make ( tree, tree_kind::BINARY, tree.token );

		tree_next ( tree );
		tree_adopt ( tree, made, left );
		tree_adopt ( tree, made, tree_binary ( tree, level + 1 ) );
		left = made;

	}

	return left;

}

int32_t render::tree_expression ( shader_tree& tree ) {

	int32_t left = tree_binary ( tree, 0 );

	if ( tree_take ( tree, "?" ) ) {

		int32_t made = tree_make ( tree, tree_kind::TERNARY, "" );

		tree_adopt ( tree, made, left );
		tree_adopt ( tree, made, tree_expression ( tree ) );
		tree_need ( tree, ":" );
		tree_adopt ( tree, made, tree_expression ( tree ) );

		return made;

	}

	if ( tree.kind == 'p' && ( tree_is ( tree, "=" ) || tree_is ( tree, "+=" ) || tree_is ( tree, "-=" ) || tree_is ( tree, "*=" ) || tree_is ( tree, "/=" ) ) ) {

		int32_t made = tree_make ( tree, tree_kind::ASSIGN, tree.token );

		tree_next ( tree );
		tree_adopt ( tree, made, left );
		tree_adopt ( tree, made, tree_expression ( tree ) );

		return made;

	}

	return left;

}

int32_t render::tree_declare ( shader_tree& tree, int32_t type ) {

	int32_t made = tree_make ( tree, tree_kind::DECLARE, tree.token );

	tree_next ( tree );

	if ( tree_take ( tree, "[" ) ) {

		int32_t length = 0;

		for ( const char* digit = tree.token; *digit >= '0' && *digit <= '9'; digit++ )
			length = length * 10 + ( *digit - '0' );

		tree_next ( tree );
		tree_need ( tree, "]" );
		type = tree_array ( tree, type, length );

	}

	tree.nodes [ static_cast < size_t > ( made ) ].type = type;

	if ( tree_take ( tree, "=" ) )
		tree_adopt ( tree, made, tree_expression ( tree ) );

	tree_need ( tree, ";" );

	return made;

}

int32_t render::tree_statement ( shader_tree& tree ) {

	while ( tree_is ( tree, "[" ) ) {

		while ( tree.kind && !tree_is ( tree, "]" ) )
			tree_next ( tree );

		tree_next ( tree );

	}

	if ( tree_is ( tree, "{" ) )
		return tree_block ( tree );

	if ( tree_take ( tree, ";" ) )
		return tree_make ( tree, tree_kind::EMPTY, "" );

	if ( tree_take ( tree, "if" ) ) {

		int32_t made = tree_make ( tree, tree_kind::IF, "" );

		tree_need ( tree, "(" );
		tree_adopt ( tree, made, tree_expression ( tree ) );
		tree_need ( tree, ")" );
		tree_adopt ( tree, made, tree_statement ( tree ) );

		if ( tree_take ( tree, "else" ) )
			tree_adopt ( tree, made, tree_statement ( tree ) );

		return made;

	}

	if ( tree_take ( tree, "while" ) ) {

		int32_t made = tree_make ( tree, tree_kind::WHILE, "" );

		tree_need ( tree, "(" );
		tree_adopt ( tree, made, tree_expression ( tree ) );
		tree_need ( tree, ")" );
		tree_adopt ( tree, made, tree_statement ( tree ) );

		return made;

	}

	if ( tree_take ( tree, "for" ) ) {

		int32_t made = tree_make ( tree, tree_kind::FOR, "" );

		tree_need ( tree, "(" );
		tree_adopt ( tree, made, tree_statement ( tree ) );
		tree_adopt ( tree, made, tree_expression ( tree ) );
		tree_need ( tree, ";" );
		tree_adopt ( tree, made, tree_expression ( tree ) );
		tree_need ( tree, ")" );
		tree_adopt ( tree, made, tree_statement ( tree ) );

		return made;

	}

	if ( tree_take ( tree, "return" ) ) {

		int32_t made = tree_make ( tree, tree_kind::RETURN, "" );

		if ( !tree_is ( tree, ";" ) )
			tree_adopt ( tree, made, tree_expression ( tree ) );

		tree_need ( tree, ";" );

		return made;

	}

	if ( tree_take ( tree, "break" ) ) {

		tree_need ( tree, ";" );

		return tree_make ( tree, tree_kind::BREAK, "" );

	}

	if ( tree_take ( tree, "continue" ) ) {

		tree_need ( tree, ";" );

		return tree_make ( tree, tree_kind::CONTINUE, "" );

	}

	if ( tree.kind == 'a' ) {

		int32_t type = tree_named ( tree, tree.token );
		const char* peek = tree.at;

		while ( peek < tree.end && ( *peek == ' ' || *peek == '\t' || *peek == '\n' || *peek == '\r' ) )
			peek++;

		if ( type >= 0 && peek < tree.end && *peek != '(' ) {

			tree_next ( tree );

			return tree_declare ( tree, type );

		}

	}

	int32_t made = tree_make ( tree, tree_kind::EXPRESSION, "" );

	tree_adopt ( tree, made, tree_expression ( tree ) );
	tree_need ( tree, ";" );

	return made;

}

int32_t render::tree_block ( shader_tree& tree ) {

	int32_t made = tree_make ( tree, tree_kind::BLOCK, "" );

	tree_need ( tree, "{" );

	while ( !tree_is ( tree, "}" ) && tree.kind && !tree.problem )
		tree_adopt ( tree, made, tree_statement ( tree ) );

	tree_need ( tree, "}" );

	return made;

}

bool render::tree_fields ( shader_tree& tree, tree_record& made ) {

	if ( !tree_need ( tree, "{" ) )
		return false;

	while ( !tree_is ( tree, "}" ) && tree.kind && !tree.problem ) {

		if ( made.count >= tree_field_room ) {

			tree.problem = "a shader struct has too many fields";

			return false;

		}

		tree_field& field = made.fields [ made.count ];

		field.type = tree_named ( tree, tree.token );
		tree_next ( tree );
		tree_copy ( field.name, tree.token );
		tree_next ( tree );

		if ( field.type < 0 || !tree_need ( tree, ";" ) ) {

			tree.problem = "a shader struct field has a type the compiler does not know";

			return false;

		}

		made.count++;

	}

	return tree_need ( tree, "}" ) && tree_need ( tree, ";" );

}

bool render::tree_slot ( shader_tree& tree, int32_t& slot ) {

	if ( !tree_need ( tree, ":" ) || !tree_need ( tree, "register" ) || !tree_need ( tree, "(" ) )
		return false;

	slot = 0;

	for ( const char* digit = tree.token + 1; *digit >= '0' && *digit <= '9'; digit++ )
		slot = slot * 10 + ( *digit - '0' );

	tree_next ( tree );

	return tree_need ( tree, ")" );

}

bool render::tree_top ( shader_tree& tree ) {

	if ( tree_take ( tree, "[" ) ) {

		bool threads = tree_is ( tree, "numthreads" );
		int32_t which = 0;

		while ( tree.kind && !tree_is ( tree, "]" ) ) {

			if ( threads && tree.kind == 'n' && which < 3 ) {

				int32_t value = 0;

				for ( const char* digit = tree.token; *digit >= '0' && *digit <= '9'; digit++ )
					value = value * 10 + ( *digit - '0' );

				tree.threads [ which++ ] = value;
				tree.threads_set = true;

			}

			tree_next ( tree );

		}

		tree_next ( tree );

		return true;

	}

	if ( tree_take ( tree, "struct" ) ) {

		tree_record made;

		tree_copy ( made.name, tree.token );
		tree_next ( tree );

		if ( !tree_fields ( tree, made ) )
			return false;

		tree.records.push ( made );

		return true;

	}

	if ( tree_take ( tree, "cbuffer" ) ) {

		tree_record made;
		int32_t slot = 0;

		tree_copy ( made.name, tree.token );
		tree_next ( tree );

		if ( !tree_slot ( tree, slot ) || !tree_fields ( tree, made ) )
			return false;

		tree.records.push ( made );

		for ( int32_t i = 0; i < made.count; i++ ) {

			tree_global global;

			tree_copy ( global.name, made.fields [ i ].name );
			global.type = made.fields [ i ].type;
			global.place = tree_place::UNIFORM;
			global.slot = slot;
			global.member = i;
			global.value = tree.records.count ( ) - 1;
			tree.globals.push ( global );

		}

		return true;

	}

	if ( tree_is ( tree, "StructuredBuffer" ) || tree_is ( tree, "RWStructuredBuffer" ) ) {

		tree_global global;

		global.place = tree.token [ 0 ] == 'R' ? tree_place::WRITE : tree_place::READ;
		tree_next ( tree );
		tree_need ( tree, "<" );
		global.type = tree_named ( tree, tree.token );
		tree_next ( tree );
		tree_need ( tree, ">" );
		tree_copy ( global.name, tree.token );
		tree_next ( tree );

		if ( global.type < 0 || !tree_slot ( tree, global.slot ) || !tree_need ( tree, ";" ) ) {

			tree.problem = "a shader buffer is not the shape the compiler expects";

			return false;

		}

		tree.globals.push ( global );

		return true;

	}

	if ( tree_take ( tree, "static" ) ) {

		tree_global global;

		tree_need ( tree, "const" );
		global.type = tree_named ( tree, tree.token );
		tree_next ( tree );
		tree_copy ( global.name, tree.token );
		tree_next ( tree );
		tree_need ( tree, "=" );
		global.value = tree_expression ( tree );
		tree.globals.push ( global );

		return tree_need ( tree, ";" ) && global.type >= 0;

	}

	tree_function made;

	made.result = tree_named ( tree, tree.token );
	tree_next ( tree );
	tree_copy ( made.name, tree.token );
	tree_next ( tree );

	if ( made.result < 0 || !tree_need ( tree, "(" ) ) {

		tree.problem = "the shader has a declaration the compiler cannot read";

		return false;

	}

	while ( !tree_is ( tree, ")" ) && tree.kind && !tree.problem ) {

		if ( made.param_count >= tree_param_room ) {

			tree.problem = "a shader function has too many parameters";

			return false;

		}

		tree_param& param = made.params [ made.param_count++ ];

		if ( tree_take ( tree, "inout" ) )
			param.flow = 2;
		else if ( tree_take ( tree, "out" ) )
			param.flow = 1;
		else
			tree_take ( tree, "in" );

		param.type = tree_named ( tree, tree.token );
		tree_next ( tree );
		tree_copy ( param.name, tree.token );
		tree_next ( tree );

		if ( tree_take ( tree, ":" ) ) {

			made.entry = true;
			tree_next ( tree );

		}

		if ( param.type < 0 ) {

			tree.problem = "a shader parameter has a type the compiler does not know";

			return false;

		}

		if ( !tree_take ( tree, "," ) )
			break;

	}

	tree_need ( tree, ")" );

	if ( made.entry && tree.threads_set )
		for ( int32_t i = 0; i < 3; i++ )
			made.threads [ i ] = tree.threads [ i ];

	made.body = tree_block ( tree );
	tree.functions.push ( made );

	return !tree.problem;

}

bool render::tree_parse ( const char* source, int32_t size, shader_tree& tree ) {

	tree.at = source;
	tree.end = source + size;
	tree.problem = nullptr;
	tree_next ( tree );

	while ( tree.kind && !tree.problem )
		if ( !tree_top ( tree ) && !tree.problem )
			tree.problem = "the shader could not be read";

	return !tree.problem;

}