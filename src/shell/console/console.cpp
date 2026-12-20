#include "shell/console/console.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/style/icons/icons.h"
#include "editor/core/core.h"
#include "editor/shared/disk/disk.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const wchar_t* const shell::console_words [ console_word_count ] = {
	L"help", L"tools", L"clear", L"echo", L"set", L"vars", L"repeat", L"run",
	L"archive", L"finder", L"modelab", L"modelaim", L"modelanim", L"modelautosave", L"modelbake", L"modelbind", L"modelblend", L"modelbody",
	L"modelboolean", L"modelbrowse", L"modelbuffers", L"modelcamera", L"modelchecks", L"modelclipfile", L"modelcliprotate", L"modelclipsave", L"modelcompanion", L"modelcurve",
	L"modeldecimate", L"modeldeletefaces", L"modeldiff", L"modeleffect", L"modelevent", L"modelexport", L"modelfit", L"modelfork", L"modelframe", L"modelgameclip",
	L"modelgeometry", L"modelgizmo", L"modelgraph", L"modelgraphedit", L"modelgraphset", L"modelhull", L"modelik", L"modelimport", L"modelimportmesh", L"modelimportnew",
	L"modeljoint", L"modelkey", L"modellookat", L"modelmaterial", L"modelmove", L"modelmovephysics", L"modelmovesel", L"modelmultires", L"modelnew", L"modelnewclip",
	L"modelnewempty", L"modelonion", L"modelopen", L"modeloverlay", L"modelpaint", L"modelphysmesh", L"modelpick", L"modelpreset", L"modelproject", L"modelquadremesh",
	L"modelragdoll", L"modelredo", L"modelremesh", L"modelrender", L"modelrestore", L"modelretarget", L"modelrootmotion", L"modelsave", L"modelsculpt", L"modelsculptmode",
	L"modelselect", L"modelselectmode", L"modelset", L"modelshrinkwrap", L"modelstarter", L"modelsubdivide", L"modeltransform", L"modelturntable", L"modeluv", L"modelview",
	L"modelviewmodel", L"modelvmdl", L"modelvpk", L"modelweights", L"modifier", L"renderqueue", L"scenecamera", L"scenelight", L"scenenode", L"sceneobject",
	L"shortcuts", L"simulate", L"theme", L"tour", L"workspace", L"modelundo", L"sceneanimate", L"generate", L"library", L"assetlist", L"assetbrowser", L"cursor", L"edgeweights", L"poselibrary", L"boneconstraint", L"materialslot", L"editobject", L"pencil", L"compositor", L"shader", L"paintbrush", L"scenehistory", L"uvedit", L"addon", L"geonodes", L"sequencer", L"meshmodifier", L"environment", L"paintlayer", L"vertexpaint", L"tool", L"here", L"sendtogame", L"undohistory", L"timelinesound", L"motionpaths", L"ocean", L"fracture", L"cloth", L"dynamicpaint", L"hair", L"curvetext", L"retopo", L"viewlayer", L"renderlayers", L"override", L"panes", L"pencilmod", L"lineart", L"lightlink", L"holdout", L"lightpaths", L"livetrace", L"udim", L"autorig", L"alembic", L"source1", L"realtime", L"trackcamera", L"gputrace"
};

void shell::console_wrap_text ( const wchar_t* text, int32_t width, base::list < base::text >& out ) {

	out.clear ( );

	const wchar_t* at = text ? text : L"";

	while ( true ) {

		const wchar_t* line_end = at;

		while ( *line_end && *line_end != L'\n' )
			line_end++;

		const wchar_t* start = at;

		while ( start < line_end ) {

			const wchar_t* stop = start;
			const wchar_t* space = nullptr;

			while ( stop < line_end && stop - start < width ) {

				if ( *stop == L' ' )
					space = stop;

				stop++;

			}

			if ( stop < line_end && space && space > start )
				stop = space;

			wchar_t piece [ 512 ] = { };
			int32_t n = 0;

			for ( const wchar_t* p = start; p < stop && n < 511; p++ )
				piece [ n++ ] = *p;

			out.push ( base::text ( piece ) );
			start = stop;

			while ( start < line_end && *start == L' ' )
				start++;

		}

		if ( line_end == at )
			out.push ( base::text ( L"" ) );

		if ( !*line_end )
			break;

		at = line_end + 1;

	}

}

