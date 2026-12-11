#include "render/shader_words/shader_words.h"

void render::words_put ( base::list < uint32_t >& out, uint32_t op, const uint32_t* operands, int32_t count ) {

	out.push ( ( static_cast < uint32_t > ( count + 1 ) << 16 ) | op );

	for ( int32_t i = 0; i < count; i++ )
		out.push ( operands [ i ] );

}

void render::words_text ( base::list < uint32_t >& out, const char* text ) {

	uint32_t word = 0;
	int32_t held = 0;

	for ( ; ; text++ ) {

		word |= static_cast < uint32_t > ( static_cast < uint8_t > ( *text ) ) << ( held * 8 );
		held++;

		if ( held == 4 ) {

			out.push ( word );
			word = 0;
			held = 0;

		}

		if ( !*text )
			break;

	}

	if ( held )
		out.push ( word );

}

const render::tree_type& render::words_shape ( const shader_words& w, int32_t type ) {

	return w.tree->types [ static_cast < size_t > ( type ) ];

}

int32_t render::words_scalar ( shader_words& w, int32_t type ) {

	tree_type shape = words_shape ( w, type );

	return tree_plain ( *w.tree, shape.base, 1 );

}

uint32_t render::words_kind ( shader_words& w, int32_t type ) {

	while ( w.types.count ( ) <= type || w.types.count ( ) < w.tree->types.count ( ) )
		w.types.push ( word_type ( ) );

	if ( w.types [ static_cast < size_t > ( type ) ].value )
		return w.types [ static_cast < size_t > ( type ) ].value;

	tree_type shape = words_shape ( w, type );
	uint32_t id = 0;

	if ( shape.base == tree_base::STRUCT ) {

		tree_record record = w.tree->records [ static_cast < size_t > ( shape.record ) ];
		uint32_t operands [ tree_field_room + 1 ] = { };

		for ( int32_t i = 0; i < record.count; i++ )
			operands [ i + 1 ] = words_kind ( w, record.fields [ i ].type );

		id = w.bound++;
		operands [ 0 ] = id;
		words_put ( w.kinds, 30, operands, record.count + 1 );

	} else if ( shape.base == tree_base::ARRAY ) {

		uint32_t element = words_kind ( w, shape.element );
		uint32_t length = words_count ( w, shape.length );

		id = w.bound++;

		const uint32_t operands [ 3 ] = { id, element, length };

		words_put ( w.kinds, 28, operands, 3 );

	} else if ( shape.width > 1 ) {

		uint32_t element = words_kind ( w, tree_plain ( *w.tree, shape.base, 1 ) );

		id = w.bound++;

		const uint32_t operands [ 3 ] = { id, element, static_cast < uint32_t > ( shape.width ) };

		words_put ( w.kinds, 23, operands, 3 );

	} else {

		id = w.bound++;

		const uint32_t operands [ 3 ] = { id, 32, shape.base == tree_base::INT ? 1u : 0u };

		if ( shape.base == tree_base::VOID )
			words_put ( w.kinds, 19, operands, 1 );
		else if ( shape.base == tree_base::BOOL )
			words_put ( w.kinds, 20, operands, 1 );
		else if ( shape.base == tree_base::FLOAT )
			words_put ( w.kinds, 22, operands, 2 );
		else
			words_put ( w.kinds, 21, operands, 3 );

	}

	while ( w.types.count ( ) <= type || w.types.count ( ) < w.tree->types.count ( ) )
		w.types.push ( word_type ( ) );

	w.types [ static_cast < size_t > ( type ) ].value = id;

	return id;

}

uint32_t render::words_pointer ( shader_words& w, int32_t type, uint32_t storage ) {

	uint32_t kind = words_kind ( w, type );
	int32_t slot = storage == class_function ? 0 : storage == class_uniform ? 1 : storage == class_storage ? 2 : 3;

	if ( w.types [ static_cast < size_t > ( type ) ].pointers [ slot ] )
		return w.types [ static_cast < size_t > ( type ) ].pointers [ slot ];

	uint32_t id = w.bound++;
	const uint32_t operands [ 3 ] = { id, storage, kind };

	words_put ( w.kinds, 32, operands, 3 );
	w.types [ static_cast < size_t > ( type ) ].pointers [ slot ] = id;

	return id;

}

uint32_t render::words_constant ( shader_words& w, int32_t type, uint32_t bits ) {

	for ( const word_constant& have : w.constants )
		if ( have.type == type && have.bits == bits )
			return have.id;

	uint32_t kind = words_kind ( w, type );
	word_constant made;

	made.type = type;
	made.bits = bits;
	made.id = w.bound++;

	const uint32_t operands [ 3 ] = { kind, made.id, bits };

	if ( words_shape ( w, type ).base == tree_base::BOOL )
		words_put ( w.kinds, bits ? 41 : 42, operands, 2 );
	else
		words_put ( w.kinds, 43, operands, 3 );

	w.constants.push ( made );

	return made.id;

}

uint32_t render::words_count ( shader_words& w, int32_t value ) {

	return words_constant ( w, tree_plain ( *w.tree, tree_base::UINT, 1 ), static_cast < uint32_t > ( value ) );

}

float render::words_real ( const char* text ) {

	double value = 0.0;
	double scale = 1.0;
	int32_t exponent = 0;
	bool negative = false;

	for ( ; *text >= '0' && *text <= '9'; text++ )
		value = value * 10.0 + ( *text - '0' );

	if ( *text == '.' )
		for ( text++; *text >= '0' && *text <= '9'; text++ ) {

			scale *= 0.1;
			value += ( *text - '0' ) * scale;

		}

	if ( *text == 'e' || *text == 'E' ) {

		text++;

		if ( *text == '-' || *text == '+' )
			negative = *text++ == '-';

		for ( ; *text >= '0' && *text <= '9'; text++ )
			exponent = exponent * 10 + ( *text - '0' );

	}

	for ( int32_t i = 0; i < exponent; i++ )
		value = negative ? value * 0.1 : value * 10.0;

	return static_cast < float > ( value );

}

void render::words_live ( shader_words& w ) {

	if ( !w.ended )
		return;

	const uint32_t label [ 1 ] = { w.bound++ };

	words_put ( w.code, 248, label, 1 );
	w.ended = false;

}

uint32_t render::words_op ( shader_words& w, uint32_t op, int32_t type, const uint32_t* operands, int32_t count ) {

	uint32_t kind = words_kind ( w, type );

	words_live ( w );

	uint32_t all [ 48 ] = { kind, w.bound++ };

	for ( int32_t i = 0; i < count && i < 46; i++ )
		all [ i + 2 ] = operands [ i ];

	words_put ( w.code, op, all, count + 2 );

	return all [ 1 ];

}

