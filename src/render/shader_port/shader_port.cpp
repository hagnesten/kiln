#include "render/shader_port/shader_port.h"
#include "render/gpu/gpu.h"

const char* const render::port_types [ port_type_count ] [ 2 ] = {
	{ "float2", "vec2" }, { "float3", "vec3" }, { "float4", "vec4" }, { "int2", "ivec2" }, { "int3", "ivec3" }, { "int4", "ivec4" }, { "uint2", "uvec2" }, { "uint3", "uvec3" }, { "uint4", "uvec4" },
	{ "bool2", "bvec2" }, { "bool3", "bvec3" }, { "bool4", "bvec4" }, { "lerp", "mix" }, { "frac", "fract" }, { "atan2", "atan" }, { "fmod", "mod" }, { "rsqrt", "inversesqrt" },
	{ "input", "input_" }, { "output", "output_" }, { "sample", "sample_" }, { "filter", "filter_" }, { "common", "common_" }, { "active", "active_" }, { "partition", "partition_" }, { "packed", "packed_" },
	{ "resource", "resource_" }, { "patch", "patch_" }, { "smooth", "smooth_" }, { "flat", "flat_" }, { "buffer", "buffer_" }, { "uniform", "uniform_" }, { "shared", "shared_" }, { "half", "half_" }, { "fixed", "fixed_" }, { "asfloat", "uintBitsToFloat" }
};

const char* const render::port_prelude = "#version 430\nfloat saturate ( float v ) { return clamp ( v, 0.0, 1.0 ); } vec3 saturate ( vec3 v ) { return clamp ( v, vec3 ( 0.0 ), vec3 ( 1.0 ) ); } bvec3 isfinite ( vec3 v ) { return not ( bvec3 ( isnan ( v.x ) || isinf ( v.x ), isnan ( v.y ) || isinf ( v.y ), isnan ( v.z ) || isinf ( v.z ) ) ); }\n";

bool render::port_same ( const char* a, const char* b ) {

	for ( ; *a && *b; a++, b++ )
		if ( *a != *b )
			return false;

	return *a == *b;

}

void render::port_add ( port_state& state, const char* text ) {

	for ( ; text && *text; text++ ) {

		state.out->push ( *text );

		if ( *text != ' ' && *text != '\t' && *text != '\n' && *text != '\r' )
			state.last = *text;

	}

}

void render::port_number ( port_state& state, int32_t value ) {

	char digits [ 16 ] = { };
	int32_t n = 0;

	if ( value < 0 ) {

		port_add ( state, "-" );
		value = -value;

	}

	do {

		digits [ n++ ] = static_cast < char > ( '0' + value % 10 );
		value /= 10;

	} while ( value && n < 15 );

	while ( n > 0 ) {

		char single [ 2 ] = { digits [ --n ], 0 };

		port_add ( state, single );

	}

}

void render::port_space ( port_state& state, bool keep ) {

	while ( state.at < state.end && ( *state.at == ' ' || *state.at == '\t' || *state.at == '\n' || *state.at == '\r' ) ) {

		if ( keep && *state.at != '\r' )
			state.out->push ( *state.at );

		state.at++;

	}

}

bool render::port_word ( port_state& state, char out [ port_name_room ] ) {

	int32_t n = 0;

	port_space ( state, false );

	while ( state.at < state.end && n < port_name_room - 1 ) {

		char c = *state.at;
		bool letter = ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_';
		bool digit = c >= '0' && c <= '9';

		if ( !letter && !( digit && n > 0 ) )
			break;

		out [ n++ ] = c;
		state.at++;

	}

	out [ n ] = 0;

	return n > 0;

}

bool render::port_expect ( port_state& state, char wanted ) {

	port_space ( state, false );

	if ( state.at >= state.end || *state.at != wanted )
		return false;

	state.at++;

	return true;

}

const char* render::port_type ( const char* name ) {

	for ( int32_t i = 0; i < port_type_count; i++ )
		if ( port_same ( name, port_types [ i ] [ 0 ] ) )
			return port_types [ i ] [ 1 ];

	return name;

}

