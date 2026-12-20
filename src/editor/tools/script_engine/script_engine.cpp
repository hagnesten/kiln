#include "editor/tools/script_engine/script_engine.h"
#include "editor/tools/mcp/mcp.h"
#include "shell/console/console.h"
#include "assets/expression/expression.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::prepare_script ( const base::list < base::text >& lines, script_program& out, base::text& problem ) {

	out = script_program ( );

	base::list < int32_t > open;

	auto fail = [ & ] ( int32_t line, const wchar_t* what ) {

		problem = base::text ( base::writer ( ).add ( L"line " ).number ( line + 1 ).add ( L": " ).add ( what ).text ( ) );

		return false;

	};

	for ( int32_t i = 0; i < lines.count ( ); i++ ) {

		const wchar_t* raw = lines [ static_cast < size_t > ( i ) ].get ( );

		while ( *raw == L' ' || *raw == L'\t' )
			raw++;

		script_line& line = out.lines.emplace ( );

		line.text = base::text ( *raw == L'#' ? L"" : raw );

		const wchar_t* text = line.text.get ( );
		wchar_t word [ 32 ] = { };
		int32_t n = 0;

		while ( text [ n ] && text [ n ] != L' ' && text [ n ] != L'\t' && n < 31 ) {

			word [ n ] = text [ n ];
			n++;

		}

		int32_t at = n;

		while ( text [ at ] == L' ' || text [ at ] == L'\t' )
			at++;

		line.rest_at = at;

		if ( base::same_text ( word, L"else" ) && text [ at ] == L'i' && text [ at + 1 ] == L'f' && ( text [ at + 2 ] == L' ' || text [ at + 2 ] == L'\t' ) ) {

			base::copy_text ( L"elif", word, 32 );
			at += 2;

			while ( text [ at ] == L' ' || text [ at ] == L'\t' )
				at++;

			line.rest_at = at;

		}

		if ( base::same_text ( word, L"if" ) ) {

			line.word = script_word::IF;
			line.branches.push ( i );
			open.push ( i );

		} else if ( base::same_text ( word, L"elif" ) || base::same_text ( word, L"else" ) ) {

			line.word = base::same_text ( word, L"elif" ) ? script_word::ELIF : script_word::ELSE;

			if ( open.empty ( ) || out.lines [ static_cast < size_t > ( open [ static_cast < size_t > ( open.count ( ) - 1 ) ] ) ].word != script_word::IF )
				return fail ( i, L"else without an if" );

			script_line& head = out.lines [ static_cast < size_t > ( open [ static_cast < size_t > ( open.count ( ) - 1 ) ] ) ];

			if ( out.lines [ static_cast < size_t > ( head.branches [ static_cast < size_t > ( head.branches.count ( ) - 1 ) ] ) ].word == script_word::ELSE )
				return fail ( i, L"nothing can follow else before end" );

			head.branches.push ( i );

		} else if ( base::same_text ( word, L"end" ) ) {

			line.word = script_word::END;

			if ( open.empty ( ) )
				return fail ( i, L"end without an if, repeat, while or function" );

			out.lines [ static_cast < size_t > ( open [ static_cast < size_t > ( open.count ( ) - 1 ) ] ) ].end = i;
			line.end = open [ static_cast < size_t > ( open.count ( ) - 1 ) ];
			open.pop ( );

		} else if ( base::same_text ( word, L"repeat" ) ) {

			int32_t after = at;

			while ( text [ after ] && text [ after ] != L' ' && text [ after ] != L'\t' )
				after++;

			while ( text [ after ] == L' ' || text [ after ] == L'\t' )
				after++;

			bool block = !text [ after ] || ( text [ after ] == L'a' && text [ after + 1 ] == L's' && ( text [ after + 2 ] == L' ' || text [ after + 2 ] == L'\t' ) );

			if ( !text [ at ] )
				return fail ( i, L"repeat needs a count" );

			line.word = block ? script_word::REPEAT : script_word::REPEAT_LINE;

			if ( block )
				open.push ( i );

		} else if ( base::same_text ( word, L"while" ) ) {

			line.word = script_word::WHILE;
			open.push ( i );

		} else if ( base::same_text ( word, L"function" ) ) {

			line.word = script_word::FUNCTION;

			if ( !open.empty ( ) )
				return fail ( i, L"functions are made at the top level, not inside a block" );

			open.push ( i );

		} else if ( base::same_text ( word, L"return" ) )
			line.word = script_word::RETURN;
		else if ( base::same_text ( word, L"break" ) )
			line.word = script_word::BREAK;
		else if ( base::same_text ( word, L"set" ) )
			line.word = script_word::SET;
		else if ( base::same_text ( word, L"call" ) )
			line.word = script_word::CALL;

		if ( ( line.word == script_word::IF || line.word == script_word::ELIF || line.word == script_word::WHILE || line.word == script_word::SET || line.word == script_word::CALL || line.word == script_word::FUNCTION ) && !text [ line.rest_at ] )
			return fail ( i, L"this line needs more after its first word" );

	}

	if ( !open.empty ( ) ) {

		const script_line& unclosed = out.lines [ static_cast < size_t > ( open [ static_cast < size_t > ( open.count ( ) - 1 ) ] ) ];

		return fail ( open [ static_cast < size_t > ( open.count ( ) - 1 ) ], base::writer ( ).add ( unclosed.text.get ( ) ).add ( L" has no end" ).text ( ) );

	}

	for ( int32_t i = 0; i < out.lines.count ( ); i++ ) {

		const script_line& line = out.lines [ static_cast < size_t > ( i ) ];

		if ( line.word != script_word::FUNCTION )
			continue;

		base::list < base::text > words;

		split_script_words ( line.text.get ( ) + line.rest_at, words );

		if ( words.empty ( ) )
			return fail ( i, L"a function needs a name" );

		if ( find_script_function ( out, words [ 0 ].get ( ) ) >= 0 )
			return fail ( i, L"there is already a function with this name" );

		script_function& made = out.functions.emplace ( );

		made.name = words [ 0 ];
		made.first = i + 1;
		made.last = line.end;

		for ( int32_t w = 1; w < words.count ( ); w++ )
			made.params.push ( words [ static_cast < size_t > ( w ) ] );

	}

	return true;

}

