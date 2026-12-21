#include "shell/menus/menus.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/workspaces/workspaces.h"
#include "shell/actions/actions.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const shell::app_menu shell::app_menus [ menu_count ] = {
	{ L"File", L"new_template,new_box,new_sphere,new_cylinder,new_plane,new_cone,new_torus,-,open_file,import_new,project_open,open_archive,-,asset_browser,library_list,library_append,library_link,library_link_collection,library_reload,asset_tags_list,asset_tags_clear,@model_asset_tags,override_color,override_modifiers,override_clear,@model_library_override,-,project_save,save_vmdl,export_file,export_vpk,@model_export_gltf,@model_export_vmdl,-,alembic_preview,@model_alembic,source1_preview,@model_source1,-,@model_new,@model_open,@model_import_file,@model_import_gltf,@model_fork,@model_preset,-,@model_archive,@model_list,@model_assets" },
	{ L"Edit", L"undo,redo,history_list,undo_history,@model_history,@model_scene_history,@model_undo_history,-,@model_set,@model_fields,@model_autosave,@model_ab,@model_diff,-,@model_script" },
	{ L"View", L"view_lit,view_clay,view_wire,view_albedo,view_normals,view_uv,live_trace_toggle,live_trace_state,@model_live_trace,realtime_view,realtime_renders,realtime_path,@model_realtime,gpu_trace_on,gpu_trace_off,@model_gpu_trace,-,track_view,track_detect,track_follow,track_solve,track_apply,@model_track_camera,-,grid,bones,hitboxes,physics,-,@model_camera,@model_onion,-,motion_paths,ghosts_on,ghosts_off,@model_motion_paths,-,view_layer_add,view_layer_all,view_layer_list,@model_view_layer,-,toggle_outliner,toggle_inspector,toggle_history,panes_focus,panes_all,@model_panes,@model_workspace,-,@model_outline,@model_stats,@model_buffers,@model_viewmodel,-,theme,fullscreen,watch_agent" },
	{ L"Add", L"scene_object,scene_light,scene_camera,add_empty,material,-,add_curve,curve_bezier,add_nurbs,add_text,add_metaball,add_ocean,@model_generate,curve_profile,text_follow,text_fonts,@model_curve_text,-,geometry_nodes,geometry_scatter,geometry_rocky,geometry_apply,@model_geometry_nodes,-,pencil_draw,pencil_mesh,pencil_clear,@model_pencil,pencil_mods,pencil_smooth,pencil_noise,pencil_build,pencil_shadow,pencil_glow,pencil_outline,@model_pencil_modifier,-,@model_import_mesh,@model_companion,@model_effect" },
	{ L"Select", L"select_vertex,select_edge,select_face,-,select_clear,select_grow,select_less,select_linked,select_loop,select_ring,select_similar,select_path,@model_select" },
	{ L"Mesh", L"gizmo_move,gizmo_rotate,gizmo_scale,gizmo_off,@model_transform_selection,@model_move_selection,-,extrude,inset,bevel,loopcut,knife,bridge,fill,split,merge,-,poke,collapse,dissolve,connect,spin,rip,slide,mark_sharp,refine,coarsen,degenerate,symmetrize,snap_symmetry,-,flip,normals,delete,-,model_mirror,model_subsurf,model_solidify,model_modifiers_list,model_modifiers_apply,@model_mesh_modifiers,-,subdivide,remesh,decimate,boolean,@model_quad_remesh,@model_shrinkwrap,@model_transform_mesh" },
	{ L"UV", L"unwrap,uv_align_u,uv_align_v,uv_stitch,uv_pin,uv_unpin,@model_uv_edit,-,udim_tiles,udim_spread,udim_new,udim_load,udim_save,@model_udim,-,bake,@model_paint,-,texture_paint,brush_draw,brush_erase,brush_soften,brush_smear,brush_clone,brush_stencil,stencil_clear,stencil_invert,stencil_image,@model_paint_brush,-,paint_layer_add,paint_layer_list,paint_layer_merge,@model_paint_layers,-,vertex_paint,vertex_fill,vertex_clear,@model_vertex_colors" },
	{ L"Sculpt", L"@model_sculpt,@model_sculpt_options,dyntopo_on,dyntopo_off,-,multires,remesh,subdivide,bake" },
	{ L"Weights", L"weights_heat,@model_weights,@model_bone_weights,@model_bind_vertices,@model_brush" },
	{ L"Rig", L"auto_rig,auto_rig_human,auto_rig_animal,auto_rig_preview,auto_rig_remove,@model_auto_rig,-,@model_bones,add_bone,@model_rename_bone,@model_reparent_bone,@model_remove_bone,@model_bind_pose,-,@model_attachment,@model_fit_hitbox,-,@model_body,@model_ik,-,constraint_ik,constraint_track,constraint_list,@model_bone_constraints,-,pose_save,pose_apply,pose_rest,@model_pose_library" },
	{ L"Animation", L"key_location,key_rotation,key_scale,scene_play,scene_stop,anim_list,@model_scene_animate,-,sound_load,sound_mute,sound_unmute,sound_clear,@model_timeline_sound,-,shape_inflate,shape_squash,shape_twist,-,new_clip,@model_key,@model_keys,@model_curve,@model_pose,-,@model_blend_clip,@model_retarget,@model_root_motion,@model_events,-,@model_clip_save,@model_clip_file,@model_clip_rotate,-,@model_animations,@model_game_clips,@model_game_clip,-,@model_graph,@model_graph_set,@model_graph_edit" },
	{ L"Physics", L"@model_hull,@model_physics_mesh,@model_transform_physics,-,@model_joints,@model_joint,ragdoll" },
	{ L"Render", L"render,turntable,@model_render,environment_load,environment_clear,@model_environment,-,compositor,compositor_reset,@model_compositor,-,sequencer,sequencer_list,@model_sequencer,-,render_queue_list,render_cancel,@model_render_queue,-,render_layers,@model_render_layers,-,line_art_toggle,line_art_paper,@model_line_art,-,caustics_toggle,transparent_toggle,@model_light_paths,light_link_state,light_link_clear,@model_light_link,holdout_set,catcher_set,holdout_clear,@model_holdout,-,scene_camera,scene_light,material,-,shader_nodes,shader_materials,@model_shader" },
	{ L"Ship", L"send_to_game,@model_send_to_game,@model_material_compile,-,checks,@model_verify,-,save_vmdl,export_vpk,export_file,@model_export_gltf,@model_export_vmdl,-,alembic_preview,@model_alembic,source1_preview,@model_source1" },
	{ L"Help", L"here,@model_here,finder,shortcuts,console,tour,-,addon_list,addon_reload,@model_addons" },
	{ L"Object", L"duplicate_item,instance_item,hide_item,@model_modifier,-,separate,join_object,-,look_through,scene_list,convert_mesh,library_local,-,cursor_to_selection,cursor_to_origin,selection_to_cursor,pivot_cursor,pivot_each,@model_cursor,-,pick_list,pick_clear,@model_scene_pick,-,object_edit,object_edit_done,object_edit_cancel,-,slot_add,slot_assign,slot_assign_clicked,slot_list,@model_material_slots,-,crease_sharp,bevel_weight_sharp,edge_weight_clicked,clear_edge_weights,@model_edge_weights,-,retopo_draw,retopo_relax,retopo_snap,retopo_off,@model_retopo,-,key_location,key_rotation,key_scale,@model_scene_animate" },
	{ L"Effect", L"@particle_new,@particle_open,@particle_archive,@particle_list_systems,-,@particle_effect,@particle_module,@particle_text,@particle_classes,@particle_class,-,@particle_set,@particle_add_module,@particle_remove_module,@particle_move_module,@particle_preset,@particle_rain,@particle_snow,-,@particle_add_child,@particle_fork,@particle_control_point,-,@particle_simulate,@particle_checks,-,@particle_undo,@particle_redo,@particle_history,-,@particle_save,@particle_verify" },
	{ L"Simulate", L"sim_rigid,sim_passive,sim_cloth,cloth_pin,cloth_unpin,cloth_sew,@model_cloth,sim_soft,sim_particles,sim_hair,hair_comb,hair_cut,hair_reset,@model_hair,sim_fluid,sim_smoke,sim_none,-,add_ocean,ocean_state,@model_ocean,-,fracture,@model_fracture,dynamic_paint,@model_dynamic_paint,-,field_wind,field_vortex,field_attract,field_turbulence,-,sim_bake,sim_play,sim_stop,sim_clear,sim_list,@model_simulate" }
};

