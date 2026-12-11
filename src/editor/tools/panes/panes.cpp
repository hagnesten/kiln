#include "editor/tools/panes/panes.h"
#include "editor/tools/graph/graph.h"
#include "editor/views/inspector/inspector.h"
#include "editor/shared/disk/disk.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"

bool models::editor::model_headless ( ) const {

	return owner && ( owner->argument ( L"--capture" ) || owner->argument ( L"--self-test" ) || owner->argument ( L"--script-file" ) || owner->argument ( L"--mcp" ) );

}

bool models::editor::model_layout_file ( base::writer& out ) const {

	wchar_t folder [ layout_path_room ] = { };

	if ( model_headless ( ) || !platform::settings_folder ( folder, layout_path_room ) )
		return false;

	base::writer path;

	path.add ( folder ).add ( L"\\model-layout" );

	if ( model_workspace > 0 )
		path.add ( L"-" ).number ( model_workspace );

	path.add ( L".txt" );
	disk::native_path ( path.text ( ), out );

	return true;

}

void models::editor::model_layout_setup ( ) {

	if ( model_dock.count > 0 )
		return;

	layout::pane_spec specs [ pane_count ];

	specs [ pane_outliner ] = { "outliner", L"Outliner", layout::edge::LEFT, 0, outliner_width, 200.0f, metric::field + 8.0f, 260.0f, 140.0f, icons::LIST, true };
	specs [ pane_inspector ] = { "inspector", L"Inspector", layout::edge::RIGHT, 0, inspector_width, 240.0f, metric::field + 8.0f, 420.0f, 200.0f, icons::INFO, true, 1.5f };
	specs [ pane_history ] = { "history", L"History", layout::edge::RIGHT, 0, inspector_width, 240.0f, metric::field + 8.0f, 180.0f, 100.0f, icons::HISTORY, true, 0.5f };
	specs [ pane_graph ] = { "graph", L"Animation graph", layout::edge::BOTTOM, 0, graph_pane_height, 140.0f, metric::field + 6.0f, 420.0f, 320.0f };

	model_dock.name = "model_dock";
	model_dock.center_width = pane_center_width;
	model_dock.center_height = pane_center_height;

	for ( int32_t i = 0; i < pane_count; i++ )
		model_panes [ i ] = layout::add_pane ( model_dock, specs [ i ] );

	base::writer path;
	base::list < char > text;

	if ( model_layout_file ( path ) && files::read_limited ( path.text ( ), text, layout::file_room ) && text.count ( ) > 1 )
		layout::read ( model_dock, text.data ( ) );

	model_dock.changed = false;

}

bool models::editor::model_panes_op ( const wchar_t* op, const wchar_t* name, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"toggle";
	const wchar_t* names [ pane_count ] = { L"outliner", L"inspector", L"history", L"timeline" };

	model_layout_setup ( );

	auto report = [ & ] ( ) {

		for ( int32_t p = 0; p < pane_count; p++ ) {

			bool shown = p == pane_graph ? model_graph_open : model_dock.panes [ model_panes [ p ] ].shown;

			note.add ( p ? L", " : L"" ).add ( names [ p ] ).add ( shown ? L" shown" : L" collapsed" );

		}

	};

	if ( base::same_text ( verb, L"list" ) ) {

		report ( );

		return true;

	}

	if ( base::same_text ( verb, L"focus" ) || base::same_text ( verb, L"all" ) ) {

		bool any = false;

		for ( int32_t p = 0; p < pane_count; p++ )
			any = any || ( p != pane_graph && model_dock.panes [ model_panes [ p ] ].shown );

		bool show_all = base::same_text ( verb, L"all" ) || !any;

		for ( int32_t p = 0; p < pane_count; p++ )
			if ( p != pane_graph )
				model_dock.panes [ model_panes [ p ] ].shown = show_all;

		model_dock.changed = true;
		redraw ( 2 );
		note.add ( show_all ? L"Every side pane is back: " : L"Side panes collapsed; their icons at the window edges bring them back: " );
		report ( );

		return true;

	}

	int32_t chosen = -1;

	for ( int32_t p = 0; p < pane_count && name; p++ )
		if ( base::same_text ( name, names [ p ] ) || ( p == pane_graph && base::same_text ( name, L"graph" ) ) )
			chosen = p;

	if ( chosen < 0 ) {

		note.add ( L"Name a pane: outliner, inspector, history or timeline." );

		return false;

	}

	bool shown = chosen == pane_graph ? model_graph_open : model_dock.panes [ model_panes [ chosen ] ].shown;
	bool wanted = base::same_text ( verb, L"show" ) ? true : ( base::same_text ( verb, L"hide" ) ? false : !shown );

	if ( !base::same_text ( verb, L"show" ) && !base::same_text ( verb, L"hide" ) && !base::same_text ( verb, L"toggle" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use toggle, show, hide, focus, all or list." );

		return false;

	}

	if ( chosen == pane_graph )
		model_graph_open = wanted;
	else
		model_dock.panes [ model_panes [ chosen ] ].shown = wanted;

	model_dock.changed = true;
	redraw ( 2 );
	note.add ( L"The " ).add ( names [ chosen ] ).add ( wanted ? L" is shown." : ( chosen == pane_graph ? L" is closed." : L" is collapsed; its icon at the window edge brings it back." ) );

	return true;

}

void models::editor::model_layout_save ( ) {

	if ( !model_dock.changed || mouse_down || model_dock.dragging >= 0 )
		return;

	model_dock.changed = false;

	base::writer path;
	base::writer body;
	base::list < uint8_t > bytes;

	if ( !model_layout_file ( path ) )
		return;

	layout::write ( model_dock, body );

	for ( const wchar_t* at = body.text ( ); *at; at++ )
		bytes.push ( static_cast < uint8_t > ( *at ) );

	disk::write_bytes ( path.text ( ), bytes );

}