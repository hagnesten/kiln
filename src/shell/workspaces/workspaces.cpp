#include "shell/workspaces/workspaces.h"
#include "shell/app/app.h"
#include "editor/core/core.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const shell::workspace_names [ workspace_count ] = { L"Layout", L"Model", L"Sculpt", L"Weights", L"Rig", L"Animate", L"Physics", L"Ship", L"Effects" };

const wchar_t* const shell::workspace_tips [ workspace_count ] = {
	L"Everything at once: outline, viewport, inspector and history",
	L"Mesh work in clay: select, move, extrude, subdivide, remesh, decimate",
	L"Sculpt brushes on the surface, clay shading, mirror and stroke spacing",
	L"Paint skin weights on the picked bone straight onto the mesh",
	L"Bones, attachments and hitboxes shown in the viewport",
	L"Clips, the graph and onion skins for posing and keys",
	L"Collision hulls, spheres, capsules and ragdoll joints",
	L"Check the model for problems before writing .vmdl_c, VPK or glTF",
	L"Build particle effects: emitters, modules, children, timeline and preview"
};

const wchar_t* const shell::workspace_hints [ workspace_count ] = {
	L"Drag  orbit     Shift drag  pan     Wheel  zoom     Alt click  3D cursor     Ctrl Z  undo",
	L"Click  select     Drag  box select     Shift  add to selection     Alt click  3D cursor",
	L"Drag  stroke     Shift drag  invert     Wheel  zoom",
	L"Drag  paint weight     Shift drag  remove weight",
	L"Click a bone in the outline to show it     Drag  orbit",
	L"Space  play     Left Right  step a frame",
	L"Drag  orbit     Shift drag  pan",
	L"Save writes .vmdl_c into the folder and reloads it to compare",
	L"Drag  orbit     Shift drag  pan     Space  play     Ctrl N  new effect"
};

int32_t shell::find_workspace ( const wchar_t* name ) {

	for ( int32_t i = 0; i < workspace_count; i++ )
		if ( base::same_text ( name, workspace_names [ i ] ) )
			return i;

	return -1;

}

void shell::app::apply_workspace ( int32_t index ) {

	if ( index < 0 || index >= workspace_count || !tool )
		return;

	workspace kind = static_cast < workspace > ( index );

	if ( kind == workspace::EFFECTS ) {

		if ( !effects )
			return;

		current_workspace = index;
		pending = base::max ( pending, 3 );

		return;

	}

	models::editor& editor = *static_cast < models::editor* > ( tool );
	bool restored = editor.model_enter_workspace ( index );

	current_workspace = index;
	editor.model_sculpt_on = kind == workspace::SCULPT;
	editor.model_brush_on = kind == workspace::WEIGHTS;
	editor.model_show_bones = kind == workspace::RIG || kind == workspace::ANIMATE || kind == workspace::WEIGHTS;
	editor.model_show_hitboxes = kind == workspace::RIG;
	editor.model_show_physics = kind == workspace::PHYSICS;
	editor.model_graph_open = kind == workspace::ANIMATE;
	editor.model_browsing = false;

	if ( !restored && ( kind == workspace::SCULPT || kind == workspace::MODEL ) )
		editor.model_render_mode = plugin::scene_view::CLAY;
	else if ( !restored && ( kind == workspace::LAYOUT || kind == workspace::SHIP ) )
		editor.model_render_mode = plugin::scene_view::LIT;

	if ( kind == workspace::SHIP && editor.model_open )
		tool->script ( L"modelchecks", L"" );

	pending = base::max ( pending, 3 );

}