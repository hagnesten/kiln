#include "shell/actions/actions.h"
#include "shell/app/app.h"
#include "shell/workspaces/workspaces.h"
#include "shell/finder/finder.h"
#include "editor/core/core.h"
#include "editor/tools/addons/addons.h"
#include "base/strings/strings.h"

void shell::split_action_args ( const wchar_t* args, base::list < base::text >& names, base::list < base::text >& values ) {

	names.clear ( );
	values.clear ( );

	const wchar_t* at = args ? args : L"";

	while ( *at && names.count ( ) < action_arg_room ) {

		wchar_t name [ 64 ] = { };
		wchar_t value [ 256 ] = { };
		int32_t n = 0;

		while ( *at && *at != L'=' && *at != L';' && n < 63 )
			name [ n++ ] = *at++;

		n = 0;

		if ( *at == L'=' ) {

			at++;

			while ( *at && *at != L';' && n < 255 )
				value [ n++ ] = *at++;

		}

		if ( *at == L';' )
			at++;

		if ( !name [ 0 ] )
			continue;

		names.push ( base::text ( name ) );
		values.push ( base::text ( value ) );

	}

}

void shell::app::reset_bindings ( ) {

	for ( int32_t i = 0; i < key_action_count; i++ ) {

		bindings [ i ] [ 0 ] = key_actions [ i ].first;
		bindings [ i ] [ 1 ] = key_actions [ i ].second;

	}

	bindings_ready = true;

}

void shell::app::ensure_bindings ( ) {

	if ( bindings_ready )
		return;

	reset_bindings ( );
	load_bindings ( );

}

int32_t shell::app::finder_entry_of ( const char* name ) {

	if ( !finder.built )
		build_finder ( );

	base::text wide;

	finder_wide ( name, wide );

	for ( int32_t e = 0; e < finder.entries.count ( ); e++ )
		if ( base::same_text ( finder.entries [ static_cast < size_t > ( e ) ].name.get ( ), wide.get ( ) ) )
			return e;

	return -1;

}

bool shell::app::call_tool ( int32_t entry, const plugin::mcp_argument* args, int32_t count, base::text& reply ) {

	if ( !tool || entry < 0 || entry >= finder.entries.count ( ) )
		return false;

	base::list < wchar_t > buffer;

	buffer.resize ( plugin::mcp_reply_room );
	buffer [ 0 ] = 0;

	models::editor* editor = static_cast < models::editor* > ( tool );
	int32_t before = editor->model_steps.at;
	int32_t target = finder.entries [ static_cast < size_t > ( entry ) ].index;
	bool ok = false;

	if ( target >= effects_index_base ) {

		ok = effects && effects->mcp_call ( target - effects_index_base, args, count, buffer.data ( ), buffer.count ( ) );

		if ( ok )
			apply_workspace ( static_cast < int32_t > ( workspace::EFFECTS ) );

	} else if ( target >= models::addon_index_base ) {

		base::writer note;

		ok = editor->model_addon_run ( target - models::addon_index_base, args, count, note );
		base::copy_text ( note.text ( ), buffer.data ( ), buffer.count ( ) );

	} else
		ok = tool->mcp_call ( target, args, count, buffer.data ( ), buffer.count ( ) );

	if ( ok )
		adjust_record ( entry, before, args, count );

	if ( editor->model_workspace_request >= 0 ) {

		apply_workspace ( editor->model_workspace_request );
		editor->model_workspace_request = -1;

	}

	reply = base::text ( buffer [ 0 ] ? buffer.data ( ) : ( ok ? L"Done." : L"The command failed." ) );
	log ( ok ? plugin::note::GOOD : plugin::note::FAIL, reply.get ( ) );
	pending = base::max ( pending, 3 );

	return ok;

}

void shell::app::open_finder_at ( int32_t entry, const wchar_t* args ) {

	if ( entry < 0 || entry >= finder.entries.count ( ) )
		return;

	open_finder ( finder.entries [ static_cast < size_t > ( entry ) ].title.get ( ) );
	finder.want_entry = entry;
	finder.prefill = base::text ( args ? args : L"" );

}

