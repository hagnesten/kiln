#include "editor/tools/workspace_state/workspace_state.h"
#include "editor/tools/panes/panes.h"
#include "assets/select_modes/select_modes.h"
#include "base/writer/writer.h"
#include "base/files/files.h"

const uint8_t models::workspace_panes [ workspace_slots ] [ 4 ] = {
	{ 1, 1, 1, 0 },
	{ 1, 1, 0, 0 },
	{ 0, 1, 0, 0 },
	{ 1, 1, 0, 0 },
	{ 1, 1, 0, 0 },
	{ 1, 1, 0, 1 },
	{ 1, 1, 0, 0 },
	{ 1, 1, 1, 0 }
};

bool models::editor::model_enter_workspace ( int32_t index ) {

	if ( index < 0 || index >= workspace_slots )
		return false;

	model_layout_setup ( );

	workspace_state& leaving = model_workspaces [ model_workspace ];
	base::writer body;

	layout::write ( model_dock, body );
	leaving.used = true;
	leaving.dock = base::text ( body.text ( ) );
	leaving.camera = model_camera;
	leaving.select_mode = model_select_mode;
	leaving.gizmo_mode = model_gizmo_mode;
	leaving.render_mode = model_render_mode;

	workspace_state& entering = model_workspaces [ index ];
	bool restored = entering.used && index != model_workspace;

	model_workspace = index;

	if ( restored ) {

		base::list < char > text;

		for ( const wchar_t* at = entering.dock.get ( ); at && *at; at++ )
			text.push ( static_cast < char > ( *at ) );

		text.push ( 0 );
		layout::read ( model_dock, text.data ( ) );
		model_camera = entering.camera;
		model_set_select_mode ( entering.select_mode );
		model_gizmo_mode = entering.gizmo_mode;
		model_render_mode = entering.render_mode;

	} else if ( !entering.used ) {

		base::writer path;
		base::list < char > text;

		if ( model_layout_file ( path ) && files::read_limited ( path.text ( ), text, layout::file_room ) && text.count ( ) > 1 )
			layout::read ( model_dock, text.data ( ) );
		else
			for ( int32_t p = 0; p < pane_count; p++ )
				if ( p != pane_graph )
					layout::show ( model_dock, model_panes [ p ], workspace_panes [ index ] [ p ] != 0 );

	}

	model_dock.changed = true;
	redraw ( 2 );

	return restored;

}