#include "editor/tools/addons/addons.h"
#include "editor/tools/mcp/mcp.h"
#include "shell/console/console.h"
#include "assets/expression/expression.h"
#include "platform/files/files.h"
#include "editor/shared/disk/disk.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::addon_lookup ( void* context, const wchar_t* name, double& value ) {

	const addon_scope* scope = static_cast < const addon_scope* > ( context );

	for ( int32_t k = scope->names.count ( ) - 1; k >= 0; k-- )
		if ( base::same_text ( scope->names [ static_cast < size_t > ( k ) ].get ( ), name ) )
			return base::parse_real ( scope->values [ static_cast < size_t > ( k ) ].get ( ), value );

	return false;

}

bool models::expand_addon_line ( const wchar_t* line, const addon_scope& scope, base::writer& out, base::text& problem ) {

	for ( const wchar_t* at = line; *at; ) {

		if ( *at == L'$' ) {

			wchar_t name [ 64 ] = { };
			int32_t n = 0;
			const wchar_t* after = at + 1;

			while ( ( ( *after >= L'a' && *after <= L'z' ) || ( *after >= L'A' && *after <= L'Z' ) || ( *after >= L'0' && *after <= L'9' ) || *after == L'_' ) && n < 63 )
				name [ n++ ] = *after++;

			const wchar_t* found = nullptr;

			for ( int32_t k = scope.names.count ( ) - 1; k >= 0 && !found; k-- )
				if ( base::same_text ( scope.names [ static_cast < size_t > ( k ) ].get ( ), name ) )
					found = scope.values [ static_cast < size_t > ( k ) ].get ( );

			if ( !n || !found ) {

				problem = base::text ( base::writer ( ).add ( L"no input called $" ).add ( name ).text ( ) );

				return false;

			}

			out.add ( found );
			at = after;

			continue;

		}

		if ( *at == L'{' ) {

			wchar_t text [ 256 ] = { };
			int32_t n = 0;
			const wchar_t* after = at + 1;

			while ( *after && *after != L'}' && n < 255 )
				text [ n++ ] = *after++;

			double value = 0.0;
			base::text failed;

			if ( *after != L'}' || !assets::evaluate_expression ( text, addon_lookup, const_cast < addon_scope* > ( &scope ), value, failed ) ) {

				problem = base::text ( base::writer ( ).add ( L"cannot work out {" ).add ( text ).add ( L"}" ).text ( ) );

				return false;

			}

			out.fixed ( value, 4 );
			at = after + 1;

			continue;

		}

		out.add ( *at++ );

	}

	return true;

}

bool models::parse_addon ( const wchar_t* path, const base::list < uint8_t >& bytes, addon_entry& out ) {

	out = addon_entry ( );
	out.path = base::text ( path );

	base::list < wchar_t > current;

	for ( int32_t i = 0; i <= bytes.count ( ); i++ ) {

		uint8_t value = i < bytes.count ( ) ? bytes [ static_cast < size_t > ( i ) ] : static_cast < uint8_t > ( '\n' );

		if ( value == '\r' )
			continue;

		if ( value != '\n' ) {

			current.push ( static_cast < wchar_t > ( value ) );

			continue;

		}

		current.push ( 0 );

		const wchar_t* line = current.data ( );

		while ( *line == L' ' || *line == L'\t' )
			line++;

		if ( base::starts_with ( line, base::text_length ( line ), L"name:" ) || base::starts_with ( line, base::text_length ( line ), L"about:" ) || base::starts_with ( line, base::text_length ( line ), L"menu:" ) || base::starts_with ( line, base::text_length ( line ), L"input:" ) ) {

			const wchar_t* value_at = line;

			while ( *value_at && *value_at != L':' )
				value_at++;

			value_at++;

			while ( *value_at == L' ' )
				value_at++;

			if ( line [ 0 ] == L'n' )
				out.name = base::text ( value_at );
			else if ( line [ 0 ] == L'a' )
				out.about = base::text ( value_at );
			else if ( line [ 0 ] == L'm' )
				out.menu = base::text ( value_at );
			else if ( out.inputs.count ( ) < addon_input_limit ) {

				addon_input& input = out.inputs.emplace ( );
				wchar_t word [ 64 ] = { };
				int32_t n = 0;

				while ( *value_at && *value_at != L' ' && n < 63 )
					word [ n++ ] = *value_at++;

				input.name = base::text ( word );

				while ( *value_at == L' ' )
					value_at++;

				n = 0;

				wchar_t fallback [ 64 ] = { };

				while ( *value_at && *value_at != L' ' && n < 63 )
					fallback [ n++ ] = *value_at++;

				input.fallback = base::text ( fallback );

				while ( *value_at == L' ' )
					value_at++;

				input.about = base::text ( value_at );

			}

		} else if ( *line && *line != L'#' && out.lines.count ( ) < addon_line_limit )
			out.lines.push ( base::text ( line ) );

		current.clear ( );

	}

	return !out.name.empty ( ) && !out.lines.empty ( );

}