bool shell::console_split_args ( const wchar_t* text, base::list < base::text >& keys, base::list < base::text >& values ) {

	keys.clear ( );
	values.clear ( );

	const wchar_t* at = text ? text : L"";

	while ( *at ) {

		while ( *at == L' ' || *at == L'\t' )
			at++;

		if ( !*at )
			break;

		wchar_t key [ 64 ] = { };
		wchar_t value [ 1024 ] = { };
		int32_t n = 0;

		while ( *at && *at != L'=' && *at != L' ' && n < 63 )
			key [ n++ ] = *at++;

		if ( *at != L'=' )
			return false;

		at++;
		n = 0;

		if ( *at == L'"' ) {

			at++;

			while ( *at && *at != L'"' && n < 1023 )
				value [ n++ ] = *at++;

			if ( *at == L'"' )
				at++;

		} else
			while ( *at && *at != L' ' && *at != L'\t' && n < 1023 )
				value [ n++ ] = *at++;

		keys.push ( base::text ( key ) );
		values.push ( base::text ( value ) );

	}

	return true;

}

void shell::app::console_print ( const wchar_t* text, console_kind kind ) {

	base::list < base::text > pieces;

	console_wrap_text ( text, console_wrap, pieces );

	for ( const base::text& piece : pieces ) {

		if ( console.lines.count ( ) >= console_line_limit )
			console.lines.remove_range ( 0, static_cast < size_t > ( console_line_limit / 4 ) );

		console_line& line = console.lines.emplace ( );

		line.text = piece;
		line.kind = kind;

	}

	console.stick = true;
	pending = base::max ( pending, 2 );

}

void shell::app::console_toggle ( ) {

	console.open = !console.open;

	if ( console.open ) {

		shortcuts_open = false;
		console.focus_input = true;

		if ( !console.greeted ) {

			console.greeted = true;
			console_print ( L"Kiln console. Type a command and press Enter.", console_kind::GUIDE );
			console_print ( L"help explains the console, tools lists every tool, help <tool> shows a tool's inputs. Tab completes, Up and Down step through what you typed before.", console_kind::GUIDE );

		}

	}

	pending = base::max ( pending, 3 );

}

void shell::app::console_help ( const wchar_t* topic ) {

	if ( !topic || !*topic ) {

		const wchar_t* guide [ 11 ] = {
			L"model_<tool> key=value ...   run any tool, like model_geometry op=bevel amount=0.5; quote values with spaces",
			L"<script command> ...         every capture-script command works, like modelselect mesh 0 or simulate bake 48",
			L"help <tool or word>          what a tool does and the inputs it takes",
			L"tools [word]                 list the tools, or only those whose name or description has the word",
			L"set name value               keep a value; write $name anywhere to use it",
			L"vars                         list the values you set",
			L"repeat N command             run a command N times; $i counts from 0",
			L"run path.txt                 run every line of a text file; lines starting with # are skipped",
			L"echo text                    print text, with $names filled in",
			L"clear                        empty the console",
			L"Every tool here is also in the finder (Ctrl+K) with a form, and most are in the menus."
		};

		for ( const wchar_t* line : guide )
			console_print ( line, console_kind::GUIDE );

		return;

	}

	if ( !finder.built )
		build_finder ( );

	for ( const finder_entry& entry : finder.entries ) {

		if ( !base::same_text ( entry.name.get ( ), topic ) && !base::same_text ( entry.title.get ( ), topic ) )
			continue;

		base::writer head;

		head.add ( entry.name.get ( ) ).add ( L"  (" ).add ( entry.title.get ( ) ).add ( L")" );
		console_print ( head.text ( ), console_kind::OUTPUT );
		console_print ( entry.about.get ( ), console_kind::GUIDE );

		for ( const finder_input& input : entry.inputs ) {

			base::writer line;

			line.add ( L"  " ).add ( input.name.get ( ) ).add ( input.needed ? L" (needed)" : L"" ).add ( L": " ).add ( input.about.get ( ) );
			console_print ( line.text ( ), console_kind::GUIDE );

		}

		return;

	}

	for ( const wchar_t* word : console_words )
		if ( base::same_text ( word, topic ) ) {

			base::writer line;

			line.add ( topic ).add ( L" is a script command. It takes the same words as in a capture script; run it with no words to see what it reports, or look for the matching tool with tools " ).add ( topic + ( base::starts_with ( topic, base::text_length ( topic ), L"model" ) ? 5 : 0 ) );
			console_print ( line.text ( ), console_kind::GUIDE );

			return;

		}

	console_print ( L"Nothing by that name. Try tools to list them.", console_kind::FAILURE );

}