uint32_t render::words_extended ( shader_words& w, uint32_t which, int32_t type, const uint32_t* operands, int32_t count ) {

	uint32_t all [ 8 ] = { w.extended, which };

	for ( int32_t i = 0; i < count && i < 6; i++ )
		all [ i + 2 ] = operands [ i ];

	return words_op ( w, 12, type, all, count + 2 );

}

render::word_value render::words_convert ( shader_words& w, word_value value, int32_t type ) {

	if ( value.type == type || value.type < 0 || type < 0 )
		return value;

	tree_type from = words_shape ( w, value.type );
	tree_type to = words_shape ( w, type );
	word_value made;

	made.type = type;

	if ( from.base == tree_base::STRUCT || from.base == tree_base::ARRAY || to.base == tree_base::STRUCT || to.base == tree_base::ARRAY || from.base == tree_base::VOID ) {

		w.problem = "the shader mixes values of different kinds";

		return value;

	}

	if ( from.width == 1 && to.width > 1 ) {

		word_value single = words_convert ( w, value, tree_plain ( *w.tree, to.base, 1 ) );
		const uint32_t parts [ 4 ] = { single.id, single.id, single.id, single.id };

		made.id = words_op ( w, 80, type, parts, to.width );

		return made;

	}

	if ( from.width != to.width ) {

		w.problem = "the shader mixes vectors of different sizes";

		return value;

	}

	const uint32_t one [ 1 ] = { value.id };

	if ( from.base == tree_base::BOOL || to.base == tree_base::BOOL ) {

		w.problem = "the shader uses a true or false value as a number";

		return value;

	}

	if ( to.base == tree_base::FLOAT )
		made.id = words_op ( w, from.base == tree_base::INT ? 111 : 112, type, one, 1 );
	else if ( from.base == tree_base::FLOAT )
		made.id = words_op ( w, to.base == tree_base::INT ? 110 : 109, type, one, 1 );
	else
		made.id = words_op ( w, 124, type, one, 1 );

	return made;

}

int32_t render::words_common ( shader_words& w, int32_t a, int32_t b ) {

	if ( a == b )
		return a;

	tree_type left = words_shape ( w, a );
	tree_type right = words_shape ( w, b );
	tree_base base = left.base == tree_base::FLOAT || right.base == tree_base::FLOAT ? tree_base::FLOAT : left.base == tree_base::UINT || right.base == tree_base::UINT ? tree_base::UINT : left.base == tree_base::INT || right.base == tree_base::INT ? tree_base::INT : tree_base::BOOL;

	return tree_plain ( *w.tree, base, left.width > right.width ? left.width : right.width );

}

render::word_value render::words_load ( shader_words& w, word_place place ) {

	word_value made;
	const uint32_t one [ 1 ] = { place.pointer };

	made.type = place.type;
	made.id = words_op ( w, 61, place.type, one, 1 );

	return made;

}

render::word_place render::words_place ( shader_words& w, int32_t node ) {

	tree_node here = w.tree->nodes [ static_cast < size_t > ( node ) ];
	word_place made;
	int32_t int_type = tree_plain ( *w.tree, tree_base::INT, 1 );

	if ( here.kind == tree_kind::NAME ) {

		for ( int32_t i = w.scope.count ( ) - 1; i >= 0; i-- ) {

			const word_local& local = w.scope [ static_cast < size_t > ( i ) ];

			if ( !tree_same ( local.name, here.text ) )
				continue;

			made.pointer = local.pointer;
			made.type = local.type;
			made.whole = true;

			return made;

		}

		for ( int32_t g = 0; g < w.tree->globals.count ( ); g++ ) {

			tree_global global = w.tree->globals [ static_cast < size_t > ( g ) ];

			if ( global.place != tree_place::UNIFORM || !tree_same ( global.name, here.text ) )
				continue;

			uint32_t pointer_kind = words_pointer ( w, global.type, class_uniform );
			uint32_t member = words_constant ( w, int_type, static_cast < uint32_t > ( global.member ) );

			words_live ( w );

			const uint32_t operands [ 4 ] = { pointer_kind, w.bound++, w.uniform_block, member };

			words_put ( w.code, 65, operands, 4 );
			made.pointer = operands [ 1 ];
			made.type = global.type;
			made.storage = class_uniform;

			return made;

		}

		return made;

	}

	if ( here.kind == tree_kind::MEMBER ) {

		word_place base = words_place ( w, here.first );

		if ( !base.pointer )
			return made;

		tree_type shape = words_shape ( w, base.type );
		int32_t index = -1;
		int32_t type = -1;

		if ( shape.base == tree_base::STRUCT ) {

			tree_record record = w.tree->records [ static_cast < size_t > ( shape.record ) ];

			for ( int32_t i = 0; i < record.count; i++ )
				if ( tree_same ( record.fields [ i ].name, here.text ) ) {

					index = i;
					type = record.fields [ i ].type;

				}

		} else if ( shape.width > 1 && here.text [ 0 ] && !here.text [ 1 ] ) {

			char c = here.text [ 0 ];

			index = c == 'x' || c == 'r' ? 0 : c == 'y' || c == 'g' ? 1 : c == 'z' || c == 'b' ? 2 : c == 'w' || c == 'a' ? 3 : -1;
			type = tree_plain ( *w.tree, shape.base, 1 );

		}

		if ( index < 0 )
			return made;

		uint32_t pointer_kind = words_pointer ( w, type, base.storage );
		uint32_t member = words_constant ( w, int_type, static_cast < uint32_t > ( index ) );

		words_live ( w );

		const uint32_t operands [ 4 ] = { pointer_kind, w.bound++, base.pointer, member };

		words_put ( w.code, 65, operands, 4 );
		made.pointer = operands [ 1 ];
		made.type = type;
		made.storage = base.storage;

		return made;

	}

	if ( here.kind == tree_kind::INDEX ) {

		tree_node target = w.tree->nodes [ static_cast < size_t > ( here.first ) ];

		if ( target.kind == tree_kind::NAME ) {

			for ( int32_t g = 0; g < w.tree->globals.count ( ); g++ ) {

				tree_global global = w.tree->globals [ static_cast < size_t > ( g ) ];

				if ( global.place != tree_place::WRITE || !tree_same ( global.name, target.text ) )
					continue;

				word_value index = words_value ( w, target.next );
				uint32_t pointer_kind = words_pointer ( w, global.type, class_storage );
				uint32_t zero = words_constant ( w, int_type, 0 );

				words_live ( w );

				const uint32_t operands [ 5 ] = { pointer_kind, w.bound++, w.global_ids [ static_cast < size_t > ( g ) ], zero, index.id };

				words_put ( w.code, 65, operands, 5 );
				made.pointer = operands [ 1 ];
				made.type = global.type;
				made.storage = class_storage;

				return made;

			}

		}

		word_place base = words_place ( w, here.first );

		if ( !base.pointer || words_shape ( w, base.type ).base != tree_base::ARRAY )
			return made;

		int32_t element = words_shape ( w, base.type ).element;
		word_value index = words_value ( w, target.next );
		uint32_t pointer_kind = words_pointer ( w, element, base.storage );

		words_live ( w );

		const uint32_t operands [ 4 ] = { pointer_kind, w.bound++, base.pointer, index.id };

		words_put ( w.code, 65, operands, 4 );
		made.pointer = operands [ 1 ];
		made.type = element;
		made.storage = base.storage;

		return made;

	}

	return made;

}