void shell::app::run_action ( int32_t action ) {

	if ( action < 0 || action >= key_action_count || !key_actions [ action ].id )
		return;

	const key_action& item = key_actions [ action ];

	if ( !item.tool ) {

		switch ( key_app_action ( item.id ) ) {

			case app_action::FINDER:
				if ( finder.open )
					close_finder ( );
				else
					open_finder ( nullptr );
				break;

			case app_action::OPEN_FILE:
				pending_request = request::OPEN_FILE;
				break;

			case app_action::OPEN_ARCHIVE:
				pending_request = request::OPEN_ARCHIVE;
				break;

			case app_action::THEME:
				set_light ( !light );
				break;

			case app_action::WATCH:
				watch_toggle ( );
				break;

			case app_action::FULLSCREEN:
				fullscreen = !fullscreen;
				pending_request = fullscreen ? request::FULLSCREEN : request::WINDOWED;
				break;

			case app_action::SHORTCUTS:
				shortcuts_open = !shortcuts_open;
				break;

			case app_action::TOUR:
				tour_step = 0;
				break;

			case app_action::CONSOLE:
				console_toggle ( );
				break;

			case app_action::ASSETS:
				if ( assets_open )
					assets_open = false;
				else
					open_asset_browser ( nullptr );
				break;

			default:
				break;

		}

		pending = base::max ( pending, 3 );

		return;

	}

	int32_t entry = finder_entry_of ( item.tool );

	if ( entry < 0 )
		return;

	base::list < base::text > names;
	base::list < base::text > values;
	base::list < plugin::mcp_argument > passed;
	bool complete = true;

	split_action_args ( item.args, names, values );

	models::editor* editor = static_cast < models::editor* > ( tool );
	base::writer known;

	for ( int32_t k = 0; k < values.count ( ); k++ ) {

		if ( !base::same_text ( values [ static_cast < size_t > ( k ) ].get ( ), L"@picked" ) )
			continue;

		const wchar_t* picked = editor->scene_name_of ( editor->model_scene_pick );

		values [ static_cast < size_t > ( k ) ] = base::text ( picked ? picked : L"" );

		if ( !picked || !*picked ) {

			names.remove_at ( static_cast < size_t > ( k ) );
			values.remove_at ( static_cast < size_t > ( k ) );
			k--;

		}

	}

	for ( int32_t k = 0; k < names.count ( ); k++ )
		known.add ( k ? L";" : L"" ).add ( names [ static_cast < size_t > ( k ) ].get ( ) ).add ( L"=" ).add ( values [ static_cast < size_t > ( k ) ].get ( ) );

	for ( const finder_input& input : finder.entries [ static_cast < size_t > ( entry ) ].inputs ) {

		bool given = false;

		for ( const base::text& name : names )
			given = given || base::same_text ( name.get ( ), input.name.get ( ) );

		complete = complete && ( given || !input.needed );

	}

	bool named = false;

	for ( const base::text& name : names )
		named = named || base::same_text ( name.get ( ), L"name" );

	if ( !complete || ( item.tool && base::same_text ( item.tool, "model_scene_node" ) && !named && !base::same_text ( values.empty ( ) ? L"" : values [ 0 ].get ( ), L"list" ) ) ) {

		open_finder_at ( entry, known.text ( ) );

		return;

	}

	for ( int32_t k = 0; k < names.count ( ); k++ )
		passed.push ( plugin::mcp_argument { names [ static_cast < size_t > ( k ) ].get ( ), values [ static_cast < size_t > ( k ) ].get ( ) } );

	base::text reply;

	call_tool ( entry, passed.data ( ), passed.count ( ), reply );

}

int32_t shell::app::action_for_key ( uint32_t code ) {

	ensure_bindings ( );

	for ( int32_t i = 0; i < key_action_count; i++ )
		for ( int32_t k = 0; k < 2; k++ )
			if ( chord_matches ( bindings [ i ] [ k ], code, key_control, key_shift, key_alt ) )
				return i;

	return -1;

}

bool shell::app::keymap_key ( uint32_t code ) {

	int32_t action = action_for_key ( code );

	if ( action < 0 )
		return false;

	if ( ( ( shortcuts_open || console.open || assets_open ) && key_actions [ action ].tool ) || ( focused_field && ( key_actions [ action ].tool || ( !key_control && !key_alt && !( code >= keys_function_first && code <= keys_function_last ) ) ) ) )
		return false;

	run_action ( action );

	return true;

}

void shell::app::action_shortcut ( int32_t action, base::writer& out ) {

	ensure_bindings ( );

	if ( action < 0 || action >= key_action_count )
		return;

	chord_text ( bindings [ action ] [ 0 ], out );

	if ( bindings [ action ] [ 1 ].code ) {

		out.add ( L"  " );
		chord_text ( bindings [ action ] [ 1 ], out );

	}

}