int32_t models::find_script_function ( const script_program& program, const wchar_t* name ) {

	for ( int32_t f = 0; name && f < program.functions.count ( ); f++ )
		if ( base::same_text ( program.functions [ static_cast < size_t > ( f ) ].name.get ( ), name ) )
			return f;

	return -1;

}

void models::script_value_text ( double value, base::writer& out ) {

	double whole = static_cast < double > ( static_cast < int64_t > ( value ) );

	if ( value == whole && value < 1e15 && value > -1e15 ) {

		out.number ( static_cast < int64_t > ( value ) );

		return;

	}

	base::writer made;

	made.fixed ( value, 6 );

	const wchar_t* text = made.text ( );
	int32_t length = base::text_length ( text );

	while ( length > 1 && text [ length - 1 ] == L'0' )
		length--;

	if ( length > 1 && text [ length - 1 ] == L'.' )
		length--;

	for ( int32_t k = 0; k < length; k++ )
		out.add ( text [ k ] );

}

void models::script_bind ( script_run& run, const wchar_t* name, const wchar_t* value ) {

	for ( int32_t k = run.names.count ( ) - 1; k >= 0; k-- )
		if ( base::same_text ( run.names [ static_cast < size_t > ( k ) ].get ( ), name ) ) {

			run.values [ static_cast < size_t > ( k ) ] = base::text ( value );

			return;

		}

	run.names.push ( base::text ( name ) );
	run.values.push ( base::text ( value ) );

}

const wchar_t* models::script_value ( const script_run& run, const wchar_t* name ) {

	for ( int32_t k = run.names.count ( ) - 1; k >= 0; k-- )
		if ( base::same_text ( run.names [ static_cast < size_t > ( k ) ].get ( ), name ) )
			return run.values [ static_cast < size_t > ( k ) ].get ( );

	return nullptr;

}

bool models::script_lookup ( void* context, const wchar_t* name, double& value ) {

	const wchar_t* found = script_value ( *static_cast < const script_run* > ( context ), name );

	return found && base::parse_real ( found, value );

}

bool models::script_call ( void* context, const wchar_t* name, const double* values, int32_t count, double& value ) {

	script_run* run = static_cast < script_run* > ( context );
	int32_t function = run->program ? find_script_function ( *run->program, name ) : -1;

	if ( function < 0 || !run->owner )
		return false;

	base::list < base::text > arguments;

	for ( int32_t k = 0; k < count; k++ ) {

		base::writer text;

		script_value_text ( values [ k ], text );
		arguments.push ( base::text ( text.text ( ) ) );

	}

	return static_cast < editor* > ( run->owner )->script_invoke ( *run, function, arguments, value );

}