render::word_value render::words_read ( shader_words& w, int32_t global, word_value index ) {

	tree_global source = w.tree->globals [ static_cast < size_t > ( global ) ];
	tree_type shape = words_shape ( w, source.type );
	tree_record record = w.tree->records [ static_cast < size_t > ( shape.record ) ];
	int32_t uint_type = tree_plain ( *w.tree, tree_base::UINT, 1 );
	int32_t int_type = tree_plain ( *w.tree, tree_base::INT, 1 );
	uint32_t pointer_kind = words_pointer ( w, uint_type, class_storage );
	uint32_t zero = words_constant ( w, int_type, 0 );
	int32_t stride = 0;
	uint32_t fields [ tree_field_room ] = { };
	word_value made;

	for ( int32_t i = 0; i < record.count; i++ )
		stride += words_shape ( w, record.fields [ i ].type ).width;

	word_value at = words_convert ( w, index, uint_type );
	const uint32_t scale [ 2 ] = { at.id, words_count ( w, stride ) };
	uint32_t start = words_op ( w, 132, uint_type, scale, 2 );
	int32_t offset = 0;

	for ( int32_t i = 0; i < record.count; i++ ) {

		tree_type field = words_shape ( w, record.fields [ i ].type );
		int32_t single = tree_plain ( *w.tree, field.base, 1 );
		uint32_t parts [ 4 ] = { };

		for ( int32_t k = 0; k < field.width; k++ ) {

			const uint32_t sum [ 2 ] = { start, words_count ( w, offset + k ) };
			uint32_t where = words_op ( w, 128, uint_type, sum, 2 );
			const uint32_t chain [ 4 ] = { pointer_kind, w.bound++, w.global_ids [ static_cast < size_t > ( global ) ], zero };
			uint32_t full [ 5 ] = { chain [ 0 ], chain [ 1 ], chain [ 2 ], chain [ 3 ], where };

			words_put ( w.code, 65, full, 5 );

			const uint32_t from [ 1 ] = { full [ 1 ] };
			uint32_t raw = words_op ( w, 61, uint_type, from, 1 );
			const uint32_t cast [ 1 ] = { raw };

			parts [ k ] = field.base == tree_base::UINT ? raw : words_op ( w, 124, single, cast, 1 );

		}

		fields [ i ] = field.width == 1 ? parts [ 0 ] : words_op ( w, 80, record.fields [ i ].type, parts, field.width );
		offset += field.width;

	}

	made.type = source.type;
	made.id = words_op ( w, 80, source.type, fields, record.count );

	return made;

}

render::word_value render::words_member ( shader_words& w, int32_t node ) {

	word_place place = words_place ( w, node );

	if ( place.pointer )
		return words_load ( w, place );

	tree_node here = w.tree->nodes [ static_cast < size_t > ( node ) ];
	word_value base = words_value ( w, here.first );
	word_value made;

	if ( base.type < 0 )
		return made;

	tree_type shape = words_shape ( w, base.type );

	if ( shape.base == tree_base::STRUCT ) {

		tree_record record = w.tree->records [ static_cast < size_t > ( shape.record ) ];

		for ( int32_t i = 0; i < record.count; i++ )
			if ( tree_same ( record.fields [ i ].name, here.text ) ) {

				const uint32_t operands [ 2 ] = { base.id, static_cast < uint32_t > ( i ) };

				made.type = record.fields [ i ].type;
				made.id = words_op ( w, 81, made.type, operands, 2 );

			}

		if ( made.type < 0 )
			w.problem = "the shader names a field its struct does not have";

		return made;

	}

	uint32_t picks [ 6 ] = { base.id, base.id };
	int32_t count = 0;

	for ( const char* at = here.text; *at && count < 4; at++, count++ ) {

		char c = *at;
		int32_t index = c == 'x' || c == 'r' ? 0 : c == 'y' || c == 'g' ? 1 : c == 'z' || c == 'b' ? 2 : c == 'w' || c == 'a' ? 3 : -1;

		if ( index < 0 || index >= shape.width ) {

			w.problem = "the shader picks a component its vector does not have";

			return made;

		}

		picks [ count + 2 ] = static_cast < uint32_t > ( index );

	}

	made.type = tree_plain ( *w.tree, shape.base, count );

	if ( count == 1 ) {

		const uint32_t operands [ 2 ] = { base.id, picks [ 2 ] };

		made.id = words_op ( w, 81, made.type, operands, 2 );

	} else
		made.id = words_op ( w, 79, made.type, picks, count + 2 );

	return made;

}

