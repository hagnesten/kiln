#include "editor/tools/here/here.h"
#include "editor/core/core.h"
#include "shell/keymap/keymap.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const models::here_entry models::here_entries [ here_place_count ] = {
	{ L"empty", L"Nothing open", L"Start a model from a shape or a template, or open a file or a project.", L"new_template,new_box,new_sphere,new_torus,open_file,import_new,project_open,open_archive,asset_browser,tour" },
	{ L"model", L"The model", L"Nothing is picked. Box-select vertices with Ctrl-drag, pick an item in the outline, or work on the whole model.", L"select_vertex,select_face,view_lit,view_wire,ws_sculpt,model_subsurf,model_mirror,scene_object,scene_light,texture_paint,vertex_paint,unwrap,render,project_save,save_vmdl,send_to_game" },
	{ L"selection", L"Selected vertices", L"Edit the picked vertices, edges or faces; every edit is one undo step and Adjust Last Operation tunes it.", L"gizmo_move,gizmo_rotate,extrude,inset,bevel,loopcut,merge,fill,symmetrize,select_grow,select_linked,weights_heat,uv_stitch,cursor_to_selection,delete,select_clear" },
	{ L"sculpt", L"Sculpting", L"Drag on the model to sculpt with the brush in the panel above; Shift inverts it.", L"dyntopo_on,dyntopo_off,multires,remesh,subdivide,view_clay,undo,ws_layout" },
	{ L"paint", L"Texture paint", L"Drag on the model or the UV pane to paint the color texture of the picked material.", L"brush_draw,brush_erase,brush_soften,brush_smear,brush_clone,brush_stencil,stencil_image,paint_layer_add,paint_layer_merge,bake,texture_paint" },
	{ L"vertex_paint", L"Vertex paint", L"Drag on the model to color its vertices; the colors blend across each face.", L"vertex_fill,vertex_clear,view_lit,vertex_paint" },
	{ L"pencil", L"Grease pencil", L"Drag in the viewport to draw strokes in 3D.", L"pencil_draw,pencil_mesh,pencil_clear,pencil_smooth,pencil_noise,pencil_glow" },
	{ L"scene_object", L"A scene object", L"Move it with the gizmo, change it in the fields below, or give it motion, physics and nodes.", L"object_edit,duplicate_item,instance_item,hide_item,key_location,key_rotation,shape_inflate,sim_rigid,sim_cloth,geometry_nodes,slot_add,convert_mesh,join_object,look_through" },
	{ L"bone", L"A bone", L"Pose it, constrain it or weight vertices to it.", L"constraint_ik,constraint_track,constraint_list,pose_save,pose_apply,pose_rest,add_bone,weights_heat,bones,ws_rig,ws_animate" },
	{ L"attachment", L"An attachment", L"Move it in the fields below; effects hang from it in the game.", L"bones,ws_rig,checks" },
	{ L"hitbox", L"A hitbox", L"Change its shape in the fields below or fit it to its bone's vertices with the button beside the name.", L"hitboxes,ws_rig,checks" },
	{ L"mesh", L"A mesh", L"Edit its draw calls, add live modifiers or change its surface.", L"select_vertex,model_subsurf,model_mirror,model_solidify,remesh,decimate,subdivide,unwrap,view_wire" },
	{ L"material", L"A material", L"Change its look in the fields below, build it from shader nodes, or paint it.", L"material,shader_nodes,shader_materials,texture_paint,view_albedo,bake" },
	{ L"physics", L"Physics", L"Collision shapes the game uses; rebuild hulls or add joints for a ragdoll.", L"physics,ragdoll,ws_physics,checks" },
	{ L"animation", L"An animation", L"Play and key it in the timeline under the viewport.", L"new_clip,scene_play,scene_stop,key_location,key_rotation,anim_list,ws_animate" }
};

int32_t models::here_actions ( int32_t place, base::list < int32_t >& out ) {

	out.clear ( );

	if ( place < 0 || place >= here_place_count )
		return 0;

	const wchar_t* at = here_entries [ place ].actions;
	wchar_t id [ 64 ] = { };

	while ( at && *at && out.count ( ) < here_action_limit ) {

		int32_t n = 0;

		while ( *at && *at != L',' && n < 63 )
			id [ n++ ] = *at++;

		id [ n ] = 0;

		if ( *at == L',' )
			at++;

		int32_t action = shell::find_key_action ( id );

		if ( action >= 0 )
			out.push ( action );

	}

	return out.count ( );

}