bool shell::app::console_call ( int32_t entry, const wchar_t* rest ) {

	base::list < base::text > keys;
	base::list < base::text > values;

	if ( !console_split_args ( rest, keys, values ) ) {

		console_print ( L"Give the tool's inputs as key=value, like op=bevel amount=0.5. help <tool> lists them.", console_kind::FAILURE );

		return false;

	}

	base::list < plugin::mcp_argument > passed;

	for ( int32_t i = 0; i < keys.count ( ); i++ ) {

		plugin::mcp_argument& argument = passed.emplace ( );

		argument.key = keys [ static_cast < size_t > ( i ) ].get ( );
		argument.value = values [ static_cast < size_t > ( i ) ].get ( );

	}

	base::text reply;
	bool ok = call_tool ( entry, passed.data ( ), passed.count ( ), reply );

	console_print ( reply.get ( ) ? reply.get ( ) : L"", ok ? console_kind::OUTPUT : console_kind::FAILURE );

	return ok;

}

bool shell::app::console_run ( const wchar_t* line, int32_t depth ) {

	if ( depth > console_depth_limit ) {

		console_print ( L"Scripts call each other too deeply.", console_kind::FAILURE );

		return false;

	}

	base::writer expanded;

	for ( const wchar_t* at = line ? line : L""; *at; ) {

		if ( *at != L'$' ) {

			expanded.add ( *at++ );

			continue;

		}

		wchar_t name [ 64 ] = { };
		int32_t n = 0;
		const wchar_t* after = at + 1;

		while ( ( ( *after >= L'a' && *after <= L'z' ) || ( *after >= L'A' && *after <= L'Z' ) || ( *after >= L'0' && *after <= L'9' ) || *after == L'_' ) && n < 63 )
			name [ n++ ] = *after++;

		const wchar_t* found = nullptr;

		for ( const console_variable& variable : console.variables )
			if ( base::same_text ( variable.name.get ( ), name ) )
				found = variable.value.get ( );

		if ( n && found ) {

			expanded.add ( found );
			at = after;

		} else
			expanded.add ( *at++ );

	}

	const wchar_t* text = expanded.text ( );

	while ( *text == L' ' || *text == L'\t' )
		text++;

	if ( !*text || *text == L'#' )
		return true;

	wchar_t word [ 128 ] = { };
	int32_t n = 0;

	while ( *text && *text != L' ' && *text != L'\t' && n < 127 )
		word [ n++ ] = *text++;

	while ( *text == L' ' || *text == L'\t' )
		text++;

	const wchar_t* rest = text;

	if ( base::same_text ( word, L"help" ) ) {

		console_help ( rest );

		return true;

	}

	if ( base::same_text ( word, L"clear" ) ) {

		console.lines.clear ( );

		return true;

	}

	if ( base::same_text ( word, L"echo" ) ) {

		console_print ( rest, console_kind::OUTPUT );

		return true;

	}

	if ( base::same_text ( word, L"tools" ) ) {

		if ( !finder.built )
			build_finder ( );

		int32_t shown = 0;

		for ( const finder_entry& entry : finder.entries ) {

			if ( *rest && !base::contains_folded ( entry.name.get ( ), rest ) && !base::contains_folded ( entry.about.get ( ), rest ) )
				continue;

			base::writer row;

			row.add ( entry.name.get ( ) );

			for ( int32_t pad = entry.name.size ( ); pad < 28; pad++ )
				row.add ( L' ' );

			row.add ( entry.summary.get ( ) );
			console_print ( row.text ( ), console_kind::OUTPUT );
			shown++;

		}

		base::writer total;

		total.number ( shown ).add ( shown == 1 ? L" tool" : L" tools" );
		console_print ( total.text ( ), console_kind::GUIDE );

		return true;

	}

	if ( base::same_text ( word, L"set" ) ) {

		wchar_t name [ 64 ] = { };
		int32_t k = 0;

		while ( *rest && *rest != L' ' && k < 63 )
			name [ k++ ] = *rest++;

		while ( *rest == L' ' )
			rest++;

		if ( !name [ 0 ] ) {

			console_print ( L"set name value", console_kind::FAILURE );

			return false;

		}

		for ( console_variable& variable : console.variables )
			if ( base::same_text ( variable.name.get ( ), name ) ) {

				variable.value = base::text ( rest );

				return true;

			}

		if ( console.variables.count ( ) >= console_variable_limit ) {

			console_print ( L"Too many values; clear some with set name and nothing after it.", console_kind::FAILURE );

			return false;

		}

		console_variable& made = console.variables.emplace ( );

		made.name = base::text ( name );
		made.value = base::text ( rest );

		return true;

	}

	if ( base::same_text ( word, L"vars" ) ) {

		for ( const console_variable& variable : console.variables ) {

			base::writer row;

			row.add ( L"$" ).add ( variable.name.get ( ) ).add ( L" = " ).add ( variable.value.get ( ) );
			console_print ( row.text ( ), console_kind::OUTPUT );

		}

		if ( console.variables.empty ( ) )
			console_print ( L"No values yet. set name value keeps one.", console_kind::GUIDE );

		return true;

	}

	if ( base::same_text ( word, L"repeat" ) ) {

		double count = 0.0;
		wchar_t number [ 32 ] = { };
		int32_t k = 0;

		while ( *rest && *rest != L' ' && k < 31 )
			number [ k++ ] = *rest++;

		while ( *rest == L' ' )
			rest++;

		if ( !base::parse_real ( number, count ) || count < 0.0 || !*rest ) {

			console_print ( L"repeat N command, like repeat 4 modelgeometry extrude 2", console_kind::FAILURE );

			return false;

		}

		int32_t times = base::min ( static_cast < int32_t > ( count ), console_repeat_limit );
		bool ok = true;

		for ( int32_t i = 0; i < times && ok; i++ ) {

			base::writer index;

			index.number ( i );
			console_run ( base::writer ( ).add ( L"set i " ).add ( index.text ( ) ).text ( ), depth + 1 );
			ok = console_run ( rest, depth + 1 );

		}

		return ok;

	}

	if ( base::same_text ( word, L"run" ) ) {

		base::list < uint8_t > bytes;

		if ( !*rest || !disk::read_bytes_from_disk ( rest, bytes ) ) {

			console_print ( L"Could not read that file. run path.txt runs one command per line.", console_kind::FAILURE );

			return false;

		}

		models::editor* runner = tool ? static_cast < models::editor* > ( tool ) : nullptr;

		if ( !runner ) {

			console_print ( L"Scripts run once a model editor is open.", console_kind::FAILURE );

			return false;

		}

		base::writer program;
		base::list < wchar_t > report;

		for ( const console_variable& variable : console.variables )
			program.add ( L"set " ).add ( variable.name.get ( ) ).add ( L" " ).add ( variable.value.get ( ) ).add ( L"\n" );

		for ( uint8_t value : bytes )
			if ( value != '\r' )
				program.add ( static_cast < wchar_t > ( value ) );

		bool ok = runner->model_script ( program.text ( ), report );
		int32_t lines = 0;
		base::writer row;

		for ( const wchar_t* at = report.data ( ); at && *at; at++ ) {

			if ( *at != L'\n' ) {

				row.add ( *at );

				continue;

			}

			console_print ( row.text ( ), console_kind::OUTPUT );
			row.clear ( );
			lines++;

		}

		if ( row.size ( ) ) {

			console_print ( row.text ( ), console_kind::OUTPUT );
			lines++;

		}

		base::writer done;

		done.add ( ok ? L"Ran " : L"Stopped or failed after " ).number ( lines ).add ( lines == 1 ? L" command" : L" commands" );
		console_print ( done.text ( ), ok ? console_kind::GUIDE : console_kind::FAILURE );

		return ok;

	}

	if ( !finder.built )
		build_finder ( );

	for ( int32_t e = 0; e < finder.entries.count ( ); e++ )
		if ( base::same_text ( finder.entries [ static_cast < size_t > ( e ) ].name.get ( ), word ) )
			return console_call ( e, rest );

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;
	base::text before = editor ? editor->model_save_note : base::text ( L"" );

	if ( editor )
		editor->model_save_note = base::text ( L"" );

	if ( !text_command ( word, rest ) ) {

		if ( editor )
			editor->model_save_note = before;

		base::writer problem;

		problem.add ( L"Unknown command " ).add ( word ).add ( L". help explains the console and tools lists every tool." );
		console_print ( problem.text ( ), console_kind::FAILURE );

		return false;

	}

	if ( editor && !editor->model_save_note.empty ( ) )
		console_print ( editor->model_save_note.get ( ), console_kind::OUTPUT );
	else
		console_print ( L"Done.", console_kind::OUTPUT );

	pending = base::max ( pending, 3 );

	return true;

}