render::word_value render::words_arithmetic ( shader_words& w, const char* op, word_value a, word_value b ) {

	word_value made;
	int32_t bool_type = tree_plain ( *w.tree, tree_base::BOOL, 1 );

	if ( a.type < 0 || b.type < 0 )
		return made;

	if ( tree_same ( op, "&&" ) || tree_same ( op, "||" ) ) {

		const uint32_t operands [ 2 ] = { a.id, b.id };

		made.type = bool_type;
		made.id = words_op ( w, op [ 0 ] == '&' ? 167 : 166, bool_type, operands, 2 );

		return made;

	}

	if ( tree_same ( op, "<<" ) || tree_same ( op, ">>" ) ) {

		word_value amount = words_convert ( w, b, a.type );
		const uint32_t operands [ 2 ] = { a.id, amount.id };

		made.type = a.type;
		made.id = words_op ( w, op [ 0 ] == '<' ? 196 : words_shape ( w, a.type ).base == tree_base::INT ? 195 : 194, a.type, operands, 2 );

		return made;

	}

	int32_t common = words_common ( w, a.type, b.type );
	word_value left = words_convert ( w, a, common );
	word_value right = words_convert ( w, b, common );
	tree_base base = words_shape ( w, common ).base;
	const uint32_t operands [ 2 ] = { left.id, right.id };
	bool real = base == tree_base::FLOAT;
	bool whole = base == tree_base::INT;
	bool truth = base == tree_base::BOOL;
	uint32_t code = 0;
	bool compares = false;

	if ( tree_same ( op, "+" ) )
		code = real ? 129 : 128;
	else if ( tree_same ( op, "-" ) )
		code = real ? 131 : 130;
	else if ( tree_same ( op, "*" ) )
		code = real ? 133 : 132;
	else if ( tree_same ( op, "/" ) )
		code = real ? 136 : whole ? 135 : 134;
	else if ( tree_same ( op, "%" ) )
		code = real ? 140 : whole ? 138 : 137;
	else if ( tree_same ( op, "|" ) )
		code = 197;
	else if ( tree_same ( op, "^" ) )
		code = 198;
	else if ( tree_same ( op, "&" ) )
		code = 199;
	else {

		compares = true;

		if ( tree_same ( op, "==" ) )
			code = real ? 180 : truth ? 164 : 170;
		else if ( tree_same ( op, "!=" ) )
			code = real ? 183 : truth ? 165 : 171;
		else if ( tree_same ( op, "<" ) )
			code = real ? 184 : whole ? 177 : 176;
		else if ( tree_same ( op, ">" ) )
			code = real ? 186 : whole ? 173 : 172;
		else if ( tree_same ( op, "<=" ) )
			code = real ? 188 : whole ? 179 : 178;
		else if ( tree_same ( op, ">=" ) )
			code = real ? 190 : whole ? 175 : 174;

	}

	if ( !code || ( truth && !compares ) ) {

		w.problem = "the shader uses an operator the compiler does not know";

		return made;

	}

	made.type = compares ? tree_plain ( *w.tree, tree_base::BOOL, words_shape ( w, common ).width ) : common;
	made.id = words_op ( w, code, made.type, operands, 2 );

	return made;

}

render::word_value render::words_call ( shader_words& w, int32_t node ) {

	tree_node here = w.tree->nodes [ static_cast < size_t > ( node ) ];
	word_value made;
	word_value given [ tree_param_room ] = { };
	int32_t nodes [ tree_param_room ] = { };
	int32_t count = 0;
	int32_t float_type = tree_plain ( *w.tree, tree_base::FLOAT, 1 );
	int32_t user = -1;

	for ( int32_t child = here.first; child >= 0 && count < tree_param_room; child = w.tree->nodes [ static_cast < size_t > ( child ) ].next )
		nodes [ count++ ] = child;

	for ( int32_t f = 0; f < w.function_ids.count ( ); f++ )
		if ( tree_same ( w.tree->functions [ static_cast < size_t > ( f ) ].name, here.text ) )
			user = f;

	if ( user >= 0 ) {

		tree_function target = w.tree->functions [ static_cast < size_t > ( user ) ];
		uint32_t operands [ tree_param_room + 1 ] = { w.function_ids [ static_cast < size_t > ( user ) ] };

		if ( target.param_count != count ) {

			w.problem = "the shader calls a function with the wrong number of values";

			return made;

		}

		for ( int32_t i = 0; i < count; i++ ) {

			if ( target.params [ i ].flow == 0 ) {

				operands [ i + 1 ] = words_convert ( w, words_value ( w, nodes [ i ] ), target.params [ i ].type ).id;

				continue;

			}

			word_place place = words_place ( w, nodes [ i ] );

			if ( !place.pointer || !place.whole || place.type != target.params [ i ].type ) {

				w.problem = "the shader passes something other than a plain variable of the right type to an out parameter";

				return made;

			}

			operands [ i + 1 ] = place.pointer;

		}

		made.type = target.result;
		made.id = words_op ( w, 57, target.result, operands, count + 1 );

		return made;

	}

	for ( int32_t i = 0; i < count; i++ )
		given [ i ] = words_value ( w, nodes [ i ] );

	if ( w.problem )
		return made;

	int32_t built = tree_named ( *w.tree, here.text );

	if ( built >= 0 ) {

		tree_type shape = words_shape ( w, built );

		made.type = built;

		if ( count == 1 && ( shape.width == 1 || words_shape ( w, given [ 0 ].type ).width == 1 || words_shape ( w, given [ 0 ].type ).width == shape.width ) )
			return words_convert ( w, given [ 0 ], built );

		uint32_t parts [ tree_param_room ] = { };
		int32_t width = 0;

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t part_width = words_shape ( w, given [ i ].type ).width;

			parts [ i ] = words_convert ( w, given [ i ], tree_plain ( *w.tree, shape.base, part_width ) ).id;
			width += part_width;

		}

		if ( width != shape.width ) {

			w.problem = "the shader builds a vector from the wrong number of parts";

			return made;

		}

		made.id = words_op ( w, 80, built, parts, count );

		return made;

	}

	if ( tree_same ( here.text, "asfloat" ) && count == 1 ) {

		const uint32_t operands [ 1 ] = { given [ 0 ].id };

		made.type = float_type;
		made.id = words_op ( w, 124, float_type, operands, 1 );

		return made;

	}

	const char* const one_names [ 12 ] = { "abs", "sqrt", "sin", "cos", "normalize", "saturate", "length", "log", "exp", "floor", "acos", "asin" };
	const uint32_t one_codes [ 12 ] = { 4, 31, 13, 14, 69, 43, 66, 28, 27, 8, 17, 16 };
	const char* const many_names [ 7 ] = { "min", "max", "pow", "cross", "clamp", "smoothstep", "atan2" };
	const uint32_t many_codes [ 7 ] = { 37, 40, 26, 68, 43, 49, 25 };

	for ( int32_t i = 0; i < 12; i++ ) {

		if ( !tree_same ( here.text, one_names [ i ] ) || count != 1 )
			continue;

		int32_t width = words_shape ( w, given [ 0 ].type ).width;
		tree_base base = words_shape ( w, given [ 0 ].type ).base;

		if ( i == 0 && base == tree_base::INT ) {

			const uint32_t operands [ 1 ] = { given [ 0 ].id };

			made.type = given [ 0 ].type;
			made.id = words_extended ( w, 5, made.type, operands, 1 );

			return made;

		}

		int32_t type = tree_plain ( *w.tree, tree_base::FLOAT, width );
		word_value value = words_convert ( w, given [ 0 ], type );

		if ( i == 5 ) {

			uint32_t low = words_convert ( w, word_value { words_constant ( w, float_type, 0 ), float_type }, type ).id;
			float one = 1.0f;
			uint32_t one_bits = 0;

			__builtin_memcpy ( &one_bits, &one, 4 );

			uint32_t high = words_convert ( w, word_value { words_constant ( w, float_type, one_bits ), float_type }, type ).id;
			const uint32_t operands [ 3 ] = { value.id, low, high };

			made.type = type;
			made.id = words_extended ( w, 43, type, operands, 3 );

			return made;

		}

		const uint32_t operands [ 1 ] = { value.id };

		made.type = i == 6 ? float_type : type;
		made.id = words_extended ( w, one_codes [ i ], made.type, operands, 1 );

		return made;

	}

	for ( int32_t i = 0; i < 7; i++ ) {

		if ( !tree_same ( here.text, many_names [ i ] ) || count < 2 || count > 3 )
			continue;

		int32_t common = words_common ( w, given [ 0 ].type, given [ 1 ].type );

		if ( count == 3 )
			common = words_common ( w, common, given [ 2 ].type );

		tree_base base = words_shape ( w, common ).base;

		if ( i >= 2 || base == tree_base::BOOL )
			common = tree_plain ( *w.tree, tree_base::FLOAT, words_shape ( w, common ).width );

		base = words_shape ( w, common ).base;

		uint32_t operands [ 3 ] = { };

		for ( int32_t k = 0; k < count; k++ )
			operands [ k ] = words_convert ( w, given [ k ], common ).id;

		uint32_t code = many_codes [ i ];

		if ( i < 2 && base == tree_base::INT )
			code = i == 0 ? 39 : 42;
		else if ( i < 2 && base == tree_base::UINT )
			code = i == 0 ? 38 : 41;

		made.type = common;
		made.id = words_extended ( w, code, common, operands, count );

		return made;

	}

	if ( tree_same ( here.text, "dot" ) && count == 2 ) {

		int32_t common = words_common ( w, given [ 0 ].type, given [ 1 ].type );
		const uint32_t operands [ 2 ] = { words_convert ( w, given [ 0 ], common ).id, words_convert ( w, given [ 1 ], common ).id };

		made.type = float_type;
		made.id = words_op ( w, 148, float_type, operands, 2 );

		return made;

	}

	if ( tree_same ( here.text, "all" ) && count == 1 ) {

		const uint32_t operands [ 1 ] = { given [ 0 ].id };

		made.type = tree_plain ( *w.tree, tree_base::BOOL, 1 );
		made.id = words_shape ( w, given [ 0 ].type ).width > 1 ? words_op ( w, 155, made.type, operands, 1 ) : given [ 0 ].id;

		return made;

	}

	if ( tree_same ( here.text, "isfinite" ) && count == 1 ) {

		int32_t truth = tree_plain ( *w.tree, tree_base::BOOL, words_shape ( w, given [ 0 ].type ).width );
		const uint32_t operands [ 1 ] = { given [ 0 ].id };
		uint32_t nan = words_op ( w, 156, truth, operands, 1 );
		uint32_t endless = words_op ( w, 157, truth, operands, 1 );
		const uint32_t either [ 2 ] = { nan, endless };
		const uint32_t bad [ 1 ] = { words_op ( w, 166, truth, either, 2 ) };

		made.type = truth;
		made.id = words_op ( w, 168, truth, bad, 1 );

		return made;

	}

	w.problem = "the shader calls a function the compiler does not know";

	return made;

}