const wchar_t* const shell::workspace_menus [ 9 ] = {
	L"File,Edit,View,Add,Object,Simulate,Render,Help",
	L"File,Edit,View,Add,Object,Select,Mesh,UV,Help",
	L"File,Edit,View,Sculpt,Help",
	L"File,Edit,View,Weights,Help",
	L"File,Edit,View,Rig,Help",
	L"File,Edit,View,Animation,Help",
	L"File,Edit,View,Physics,Simulate,Help",
	L"File,Edit,View,Ship,Render,Help",
	L"File,View,Effect,Help"
};

int32_t shell::menu_items ( const wchar_t* items, wchar_t out [ menu_item_room ] [ 64 ] ) {

	int32_t count = 0;
	const wchar_t* at = items ? items : L"";

	while ( *at && count < menu_item_room ) {

		int32_t n = 0;

		while ( *at && *at != L',' && n < 63 )
			out [ count ] [ n++ ] = *at++;

		out [ count ] [ n ] = 0;

		if ( *at == L',' )
			at++;

		if ( n )
			count++;

	}

	return count;

}

int32_t shell::find_menu ( const wchar_t* title ) {

	for ( int32_t i = 0; title && i < menu_count; i++ )
		if ( base::same_text ( app_menus [ i ].title, title ) )
			return i;

	return -1;

}