void shell::app::console_complete ( ) {

	plugin::field& input = console.input;
	wchar_t word [ 128 ] = { };
	int32_t n = 0;

	while ( n < input.length && input.text [ n ] != L' ' && n < 127 ) {

		word [ n ] = input.text [ n ];
		n++;

	}

	if ( !n || n < input.length )
		return;

	if ( !finder.built )
		build_finder ( );

	base::list < const wchar_t* > matches;

	for ( const finder_entry& entry : finder.entries )
		if ( base::starts_with ( entry.name.get ( ), entry.name.size ( ), word ) )
			matches.push ( entry.name.get ( ) );

	for ( const wchar_t* candidate : console_words )
		if ( base::starts_with ( candidate, base::text_length ( candidate ), word ) )
			matches.push ( candidate );

	if ( matches.empty ( ) )
		return;

	int32_t common = base::text_length ( matches [ 0 ] );

	for ( const wchar_t* candidate : matches ) {

		int32_t k = 0;

		while ( k < common && candidate [ k ] && candidate [ k ] == matches [ 0 ] [ k ] )
			k++;

		common = k;

	}

	wchar_t filled [ 160 ] = { };

	for ( int32_t k = 0; k < common && k < 158; k++ )
		filled [ k ] = matches [ 0 ] [ k ];

	if ( matches.count ( ) == 1 )
		filled [ common ] = L' ';

	set_field_text ( input, filled );

	if ( matches.count ( ) > 1 ) {

		base::writer listed;

		for ( int32_t i = 0; i < matches.count ( ) && i < 24; i++ )
			listed.add ( i ? L"  " : L"" ).add ( matches [ static_cast < size_t > ( i ) ] );

		if ( matches.count ( ) > 24 )
			listed.add ( L"  and " ).number ( matches.count ( ) - 24 ).add ( L" more" );

		console_print ( listed.text ( ), console_kind::GUIDE );

	}

}