render::word_value render::words_value ( shader_words& w, int32_t node ) {

	word_value made;

	if ( node < 0 || w.problem )
		return made;

	tree_node here = w.tree->nodes [ static_cast < size_t > ( node ) ];
	int32_t int_type = tree_plain ( *w.tree, tree_base::INT, 1 );

	if ( here.kind == tree_kind::NUMBER ) {

		bool real = false;
		bool natural = false;
		int32_t length = 0;

		for ( const char* at = here.text; *at; at++, length++ )
			real = real || *at == '.' || *at == 'e' || *at == 'E' || *at == 'f';

		natural = !real && length > 0 && here.text [ length - 1 ] == 'u';

		if ( real ) {

			float value = words_real ( here.text );
			uint32_t bits = 0;

			__builtin_memcpy ( &bits, &value, 4 );
			made.type = tree_plain ( *w.tree, tree_base::FLOAT, 1 );
			made.id = words_constant ( w, made.type, bits );

			return made;

		}

		uint32_t value = 0;

		for ( const char* at = here.text; *at >= '0' && *at <= '9'; at++ )
			value = value * 10u + static_cast < uint32_t > ( *at - '0' );

		made.type = natural ? tree_plain ( *w.tree, tree_base::UINT, 1 ) : int_type;
		made.id = words_constant ( w, made.type, value );

		return made;

	}

	if ( here.kind == tree_kind::NAME ) {

		word_place place = words_place ( w, node );

		if ( place.pointer )
			return words_load ( w, place );

		for ( int32_t g = 0; g < w.tree->globals.count ( ); g++ ) {

			tree_global global = w.tree->globals [ static_cast < size_t > ( g ) ];

			if ( global.place == tree_place::CONSTANT && tree_same ( global.name, here.text ) ) {

				made.type = global.type;
				made.id = w.global_ids [ static_cast < size_t > ( g ) ];

				return made;

			}

		}

		if ( tree_same ( here.text, "true" ) || tree_same ( here.text, "false" ) ) {

			made.type = tree_plain ( *w.tree, tree_base::BOOL, 1 );
			made.id = words_constant ( w, made.type, here.text [ 0 ] == 't' ? 1u : 0u );

			return made;

		}

		w.problem = "the shader uses a name that was never declared";

		return made;

	}

	if ( here.kind == tree_kind::MEMBER )
		return words_member ( w, node );

	if ( here.kind == tree_kind::INDEX ) {

		tree_node target = w.tree->nodes [ static_cast < size_t > ( here.first ) ];

		if ( target.kind == tree_kind::NAME )
			for ( int32_t g = 0; g < w.tree->globals.count ( ); g++ ) {

				tree_global global = w.tree->globals [ static_cast < size_t > ( g ) ];

				if ( global.place == tree_place::READ && tree_same ( global.name, target.text ) )
					return words_read ( w, g, words_value ( w, target.next ) );

			}

		word_place place = words_place ( w, node );

		if ( place.pointer )
			return words_load ( w, place );

		w.problem = "the shader indexes something that is not an array or a buffer";

		return made;

	}

	if ( here.kind == tree_kind::CALL )
		return words_call ( w, node );

	if ( here.kind == tree_kind::UNARY ) {

		word_value inner = words_value ( w, here.first );

		if ( inner.type < 0 )
			return made;

		const uint32_t operands [ 1 ] = { inner.id };
		tree_base base = words_shape ( w, inner.type ).base;

		made.type = inner.type;
		made.id = words_op ( w, here.text [ 0 ] == '!' ? 168 : base == tree_base::FLOAT ? 127 : 126, inner.type, operands, 1 );

		return made;

	}

	if ( here.kind == tree_kind::BINARY ) {

		int32_t second = w.tree->nodes [ static_cast < size_t > ( here.first ) ].next;
		word_value a = words_value ( w, here.first );
		word_value b = words_value ( w, second );

		return words_arithmetic ( w, here.text, a, b );

	}

	if ( here.kind == tree_kind::TERNARY ) {

		int32_t second = w.tree->nodes [ static_cast < size_t > ( here.first ) ].next;
		int32_t third = w.tree->nodes [ static_cast < size_t > ( second ) ].next;
		word_value test = words_value ( w, here.first );
		word_value a = words_value ( w, second );
		word_value b = words_value ( w, third );

		if ( test.type < 0 || a.type < 0 || b.type < 0 )
			return made;

		int32_t common = words_common ( w, a.type, b.type );
		int32_t width = words_shape ( w, common ).width;

		a = words_convert ( w, a, common );
		b = words_convert ( w, b, common );

		if ( width > 1 ) {

			const uint32_t parts [ 4 ] = { test.id, test.id, test.id, test.id };

			test.id = words_op ( w, 80, tree_plain ( *w.tree, tree_base::BOOL, width ), parts, width );

		}

		const uint32_t operands [ 3 ] = { test.id, a.id, b.id };

		made.type = common;
		made.id = words_op ( w, 169, common, operands, 3 );

		return made;

	}

	if ( here.kind == tree_kind::ASSIGN || here.kind == tree_kind::STEP ) {

		word_place place = words_place ( w, here.first );

		if ( !place.pointer ) {

			w.problem = "the shader assigns to something that cannot be assigned";

			return made;

		}

		word_value fresh;

		if ( here.kind == tree_kind::STEP ) {

			word_value one;

			one.type = int_type;
			one.id = words_constant ( w, int_type, 1 );
			fresh = words_arithmetic ( w, here.text [ 0 ] == '+' ? "+" : "-", words_load ( w, place ), one );

		} else {

			int32_t second = w.tree->nodes [ static_cast < size_t > ( here.first ) ].next;

			fresh = words_value ( w, second );

			if ( here.text [ 1 ] == '=' ) {

				const char op [ 2 ] = { here.text [ 0 ], 0 };

				fresh = words_arithmetic ( w, op, words_load ( w, place ), fresh );

			}

		}

		fresh = words_convert ( w, fresh, place.type );

		if ( w.problem || fresh.type < 0 )
			return made;

		words_live ( w );

		const uint32_t operands [ 2 ] = { place.pointer, fresh.id };

		words_put ( w.code, 62, operands, 2 );

		return fresh;

	}

	w.problem = "the shader has an expression the compiler does not handle";

	return made;

}