int32_t shell::app::menu_tool_entry ( const wchar_t* item ) {

	char narrow [ 64 ] = { };
	int32_t n = 0;

	for ( const wchar_t* at = item + 1; *at && n < 63; at++ )
		narrow [ n++ ] = static_cast < char > ( *at );

	return finder_entry_of ( narrow );

}

void shell::app::menu_activate ( const wchar_t* item ) {

	menu_open = -1;

	if ( item [ 0 ] == L'@' ) {

		int32_t entry = menu_tool_entry ( item );

		if ( entry < 0 )
			return;

		if ( finder.entries [ static_cast < size_t > ( entry ) ].inputs.empty ( ) ) {

			base::text reply;

			call_tool ( entry, nullptr, 0, reply );

		} else
			open_finder_at ( entry, nullptr );

		return;

	}

	run_action ( find_key_action ( item ) );

}

void shell::app::draw_menu_bar ( math::rect bar ) {

	wchar_t titles [ menu_item_room ] [ 64 ];
	int32_t count = menu_items ( workspace_menus [ base::clamp ( current_workspace, 0, 8 ) ], titles );
	float x = bar.x + 6.0f;

	canvas.fill ( bar, 0.0f, ink ( plugin::tone::SUNKEN ) );
	canvas.fill ( math::rect ( bar.x, bar.bottom ( ) - 1.0f, bar.w, 1.0f ), 0.0f, ink ( plugin::tone::LINE ) );

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t menu = find_menu ( titles [ i ] );

		if ( menu < 0 )
			continue;

		float label_w = math::ceil ( canvas.measure ( app_menus [ menu ].title, render::font::UI ) );
		math::rect cell ( x, bar.y + 2.0f, label_w + 20.0f, bar.h - 4.0f );
		uint64_t id = make_id ( "menu_title", menu );
		plugin::widget& item = state ( id );

		agent.menu_cells [ menu ] = cell;

		if ( interact ( id, cell, item ) )
			menu_open = menu_open == menu ? -1 : menu;

		if ( menu_open >= 0 && menu_open != menu && item.hover > 0.5f )
			menu_open = menu;

		if ( menu_open == menu )
			menu_anchor = cell;

		if ( menu_open == menu || item.hover > 0.5f )
			canvas.fill ( cell, theme::radius, ink ( menu_open == menu ? plugin::tone::RAISED : plugin::tone::HOVER ) );

		canvas.text ( app_menus [ menu ].title, render::font::UI, cell.center ( ), menu_open == menu ? ink ( plugin::tone::INK ) : ink ( plugin::tone::INK_SOFT ), render::align::CENTER );
		x = cell.right ( ) + 2.0f;

	}

}