bool shell::app::console_key ( uint32_t code ) {

	if ( !console.open || finder.open )
		return false;

	if ( code == keys::ESCAPE && console.input.length == 0 ) {

		console.open = false;
		focus_id = 0;
		focused_field = nullptr;
		pending = base::max ( pending, 3 );

		return true;

	}

	if ( focused_field != &console.input )
		return false;

	if ( code == keys::TAB ) {

		console_complete ( );

		return true;

	}

	if ( code == keys::UP || code == keys::DOWN ) {

		int32_t count = console.history.count ( );

		if ( !count )
			return true;

		if ( code == keys::UP )
			console.history_at = console.history_at < 0 ? count - 1 : base::max ( console.history_at - 1, 0 );
		else
			console.history_at = console.history_at < 0 ? -1 : ( console.history_at + 1 >= count ? -1 : console.history_at + 1 );

		set_field_text ( console.input, console.history_at < 0 ? L"" : console.history [ static_cast < size_t > ( console.history_at ) ].get ( ) );

		return true;

	}

	return false;

}

void shell::app::draw_console ( math::rect area ) {

	canvas.fill ( area, 0.0f, ink ( plugin::tone::BASE ) );

	float column = base::min ( area.w - 48.0f, 1100.0f );
	float left = math::round ( area.center ( ).x - column * 0.5f );
	float y = area.y + 24.0f;

	canvas.text ( L"Console", render::font::DISPLAY, math::vec2 ( left, y + 12.0f ), ink ( plugin::tone::TITLE ) );

	if ( button ( make_id ( "console_close" ), math::rect ( left + column - 90.0f, y, 90.0f, 30.0f ), L"Close", icons::CLOSE, false ) )
		console.open = false;

	if ( button ( make_id ( "console_clear" ), math::rect ( left + column - 190.0f, y, 94.0f, 30.0f ), L"Clear", icons::REMOVE, false ) )
		console.lines.clear ( );

	if ( button ( make_id ( "console_help" ), math::rect ( left + column - 290.0f, y, 94.0f, 30.0f ), L"Help", icons::INFO, false ) )
		console_run ( L"help", 0 );

	y += 40.0f;
	canvas.text ( L"Run any tool or script command by typing it. Tab completes, Up and Down bring back earlier lines, Esc on an empty line closes the console.", render::font::SMALL, math::vec2 ( left, y + 8.0f ), ink ( plugin::tone::INK_SOFT ), render::align::LEFT, column );
	y += 26.0f;

	math::rect input_area ( left, area.bottom ( ) - 48.0f, column, 32.0f );
	math::rect output ( left, y, column, input_area.y - y - 10.0f );
	uint64_t output_id = make_id ( "console_output" );
	float content = static_cast < float > ( console.lines.count ( ) ) * console_row + 16.0f;
	float most = base::max ( content - output.h, 0.0f );
	float wheel = take_wheel ( output_id );

	canvas.outline ( output, theme::radius, ink ( plugin::tone::SUNKEN ), 1.0f, ink ( plugin::tone::LINE ) );
	scroll_region ( output_id, output );

	if ( wheel != 0.0f ) {

		console.scroll.offset = base::clamp ( console.scroll.offset - wheel * console_row * 3.0f, 0.0f, most );
		console.stick = console.scroll.offset >= most - 1.0f;

	}

	if ( console.stick )
		console.scroll.offset = most;

	console.scroll.offset = base::clamp ( console.scroll.offset, 0.0f, most );
	canvas.push_clip ( math::rect ( output.x + 2.0f, output.y + 2.0f, output.w - 4.0f, output.h - 4.0f ) );

	for ( int32_t i = 0; i < console.lines.count ( ); i++ ) {

		float row_y = output.y + 8.0f + static_cast < float > ( i ) * console_row - console.scroll.offset;

		if ( row_y + console_row < output.y || row_y > output.bottom ( ) )
			continue;

		const console_line& line = console.lines [ static_cast < size_t > ( i ) ];
		plugin::tone tone = line.kind == console_kind::INPUT ? plugin::tone::ACCENT : line.kind == console_kind::FAILURE ? plugin::tone::DANGER : line.kind == console_kind::GUIDE ? plugin::tone::INK_SOFT : plugin::tone::INK;

		canvas.text ( line.text.get ( ), render::font::MONO, math::vec2 ( output.x + 12.0f, row_y + console_row * 0.5f ), ink ( tone ), render::align::LEFT, output.w - 24.0f );

	}

	canvas.pop_clip ( );

	uint64_t input_id = make_id ( "console_input" );

	if ( console.focus_input ) {

		focus ( input_id, console.input, false );
		console.focus_input = false;

	}

	if ( text_field ( input_id, console.input, input_area, L"Type a command, like help, tools bevel or model_select rule=linked", icons::CONSOLE, render::font::MONO ) ) {

		base::text line ( console.input.text );

		if ( line.size ( ) ) {

			if ( console.history.count ( ) >= console_history_limit )
				console.history.remove_at ( 0 );

			console.history.push ( line );
			console.history_at = -1;

			base::writer echo;

			echo.add ( L"> " ).add ( line.get ( ) );
			console_print ( echo.text ( ), console_kind::INPUT );
			set_field_text ( console.input, L"" );
			console_run ( line.get ( ), 0 );

		}

		console.focus_input = true;

	}

	base::writer hint;
	int32_t shown = 0;

	if ( console.input.length ) {

		wchar_t word [ 128 ] = { };
		int32_t n = 0;

		while ( n < console.input.length && console.input.text [ n ] != L' ' && n < 127 ) {

			word [ n ] = console.input.text [ n ];
			n++;

		}

		if ( !finder.built )
			build_finder ( );

		for ( const finder_entry& entry : finder.entries )
			if ( shown < 1 && base::same_text ( entry.name.get ( ), word ) ) {

				hint.add ( entry.summary.get ( ) ).add ( L"  Inputs:" );

				for ( const finder_input& input : entry.inputs )
					hint.add ( L" " ).add ( input.name.get ( ) ).add ( L"=" );

				shown++;

			}

		for ( const finder_entry& entry : finder.entries )
			if ( !shown && n == console.input.length && base::starts_with ( entry.name.get ( ), entry.name.size ( ), word ) && hint.size ( ) < 400 )
				hint.add ( hint.size ( ) ? L"  " : L"" ).add ( entry.name.get ( ) );

	}

	canvas.text ( hint.size ( ) ? hint.text ( ) : L"Enter runs the line.", render::font::SMALL, math::vec2 ( left, input_area.bottom ( ) + 9.0f ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, column );

}