int32_t render::port_words ( const char* type ) {

	if ( port_same ( type, "float" ) || port_same ( type, "int" ) || port_same ( type, "uint" ) )
		return 1;

	if ( port_same ( type, "float2" ) )
		return 2;

	if ( port_same ( type, "float3" ) )
		return 3;

	if ( port_same ( type, "float4" ) )
		return 4;

	return 0;

}

bool render::port_members ( port_state& state, port_struct& made ) {

	if ( !port_expect ( state, '{' ) )
		return false;

	made.count = 0;

	while ( !port_expect ( state, '}' ) ) {

		if ( made.count >= port_member_room )
			return false;

		port_member& member = made.members [ made.count ];

		if ( !port_word ( state, member.type ) || !port_word ( state, member.name ) || !port_expect ( state, ';' ) )
			return false;

		made.count++;

	}

	return port_expect ( state, ';' );

}

bool render::port_register ( port_state& state, int32_t& slot ) {

	char word [ port_name_room ] = { };

	if ( !port_expect ( state, ':' ) || !port_word ( state, word ) || !port_same ( word, "register" ) || !port_expect ( state, '(' ) || !port_word ( state, word ) || !port_expect ( state, ')' ) )
		return false;

	slot = 0;

	for ( const char* digit = word + 1; *digit >= '0' && *digit <= '9'; digit++ )
		slot = slot * 10 + ( *digit - '0' );

	return true;

}

bool render::port_reader ( port_state& state, bool written ) {

	char type [ port_name_room ] = { };
	char name [ port_name_room ] = { };
	int32_t slot = 0;

	if ( !port_expect ( state, '<' ) || !port_word ( state, type ) || !port_expect ( state, '>' ) || !port_word ( state, name ) || !port_register ( state, slot ) || !port_expect ( state, ';' ) )
		return false;

	if ( written ) {

		port_add ( state, "layout ( std430, binding = " );
		port_number ( state, port_written_base + slot );
		port_add ( state, " ) buffer " );
		port_add ( state, name );
		port_add ( state, "_block { " );
		port_add ( state, port_type ( type ) );
		port_add ( state, " " );
		port_add ( state, name );
		port_add ( state, " [ ]; };" );

		return true;

	}

	const port_struct* shape = nullptr;

	for ( int32_t i = 0; i < state.struct_count; i++ )
		if ( port_same ( state.structs [ i ].name, type ) )
			shape = &state.structs [ i ];

	if ( !shape || state.reader_count >= port_reader_room )
		return false;

	int32_t stride = 0;

	for ( int32_t i = 0; i < shape->count; i++ ) {

		int32_t words = port_words ( shape->members [ i ].type );

		if ( !words )
			return false;

		stride += words;

	}

	for ( int32_t i = 0; i < port_name_room; i++ )
		state.readers [ state.reader_count ] [ i ] = name [ i ];

	state.reader_count++;
	port_add ( state, "layout ( std430, binding = " );
	port_number ( state, slot );
	port_add ( state, " ) readonly buffer " );
	port_add ( state, name );
	port_add ( state, "_block { uint " );
	port_add ( state, name );
	port_add ( state, "_raw [ ]; }; " );
	port_add ( state, type );
	port_add ( state, " " );
	port_add ( state, name );
	port_add ( state, "_at ( int port_at ) { int port_base = port_at * " );
	port_number ( state, stride );
	port_add ( state, "; " );
	port_add ( state, type );
	port_add ( state, " port_made; " );

	int32_t offset = 0;

	for ( int32_t i = 0; i < shape->count; i++ ) {

		const port_member& member = shape->members [ i ];
		int32_t words = port_words ( member.type );
		bool real = member.type [ 0 ] == 'f';

		port_add ( state, "port_made." );
		port_add ( state, member.name );
		port_add ( state, " = " );
		port_add ( state, port_type ( member.type ) );
		port_add ( state, " ( " );

		for ( int32_t k = 0; k < words; k++ ) {

			port_add ( state, k ? ", " : "" );
			port_add ( state, real ? "uintBitsToFloat ( " : "" );
			port_add ( state, name );
			port_add ( state, "_raw [ port_base + " );
			port_number ( state, offset + k );
			port_add ( state, real ? " ] )" : " ]" );

		}

		port_add ( state, " ); " );
		offset += words;

	}

	port_add ( state, "return port_made; }" );

	return true;

}