bool models::expand_script_line ( const wchar_t* line, script_run& run, base::writer& out, base::text& problem ) {

	for ( const wchar_t* at = line; *at; ) {

		if ( *at == L'$' ) {

			wchar_t name [ 64 ] = { };
			int32_t n = 0;
			const wchar_t* after = at + 1;

			while ( ( ( *after >= L'a' && *after <= L'z' ) || ( *after >= L'A' && *after <= L'Z' ) || ( *after >= L'0' && *after <= L'9' ) || *after == L'_' ) && n < 63 )
				name [ n++ ] = *after++;

			const wchar_t* found = n ? script_value ( run, name ) : nullptr;

			if ( !found ) {

				if ( run.strict ) {

					problem = base::text ( base::writer ( ).add ( L"no input or value called $" ).add ( name ).text ( ) );

					return false;

				}

				out.add ( *at++ );

				continue;

			}

			out.add ( found );
			at = after;

			continue;

		}

		if ( *at == L'{' ) {

			wchar_t text [ 256 ] = { };
			int32_t n = 0;
			int32_t nested = 0;
			const wchar_t* after = at + 1;

			while ( *after && ( *after != L'}' || nested ) && n < 255 ) {

				nested += *after == L'{' ? 1 : *after == L'}' ? -1 : 0;
				text [ n++ ] = *after++;

			}

			double value = 0.0;
			base::text failed;

			if ( *after != L'}' || !assets::evaluate_expression ( text, script_lookup, &run, value, failed, script_call ) ) {

				if ( !run.problem.empty ( ) ) {

					problem = run.problem;

					return false;

				}

				if ( run.strict ) {

					problem = base::text ( base::writer ( ).add ( L"cannot work out {" ).add ( text ).add ( L"}: " ).add ( failed.get ( ) ).text ( ) );

					return false;

				}

				out.add ( *at++ );

				continue;

			}

			script_value_text ( value, out );
			at = after + 1;

			continue;

		}

		out.add ( *at++ );

	}

	return true;

}

bool models::script_condition ( const wchar_t* text, script_run& run, bool& out ) {

	base::writer expanded;
	base::text problem;
	double value = 0.0;

	if ( !expand_script_line ( text, run, expanded, problem ) ) {

		run.problem = problem;

		return false;

	}

	if ( assets::evaluate_expression ( expanded.text ( ), script_lookup, &run, value, problem, script_call ) ) {

		out = value != 0.0;

		return true;

	}

	if ( !run.problem.empty ( ) )
		return false;

	const wchar_t* whole = expanded.text ( );

	for ( const wchar_t* at = whole; *at; at++ ) {

		bool same = at [ 0 ] == L'=' && at [ 1 ] == L'=';
		bool differ = at [ 0 ] == L'!' && at [ 1 ] == L'=';

		if ( !same && !differ )
			continue;

		base::writer left;
		base::writer right;
		const wchar_t* start = whole;
		const wchar_t* stop = at;

		while ( *start == L' ' )
			start++;

		while ( stop > start && stop [ -1 ] == L' ' )
			stop--;

		for ( const wchar_t* p = start; p < stop; p++ )
			left.add ( *p );

		const wchar_t* other = at + 2;

		while ( *other == L' ' )
			other++;

		right.add ( other );

		const wchar_t* tail = right.text ( );
		int32_t length = base::text_length ( tail );
		base::writer trimmed;

		while ( length > 0 && tail [ length - 1 ] == L' ' )
			length--;

		for ( int32_t k = 0; k < length; k++ )
			trimmed.add ( tail [ k ] );

		bool equal = !base::compare_folded ( left.text ( ), trimmed.text ( ) );

		out = same ? equal : !equal;

		return true;

	}

	run.problem = base::text ( base::writer ( ).add ( L"cannot work out " ).add ( expanded.text ( ) ).add ( L": " ).add ( problem.get ( ) ).text ( ) );

	return false;

}