void models::here_finder_keys ( const shell::key_chord* bindings, base::writer& out ) {

	int32_t finder = shell::find_key_action ( L"finder" );

	if ( finder >= 0 )
		shell::chord_text ( bindings ? bindings [ finder * 2 ] : shell::key_actions [ finder ].first, out );

	if ( !out.size ( ) )
		out.add ( L"The finder" );

}

int32_t models::here_place_named ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < here_place_count; k++ )
		if ( base::same_text ( name, here_entries [ k ].name ) )
			return k;

	return -1;

}

int32_t models::editor::model_here_place ( ) {

	if ( !model_open )
		return static_cast < int32_t > ( here_place::EMPTY );

	if ( model_sculpt_on )
		return static_cast < int32_t > ( here_place::SCULPT );

	if ( model_tex_on )
		return static_cast < int32_t > ( here_place::PAINT );

	if ( model_vpaint_on )
		return static_cast < int32_t > ( here_place::VERTEX_PAINT );

	if ( model_pencil_on )
		return static_cast < int32_t > ( here_place::PENCIL );

	if ( !model_selection.empty ( ) )
		return static_cast < int32_t > ( here_place::SELECTION );

	if ( scene_links_of ( model_scene_pick ) )
		return static_cast < int32_t > ( here_place::SCENE_OBJECT );

	if ( outline_pick < 0 || outline_pick >= model_outline.count ( ) )
		return static_cast < int32_t > ( here_place::MODEL );

	switch ( model_outline [ static_cast < size_t > ( outline_pick ) ].kind ) {

		case assets::outline_kind::BONE:
			return static_cast < int32_t > ( here_place::BONE );

		case assets::outline_kind::ATTACHMENT:
			return static_cast < int32_t > ( here_place::ATTACHMENT );

		case assets::outline_kind::HITBOX:
		case assets::outline_kind::HITBOX_SET:
			return static_cast < int32_t > ( here_place::HITBOX );

		case assets::outline_kind::MESH:
		case assets::outline_kind::LOD:
		case assets::outline_kind::BODY_GROUP:
			return static_cast < int32_t > ( here_place::MESH );

		case assets::outline_kind::MATERIAL:
			return static_cast < int32_t > ( here_place::MATERIAL );

		case assets::outline_kind::PHYSICS:
			return static_cast < int32_t > ( here_place::PHYSICS );

		case assets::outline_kind::ANIMATION:
		case assets::outline_kind::SEQUENCE:
			return static_cast < int32_t > ( here_place::ANIMATION );

		default:
			return static_cast < int32_t > ( here_place::MODEL );

	}

}

bool models::editor::model_here ( const wchar_t* op, const wchar_t* place_name, base::long_writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"show" ) || base::same_text ( verb, L"hide" ) || base::same_text ( verb, L"toggle" ) ) {

		model_here_open = base::same_text ( verb, L"toggle" ) ? !model_here_open : base::same_text ( verb, L"show" );
		note.add ( model_here_open ? L"What can I do here? is open at the top of the inspector." : L"What can I do here? is folded to its header." );
		redraw ( 2 );

		return true;

	}

	if ( !base::same_text ( verb, L"list" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use list, show, hide or toggle." );

		return false;

	}

	int32_t place = place_name && *place_name ? here_place_named ( place_name ) : model_here_place ( );

	if ( place < 0 ) {

		note.add ( L"No place named " ).add ( place_name ).add ( L"; use " );

		for ( int32_t k = 0; k < here_place_count; k++ )
			note.add ( k ? L", " : L"" ).add ( here_entries [ k ].name );

		note.add ( L"." );

		return false;

	}

	base::list < int32_t > actions;

	here_actions ( place, actions );
	note.add ( here_entries [ place ].title ).add ( L": " ).add ( here_entries [ place ].explain );

	for ( int32_t action : actions ) {

		base::writer keys;
		const shell::key_chord* chord = model_key_bindings ? model_key_bindings + action * 2 : &shell::key_actions [ action ].first;

		shell::chord_text ( *chord, keys );
		note.add ( L"\n- " ).add ( shell::key_actions [ action ].label );

		if ( keys.size ( ) )
			note.add ( L" (" ).add ( keys.text ( ) ).add ( L")" );

		note.add ( L" [" ).add ( shell::key_actions [ action ].id ).add ( L"]" );

	}

	base::writer finder_keys;

	here_finder_keys ( model_key_bindings, finder_keys );
	note.add ( L"\n" ).add ( finder_keys.text ( ) ).add ( L" finds every other command." );

	return true;

}