int32_t models::editor::find_addon ( const wchar_t* name ) {

	for ( int32_t a = 0; name && a < model_addons.count ( ); a++ )
		if ( base::same_text ( model_addons [ static_cast < size_t > ( a ) ].name.get ( ), name ) )
			return a;

	return -1;

}

bool models::editor::model_addon_load ( const wchar_t* folder, base::writer& note ) {

	base::list < platform::folder_entry > entries;

	model_addons.clear ( );
	model_addons_loaded = true;
	model_addon_revision++;

	if ( folder && *folder )
		model_addon_folder = base::text ( folder );

	if ( model_addon_folder.empty ( ) || !platform::list_folder ( model_addon_folder.get ( ), entries ) ) {

		note.add ( L"No add-ons folder to read" );

		return false;

	}

	int32_t skipped = 0;

	for ( const platform::folder_entry& entry : entries ) {

		if ( entry.folder || !base::ends_with_folded ( entry.name.get ( ), L".addon" ) || model_addons.count ( ) >= addon_limit )
			continue;

		base::writer path;
		const wchar_t* root = model_addon_folder.get ( );
		int32_t length = base::text_length ( root );
		base::list < uint8_t > bytes;
		addon_entry made;

		path.add ( root );

		if ( length && root [ length - 1 ] != L'\\' && root [ length - 1 ] != L'/' )
			path.add ( L"/" );

		path.add ( entry.name.get ( ) );

		if ( disk::read_bytes_from_disk ( path.text ( ), bytes ) && parse_addon ( path.text ( ), bytes, made ) && find_addon ( made.name.get ( ) ) < 0 )
			model_addons.push ( static_cast < addon_entry&& > ( made ) );
		else
			skipped++;

	}

	note.add ( L"Loaded " ).number ( model_addons.count ( ) ).add ( model_addons.count ( ) == 1 ? L" add-on from " : L" add-ons from " ).add ( model_addon_folder.get ( ) );

	if ( skipped )
		note.add ( L"; " ).number ( skipped ).add ( L" files lacked a name: line or any commands" );

	return true;

}

bool models::editor::model_addon_run ( int32_t index, const plugin::mcp_argument* args, int32_t count, base::writer& note ) {

	if ( index < 0 || index >= model_addons.count ( ) ) {

		note.add ( L"No such add-on." );

		return false;

	}

	const addon_entry addon = model_addons [ static_cast < size_t > ( index ) ];

	if ( !addon.enabled ) {

		note.add ( L"The add-on " ).add ( addon.name.get ( ) ).add ( L" is turned off; enable it first." );

		return false;

	}

	addon_scope scope;

	for ( const addon_input& input : addon.inputs ) {

		const wchar_t* given = nullptr;

		for ( int32_t a = 0; a < count; a++ )
			if ( args [ a ].key && base::same_text ( args [ a ].key, input.name.get ( ) ) && args [ a ].value && *args [ a ].value )
				given = args [ a ].value;

		scope.names.push ( input.name );
		scope.values.push ( base::text ( given ? given : input.fallback.get ( ) ) );

	}

	int32_t ran = 0;
	base::text last;
	bool held = model_journal_hold == 0;

	if ( held )
		model_scene_watch ( nullptr );

	model_journal_hold++;

	auto release = [ & ] ( ) {

		model_journal_hold--;

		if ( held )
			model_scene_watch ( base::writer ( ).add ( L"Add-on " ).add ( addon.name.get ( ) ).text ( ) );

	};

	for ( const base::text& raw : addon.lines ) {

		const wchar_t* line = raw.get ( );
		int32_t times = 1;
		bool looped = false;

		if ( base::starts_with ( line, base::text_length ( line ), L"repeat " ) ) {

			base::writer head;
			base::text problem;
			const wchar_t* after = line + 7;
			wchar_t number [ 64 ] = { };
			int32_t n = 0;

			while ( *after && *after != L' ' && n < 63 )
				number [ n++ ] = *after++;

			while ( *after == L' ' )
				after++;

			double value = 0.0;

			if ( !expand_addon_line ( number, scope, head, problem ) || !base::parse_real ( head.text ( ), value ) ) {

				note.add ( addon.name.get ( ) ).add ( L" stopped: repeat needs a count, " ).add ( problem.get ( ) ? problem.get ( ) : L"" );
				release ( );

				return false;

			}

			times = base::max ( 0, base::min ( static_cast < int32_t > ( value ), 1000 ) );
			line = after;
			looped = true;

		}

		for ( int32_t i = 0; i < times; i++ ) {

			if ( looped ) {

				scope.names.push ( base::text ( L"i" ) );
				scope.values.push ( base::text ( base::writer ( ).number ( i ).text ( ) ) );

			}

			base::writer expanded;
			base::text problem;
			bool expanded_ok = expand_addon_line ( line, scope, expanded, problem );

			if ( looped ) {

				scope.names.pop ( );
				scope.values.pop ( );

			}

			if ( !expanded_ok ) {

				note.add ( addon.name.get ( ) ).add ( L" stopped: " ).add ( problem.get ( ) );
				release ( );

				return false;

			}

			wchar_t word [ 128 ] = { };
			int32_t n = 0;
			const wchar_t* text = expanded.text ( );

			while ( *text && *text != L' ' && n < 127 )
				word [ n++ ] = *text++;

			while ( *text == L' ' )
				text++;

			bool ok = false;
			int32_t tool = -1;

			for ( int32_t k = 0; k < model_mcp_count && tool < 0; k++ ) {

				const char* candidate = model_mcp_tools [ k ].name;
				int32_t c = 0;

				while ( candidate [ c ] && word [ c ] && static_cast < wchar_t > ( candidate [ c ] ) == word [ c ] )
					c++;

				if ( !candidate [ c ] && !word [ c ] )
					tool = k;

			}

			if ( tool >= 0 ) {

				base::list < base::text > keys;
				base::list < base::text > values;
				base::list < plugin::mcp_argument > passed;
				base::list < wchar_t > reply;

				shell::console_split_args ( text, keys, values );

				for ( int32_t k = 0; k < keys.count ( ); k++ )
					passed.push ( plugin::mcp_argument { keys [ static_cast < size_t > ( k ) ].get ( ), values [ static_cast < size_t > ( k ) ].get ( ) } );

				reply.resize ( plugin::mcp_reply_room );
				reply [ 0 ] = 0;
				ok = mcp_call ( tool, passed.data ( ), passed.count ( ), reply.data ( ), reply.count ( ) );
				last = base::text ( reply.data ( ) );

			} else {

				model_save_note = base::text ( L"" );
				ok = script ( word, text );
				last = model_save_note;

			}

			if ( !ok ) {

				note.add ( addon.name.get ( ) ).add ( L" stopped at " ).add ( expanded.text ( ) ).add ( L": " ).add ( last.get ( ) ? last.get ( ) : L"the command failed" );
				release ( );

				return false;

			}

			ran++;

		}

	}

	release ( );
	note.add ( L"Ran " ).add ( addon.name.get ( ) ).add ( L": " ).number ( ran ).add ( ran == 1 ? L" command" : L" commands" );

	if ( last.get ( ) && *last.get ( ) )
		note.add ( L"; last: " ).add ( last.get ( ) );

	return true;

}

