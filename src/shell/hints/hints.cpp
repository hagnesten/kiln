#include "shell/hints/hints.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/workspaces/workspaces.h"
#include "shell/style/icons/icons.h"
#include "editor/core/core.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const wchar_t* const shell::tour_titles [ tour_step_count ] = {
	L"Look around", L"Pick things", L"Workspaces", L"Menus", L"Find anything", L"Edit a mesh", L"Sculpt", L"Render", L"Save"
};

const wchar_t* const shell::tour_texts [ tour_step_count ] = {
	L"Drag in the viewport to orbit. Shift-drag pans and the wheel zooms. The grid under the model shows the floor, red along x and green along y.",
	L"Click a part in the outliner on the left. The inspector on the right shows its fields, and clicking a value edits it.",
	L"The tabs at the top set Kiln up for one job: Model, Sculpt, Weights, Rig, Animate, Physics or Ship. Ctrl+1 to Ctrl+8 switch between them.",
	L"Under the title bar, each workspace lists what it can do. Every menu item shows its shortcut, and hovering one explains it.",
	L"Ctrl+K searches every command in plain words. It shows what the command does and a form for its inputs, so nothing has to be memorized.",
	L"In Model, press 1, 2 or 3 to pick vertices, edges or faces. Then G moves, R rotates and S scales, E extrudes and X deletes.",
	L"The Sculpt workspace turns the brush on. Drag on the mesh to sculpt and hold Shift to invert. The inspector sets the brush.",
	L"F12 renders a still or a video with Kiln's path tracer. Add lights and cameras from the Add menu first if you want your own.",
	L"Ctrl+S saves everything as a .kiln project. F1 lists every shortcut and lets you change them. Help > Take the tour shows this again."
};

void shell::app::key_hint ( base::writer& out, const wchar_t* action, const wchar_t* verb ) {

	base::writer keys_text;

	action_shortcut ( find_key_action ( action ), keys_text );

	if ( !keys_text.size ( ) )
		return;

	out.add ( L"     " ).add ( keys_text.text ( ) ).add ( L"  " ).add ( verb );

}

void shell::app::context_hint ( base::writer& out ) {

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;
	int32_t ws = base::clamp ( current_workspace, 0, workspace_count - 1 );

	if ( console.open ) {

		out.add ( L"Type a command; Tab completes, Up recalls" );
		key_hint ( out, L"console", L"close" );

		return;

	}

	if ( shortcuts_open ) {

		out.add ( L"Click a shortcut and press new keys" );
		key_hint ( out, L"shortcuts", L"close" );

		return;

	}

	if ( assets_open ) {

		out.add ( assets_pick >= 0 ? L"Append or link the picked asset into the scene" : L"Pick an asset to bring it into the scene" );
		key_hint ( out, L"asset_browser", L"close" );

		return;

	}

	if ( !editor || !editor->model_open ) {

		out.add ( L"Start from a shape or template, or open a file" );
		key_hint ( out, L"new_template", L"new" );
		key_hint ( out, L"open_file", L"open" );
		key_hint ( out, L"finder", L"find a command" );

		return;

	}

	if ( static_cast < workspace > ( ws ) == workspace::MODEL ) {

		if ( editor->model_selection.empty ( ) ) {

			out.add ( L"Click to pick, drag to box select" );
			key_hint ( out, L"select_vertex", L"pick vertices" );
			key_hint ( out, L"select_edge", L"pick edges" );
			key_hint ( out, L"select_face", L"pick faces" );

		} else {

			out.number ( editor->model_selection.count ( ) ).add ( L" picked" );
			key_hint ( out, L"gizmo_move", L"move" );
			key_hint ( out, L"gizmo_rotate", L"rotate" );
			key_hint ( out, L"gizmo_scale", L"scale" );
			key_hint ( out, L"extrude", L"extrude" );
			key_hint ( out, L"delete", L"delete" );
			key_hint ( out, L"select_clear", L"none" );

		}

	} else
		out.add ( workspace_hints [ ws ] );

	key_hint ( out, L"finder", L"find a command" );

}

void shell::app::finish_tour ( ) {

	tour_step = -1;

	base::writer path;
	const char* done = "done";

	if ( settings_file ( L"tour.txt", path ) )
		files::write_later ( path.text ( ), done, 4 );

	pending = base::max ( pending, 3 );

}

void shell::app::draw_tour ( ) {

	if ( !tour_checked ) {

		base::writer path;
		base::list < char > text;

		tour_checked = true;

		if ( settings_file ( L"tour.txt", path ) && !files::read_limited ( path.text ( ), text, 64 ) )
			tour_step = 0;

	}

	if ( tour_step < 0 || tour_step >= tour_step_count || finder.open || shortcuts_open || assets_open || console.open )
		return;

	float strip_w = math::floor ( base::min ( tour_width, work_area.w - 32.0f ) );
	math::rect strip ( math::round ( work_area.center ( ).x - strip_w * 0.5f ), work_area.bottom ( ) - tour_height - 16.0f, strip_w, tour_height );
	uint64_t strip_id = make_id ( "tour_strip" );
	base::writer step;

	interact ( strip_id, strip, state ( strip_id ) );
	canvas.outline ( strip, 8.0f, ink ( plugin::tone::PANEL ), 1.0f, ink ( plugin::tone::ACCENT ) );
	step.add ( tour_titles [ tour_step ] ).add ( L"   " ).number ( tour_step + 1 ).add ( L" of " ).number ( tour_step_count );
	math::rect next ( strip.right ( ) - 104.0f, strip.center ( ).y - 15.0f, 92.0f, 30.0f );
	math::rect back ( next.x - 84.0f, next.y, 78.0f, 30.0f );
	math::rect skip ( back.x - 84.0f, next.y, 78.0f, 30.0f );
	bool last = tour_step == tour_step_count - 1;

	canvas.text ( step.text ( ), render::font::UI_STRONG, math::vec2 ( strip.x + 16.0f, strip.y + 18.0f ), ink ( plugin::tone::INK ) );
	canvas.paragraph ( tour_texts [ tour_step ], render::font::SMALL, math::vec2 ( strip.x + 16.0f, strip.y + 32.0f ), skip.x - strip.x - 32.0f, ink ( plugin::tone::INK_SOFT ) );

	if ( button ( make_id ( "tour_next" ), next, last ? L"Done" : L"Next", last ? icons::CHECK : icons::FORWARD, true ) ) {

		if ( last )
			finish_tour ( );
		else
			tour_step++;

	}

	if ( tour_step > 0 && button ( make_id ( "tour_back" ), back, L"Back", 0, false ) )
		tour_step--;

	if ( !last && button ( make_id ( "tour_skip" ), skip, L"Skip", 0, false ) )
		finish_tour ( );

}