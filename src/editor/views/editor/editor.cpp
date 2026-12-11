#include "editor/views/editor/editor.h"
#include "editor/views/inspector/inspector.h"
#include "editor/views/browser/browser.h"
#include "editor/tools/panes/panes.h"
#include "base/writer/writer.h"

void models::editor::draw_model_actions ( math::rect strip ) {

	if ( !model_open )
		return;

	plugin::painter& c = paint ( );
	float middle = strip.center ( ).y;
	float right = strip.right ( );
	float folder_w = base::min ( save_folder_width, strip.w - editor_tool_button * 6.0f - 24.0f );
	math::rect folder_area ( right - editor_tool_button * 6.0f - 20.0f - folder_w, middle - 13.0f, folder_w, 26.0f );
	float slot = editor_tool_button + 2.0f;

	auto at = [ & ] ( int32_t index ) {

		return math::vec2 ( right - slot * ( static_cast < float > ( index ) + 0.5f ), middle );

	};

	model_autosave_tick ( );

	if ( icon_button ( make_id ( "model_save" ), at ( 0 ), editor_tool_button, icons::EXPORT, 14.0f, L"Save as a Source 2 .vmdl_c into the folder, keeping the game path, then reload and compare" ) )
		model_save ( model_save_folder.text );

	base::writer glb_path;
	const wchar_t* stem = model_game_path.get ( );

	for ( const wchar_t* item = model_game_path.get ( ); item && *item; item++ )
		stem = *item == L'/' || *item == L'\\' ? item + 1 : stem;

	glb_path.add ( model_save_folder.text ).add ( L"\\" );

	for ( const wchar_t* item = stem; item && *item && *item != L'.'; item++ ) {

		const wchar_t one [ 2 ] = { *item, 0 };

		glb_path.add ( one );

	}

	glb_path.add ( L".glb" );

	if ( icon_button ( make_id ( "model_export_gltf" ), at ( 1 ), editor_tool_button, icons::PACKAGE, 14.0f, L"Export as .glb into the folder, for any other tool" ) && model_save_folder.text [ 0 ] ) {

		base::writer note;

		model_export_gltf ( glb_path.text ( ), note );
		model_save_note = base::text ( note.text ( ) );

	}

	if ( icon_button ( make_id ( "model_import_gltf" ), at ( 2 ), editor_tool_button, icons::IMPORT, 14.0f, L"Import the .glb of the same name from the folder, taking its vertex positions" ) && model_save_folder.text [ 0 ] ) {

		base::writer note;

		model_import_gltf ( glb_path.text ( ), note );
		model_save_note = base::text ( note.text ( ) );

	}

	if ( icon_button ( make_id ( "model_turntable" ), at ( 3 ), editor_tool_button, icons::VIDEO, 14.0f, L"Render a 72-frame turntable as turntable.mp4 into the folder" ) && model_save_folder.text [ 0 ] ) {

		base::writer target;
		base::writer note;

		target.add ( model_save_folder.text ).add ( L"\\turntable.mp4" );
		model_turntable_begin ( target.text ( ), 72, true, note );

	}

	if ( model_browsing ) {

		math::vec2 here = at ( 4 );

		c.fill ( math::rect ( here.x - editor_tool_button * 0.5f, here.y - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), 4.0f, ink ( tone::SELECT ) );

	}

	if ( icon_button ( make_id ( "model_browse" ), at ( 4 ), editor_tool_button, icons::LIBRARY, 14.0f, model_browsing ? L"Back to the open model" : L"Browse every model in the archive" ) ) {

		model_browsing = !model_browsing;
		redraw ( 2 );

	}

	if ( model_ab_showing ) {

		math::vec2 here = at ( 5 );

		c.fill ( math::rect ( here.x - editor_tool_button * 0.5f, here.y - editor_tool_button * 0.5f, editor_tool_button, editor_tool_button ), 4.0f, ink ( tone::SELECT ) );

	}

	if ( icon_button ( make_id ( "model_ab" ), at ( 5 ), editor_tool_button, icons::SWITCH, 14.0f, !model_ab_set ? L"Mark this state as B for an A/B compare" : model_ab_showing ? L"Swap back to A" : L"Swap to B, the marked state" ) ) {

		base::writer note;

		model_ab_op ( model_ab_set ? L"swap" : L"mark", note );
		model_save_note = base::text ( note.text ( ) );

	}

	model_save_folder.browse = plugin::browse_folder;

	if ( folder_w >= 72.0f )
		text_field ( make_id ( "model_save_folder" ), model_save_folder, folder_area, folder_w >= 180.0f ? L"Folder to save into" : L"Folder", icons::FOLDER, render::font::SMALL );

}

const wchar_t* models::editor::model_status_line ( base::writer& out ) const {

	if ( model_save_note.get ( ) && *model_save_note.get ( ) )
		out.add ( model_save_note.get ( ) );
	else if ( model_open )
		out.add ( model.path.get ( ) );

	return out.text ( );

}

void models::editor::draw_model_editor ( math::rect area ) {

	plugin::painter& c = paint ( );

	c.fill ( area, 0.0f, ink ( tone::SUNKEN ) );

	if ( !model_open || model_browsing ) {

		math::rect inner ( area.x + layout::area_gap, area.y + layout::area_gap, area.w - layout::area_gap * 2.0f, area.h - layout::area_gap * 2.0f );

		c.fill ( inner, layout::area_round, ink ( tone::BASE ) );
		draw_model_browser ( inner );

		return;

	}

	model_layout_setup ( );
	layout::show ( model_dock, model_panes [ pane_graph ], model_graph_open );
	layout::arrange ( model_dock, area );
	layout::handles ( model_dock, *this );

	draw_model_outliner ( layout::area ( model_dock, model_panes [ pane_outliner ] ) );
	draw_model_inspector ( layout::area ( model_dock, model_panes [ pane_inspector ] ) );
	draw_model_history ( layout::area ( model_dock, model_panes [ pane_history ] ) );

	if ( model_graph_open )
		draw_model_graph ( layout::area ( model_dock, model_panes [ pane_graph ] ) );

	draw_model_viewport ( model_dock.center );
	layout::overlay ( model_dock, *this );
	model_layout_save ( );

}