void render::words_statement ( shader_words& w, int32_t node ) {

	if ( node < 0 || w.problem )
		return;

	tree_node here = w.tree->nodes [ static_cast < size_t > ( node ) ];

	if ( here.kind == tree_kind::BLOCK ) {

		int32_t kept = w.scope.count ( );

		for ( int32_t child = here.first; child >= 0; child = w.tree->nodes [ static_cast < size_t > ( child ) ].next )
			words_statement ( w, child );

		while ( w.scope.count ( ) > kept )
			w.scope.pop ( );

		return;

	}

	if ( here.kind == tree_kind::DECLARE ) {

		word_local local;
		uint32_t pointer_kind = words_pointer ( w, here.type, class_function );

		tree_copy ( local.name, here.text );
		local.type = here.type;
		local.pointer = w.bound++;

		const uint32_t variable [ 3 ] = { pointer_kind, local.pointer, class_function };

		words_put ( w.locals, 59, variable, 3 );

		if ( here.first >= 0 ) {

			word_value start = words_convert ( w, words_value ( w, here.first ), here.type );

			if ( w.problem )
				return;

			words_live ( w );

			const uint32_t operands [ 2 ] = { local.pointer, start.id };

			words_put ( w.code, 62, operands, 2 );

		}

		w.scope.push ( local );

		return;

	}

	if ( here.kind == tree_kind::EXPRESSION ) {

		words_value ( w, here.first );

		return;

	}

	if ( here.kind == tree_kind::IF ) {

		int32_t then_node = w.tree->nodes [ static_cast < size_t > ( here.first ) ].next;
		int32_t else_node = w.tree->nodes [ static_cast < size_t > ( then_node ) ].next;
		word_value test = words_value ( w, here.first );

		if ( w.problem )
			return;

		words_live ( w );

		uint32_t then_label = w.bound++;
		uint32_t else_label = else_node >= 0 ? w.bound++ : 0;
		uint32_t merge = w.bound++;
		const uint32_t select [ 2 ] = { merge, 0 };
		const uint32_t branch [ 3 ] = { test.id, then_label, else_node >= 0 ? else_label : merge };

		words_put ( w.code, 247, select, 2 );
		words_put ( w.code, 250, branch, 3 );
		words_put ( w.code, 248, &then_label, 1 );
		w.ended = false;

		int32_t kept = w.scope.count ( );

		words_statement ( w, then_node );

		while ( w.scope.count ( ) > kept )
			w.scope.pop ( );

		if ( !w.ended )
			words_put ( w.code, 249, &merge, 1 );

		if ( else_node >= 0 ) {

			words_put ( w.code, 248, &else_label, 1 );
			w.ended = false;
			words_statement ( w, else_node );

			while ( w.scope.count ( ) > kept )
				w.scope.pop ( );

			if ( !w.ended )
				words_put ( w.code, 249, &merge, 1 );

		}

		words_put ( w.code, 248, &merge, 1 );
		w.ended = false;

		return;

	}

	if ( here.kind == tree_kind::WHILE || here.kind == tree_kind::FOR ) {

		int32_t kept = w.scope.count ( );
		int32_t test_node = here.first;
		int32_t step_node = -1;
		int32_t body_node = -1;

		if ( here.kind == tree_kind::FOR ) {

			words_statement ( w, here.first );
			test_node = w.tree->nodes [ static_cast < size_t > ( here.first ) ].next;
			step_node = w.tree->nodes [ static_cast < size_t > ( test_node ) ].next;
			body_node = w.tree->nodes [ static_cast < size_t > ( step_node ) ].next;

		} else
			body_node = w.tree->nodes [ static_cast < size_t > ( test_node ) ].next;

		words_live ( w );

		uint32_t head = w.bound++;
		uint32_t check = w.bound++;
		uint32_t body = w.bound++;
		uint32_t next = w.bound++;
		uint32_t merge = w.bound++;
		const uint32_t loop [ 3 ] = { merge, next, 0 };
		word_loop entry;

		words_put ( w.code, 249, &head, 1 );
		words_put ( w.code, 248, &head, 1 );
		words_put ( w.code, 246, loop, 3 );
		words_put ( w.code, 249, &check, 1 );
		words_put ( w.code, 248, &check, 1 );
		w.ended = false;

		word_value test = words_value ( w, test_node );

		if ( w.problem )
			return;

		const uint32_t branch [ 3 ] = { test.id, body, merge };

		words_put ( w.code, 250, branch, 3 );
		words_put ( w.code, 248, &body, 1 );
		w.ended = false;
		entry.merge = merge;
		entry.next = next;
		w.loops.push ( entry );
		words_statement ( w, body_node );
		w.loops.pop ( );

		if ( !w.ended )
			words_put ( w.code, 249, &next, 1 );

		words_put ( w.code, 248, &next, 1 );
		w.ended = false;

		if ( step_node >= 0 )
			words_value ( w, step_node );

		words_put ( w.code, 249, &head, 1 );
		words_put ( w.code, 248, &merge, 1 );
		w.ended = false;

		while ( w.scope.count ( ) > kept )
			w.scope.pop ( );

		return;

	}

	if ( here.kind == tree_kind::RETURN ) {

		if ( here.first >= 0 ) {

			word_value result = words_convert ( w, words_value ( w, here.first ), w.result_type );

			if ( w.problem )
				return;

			words_live ( w );
			words_put ( w.code, 254, &result.id, 1 );

		} else {

			words_live ( w );
			words_put ( w.code, 253, nullptr, 0 );

		}

		w.ended = true;

		return;

	}

	if ( here.kind == tree_kind::BREAK || here.kind == tree_kind::CONTINUE ) {

		if ( w.loops.empty ( ) ) {

			w.problem = "the shader breaks out of something that is not a loop";

			return;

		}

		words_live ( w );
		words_put ( w.code, 249, here.kind == tree_kind::BREAK ? &w.loops.back ( ).merge : &w.loops.back ( ).next, 1 );
		w.ended = true;

	}

}