void shell::app::draw_menu_drop ( ) {

	if ( menu_open < 0 || menu_open >= menu_count )
		return;

	wchar_t items [ menu_item_room ] [ 64 ];
	int32_t count = menu_items ( app_menus [ menu_open ].items, items );
	const wchar_t* labels [ menu_item_room ] = { };
	wchar_t shortcuts [ menu_item_room ] [ 32 ] = { };
	wchar_t forms [ menu_item_room ] [ 96 ] = { };
	const wchar_t* tips [ menu_item_room ] = { };
	float width = 240.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( items [ i ] [ 0 ] == L'-' )
			continue;

		if ( items [ i ] [ 0 ] == L'@' ) {

			int32_t entry = menu_tool_entry ( items [ i ] );

			labels [ i ] = entry >= 0 ? finder.entries [ static_cast < size_t > ( entry ) ].title.get ( ) : items [ i ];
			tips [ i ] = entry >= 0 ? finder.entries [ static_cast < size_t > ( entry ) ].summary.get ( ) : nullptr;

			if ( entry >= 0 && !finder.entries [ static_cast < size_t > ( entry ) ].inputs.empty ( ) ) {

				base::copy_text ( base::writer ( ).add ( labels [ i ] ).add ( L"..." ).text ( ), forms [ i ], 96 );
				labels [ i ] = forms [ i ];

			}

		} else {

			int32_t action = find_key_action ( items [ i ] );

			labels [ i ] = action >= 0 ? key_actions [ action ].label : items [ i ];

			base::writer keys_text;

			action_shortcut ( action, keys_text );
			base::copy_text ( keys_text.text ( ), shortcuts [ i ], 32 );

			int32_t entry = action >= 0 && key_actions [ action ].tool ? finder_entry_of ( key_actions [ action ].tool ) : -1;

			tips [ i ] = entry >= 0 ? finder.entries [ static_cast < size_t > ( entry ) ].summary.get ( ) : nullptr;

		}

		width = base::max ( width, math::ceil ( canvas.measure ( labels [ i ], render::font::UI ) + canvas.measure ( shortcuts [ i ], render::font::SMALL ) ) + 64.0f );

	}

	math::rect scrim ( 0.0f, menu_anchor.bottom ( ) + 2.0f, w, h - menu_anchor.bottom ( ) - 2.0f );
	uint64_t scrim_id = make_id ( "menu_scrim" );

	if ( interact ( scrim_id, scrim, state ( scrim_id ) ) ) {

		menu_open = -1;

		return;

	}

	float room = base::max ( h - menu_anchor.bottom ( ) - 12.0f, menu_row * 4.0f );
	float tops [ menu_item_room ] = { };
	int32_t columns [ menu_item_room ] = { };
	int32_t column_count = 1;
	float tallest = 8.0f;
	float cursor = 4.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		float step = items [ i ] [ 0 ] == L'-' ? menu_gap : menu_row;

		if ( cursor + step + 4.0f > room && cursor > 4.0f ) {

			column_count++;
			cursor = 4.0f;

			if ( items [ i ] [ 0 ] == L'-' ) {

				columns [ i ] = -1;

				continue;

			}

		}

		columns [ i ] = column_count - 1;
		tops [ i ] = cursor;
		cursor += step;
		tallest = base::max ( tallest, cursor + 4.0f );

	}

	float total = width * static_cast < float > ( column_count );
	math::rect drop ( base::max ( base::min ( menu_anchor.x, w - total - 8.0f ), 8.0f ), menu_anchor.bottom ( ) + 3.0f, total, base::min ( tallest, room ) );
	uint64_t drop_id = make_id ( "menu_drop" );

	interact ( drop_id, drop, state ( drop_id ) );
	canvas.outline ( drop, 6.0f, ink ( plugin::tone::PANEL ), 1.0f, ink ( plugin::tone::LINE_STRONG ) );
	canvas.push_clip ( drop );

	for ( int32_t c = 1; c < column_count; c++ )
		canvas.fill ( math::rect ( drop.x + width * static_cast < float > ( c ), drop.y + 8.0f, 1.0f, drop.h - 16.0f ), 0.0f, ink ( plugin::tone::LINE ) );

	for ( int32_t i = 0; i < count; i++ ) {

		if ( columns [ i ] < 0 )
			continue;

		float left = drop.x + width * static_cast < float > ( columns [ i ] );
		float y = drop.y + tops [ i ];

		if ( items [ i ] [ 0 ] == L'-' ) {

			canvas.fill ( math::rect ( left + 10.0f, y + menu_gap * 0.5f, width - 20.0f, 1.0f ), 0.0f, ink ( plugin::tone::LINE ) );

			continue;

		}

		math::rect row ( left + 4.0f, y, width - 8.0f, menu_row );
		uint64_t id = make_id ( "menu_item", menu_open * menu_item_room + i );
		plugin::widget& item = state ( id );
		bool clicked = interact ( id, row, item );
		bool aimed = agent.on && agent.phase != watch_phase::IDLE && agent.want_menu == menu_open && base::same_text ( items [ i ], agent.want_item );

		if ( aimed ) {

			agent.item_cell = row;
			agent.item_seen = true;
			canvas.fill ( row, theme::radius, ink ( agent.phase == watch_phase::PRESS_ITEM ? plugin::tone::ACCENT_SOFT : plugin::tone::HOVER ) );

		} else if ( item.hover > 0.5f ) {

			canvas.fill ( row, theme::radius, ink ( plugin::tone::HOVER ) );
			wanted_cursor = plugin::pointer::HAND;

		}

		canvas.text ( labels [ i ], render::font::UI, math::vec2 ( row.x + 10.0f, row.center ( ).y ), ink ( plugin::tone::INK ) );
		canvas.text ( shortcuts [ i ], render::font::SMALL, math::vec2 ( row.right ( ) - 10.0f, row.center ( ).y ), ink ( plugin::tone::INK_FAINT ), render::align::RIGHT );

		if ( tips [ i ] )
			tip ( id, tips [ i ], row );

		if ( clicked ) {

			canvas.pop_clip ( );
			menu_activate ( items [ i ] );

			return;

		}

	}

	canvas.pop_clip ( );

}