bool models::editor::model_addon_tool ( const wchar_t* op, const wchar_t* name, const wchar_t* folder, const wchar_t* values, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"folder" ) || base::same_text ( verb, L"reload" ) )
		return model_addon_load ( folder, note );

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"Add-ons: " ).number ( model_addons.count ( ) ).add ( model_addon_folder.empty ( ) ? L"" : L" in " ).add ( model_addon_folder.get ( ) ? model_addon_folder.get ( ) : L"" );

		for ( const addon_entry& addon : model_addons ) {

			note.add ( L"\n" ).add ( addon.name.get ( ) ).add ( addon.enabled ? L"" : L" (off)" ).add ( L": " ).add ( addon.about.get ( ) ? addon.about.get ( ) : L"" );

			for ( const addon_input& input : addon.inputs )
				note.add ( L"; " ).add ( input.name.get ( ) ).add ( L" " ).add ( input.fallback.get ( ) );

		}

		if ( model_addons.empty ( ) )
			note.add ( L"\nAn add-on is a .addon text file: name:, about:, menu: and input: name default lines, then one command per line ($name for inputs, {expression} for maths, repeat N for loops with $i)." );

		return true;

	}

	int32_t index = find_addon ( name );

	if ( index < 0 ) {

		note.add ( L"Give the name of a loaded add-on; op list shows them." );

		return false;

	}

	if ( base::same_text ( verb, L"enable" ) || base::same_text ( verb, L"disable" ) ) {

		model_addons [ static_cast < size_t > ( index ) ].enabled = base::same_text ( verb, L"enable" );
		note.add ( L"The add-on " ).add ( name ).add ( model_addons [ static_cast < size_t > ( index ) ].enabled ? L" is on" : L" is off" );

		return true;

	}

	if ( base::same_text ( verb, L"run" ) ) {

		base::list < base::text > keys;
		base::list < base::text > found;
		base::list < plugin::mcp_argument > passed;

		if ( values && *values )
			shell::console_split_args ( values, keys, found );

		for ( int32_t k = 0; k < keys.count ( ); k++ )
			passed.push ( plugin::mcp_argument { keys [ static_cast < size_t > ( k ) ].get ( ), found [ static_cast < size_t > ( k ) ].get ( ) } );

		return model_addon_run ( index, passed.data ( ), passed.count ( ), note );

	}

	note.add ( L"Add-on ops: list, folder, reload, run, enable, disable." );

	return false;

}