void render::words_function ( shader_words& w, int32_t index ) {

	tree_function made = w.tree->functions [ static_cast < size_t > ( index ) ];
	int32_t void_type = tree_plain ( *w.tree, tree_base::VOID, 1 );
	word_signature wanted;
	uint32_t kind = 0;

	if ( made.entry )
		made.result = void_type;

	wanted.ids [ wanted.count++ ] = words_kind ( w, made.result );

	for ( int32_t i = 0; i < made.param_count && !made.entry; i++ )
		wanted.ids [ wanted.count++ ] = made.params [ i ].flow ? words_pointer ( w, made.params [ i ].type, class_function ) : words_kind ( w, made.params [ i ].type );

	for ( const word_signature& have : w.signatures ) {

		bool same = have.count == wanted.count;

		for ( int32_t i = 0; same && i < wanted.count; i++ )
			same = have.ids [ i ] == wanted.ids [ i ];

		if ( same )
			kind = have.id;

	}

	if ( !kind ) {

		uint32_t operands [ tree_param_room + 2 ] = { w.bound++ };

		for ( int32_t i = 0; i < wanted.count; i++ )
			operands [ i + 1 ] = wanted.ids [ i ];

		words_put ( w.kinds, 33, operands, wanted.count + 1 );
		wanted.id = operands [ 0 ];
		kind = wanted.id;
		w.signatures.push ( wanted );

	}

	uint32_t id = w.bound++;
	const uint32_t open [ 4 ] = { wanted.ids [ 0 ], id, 0, kind };

	w.code.clear ( );
	w.locals.clear ( );
	w.scope.clear ( );
	w.loops.clear ( );
	w.ended = false;
	w.result_type = made.result;
	words_put ( w.bodies, 54, open, 4 );

	for ( int32_t i = 0; i < made.param_count; i++ ) {

		tree_param param = made.params [ i ];
		word_local local;

		tree_copy ( local.name, param.name );
		local.type = param.type;

		if ( made.entry ) {

			uint32_t pointer_kind = words_pointer ( w, param.type, class_function );

			local.pointer = w.bound++;

			const uint32_t variable [ 3 ] = { pointer_kind, local.pointer, class_function };
			const uint32_t from [ 1 ] = { w.invocation };

			words_put ( w.locals, 59, variable, 3 );

			word_value seen;

			seen.type = tree_plain ( *w.tree, tree_base::UINT, 3 );
			seen.id = words_op ( w, 61, seen.type, from, 1 );
			seen = words_convert ( w, seen, param.type );

			const uint32_t store [ 2 ] = { local.pointer, seen.id };

			words_put ( w.code, 62, store, 2 );

		} else if ( param.flow ) {

			local.pointer = w.bound++;

			const uint32_t given [ 2 ] = { wanted.ids [ i + 1 ], local.pointer };

			words_put ( w.bodies, 55, given, 2 );

		} else {

			uint32_t pointer_kind = words_pointer ( w, param.type, class_function );
			uint32_t value = w.bound++;
			const uint32_t given [ 2 ] = { wanted.ids [ i + 1 ], value };

			local.pointer = w.bound++;

			const uint32_t variable [ 3 ] = { pointer_kind, local.pointer, class_function };
			const uint32_t store [ 2 ] = { local.pointer, value };

			words_put ( w.bodies, 55, given, 2 );
			words_put ( w.locals, 59, variable, 3 );
			words_put ( w.code, 62, store, 2 );

		}

		w.scope.push ( local );

	}

	words_statement ( w, made.body );

	if ( !w.ended )
		words_put ( w.code, made.result == void_type ? 253 : 255, nullptr, 0 );

	const uint32_t label [ 1 ] = { w.bound++ };

	words_put ( w.bodies, 248, label, 1 );

	for ( uint32_t word : w.locals )
		w.bodies.push ( word );

	for ( uint32_t word : w.code )
		w.bodies.push ( word );

	words_put ( w.bodies, 56, nullptr, 0 );
	w.function_ids.push ( id );

	if ( made.entry ) {

		w.entry = id;

		for ( int32_t i = 0; i < 3; i++ )
			w.entry_threads [ i ] = made.threads [ i ];

	}

}