bool render::port_entry ( port_state& state ) {

	const char* scan = state.at;
	bool entry = false;

	for ( ; scan < state.end && *scan != ')' && *scan != ';' && *scan != '{'; scan++ )
		if ( *scan == 'S' && scan + 1 < state.end && scan [ 1 ] == 'V' && scan + 2 < state.end && scan [ 2 ] == '_' )
			entry = true;

	if ( !entry )
		return false;

	char word [ port_name_room ] = { };
	char type [ port_name_room ] = { };
	char name [ port_name_room ] = { };

	if ( !port_word ( state, word ) || !port_word ( state, word ) || !port_expect ( state, '(' ) || !port_word ( state, type ) || !port_word ( state, name ) || !port_expect ( state, ':' ) || !port_word ( state, word ) || !port_expect ( state, ')' ) || !port_expect ( state, '{' ) ) {

		state.problem = "the entry function is not the shape the port expects";

		return true;

	}

	port_add ( state, "void main ( ) { " );
	port_add ( state, port_type ( type ) );
	port_add ( state, " " );
	port_add ( state, name );
	port_add ( state, " = gl_GlobalInvocationID;" );

	return true;

}

bool render::port_attribute ( port_state& state ) {

	const char* kept = state.at;
	char word [ port_name_room ] = { };

	state.at++;

	if ( !port_word ( state, word ) ) {

		state.at = kept;

		return false;

	}

	bool threads = port_same ( word, "numthreads" );

	if ( !threads && !port_same ( word, "loop" ) && !port_same ( word, "unroll" ) && !port_same ( word, "branch" ) && !port_same ( word, "flatten" ) ) {

		state.at = kept;

		return false;

	}

	int32_t sizes [ 3 ] = { 1, 1, 1 };
	int32_t which = 0;
	bool inside = false;

	for ( ; state.at < state.end && *state.at != ']'; state.at++ ) {

		char c = *state.at;

		if ( c >= '0' && c <= '9' && which < 3 ) {

			sizes [ which ] = inside ? sizes [ which ] * 10 + ( c - '0' ) : c - '0';
			inside = true;

		} else if ( inside ) {

			inside = false;
			which++;

		}

	}

	if ( state.at < state.end )
		state.at++;

	if ( threads ) {

		port_add ( state, "layout ( local_size_x = " );
		port_number ( state, sizes [ 0 ] );
		port_add ( state, ", local_size_y = " );
		port_number ( state, sizes [ 1 ] );
		port_add ( state, ", local_size_z = " );
		port_number ( state, sizes [ 2 ] );
		port_add ( state, " ) in;" );

	}

	return true;

}