void models::split_script_words ( const wchar_t* text, base::list < base::text >& out ) {

	out.clear ( );

	for ( const wchar_t* at = text ? text : L""; *at; ) {

		while ( *at == L' ' || *at == L'\t' )
			at++;

		if ( !*at )
			break;

		base::writer word;

		if ( *at == L'"' ) {

			at++;

			while ( *at && *at != L'"' )
				word.add ( *at++ );

			if ( *at == L'"' )
				at++;

		} else
			while ( *at && *at != L' ' && *at != L'\t' )
				word.add ( *at++ );

		out.push ( base::text ( word.text ( ) ) );

	}

}

bool models::editor::script_command ( script_run& run, const wchar_t* line ) {

	base::writer expanded;
	base::text problem;
	base::text reply;
	bool ok = false;

	auto put = [ & ] ( const wchar_t* value ) {

		for ( const wchar_t* p = value ? value : L""; run.log && *p; p++ )
			run.log->push ( *p );

	};

	if ( !expand_script_line ( line, run, expanded, problem ) ) {

		run.failed++;
		run.last = problem;
		run.stopped_at = base::text ( line );
		put ( run.log && !run.log->empty ( ) ? L"\n" : L"" );
		put ( line );
		put ( L": " );
		put ( problem.get ( ) );

		return false;

	}

	wchar_t word [ 128 ] = { };
	int32_t n = 0;
	const wchar_t* text = expanded.text ( );

	while ( *text && *text != L' ' && *text != L'\t' && n < 127 )
		word [ n++ ] = *text++;

	while ( *text == L' ' || *text == L'\t' )
		text++;

	int32_t tool = -1;

	for ( int32_t k = 0; k < model_mcp_count && tool < 0; k++ ) {

		const char* candidate = model_mcp_tools [ k ].name;
		int32_t c = 0;

		while ( candidate [ c ] && word [ c ] && static_cast < wchar_t > ( candidate [ c ] ) == word [ c ] )
			c++;

		if ( !candidate [ c ] && !word [ c ] )
			tool = k;

	}

	int32_t addon = -1;

	for ( int32_t a = 0; tool < 0 && a < model_addons.count ( ) && base::starts_with ( word, base::text_length ( word ), L"addon_" ); a++ ) {

		base::writer named;

		named.add ( L"addon_" );

		for ( const wchar_t* at = model_addons [ static_cast < size_t > ( a ) ].name.get ( ); *at; at++ )
			named.add ( *at == L' ' ? L'_' : *at );

		if ( base::same_text ( named.text ( ), word ) )
			addon = a;

	}

	if ( base::same_text ( word, L"echo" ) ) {

		ok = true;
		reply = base::text ( text );

	} else if ( addon >= 0 ) {

		base::list < base::text > keys;
		base::list < base::text > values;
		base::list < plugin::mcp_argument > passed;
		base::writer answer;

		shell::console_split_args ( text, keys, values );

		for ( int32_t k = 0; k < keys.count ( ); k++ )
			passed.push ( plugin::mcp_argument { keys [ static_cast < size_t > ( k ) ].get ( ), values [ static_cast < size_t > ( k ) ].get ( ) } );

		ok = model_addon_run ( addon, passed.data ( ), passed.count ( ), answer );
		reply = base::text ( answer.text ( ) );

	} else if ( tool >= 0 ) {

		base::list < base::text > keys;
		base::list < base::text > values;
		base::list < plugin::mcp_argument > passed;
		base::list < wchar_t > answer;

		shell::console_split_args ( text, keys, values );

		for ( int32_t k = 0; k < keys.count ( ); k++ )
			passed.push ( plugin::mcp_argument { keys [ static_cast < size_t > ( k ) ].get ( ), values [ static_cast < size_t > ( k ) ].get ( ) } );

		answer.resize ( plugin::mcp_reply_room );
		answer [ 0 ] = 0;
		ok = mcp_call ( tool, passed.data ( ), passed.count ( ), answer.data ( ), answer.count ( ) );
		reply = base::text ( answer.data ( ) );

	} else {

		model_save_note = base::text ( L"" );
		ok = script ( word, text );
		reply = ok ? model_save_note : base::text ( L"unknown command" );

	}

	run.ran++;
	run.last = reply;
	put ( run.log && !run.log->empty ( ) ? L"\n" : L"" );
	put ( word );
	put ( L": " );
	put ( reply.empty ( ) ? L"done" : reply.get ( ) );

	if ( !ok ) {

		run.failed++;
		run.stopped_at = base::text ( expanded.text ( ) );

	}

	return ok;

}

