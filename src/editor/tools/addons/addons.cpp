#include "editor/tools/addons/addons.h"
#include "editor/tools/mcp/mcp.h"
#include "shell/console/console.h"
#include "editor/tools/script_engine/script_engine.h"
#include "platform/files/files.h"
#include "editor/shared/disk/disk.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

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

	script_program program;
	script_run run;
	base::text problem;

	if ( !prepare_script ( addon.lines, program, problem ) ) {

		note.add ( addon.name.get ( ) ).add ( L" cannot run: " ).add ( problem.get ( ) );

		return false;

	}

	run.program = &program;
	run.owner = this;
	run.strict = true;
	run.stop_on_fail = true;

	for ( const addon_input& input : addon.inputs ) {

		const wchar_t* given = nullptr;

		for ( int32_t a = 0; a < count; a++ )
			if ( args [ a ].key && base::same_text ( args [ a ].key, input.name.get ( ) ) && args [ a ].value && *args [ a ].value )
				given = args [ a ].value;

		run.names.push ( input.name );
		run.values.push ( base::text ( given ? given : input.fallback.get ( ) ) );

	}

	bool held = model_journal_hold == 0;

	if ( held )
		model_scene_watch ( nullptr );

	model_journal_hold++;

	bool finished = script_execute ( run, 0, program.lines.count ( ) );

	model_journal_hold--;

	if ( held )
		model_scene_watch ( base::writer ( ).add ( L"Add-on " ).add ( addon.name.get ( ) ).text ( ) );

	if ( !finished || !run.problem.empty ( ) || run.failed ) {

		note.add ( addon.name.get ( ) ).add ( L" stopped at " ).add ( run.stopped_at.get ( ) ).add ( L": " ).add ( !run.problem.empty ( ) ? run.problem.get ( ) : !run.last.empty ( ) ? run.last.get ( ) : L"the command failed" );

		return false;

	}

	note.add ( L"Ran " ).add ( addon.name.get ( ) ).add ( L": " ).number ( run.ran ).add ( run.ran == 1 ? L" command" : L" commands" );

	if ( !run.last.empty ( ) )
		note.add ( L"; last: " ).add ( run.last.get ( ) );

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
			note.add ( L"\nAn add-on is a .addon text file: name:, about:, menu: and input: name default lines, then one command per line ($name for inputs, {expression} for maths, repeat N for loops with $i, if / elif / else / end, while, set, and function ... end with return)." );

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