bool render::port_compute ( const char* source, int32_t size, base::list < char >& out, const char*& problem ) {

	port_state state;

	state.at = source;
	state.end = source + size;
	state.out = &out;
	out.clear ( );
	problem = nullptr;
	port_add ( state, port_prelude );
	state.last = 0;

	while ( state.at < state.end && !state.problem ) {

		port_space ( state, true );

		if ( state.at >= state.end )
			break;

		char c = *state.at;
		bool letter = ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || c == '_';

		if ( c >= '0' && c <= '9' ) {

			while ( state.at < state.end ) {

				char d = *state.at;
				bool part = ( d >= '0' && d <= '9' ) || ( d >= 'a' && d <= 'z' ) || ( d >= 'A' && d <= 'Z' ) || d == '.' || ( ( d == '-' || d == '+' ) && ( state.at [ -1 ] == 'e' || state.at [ -1 ] == 'E' ) );

				if ( !part )
					break;

				char single [ 2 ] = { d, 0 };

				port_add ( state, single );
				state.at++;

			}

			continue;

		}

		if ( c == '[' ) {

			bool opens = state.last == 0 || state.last == ';' || state.last == '{' || state.last == '}' || state.last == ')';

			if ( opens && port_attribute ( state ) )
				continue;

			if ( state.bracket_depth >= port_bracket_room ) {

				state.problem = "brackets nest too deep for the port";

				break;

			}

			state.closes_call [ state.bracket_depth++ ] = false;
			port_add ( state, "[" );
			state.at++;

			continue;

		}

		if ( c == ']' ) {

			bool call = state.bracket_depth > 0 && state.closes_call [ --state.bracket_depth ];

			port_add ( state, call ? ")" : "]" );
			state.at++;

			continue;

		}

		if ( !letter ) {

			char single [ 2 ] = { c, 0 };

			port_add ( state, single );
			state.at++;

			continue;

		}

		const char* before = state.at;
		char word [ port_name_room ] = { };

		port_word ( state, word );

		if ( port_same ( word, "struct" ) ) {

			if ( state.struct_count >= port_struct_room ) {

				state.problem = "too many structs for the port";

				break;

			}

			port_struct& made = state.structs [ state.struct_count ];

			if ( !port_word ( state, made.name ) || !port_members ( state, made ) ) {

				state.problem = "a struct is not the shape the port expects";

				break;

			}

			state.struct_count++;
			port_add ( state, "struct " );
			port_add ( state, made.name );
			port_add ( state, " { " );

			for ( int32_t i = 0; i < made.count; i++ ) {

				port_add ( state, port_type ( made.members [ i ].type ) );
				port_add ( state, " " );
				port_add ( state, made.members [ i ].name );
				port_add ( state, "; " );

			}

			port_add ( state, "};" );

			continue;

		}

		if ( port_same ( word, "cbuffer" ) ) {

			port_struct made;
			int32_t slot = 0;

			if ( !port_word ( state, made.name ) || !port_register ( state, slot ) || !port_members ( state, made ) ) {

				state.problem = "the constant buffer is not the shape the port expects";

				break;

			}

			port_add ( state, "layout ( std140, binding = " );
			port_number ( state, slot );
			port_add ( state, " ) uniform " );
			port_add ( state, made.name );
			port_add ( state, "_block { " );

			for ( int32_t i = 0; i < made.count; i++ ) {

				port_add ( state, port_type ( made.members [ i ].type ) );
				port_add ( state, " " );
				port_add ( state, made.members [ i ].name );
				port_add ( state, "; " );

			}

			port_add ( state, "};" );

			continue;

		}

		if ( port_same ( word, "StructuredBuffer" ) || port_same ( word, "RWStructuredBuffer" ) ) {

			if ( !port_reader ( state, word [ 0 ] == 'R' ) )
				state.problem = "a structured buffer is not the shape the port expects";

			continue;

		}

		if ( port_same ( word, "static" ) )
			continue;

		if ( port_same ( word, "void" ) ) {

			state.at = before;

			if ( port_entry ( state ) )
				continue;

			port_word ( state, word );

		}

		bool reader = false;

		for ( int32_t i = 0; i < state.reader_count; i++ )
			reader = reader || port_same ( state.readers [ i ], word );

		if ( reader ) {

			const char* kept = state.at;

			if ( port_expect ( state, '[' ) && state.bracket_depth < port_bracket_room ) {

				state.closes_call [ state.bracket_depth++ ] = true;
				port_add ( state, word );
				port_add ( state, "_at (" );

				continue;

			}

			state.at = kept;

		}

		port_add ( state, port_type ( word ) );

	}

	out.push ( '\n' );
	problem = state.problem;

	return problem == nullptr;

}

#if defined ( _WIN32 )

bool render::trace_shader_source ( const char*& text, int32_t& size ) {

	const void* data = nullptr;
	uint32_t bytes = 0;

	if ( !resource ( port_shader_resource, data, bytes ) )
		return false;

	text = static_cast < const char* > ( data );
	size = static_cast < int32_t > ( bytes );

	return true;

}

#else

extern "C" const char _binary_src_render_shaders_trace_hlsli_start [ ];

extern "C" const char _binary_src_render_shaders_trace_hlsli_end [ ];

bool render::trace_shader_source ( const char*& text, int32_t& size ) {

	text = _binary_src_render_shaders_trace_hlsli_start;
	size = static_cast < int32_t > ( _binary_src_render_shaders_trace_hlsli_end - _binary_src_render_shaders_trace_hlsli_start );

	return size > 0;

}

#endif