void render::words_globals ( shader_words& w ) {

	int32_t uint_type = tree_plain ( *w.tree, tree_base::UINT, 1 );
	int32_t float_type = tree_plain ( *w.tree, tree_base::FLOAT, 1 );
	int32_t color_type = tree_plain ( *w.tree, tree_base::FLOAT, 4 );
	int32_t place_type = tree_plain ( *w.tree, tree_base::UINT, 3 );
	int32_t block = -1;

	for ( int32_t g = 0; g < w.tree->globals.count ( ); g++ ) {

		w.global_ids.push ( 0 );

		if ( w.tree->globals [ static_cast < size_t > ( g ) ].place == tree_place::UNIFORM )
			block = w.tree->globals [ static_cast < size_t > ( g ) ].value;

	}

	if ( block >= 0 ) {

		tree_record record = w.tree->records [ static_cast < size_t > ( block ) ];
		uint32_t operands [ tree_field_room + 1 ] = { };
		int32_t cursor = 0;

		for ( int32_t i = 0; i < record.count; i++ )
			operands [ i + 1 ] = words_kind ( w, record.fields [ i ].type );

		uint32_t made = w.bound++;

		operands [ 0 ] = made;
		words_put ( w.kinds, 30, operands, record.count + 1 );

		for ( int32_t i = 0; i < record.count; i++ ) {

			int32_t width = words_shape ( w, record.fields [ i ].type ).width;
			int32_t align = width == 1 ? 4 : width == 2 ? 8 : 16;

			cursor = ( cursor + align - 1 ) / align * align;

			const uint32_t offset [ 4 ] = { made, static_cast < uint32_t > ( i ), 35, static_cast < uint32_t > ( cursor ) };

			words_put ( w.notes, 72, offset, 4 );
			cursor += width * 4;

		}

		uint32_t pointer = w.bound++;
		const uint32_t marked [ 2 ] = { made, 2 };
		const uint32_t pointing [ 3 ] = { pointer, class_uniform, made };

		w.uniform_block = w.bound++;

		const uint32_t variable [ 3 ] = { pointer, w.uniform_block, class_uniform };
		const uint32_t set [ 3 ] = { w.uniform_block, 34, 0 };
		const uint32_t binding [ 3 ] = { w.uniform_block, 33, static_cast < uint32_t > ( words_uniform_binding ) };

		words_put ( w.notes, 71, marked, 2 );
		words_put ( w.kinds, 32, pointing, 3 );
		words_put ( w.kinds, 59, variable, 3 );
		words_put ( w.notes, 71, set, 3 );
		words_put ( w.notes, 71, binding, 3 );

	}

	uint32_t pointers [ 2 ] = { };

	for ( int32_t which = 0; which < 2; which++ ) {

		uint32_t element = words_kind ( w, which ? color_type : uint_type );
		uint32_t list = w.bound++;
		uint32_t made = w.bound++;
		const uint32_t listing [ 2 ] = { list, element };
		const uint32_t stride [ 3 ] = { list, 6, which ? 16u : 4u };
		const uint32_t holder [ 2 ] = { made, list };
		const uint32_t marked [ 2 ] = { made, 2 };
		const uint32_t offset [ 4 ] = { made, 0, 35, 0 };

		pointers [ which ] = w.bound++;

		const uint32_t pointing [ 3 ] = { pointers [ which ], class_storage, made };

		words_put ( w.kinds, 29, listing, 2 );
		words_put ( w.notes, 71, stride, 3 );
		words_put ( w.kinds, 30, holder, 2 );
		words_put ( w.notes, 71, marked, 2 );
		words_put ( w.notes, 72, offset, 4 );
		words_put ( w.kinds, 32, pointing, 3 );

	}

	for ( int32_t g = 0; g < w.tree->globals.count ( ); g++ ) {

		tree_global global = w.tree->globals [ static_cast < size_t > ( g ) ];

		if ( global.place == tree_place::READ || global.place == tree_place::WRITE ) {

			bool written = global.place == tree_place::WRITE;
			uint32_t id = w.bound++;
			const uint32_t variable [ 3 ] = { pointers [ written ? 1 : 0 ], id, class_storage };
			const uint32_t set [ 3 ] = { id, 34, 0 };
			const uint32_t binding [ 3 ] = { id, 33, static_cast < uint32_t > ( ( written ? words_write_binding : words_read_binding ) + global.slot ) };

			if ( written && global.type != color_type )
				w.problem = "the shader writes a buffer of something other than float4";

			words_put ( w.kinds, 59, variable, 3 );
			words_put ( w.notes, 71, set, 3 );
			words_put ( w.notes, 71, binding, 3 );
			w.global_ids [ static_cast < size_t > ( g ) ] = id;

		} else if ( global.place == tree_place::CONSTANT ) {

			tree_node value = w.tree->nodes [ static_cast < size_t > ( global.value ) ];
			bool negative = value.kind == tree_kind::UNARY;

			if ( negative )
				value = w.tree->nodes [ static_cast < size_t > ( value.first ) ];

			float real = words_real ( value.text );
			uint32_t bits = 0;

			if ( negative )
				real = -real;

			__builtin_memcpy ( &bits, &real, 4 );

			if ( global.type != float_type || value.kind != tree_kind::NUMBER )
				w.problem = "the shader has a constant that is not a plain float";

			w.global_ids [ static_cast < size_t > ( g ) ] = words_constant ( w, float_type, bits );

		}

	}

	uint32_t input = words_pointer ( w, place_type, class_input );

	w.invocation = w.bound++;

	const uint32_t variable [ 3 ] = { input, w.invocation, class_input };
	const uint32_t built [ 3 ] = { w.invocation, 11, 28 };

	words_put ( w.kinds, 59, variable, 3 );
	words_put ( w.notes, 71, built, 3 );

}

bool render::words_compile ( const char* source, int32_t size, base::list < uint32_t >& out, const char*& problem ) {

	shader_tree tree;
	shader_words w;

	out.clear ( );
	problem = nullptr;

	if ( !tree_parse ( source, size, tree ) ) {

		problem = tree.problem;

		return false;

	}

	w.tree = &tree;
	w.extended = w.bound++;
	words_globals ( w );

	for ( int32_t f = 0; f < tree.functions.count ( ) && !w.problem; f++ )
		words_function ( w, f );

	if ( !w.problem && !w.entry )
		w.problem = "the shader has no entry function";

	if ( w.problem ) {

		problem = w.problem;

		return false;

	}

	base::list < uint32_t > import;
	base::list < uint32_t > entry;
	const uint32_t shader [ 1 ] = { 1 };
	const uint32_t model [ 2 ] = { 0, 1 };
	const uint32_t mode [ 5 ] = { w.entry, 17, static_cast < uint32_t > ( w.entry_threads [ 0 ] ), static_cast < uint32_t > ( w.entry_threads [ 1 ] ), static_cast < uint32_t > ( w.entry_threads [ 2 ] ) };

	import.push ( w.extended );
	words_text ( import, "GLSL.std.450" );
	entry.push ( 5 );
	entry.push ( w.entry );
	words_text ( entry, "main" );
	entry.push ( w.invocation );
	out.push ( words_magic );
	out.push ( words_version );
	out.push ( 0 );
	out.push ( w.bound );
	out.push ( 0 );
	words_put ( out, 17, shader, 1 );
	words_put ( out, 11, import.data ( ), import.count ( ) );
	words_put ( out, 14, model, 2 );
	words_put ( out, 15, entry.data ( ), entry.count ( ) );
	words_put ( out, 16, mode, 5 );

	for ( uint32_t word : w.notes )
		out.push ( word );

	for ( uint32_t word : w.kinds )
		out.push ( word );

	for ( uint32_t word : w.bodies )
		out.push ( word );

	return true;

}