bool models::editor::script_invoke ( script_run& run, int32_t function, const base::list < base::text >& arguments, double& result ) {

	result = 0.0;

	if ( !run.program || function < 0 || function >= run.program->functions.count ( ) )
		return false;

	if ( run.depth >= script_call_depth ) {

		run.problem = base::text ( L"functions call each other too deeply" );

		return false;

	}

	const script_function& called = run.program->functions [ static_cast < size_t > ( function ) ];
	int32_t mark = run.names.count ( );

	for ( int32_t p = 0; p < called.params.count ( ); p++ ) {

		run.names.push ( called.params [ static_cast < size_t > ( p ) ] );
		run.values.push ( p < arguments.count ( ) ? arguments [ static_cast < size_t > ( p ) ] : base::text ( L"0" ) );

	}

	run.depth++;

	bool ok = script_execute ( run, called.first, called.last );

	run.depth--;
	result = run.returning ? run.returned : 0.0;
	run.returning = false;
	run.breaking = false;
	run.returned = 0.0;

	while ( run.names.count ( ) > mark ) {

		run.names.pop ( );
		run.values.pop ( );

	}

	return ok;

}

bool models::editor::script_execute ( script_run& run, int32_t from, int32_t to ) {

	const script_program& program = *run.program;

	auto stop = [ & ] ( const script_line& line, const wchar_t* why ) {

		if ( run.problem.empty ( ) )
			run.problem = base::text ( why );

		run.stopped_at = line.text;

		return false;

	};

	auto count_of = [ & ] ( const script_line& line, int32_t& out ) {

		base::list < base::text > words;
		base::writer expanded;
		base::text problem;
		double value = 0.0;

		split_script_words ( line.text.get ( ) + line.rest_at, words );

		if ( words.empty ( ) || !expand_script_line ( words [ 0 ].get ( ), run, expanded, problem ) || !assets::evaluate_expression ( expanded.text ( ), script_lookup, &run, value, problem, script_call ) ) {

			if ( run.problem.empty ( ) )
				run.problem = base::text ( base::writer ( ).add ( L"repeat needs a count, " ).add ( problem.get ( ) ).text ( ) );

			return false;

		}

		out = base::max ( 0, base::min ( static_cast < int32_t > ( value ), script_loop_limit ) );

		return true;

	};

	for ( int32_t i = from; i < to && i < program.lines.count ( ); ) {

		if ( run.returning || run.breaking )
			return true;

		const script_line& line = program.lines [ static_cast < size_t > ( i ) ];
		const wchar_t* rest = line.text.get ( ) + line.rest_at;

		if ( !*line.text.get ( ) ) {

			i++;

			continue;

		}

		if ( ++run.steps > script_step_limit )
			return stop ( line, L"the script ran too many lines; a loop may never end" );

		switch ( line.word ) {

			case script_word::FUNCTION:

				i = line.end + 1;

				continue;

			case script_word::IF: {

				int32_t chosen = -1;
				int32_t until = line.end;

				for ( int32_t b = 0; b < line.branches.count ( ) && chosen < 0; b++ ) {

					int32_t at = line.branches [ static_cast < size_t > ( b ) ];
					const script_line& branch = program.lines [ static_cast < size_t > ( at ) ];
					int32_t next = b + 1 < line.branches.count ( ) ? line.branches [ static_cast < size_t > ( b + 1 ) ] : line.end;
					bool yes = branch.word == script_word::ELSE;

					if ( !yes && !script_condition ( branch.text.get ( ) + branch.rest_at, run, yes ) )
						return stop ( branch, L"the condition cannot be worked out" );

					if ( yes ) {

						chosen = at;
						until = next;

					}

				}

				if ( chosen >= 0 && !script_execute ( run, chosen + 1, until ) )
					return false;

				i = line.end + 1;

				continue;

			}

			case script_word::REPEAT:
			case script_word::REPEAT_LINE: {

				int32_t times = 0;

				if ( !count_of ( line, times ) )
					return stop ( line, L"repeat needs a count" );

				base::list < base::text > words;
				const wchar_t* counter = L"i";

				split_script_words ( rest, words );

				if ( line.word == script_word::REPEAT && words.count ( ) >= 3 && base::same_text ( words [ 1 ].get ( ), L"as" ) )
					counter = words [ 2 ].get ( );

				const wchar_t* command = rest;

				while ( *command && *command != L' ' && *command != L'\t' )
					command++;

				while ( *command == L' ' || *command == L'\t' )
					command++;

				for ( int32_t k = 0; k < times; k++ ) {

					int32_t mark = run.names.count ( );

					run.names.push ( base::text ( counter ) );
					run.values.push ( base::text ( base::writer ( ).number ( k ).text ( ) ) );

					bool ok = line.word == script_word::REPEAT ? script_execute ( run, i + 1, line.end ) : script_command ( run, command ) || !run.stop_on_fail;

					while ( run.names.count ( ) > mark ) {

						run.names.pop ( );
						run.values.pop ( );

					}

					if ( !ok )
						return false;

					if ( run.breaking ) {

						run.breaking = false;

						break;

					}

					if ( run.returning )
						return true;

				}

				i = line.word == script_word::REPEAT ? line.end + 1 : i + 1;

				continue;

			}

			case script_word::WHILE: {

				for ( int32_t guard = 0; ; guard++ ) {

					bool yes = false;

					if ( !script_condition ( rest, run, yes ) )
						return stop ( line, L"the condition cannot be worked out" );

					if ( !yes )
						break;

					if ( guard >= script_loop_limit )
						return stop ( line, L"while ran 10000 times; the condition never turned false" );

					if ( !script_execute ( run, i + 1, line.end ) )
						return false;

					if ( run.breaking ) {

						run.breaking = false;

						break;

					}

					if ( run.returning )
						return true;

				}

				i = line.end + 1;

				continue;

			}

			case script_word::SET: {

				base::list < base::text > words;
				const wchar_t* value_at = rest;

				split_script_words ( rest, words );

				while ( *value_at && *value_at != L' ' && *value_at != L'\t' )
					value_at++;

				while ( *value_at == L' ' || *value_at == L'\t' || *value_at == L'=' )
					value_at++;

				base::writer expanded;
				base::writer stored;
				base::text problem;
				double value = 0.0;

				if ( !expand_script_line ( value_at, run, expanded, problem ) )
					return stop ( line, problem.get ( ) );

				if ( *expanded.text ( ) && assets::evaluate_expression ( expanded.text ( ), script_lookup, &run, value, problem, script_call ) )
					script_value_text ( value, stored );
				else if ( !run.problem.empty ( ) )
					return stop ( line, run.problem.get ( ) );
				else
					stored.add ( expanded.text ( ) );

				script_bind ( run, words [ 0 ].get ( ), stored.text ( ) );
				i++;

				continue;

			}

			case script_word::RETURN: {

				if ( *rest ) {

					base::writer expanded;
					base::text problem;
					double value = 0.0;

					if ( !expand_script_line ( rest, run, expanded, problem ) || !assets::evaluate_expression ( expanded.text ( ), script_lookup, &run, value, problem, script_call ) )
						return stop ( line, problem.get ( ) );

					run.returned = value;

				}

				run.returning = true;

				return true;

			}

			case script_word::BREAK:

				run.breaking = true;

				return true;

			default:
				break;

		}

		if ( line.word == script_word::ELSE || line.word == script_word::ELIF || line.word == script_word::END ) {

			i++;

			continue;

		}

		const wchar_t* call_text = line.word == script_word::CALL ? rest : line.text.get ( );
		base::list < base::text > words;

		split_script_words ( call_text, words );

		int32_t function = words.empty ( ) ? -1 : find_script_function ( program, words [ 0 ].get ( ) );

		if ( line.word == script_word::CALL && function < 0 )
			return stop ( line, L"no function with that name" );

		if ( function >= 0 ) {

			base::list < base::text > arguments;
			double result = 0.0;

			for ( int32_t w = 1; w < words.count ( ); w++ ) {

				base::writer expanded;
				base::text problem;
				double value = 0.0;

				if ( !expand_script_line ( words [ static_cast < size_t > ( w ) ].get ( ), run, expanded, problem ) )
					return stop ( line, problem.get ( ) );

				if ( assets::evaluate_expression ( expanded.text ( ), script_lookup, &run, value, problem, script_call ) ) {

					base::writer number;

					script_value_text ( value, number );
					arguments.push ( base::text ( number.text ( ) ) );

				} else
					arguments.push ( base::text ( expanded.text ( ) ) );

			}

			if ( !script_invoke ( run, function, arguments, result ) )
				return false;

			i++;

			continue;

		}

		if ( !script_command ( run, line.text.get ( ) ) && run.stop_on_fail )
			return false;

		i++;

	}

	return true;

}