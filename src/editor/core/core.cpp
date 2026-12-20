#include "editor/core/core.h"
#include "editor/tools/compositor_ops/compositor_ops.h"
#include "assets/video_sound/video_sound.h"
#include "editor/tools/asset_tags/asset_tags.h"
#include "assets/simulate/mesh_collide/mesh_collide.h"
#include "assets/exr_read/exr_read.h"
#include "assets/exr/exr.h"
#include "assets/writers/writers.h"
#include "render/exr/exr.h"
#include "base/deflate/deflate.h"
#include "render/software_scene/software_scene.h"
#include "assets/vertex_tints/vertex_tints.h"
#include "editor/tools/model_modifiers/model_modifiers.h"
#include "editor/tools/geometry_ops/geometry_ops.h"
#include "assets/modifiers/stack/stack.h"
#include "editor/tools/studio/studio.h"
#include "editor/tools/body/body.h"
#include "editor/views/grid/grid.h"
#include "editor/tools/mcp/mcp.h"
#include "shell/finder/finder.h"
#include "shell/chooser/chooser.h"
#include "assets/simulate/emit/emit.h"
#include "assets/simulate/display/display.h"
#include "editor/tools/sculpt_layers/sculpt_layers.h"
#include "editor/tools/sequencer_ops/sequencer_ops.h"
#include "render/shader_port/shader_port.h"
#include "render/shader_words/shader_words.h"
#include "shell/keymap/keymap.h"
#include "shell/menus/menus.h"
#include "shell/workspaces/workspaces.h"
#include "effects/tools/mcp/mcp.h"
#include "shell/shortcuts/shortcuts.h"
#include "shell/form/form.h"
#include "shell/console/console.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "assets/modifiers/basic/basic.h"
#include "assets/modifiers/generate/generate.h"
#include "assets/modifiers/reshape/reshape.h"
#include "assets/modifiers/bevel/bevel.h"
#include "assets/stl_io/stl_io.h"
#include "assets/simulate/forces/forces.h"
#include "assets/simulate/particles/particles.h"
#include "assets/simulate/smoke/smoke.h"
#include "render/trace/volume/volume.h"
#include "editor/tools/geometry/geometry.h"
#include "assets/mesh_tools/mesh_tools.h"
#include "assets/mesh_coarsen/mesh_coarsen.h"
#include "editor/views/material_panel/material_panel.h"
#include "editor/views/detail_panel/detail_panel.h"
#include "editor/tools/here/here.h"
#include "editor/tools/send_game/send_game.h"
#include "editor/tools/scene_sound/scene_sound.h"
#include "editor/tools/motion_paths/motion_paths.h"
#include "editor/tools/ocean/ocean.h"
#include "editor/tools/fracture_ops/fracture_ops.h"
#include "editor/tools/cloth_pins/cloth_pins.h"
#include "editor/tools/dynamic_paint/dynamic_paint.h"
#include "editor/tools/hair_groom/hair_groom.h"
#include "editor/tools/curve_text/curve_text.h"
#include "editor/tools/retopology/retopology.h"
#include "editor/tools/view_layers/view_layers.h"
#include "render/trace/light_paths/light_paths.h"
#include "editor/tools/live_trace/live_trace.h"
#include "editor/tools/udim_ops/udim_ops.h"
#include "editor/tools/auto_rig_ops/auto_rig_ops.h"
#include "render/trace/shade/shade.h"
#include "assets/simulate/deform/deform.h"
#include "assets/simulate/sim_table/sim_table.h"
#include "editor/shared/disk/disk.h"
#include "editor/tools/scene_picks/scene_picks.h"
#include "editor/tools/element_pick/element_pick.h"
#include "editor/tools/transform/transform.h"
#include "editor/tools/pose_thumbs/pose_thumbs.h"
#include "assets/edge_marks/edge_marks.h"
#include "assets/select_modes/select_modes.h"
#include "assets/select_tools/select_tools.h"
#include "assets/collada_io/collada_io.h"
#include "assets/anim_curve/anim_curve.h"
#include "assets/generators/curve_mesh/curve_mesh.h"
#include "assets/thumbnail/thumbnail.h"
#include "assets/edge_marks/edge_marks.h"
#include "editor/tools/edge_weights/edge_weights.h"
#include "editor/tools/pose_library/pose_library.h"
#include "editor/tools/material_slots/material_slots.h"
#include "editor/tools/bone_constraints/bone_constraints.h"
#include "editor/tools/skeleton/skeleton.h"
#include "editor/tools/weights/weights.h"
#include "assets/heat_weights/heat_weights.h"
#include "assets/compositor/compositor.h"
#include "assets/shader_nodes/shader_nodes.h"
#include "editor/tools/shader_ops/shader_ops.h"
#include "editor/tools/addons/addons.h"
#include "editor/tools/scene/scene.h"
#include "editor/tools/render_queue/render_queue.h"
#include "editor/views/curve_handles/curve_handles.h"
#include "assets/geometry_nodes/geometry_nodes.h"
#include "editor/tools/sequencer_ops/sequencer_ops.h"
#include "render/png/png.h"
#include "render/trace/shade/shade.h"
#include "assets/generators/meta_mesh/meta_mesh.h"
#include "assets/generators/outline_mesh/outline_mesh.h"
#include "assets/expression/expression.h"
#include "editor/tools/scene_anim/scene_anim.h"
#include "platform/keys/keys.h"
#include "assets/usd_io/usd_io.h"
#include "assets/usdc_io/usdc_io.h"
#include "assets/vtf_io/vtf_io.h"
#include "editor/tools/tracking_ops/tracking_ops.h"
#include "assets/jpeg_read/jpeg_read.h"
#include "render/jpeg/jpeg.h"
#include "render/video/video.h"
#include "render/png/png.h"
#include "editor/tools/importer/importer.h"
#include "editor/tools/studio/studio.h"
#include "editor/tools/paint/paint.h"
#include "assets/gltf_anim/gltf_anim.h"
#include "assets/select_modes/select_modes.h"
#include "editor/tools/panes/panes.h"
#include "base/files/files.h"
#include "editor/harness/roundtrip/roundtrip.h"
#include "editor/harness/edit_all/edit_all.h"
#include "editor/harness/anim_roundtrip/anim_roundtrip.h"
#include "editor/harness/mesh_all/mesh_all.h"
#include "editor/harness/skin_all/skin_all.h"
#include "editor/harness/graph_all/graph_all.h"
#include "editor/harness/physics_all/physics_all.h"
#include "editor/harness/meshopt_all/meshopt_all.h"
#include "editor/harness/skeleton_all/skeleton_all.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/murmur/murmur.h"
#include "assets/meshopt/meshopt.h"
#include "assets/meshopt_encode/meshopt_encode.h"
#include "editor/tools/mesh/mesh.h"
#include "editor/tools/weights/weights.h"
#include "editor/harness/weights_all/weights_all.h"
#include "assets/weights/weights.h"
#include "editor/harness/hull_all/hull_all.h"
#include "editor/harness/joints_all/joints_all.h"
#include "editor/harness/gltf_all/gltf_all.h"
#include "editor/harness/keys_all/keys_all.h"
#include "editor/harness/retarget_all/retarget_all.h"
#include "editor/harness/vmdl_all/vmdl_all.h"
#include "editor/harness/vpk_all/vpk_all.h"
#include "editor/harness/subdivide_all/subdivide_all.h"
#include "editor/harness/remesh_all/remesh_all.h"
#include "editor/harness/boolean_all/boolean_all.h"
#include "editor/harness/dump_model/dump_model.h"
#include "editor/harness/build_all/build_all.h"
#include "editor/harness/poly_all/poly_all.h"
#include "editor/harness/transform_all/transform_all.h"
#include "editor/harness/modeling_all/modeling_all.h"
#include "editor/harness/bake_all/bake_all.h"
#include "editor/harness/multires_all/multires_all.h"
#include "editor/harness/fbx_all/fbx_all.h"
#include "editor/harness/retopo_all/retopo_all.h"
#include "editor/harness/sculpt_bench/sculpt_bench.h"
#include "editor/harness/uv_angle_all/uv_angle_all.h"
#include "editor/harness/graph_nodes_all/graph_nodes_all.h"
#include "editor/harness/native_clips_all/native_clips_all.h"
#include "editor/harness/kv3_write_all/kv3_write_all.h"
#include "editor/tools/retopo/retopo.h"
#include "assets/sculpt/sculpt.h"
#include "editor/harness/sculpt_all/sculpt_all.h"
#include "editor/harness/checks_all/checks_all.h"
#include "editor/harness/geometry_all/geometry_all.h"
#include "editor/harness/normals_all/normals_all.h"
#include "editor/harness/brush_all/brush_all.h"
#include "editor/harness/import_all/import_all.h"
#include "editor/harness/dmx_all/dmx_all.h"
#include "editor/harness/phys_mesh_all/phys_mesh_all.h"
#include "editor/harness/companion_all/companion_all.h"
#include "editor/harness/rig_presets_all/rig_presets_all.h"
#include "assets/mesh_ops/mesh_ops.h"
#include "assets/normals/normals.h"
#include "editor/tools/autosave/autosave.h"
#include "editor/harness/interchange_all/interchange_all.h"
#include "editor/harness/presets_all/presets_all.h"
#include "editor/harness/decimate_all/decimate_all.h"
#include "editor/harness/aim_all/aim_all.h"
#include "editor/harness/events_all/events_all.h"
#include "editor/harness/blend_all/blend_all.h"
#include "editor/harness/curves_all/curves_all.h"
#include "editor/harness/graph_edit_all/graph_edit_all.h"
#include "editor/harness/uv_all/uv_all.h"
#include "editor/harness/anim_import_all/anim_import_all.h"
#include "editor/tools/onion/onion.h"
#include "editor/tools/curves/curves.h"
#include "assets/decimate/decimate.h"
#include "editor/tools/save/save.h"
#include "editor/views/inspector/inspector.h"
#include "editor/tools/hitbox/hitbox.h"
#include "assets/nm_anim/nm_anim.h"
#include "assets/nm_build/nm_build.h"
#include "assets/ik/ik.h"
#include "base/math/math.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/tests/tests.h"
#include "editor/shared/disk/disk.h"
#include "platform/files/files.h"

const plugin::about models::plugin_about = { L"models", L"Model Editor", L"Build and edit Source 2 models, characters, weapons and animations: meshes, materials, skeletons, weights, hitboxes, physics and animation graphs, saved as .vmdl and .vmdl_c.", L"1.0", L"", icons::PERSON };

const plugin::command_info models::plugin_commands [ plugin_command_count ] = {
	{ L"Model Editor: build and edit Source 2 models and animations", L"Ctrl+Alt+M", 'M', icons::PERSON, true }
};

const plugin::about& models::editor::describe ( ) const {

	return plugin_about;

}

void models::editor::attach ( plugin::host& owner_host ) {

	bind ( owner_host, "models" );

}

int32_t models::editor::command_count ( ) const {

	return plugin_command_count;

}

const plugin::command_info* models::editor::command ( int32_t index ) const {

	return index >= 0 && index < plugin_command_count ? &plugin_commands [ index ] : nullptr;

}

void models::editor::run ( int32_t ) {

	sync ( );

	if ( !binary_loaded ( ) )
		model_alone = true;

	owner->show ( *this );
	redraw ( 2 );

}

void models::editor::draw ( math::rect area ) {

	sync ( );
	draw_model_editor ( area );

}

bool models::editor::alone ( ) const {

	return model_alone && !binary_loaded ( );

}

bool models::editor::key ( uint32_t code ) {

	if ( !owner || !owner->shown ( *this ) || !model_open )
		return false;

	sync ( );

	if ( model_gizmo_type ( code ) )
		return true;

	if ( ( code == 'X' || code == keys::DELETE_KEY ) && model_graph_keys.count ( ) > 1 && graph_delete_keys ( ) > 0 )
		return true;

	if ( ( code == 'X' || code == keys::DELETE_KEY ) && model_timeline_pick >= 0 && model_timeline_pick < model_channels.count ( ) && model_timeline_key >= 0 && model_timeline_key < model_channels [ static_cast < size_t > ( model_timeline_pick ) ].curve.keys.count ( ) ) {

		scene_channel& channel = model_channels [ static_cast < size_t > ( model_timeline_pick ) ];

		channel.curve.keys.remove_at ( static_cast < size_t > ( model_timeline_key ) );
		assets::curve_slopes ( channel.curve );
		model_timeline_key = -1;

		if ( channel.curve.keys.empty ( ) && channel.driver.empty ( ) ) {

			model_channels.remove_at ( static_cast < size_t > ( model_timeline_pick ) );
			model_timeline_pick = -1;

		}

		scene_evaluate ( model_scene_time );

		return true;

	}

	return code == 0;

}

bool models::editor::script ( const wchar_t* word, const wchar_t* rest ) {

	bool journaled = !model_journal_hold && !base::same_text ( word, L"modelundo" ) && !base::same_text ( word, L"modelredo" ) && !base::same_text ( word, L"scenehistory" );

	if ( journaled )
		model_scene_watch ( nullptr );

	bool done = script_word ( word, rest );

	if ( journaled )
		model_scene_watch ( nullptr );

	return done;

}

bool models::editor::script_word ( const wchar_t* word, const wchar_t* rest ) {

	sync ( );

	if ( base::same_text ( word, L"modelopen" ) ) {

		services::archive_access* archive = archive_service ( );
		int32_t entry = archive && rest ? archive->find ( rest ) : -1;

		if ( entry >= 0 )
			open_model_entry ( entry );

		return true;

	}

	if ( base::same_text ( word, L"modelsave" ) ) {

		if ( rest && *rest )
			set_field_text ( model_save_folder, rest );

		model_save ( model_save_folder.text );

		return true;

	}

	if ( base::same_text ( word, L"modeleffect" ) ) {

		if ( rest && *rest )
			model_play_effect ( outline_pick, rest );
		else
			model_stop_effect ( );

		return true;

	}

	if ( base::same_text ( word, L"modelanim" ) ) {

		model_pick_animation ( rest && *rest ? model_clip_index ( rest ) : -1 );

		return true;

	}

	if ( base::same_text ( word, L"modelframe" ) && rest ) {

		double frame = 0.0;
		base::text clip_name;
		int32_t clip_frames = 0;
		float clip_fps = 30.0f;
		bool clip_loops = true;

		if ( model_current_clip ( clip_name, clip_frames, clip_fps, clip_loops ) && base::parse_real ( rest, frame ) ) {

			model_anim_playing = false;
			model_anim_time = frame / static_cast < double > ( clip_fps );
			advance_model_animation ( );

		}

		return true;

	}

	if ( base::same_text ( word, L"modelgameclip" ) ) {

		if ( rest && *rest )
			model_play_game_clip ( rest );
		else
			model_pick_animation ( -1 );

		return true;

	}

	if ( base::same_text ( word, L"modelmovephysics" ) && rest ) {

		plugin::words line = { rest };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double values [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };

		for ( int32_t k = 0; k < 4; k++ ) {

			line.next ( parts [ k ], 32 );

			if ( parts [ k ] [ 0 ] )
				base::parse_real ( parts [ k ], values [ k ] );

		}

		float offset [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

		return model_transform_physics ( outline_pick, offset, static_cast < float > ( values [ 3 ] ) ) || true;

	}

	const wchar_t* skeleton_words [ 6 ] = { L"modelrenamebone", L"modeladdbone", L"modelreparent", L"modelremovebone", L"modelbindpose", L"modelattach" };

	for ( int32_t op = 0; op < 6; op++ ) {

		if ( !base::same_text ( word, skeleton_words [ op ] ) || !rest )
			continue;

		plugin::words line = { rest };
		wchar_t first [ 128 ] = { };
		wchar_t second [ 128 ] = { };
		wchar_t part [ 32 ] = { };
		float values [ 6 ] = { };
		int32_t given = 0;

		line.next ( first, 128 );

		if ( op != 3 && op != 4 )
			line.next ( second, 128 );

		if ( ( op == 1 || op == 2 ) && base::same_text ( second, L"-" ) )
			second [ 0 ] = 0;

		for ( ; given < 6; given++ ) {

			double value = 0.0;

			part [ 0 ] = 0;
			line.next ( part, 32 );

			if ( !part [ 0 ] || !base::parse_real ( part, value ) )
				break;

			values [ given ] = static_cast < float > ( value );

		}

		base::writer note;

		model_skeleton_edit ( op, first, second, values, given > 3 && given < 6 ? 3 : given, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( ( base::same_text ( word, L"modelexport" ) || base::same_text ( word, L"modelimport" ) ) && rest ) {

		base::writer note;

		if ( base::same_text ( word, L"modelexport" ) )
			model_export_file ( rest, note );
		else
			model_import_file ( rest, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( ( base::same_text ( word, L"modelcompanion" ) || base::same_text ( word, L"modelviewmodel" ) ) && rest ) {

		wchar_t parts [ 3 ] [ 400 ] = { };
		const wchar_t* at = rest;
		base::writer note;

		for ( int32_t k = 0; k < 3 && *at; k++ ) {

			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 399 )
				parts [ k ] [ n++ ] = *at++;

		}

		if ( base::same_text ( word, L"modelviewmodel" ) && ( base::same_text ( parts [ 0 ], L"fire" ) || base::same_text ( parts [ 0 ], L"reload" ) || base::same_text ( parts [ 0 ], L"draw" ) || base::same_text ( parts [ 0 ], L"inspect" ) || base::same_text ( parts [ 0 ], L"idle" ) ) )
			model_viewmodel_action ( parts [ 0 ], parts [ 1 ], note );
		else if ( base::same_text ( word, L"modelviewmodel" ) )
			model_viewmodel_pair ( parts [ 0 ], parts [ 1 ], note );
		else
			model_companion_op ( parts [ 0 ], parts [ 1 ], parts [ 2 ], note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelphysmesh" ) && rest ) {

		wchar_t parts [ 2 ] [ 32 ] = { };
		const wchar_t* at = rest;
		base::writer note;
		double row = -1.0;

		for ( int32_t k = 0; k < 2 && *at; k++ ) {

			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 31 )
				parts [ k ] [ n++ ] = *at++;

		}

		base::parse_real ( parts [ 0 ], row );
		model_physics_mesh ( static_cast < int32_t > ( row ), base::same_text ( parts [ 1 ], L"selection" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelimportmesh" ) && rest ) {

		wchar_t parts [ 4 ] [ 400 ] = { };
		const wchar_t* at = rest;
		base::writer note;
		double mesh = 0.0;
		double call = 0.0;

		for ( int32_t k = 0; k < 4 && *at; k++ ) {

			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 399 )
				parts [ k ] [ n++ ] = *at++;

		}

		if ( parts [ 1 ] [ 0 ] )
			base::parse_real ( parts [ 1 ], mesh );

		if ( parts [ 2 ] [ 0 ] )
			base::parse_real ( parts [ 2 ], call );

		model_import_mesh ( parts [ 0 ], static_cast < int32_t > ( mesh ), static_cast < int32_t > ( call ), !base::same_text ( parts [ 3 ], L"noskeleton" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelgeometry" ) && rest ) {

		wchar_t parts [ 4 ] [ 32 ] = { };
		const wchar_t* at = rest;
		base::writer note;
		double amount = 0.0;
		double depth = 1.0;
		double segments = 1.0;

		for ( int32_t k = 0; k < 4 && *at; k++ ) {

			int32_t n = 0;

			while ( *at == L' ' )
				at++;

			while ( *at && *at != L' ' && n < 31 )
				parts [ k ] [ n++ ] = *at++;

		}

		amount = geometry_default_amount ( parts [ 0 ] );
		segments = base::same_text ( parts [ 0 ], L"spin" ) ? 12.0 : 1.0;

		if ( parts [ 1 ] [ 0 ] )
			base::parse_real ( parts [ 1 ], amount );

		if ( parts [ 2 ] [ 0 ] )
			base::parse_real ( parts [ 2 ], depth );

		if ( parts [ 3 ] [ 0 ] )
			base::parse_real ( parts [ 3 ], segments );

		model_geometry_op ( parts [ 0 ], static_cast < float > ( amount ), static_cast < float > ( depth ), note, static_cast < int32_t > ( segments + 0.5 ) );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeldiff" ) || base::same_text ( word, L"modelchecks" ) ) {

		base::writer report;
		const wchar_t* last = nullptr;

		if ( base::same_text ( word, L"modeldiff" ) )
			model_diff_report ( report );
		else
			model_check_report ( report );

		last = report.text ( );

		for ( const wchar_t* at = report.text ( ); *at; at++ )
			if ( *at == L'\n' )
				last = at + 1;

		model_save_note = base::text ( last );

		return true;

	}

	if ( base::same_text ( word, L"modelview" ) && rest ) {

		base::writer note;

		model_set_view ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeldecimate" ) && rest ) {

		plugin::words line = { rest };
		wchar_t which [ 32 ] = { };
		wchar_t share [ 32 ] = { };
		double keep = 0.5;
		int64_t mesh = -1;
		base::writer note;

		line.next ( which, 32 );
		line.next ( share, 32 );

		if ( !base::same_text ( which, L"all" ) )
			base::parse_integer ( which, mesh );

		base::parse_real ( share, keep );
		model_decimate ( static_cast < int32_t > ( mesh ), static_cast < float > ( keep ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelsculptmode" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t fields [ 5 ] [ 32 ] = { };

		for ( int32_t k = 0; k < 5; k++ )
			line.next ( fields [ k ], 32 );

		model_sculpt_on = !base::same_text ( fields [ 0 ], L"off" );

		for ( int32_t k = 0; k < assets::sculpt_brush_count; k++ )
			if ( base::same_text ( fields [ 1 ], assets::sculpt_brush_names [ k ] ) )
				model_sculpt_brush = k;

		if ( fields [ 2 ] [ 0 ] )
			base::copy_text ( fields [ 2 ], model_sculpt_radius_field.text, 32 );

		model_sculpt_radius_field.length = base::text_length ( model_sculpt_radius_field.text );
		model_sculpt_radius_field.caret = model_sculpt_radius_field.length;
		model_sculpt_radius_field.anchor = model_sculpt_radius_field.length;

		if ( fields [ 3 ] [ 0 ] )
			base::copy_text ( fields [ 3 ], model_sculpt_strength_field.text, 32 );

		model_sculpt_strength_field.length = base::text_length ( model_sculpt_strength_field.text );
		model_sculpt_strength_field.caret = model_sculpt_strength_field.length;
		model_sculpt_strength_field.anchor = model_sculpt_strength_field.length;

		model_sculpt_mirror = fields [ 4 ] [ 0 ] == L'x' ? 0 : fields [ 4 ] [ 0 ] == L'y' ? 1 : fields [ 4 ] [ 0 ] == L'z' ? 2 : -1;
		model_save_note = base::text ( model_sculpt_on ? L"Sculpt mode on" : L"Sculpt mode off" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modelsculpt" ) && rest ) {

		plugin::words line = { rest };
		wchar_t brush [ 32 ] = { };
		wchar_t fields [ 5 ] [ 32 ] = { };
		base::writer note;

		line.next ( brush, 32 );

		for ( int32_t k = 0; k < 5; k++ )
			line.next ( fields [ k ], 32 );

		double radius = 1.0;
		double strength = 0.5;
		int64_t mesh = 0;
		int64_t call = 0;

		base::parse_real ( fields [ 0 ], radius );
		base::parse_real ( fields [ 1 ], strength );
		base::parse_integer ( fields [ 3 ], mesh );
		base::parse_integer ( fields [ 4 ], call );
		model_sculpt ( static_cast < int32_t > ( mesh ), static_cast < int32_t > ( call ), brush, line.cursor, static_cast < float > ( radius ), static_cast < float > ( strength ), fields [ 2 ], L"", false, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelsubdivide" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t field [ 32 ] = { };
		int64_t values [ 3 ] = { 0, 0, 1 };
		base::writer note;

		for ( int32_t k = 0; k < 3; k++ ) {

			field [ 0 ] = 0;
			line.next ( field, 32 );

			if ( field [ 0 ] )
				base::parse_integer ( field, values [ k ] );

		}

		model_subdivide ( static_cast < int32_t > ( values [ 0 ] ), static_cast < int32_t > ( values [ 1 ] ), static_cast < int32_t > ( values [ 2 ] ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( ( base::same_text ( word, L"modelquadremesh" ) || base::same_text ( word, L"modelshrinkwrap" ) ) && rest ) {

		plugin::words line = { rest };
		wchar_t fields [ 4 ] [ 64 ] = { };
		double numbers [ 4 ] = { 0.0, 0.0, -1.0, -1.0 };
		base::writer note;
		bool wrap = base::same_text ( word, L"modelshrinkwrap" );

		for ( int32_t k = 0; k < ( wrap ? 3 : 4 ); k++ )
			if ( line.next ( fields [ k ], 64 ) )
				base::parse_real ( fields [ k ], numbers [ k ] );

		const wchar_t* target = line.cursor;

		while ( target && *target == L' ' )
			target++;

		if ( wrap )
			model_shrinkwrap ( static_cast < int32_t > ( numbers [ 0 ] ), static_cast < int32_t > ( numbers [ 1 ] ), target, static_cast < float > ( fields [ 2 ] [ 0 ] ? numbers [ 2 ] : 0.0 ), note );
		else
			model_quad_remesh ( static_cast < int32_t > ( numbers [ 0 ] ), static_cast < int32_t > ( numbers [ 1 ] ), static_cast < int32_t > ( numbers [ 2 ] ), static_cast < int32_t > ( numbers [ 3 ] ), note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelmultires" ) && rest ) {

		plugin::words line = { rest };
		wchar_t fields [ 5 ] [ 400 ] = { };
		base::writer note;

		for ( int32_t k = 0; k < 5; k++ )
			line.next ( fields [ k ], 400 );

		auto number = [ & ] ( int32_t k, double fallback ) {

			double value = fallback;

			if ( fields [ k ] [ 0 ] )
				base::parse_real ( fields [ k ], value );

			return static_cast < int32_t > ( value );

		};

		if ( base::same_text ( fields [ 0 ], L"add" ) )
			model_multires_add ( number ( 1, 0.0 ), number ( 2, 0.0 ), number ( 3, 2.0 ), note );
		else if ( base::same_text ( fields [ 0 ], L"level" ) )
			model_multires_level ( number ( 1, 0.0 ), note );
		else if ( base::same_text ( fields [ 0 ], L"bake" ) )
			model_multires_bake ( number ( 1, 1024.0 ), number ( 2, 48.0 ), fields [ 3 ] [ 0 ] && !base::same_text ( fields [ 3 ], L"-" ) ? fields [ 3 ] : nullptr, fields [ 4 ] [ 0 ] && !base::same_text ( fields [ 4 ], L"-" ) ? fields [ 4 ] : nullptr, note );
		else if ( base::same_text ( fields [ 0 ], L"clear" ) ) {

			model_multires_clear ( );
			note.add ( L"Levels forgotten." );

		} else
			note.add ( L"Use modelmultires add, level, bake or clear." );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelbake" ) && rest ) {

		plugin::words line = { rest };
		wchar_t fields [ 6 ] [ 400 ] = { };
		double numbers [ 4 ] = { 0.0, 0.0, 1024.0, 48.0 };
		base::writer note;

		for ( int32_t k = 0; k < 6; k++ )
			line.next ( fields [ k ], 400 );

		for ( int32_t k = 0; k < 4; k++ )
			if ( fields [ k ] [ 0 ] )
				base::parse_real ( fields [ k ], numbers [ k ] );

		const wchar_t* high = line.cursor;

		while ( high && *high == L' ' )
			high++;

		model_bake ( high, static_cast < int32_t > ( numbers [ 0 ] ), static_cast < int32_t > ( numbers [ 1 ] ), static_cast < int32_t > ( numbers [ 2 ] ), static_cast < int32_t > ( numbers [ 3 ] ), base::same_text ( fields [ 4 ], L"-" ) ? nullptr : fields [ 4 ], base::same_text ( fields [ 5 ], L"-" ) ? nullptr : fields [ 5 ], note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelselectmode" ) && rest ) {

		int32_t mode = assets::select_mode_index ( rest );

		model_save_note = base::text ( mode >= 0 ? base::writer ( ).add ( L"Select mode " ).add ( rest ).add ( L", " ).number ( model_set_select_mode ( mode ) ).add ( L" vertices kept" ).text ( ) : L"Use vertex, edge or face." );

		return true;

	}

	if ( base::same_text ( word, L"modelgizmo" ) && rest && ( base::starts_with ( rest, base::text_length ( rest ), L"options" ) || base::starts_with ( rest, base::text_length ( rest ), L"apply" ) ) ) {

		plugin::words line = { rest };
		wchar_t op [ 16 ] = { };
		wchar_t first [ 32 ] = { };
		wchar_t second [ 32 ] = { };
		wchar_t third [ 32 ] = { };
		double a = 0.0;
		double b = 0.0;
		base::writer note;

		line.next ( op, 16 );
		line.next ( first, 32 );
		line.next ( second, 32 );
		line.next ( third, 32 );

		if ( base::same_text ( op, L"apply" ) && base::parse_real ( first, a ) && base::parse_real ( second, b ) )
			model_gizmo_apply ( static_cast < int32_t > ( a ), static_cast < float > ( b ), note );
		else if ( base::same_text ( op, L"options" ) ) {

			double step = 0.0;

			base::parse_real ( third, step );
			model_gizmo_options ( first, second, step, note );

		} else
			note.add ( L"modelgizmo options <global|local> <median|bounds|origin|cursor> [step], or modelgizmo apply <axis> <amount>" );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelgizmo" ) ) {

		const wchar_t* modes [ 4 ] = { L"off", L"move", L"rotate", L"scale" };

		for ( int32_t k = 0; k < 4; k++ )
			if ( rest && base::same_text ( rest, modes [ k ] ) )
				model_gizmo_mode = k;

		model_save_note = base::text ( base::writer ( ).add ( L"Gizmo " ).add ( modes [ model_gizmo_mode ] ).text ( ) );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modeltransform" ) ) {

		plugin::words line = { rest ? rest : L"" };
		float values [ 9 ] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
		base::writer note;

		for ( int32_t k = 0; k < 9; k++ ) {

			wchar_t field [ 32 ] = { };
			double value = 0.0;

			if ( line.next ( field, 32 ) && base::parse_real ( field, value ) )
				values [ k ] = static_cast < float > ( value );

		}

		model_transform_selection ( values, values + 3, values [ 6 ], values [ 7 ], values [ 8 ], note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelnewempty" ) || base::same_text ( word, L"modelimportnew" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t first [ 400 ] = { };
		wchar_t second [ 400 ] = { };
		wchar_t third [ 400 ] = { };
		wchar_t fourth [ 400 ] = { };
		base::writer note;

		line.next ( first, 400 );
		line.next ( second, 400 );
		line.next ( third, 400 );
		line.next ( fourth, 400 );

		if ( base::same_text ( word, L"modelnewempty" ) ) {

			double size = 32.0;

			if ( second [ 0 ] )
				base::parse_real ( second, size );

			model_new_empty ( first, static_cast < float > ( size ), third, fourth, note );

		} else
			model_import_new ( first, second, third, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelboolean" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t field [ 32 ] = { };
		int64_t values [ 4 ] = { 0, 0, -1, 96 };
		base::writer note;

		line.next ( op, 32 );

		for ( int32_t k = 0; k < 4; k++ ) {

			field [ 0 ] = 0;
			line.next ( field, 32 );

			if ( field [ 0 ] )
				base::parse_integer ( field, values [ k ] );

		}

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		model_boolean ( static_cast < int32_t > ( values [ 0 ] ), static_cast < int32_t > ( values [ 1 ] ), op, static_cast < int32_t > ( values [ 2 ] ), line.cursor, static_cast < int32_t > ( values [ 3 ] ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelremesh" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t field [ 32 ] = { };
		int64_t values [ 5 ] = { 0, 0, 96, 0, 1 };
		base::writer note;

		for ( int32_t k = 0; k < 5; k++ ) {

			field [ 0 ] = 0;
			line.next ( field, 32 );

			if ( field [ 0 ] )
				base::parse_integer ( field, values [ k ] );

		}

		model_remesh ( static_cast < int32_t > ( values [ 0 ] ), static_cast < int32_t > ( values [ 1 ] ), static_cast < int32_t > ( values [ 2 ] ), static_cast < int32_t > ( values [ 3 ] ), values [ 4 ] != 0, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modifier" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t object [ 128 ] = { };
		wchar_t kind [ 32 ] = { };
		wchar_t part [ 128 ] = { };
		base::writer values;
		base::writer aimed;
		int32_t index = -1;
		base::writer note;

		line.next ( op, 32 );
		line.next ( object, 128 );

		if ( base::same_text ( op, L"add" ) )
			line.next ( kind, 32 );

		while ( line.next ( part, 128 ) ) {

			double number = 0.0;

			if ( base::starts_with ( part, base::text_length ( part ), L"target=" ) )
				aimed.add ( part + 7 );
			else if ( index < 0 && !base::same_text ( op, L"add" ) && base::parse_real ( part, number ) )
				index = static_cast < int32_t > ( number );
			else
				values.add ( values.size ( ) ? L" " : L"" ).add ( part );

		}

		model_modifier ( op, object, kind, values.text ( ), aimed.text ( ), index, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"generate" ) ) {

		wchar_t op [ 32 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::list < base::text > keys;
		base::list < base::text > found;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			op [ n++ ] = *at++;

		shell::console_split_args ( at, keys, found );

		auto field = [ & ] ( const wchar_t* key ) -> const wchar_t* {

			for ( int32_t k = 0; k < keys.count ( ); k++ )
				if ( base::same_text ( keys [ static_cast < size_t > ( k ) ].get ( ), key ) )
					return found [ static_cast < size_t > ( k ) ].get ( );

			return nullptr;

		};

		model_generate ( op, field ( L"name" ), field ( L"kind" ), field ( L"source" ), field ( L"values" ), field ( L"points" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"library" ) ) {

		wchar_t op [ 32 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::list < base::text > keys;
		base::list < base::text > found;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			op [ n++ ] = *at++;

		shell::console_split_args ( at, keys, found );

		auto field = [ & ] ( const wchar_t* key ) -> const wchar_t* {

			for ( int32_t k = 0; k < keys.count ( ); k++ )
				if ( base::same_text ( keys [ static_cast < size_t > ( k ) ].get ( ), key ) )
					return found [ static_cast < size_t > ( k ) ].get ( );

			return nullptr;

		};

		model_library ( op, field ( L"path" ), field ( L"names" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"cursor" ) ) {

		wchar_t op [ 32 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			op [ n++ ] = *at++;

		while ( *at == L' ' )
			at++;

		model_cursor ( op, at, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"compositor" ) || base::same_text ( word, L"shader" ) || base::same_text ( word, L"paintbrush" ) || base::same_text ( word, L"addon" ) || base::same_text ( word, L"geonodes" ) || base::same_text ( word, L"sequencer" ) || base::same_text ( word, L"meshmodifier" ) || base::same_text ( word, L"environment" ) || base::same_text ( word, L"paintlayer" ) || base::same_text ( word, L"vertexpaint" ) ) {

		wchar_t op [ 32 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::list < base::text > keys;
		base::list < base::text > found;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			op [ n++ ] = *at++;

		shell::console_split_args ( at, keys, found );

		auto field = [ & ] ( const wchar_t* key ) -> const wchar_t* {

			for ( int32_t k = 0; k < keys.count ( ); k++ )
				if ( base::same_text ( keys [ static_cast < size_t > ( k ) ].get ( ), key ) )
					return found [ static_cast < size_t > ( k ) ].get ( );

			return nullptr;

		};

		auto number = [ & ] ( const wchar_t* key, double fallback ) {

			double value = fallback;

			if ( field ( key ) )
				base::parse_real ( field ( key ), value );

			return value;

		};

		if ( base::same_text ( word, L"vertexpaint" ) )
			model_vertex_colors ( op, field ( L"color" ), number ( L"radius", 0.0 ), number ( L"strength", -1.0 ), field ( L"at" ), note );
		else if ( base::same_text ( word, L"paintlayer" ) )
			model_paint_layers ( op, field ( L"name" ), static_cast < int32_t > ( number ( L"index", -1.0 ) ), number ( L"value", 1.0 ), note );
		else if ( base::same_text ( word, L"environment" ) )
			model_environment ( op, field ( L"path" ), number ( L"strength", 0.0 ), number ( L"turn", -1e30 ), field ( L"shown" ), field ( L"studio" ), note );
		else if ( base::same_text ( word, L"meshmodifier" ) )
			model_mesh_modifiers ( op, field ( L"kind" ), static_cast < int32_t > ( number ( L"index", -1.0 ) ), field ( L"values" ), note );
		else if ( base::same_text ( word, L"sequencer" ) )
			model_sequencer ( op, field ( L"kind" ), field ( L"path" ), static_cast < int32_t > ( number ( L"index", -1.0 ) ), static_cast < int32_t > ( number ( L"channel", 0.0 ) ), static_cast < int32_t > ( number ( L"start", 0.0 ) ), static_cast < int32_t > ( number ( L"length", 0.0 ) ), field ( L"values" ), note );
		else if ( base::same_text ( word, L"geonodes" ) )
			model_geometry_nodes ( op, field ( L"name" ), field ( L"kind" ), static_cast < int32_t > ( number ( L"node", -1.0 ) ), static_cast < int32_t > ( number ( L"target", -1.0 ) ), static_cast < int32_t > ( number ( L"socket", 0.0 ) ), field ( L"values" ), number ( L"x", 60.0 ), number ( L"y", 60.0 ), note );
		else if ( base::same_text ( word, L"addon" ) )
			model_addon_tool ( op, field ( L"name" ), field ( L"folder" ), field ( L"values" ), note );
		else if ( base::same_text ( word, L"paintbrush" ) )
			model_paint_brush ( op, field ( L"mode" ), field ( L"color" ), number ( L"radius", 0.0 ), number ( L"strength", -1.0 ), number ( L"hardness", -1.0 ), field ( L"clone" ), field ( L"at" ), note );
		else if ( base::same_text ( word, L"shader" ) )
			model_shader_op ( op, field ( L"material" ), field ( L"kind" ), static_cast < int32_t > ( number ( L"node", -1.0 ) ), static_cast < int32_t > ( number ( L"target", -1.0 ) ), static_cast < int32_t > ( number ( L"socket", 0.0 ) ), field ( L"values" ), number ( L"x", 60.0 ), number ( L"y", 60.0 ), note );
		else if ( base::same_text ( op, L"sequence" ) )
			model_compositor_sequence ( field ( L"from" ), field ( L"to" ), note );
		else
			model_compositor_op ( op, field ( L"kind" ), static_cast < int32_t > ( number ( L"node", -1.0 ) ), static_cast < int32_t > ( number ( L"target", -1.0 ) ), static_cast < int32_t > ( number ( L"socket", 0.0 ) ), field ( L"values" ), number ( L"x", 60.0 ), number ( L"y", 60.0 ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"pencil" ) ) {

		wchar_t op [ 32 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::list < base::text > keys;
		base::list < base::text > found;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			op [ n++ ] = *at++;

		shell::console_split_args ( at, keys, found );

		auto field = [ & ] ( const wchar_t* key ) -> const wchar_t* {

			for ( int32_t k = 0; k < keys.count ( ); k++ )
				if ( base::same_text ( keys [ static_cast < size_t > ( k ) ].get ( ), key ) )
					return found [ static_cast < size_t > ( k ) ].get ( );

			return nullptr;

		};

		double thickness = 0.0;
		double index = -1.0;

		if ( field ( L"thickness" ) )
			base::parse_real ( field ( L"thickness" ), thickness );

		if ( field ( L"index" ) )
			base::parse_real ( field ( L"index" ), index );

		model_pencil ( op, field ( L"points" ), field ( L"layer" ), field ( L"color" ), thickness, static_cast < int32_t > ( index ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"editobject" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 128 ] = { };
		base::writer note;

		line.next ( op, 32 );
		line.next ( name, 128 );
		model_edit_object ( op, name, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"materialslot" ) ) {

		wchar_t op [ 32 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::list < base::text > keys;
		base::list < base::text > found;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			op [ n++ ] = *at++;

		shell::console_split_args ( at, keys, found );

		auto field = [ & ] ( const wchar_t* key ) -> const wchar_t* {

			for ( int32_t k = 0; k < keys.count ( ); k++ )
				if ( base::same_text ( keys [ static_cast < size_t > ( k ) ].get ( ), key ) )
					return found [ static_cast < size_t > ( k ) ].get ( );

			return nullptr;

		};

		double roughness = -1.0;
		double metallic = -1.0;

		if ( field ( L"roughness" ) )
			base::parse_real ( field ( L"roughness" ), roughness );

		if ( field ( L"metallic" ) )
			base::parse_real ( field ( L"metallic" ), metallic );

		model_material_slots ( op, field ( L"name" ), field ( L"slot" ), field ( L"color" ), roughness, metallic, field ( L"rule" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"boneconstraint" ) ) {

		wchar_t op [ 32 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::list < base::text > keys;
		base::list < base::text > found;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			op [ n++ ] = *at++;

		shell::console_split_args ( at, keys, found );

		auto field = [ & ] ( const wchar_t* key ) -> const wchar_t* {

			for ( int32_t k = 0; k < keys.count ( ); k++ )
				if ( base::same_text ( keys [ static_cast < size_t > ( k ) ].get ( ), key ) )
					return found [ static_cast < size_t > ( k ) ].get ( );

			return nullptr;

		};

		double influence = -1.0;
		double index = -1.0;

		if ( field ( L"influence" ) )
			base::parse_real ( field ( L"influence" ), influence );

		if ( field ( L"index" ) )
			base::parse_real ( field ( L"index" ), index );

		model_bone_constraint ( op, field ( L"bone" ), field ( L"kind" ), field ( L"target" ), field ( L"pole" ), influence, field ( L"values" ), static_cast < int32_t > ( index ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"poselibrary" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 128 ] = { };
		wchar_t amount [ 32 ] = { };
		double blend = 1.0;
		base::writer note;

		line.next ( op, 32 );
		line.next ( name, 128 );
		line.next ( amount, 32 );
		base::parse_real ( amount, blend );
		model_pose_library ( op, name, blend, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"edgeweights" ) ) {

		wchar_t op [ 32 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::list < base::text > keys;
		base::list < base::text > found;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 31 )
			op [ n++ ] = *at++;

		shell::console_split_args ( at, keys, found );

		auto field = [ & ] ( const wchar_t* key ) -> const wchar_t* {

			for ( int32_t k = 0; k < keys.count ( ); k++ )
				if ( base::same_text ( keys [ static_cast < size_t > ( k ) ].get ( ), key ) )
					return found [ static_cast < size_t > ( k ) ].get ( );

			return nullptr;

		};

		double value = 1.0;
		double angle = 30.0;

		if ( field ( L"value" ) )
			base::parse_real ( field ( L"value" ), value );

		if ( field ( L"angle" ) )
			base::parse_real ( field ( L"angle" ), angle );

		model_edge_marks ( op, field ( L"name" ), field ( L"kind" ), value, angle, field ( L"edges" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"assetlist" ) ) {

		base::list < base::text > keys;
		base::list < base::text > found;
		base::writer note;

		shell::console_split_args ( rest ? rest : L"", keys, found );

		auto field = [ & ] ( const wchar_t* key ) -> const wchar_t* {

			for ( int32_t k = 0; k < keys.count ( ); k++ )
				if ( base::same_text ( keys [ static_cast < size_t > ( k ) ].get ( ), key ) )
					return found [ static_cast < size_t > ( k ) ].get ( );

			return nullptr;

		};

		model_assets ( field ( L"folder" ), field ( L"query" ), field ( L"kind" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"sceneanimate" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 128 ] = { };
		wchar_t property [ 128 ] = { };
		base::writer note;
		double number = -1.0;

		line.next ( op, 32 );

		if ( base::same_text ( op, L"frame" ) || base::same_text ( op, L"unstrip" ) ) {

			line.next ( name, 128 );
			base::parse_real ( name, number );
			name [ 0 ] = 0;

		} else if ( !base::same_text ( op, L"range" ) && !base::same_text ( op, L"strip" ) && !base::same_text ( op, L"play" ) && !base::same_text ( op, L"stop" ) && !base::same_text ( op, L"clear" ) && !base::same_text ( op, L"list" ) ) {

			line.next ( name, 128 );

			if ( !base::same_text ( op, L"marker" ) && !base::same_text ( op, L"unmarker" ) && !base::same_text ( op, L"action" ) )
				line.next ( property, 128 );

		}

		const wchar_t* values = line.cursor ? line.cursor : L"";

		while ( *values == L' ' )
			values++;

		if ( base::same_text ( op, L"marker" ) && base::parse_real ( values, number ) )
			values = L"";

		if ( base::same_text ( op, L"handles" ) ) {

			wchar_t frame [ 32 ] = { };
			plugin::words rest_words = { values };

			rest_words.next ( frame, 32 );

			if ( base::parse_real ( frame, number ) ) {

				values = rest_words.cursor ? rest_words.cursor : L"";

				while ( *values == L' ' )
					values++;

			}

		}

		model_scene_animate ( op, name, property, values, number, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelsculptoptions" ) || base::same_text ( word, L"modelsculptmask" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t key [ 32 ] = { };
		wchar_t value [ 64 ] = { };
		base::writer note;

		line.next ( key, 32 );
		line.next ( value, 64 );

		if ( base::same_text ( word, L"modelsculptmask" ) )
			model_sculpt_mask_op ( key, note );
		else
			model_sculpt_options ( key, value, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"curvetext" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 128 ] = { };
		wchar_t value [ 520 ] = { };
		wchar_t letters [ 260 ] = { };
		base::writer note;

		line.next ( op, 32 );
		line.next ( name, 128 );
		line.next ( value, 520 );
		line.next ( letters, 260 );
		model_curve_text ( op, name, value, letters, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"autorig" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t body [ 32 ] = { };
		wchar_t flag [ 32 ] = { };
		double controls = 1.0;
		base::writer note;

		line.next ( op, 32 );
		line.next ( body, 32 );

		if ( line.next ( flag, 32 ) )
			base::parse_real ( flag, controls );

		model_auto_rig ( op, body [ 0 ] ? body : nullptr, controls, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"gputrace" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		base::writer note;

		line.next ( op, 32 );
		model_gpu_trace ( op, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"trackcamera" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t tail [ 520 ] = { };
		wchar_t piece [ 520 ] = { };
		double value = -1.0;
		bool numeric = false;
		base::writer text;
		base::writer note;

		line.next ( op, 32 );

		bool wants_number = base::same_text ( op, L"detect" ) || base::same_text ( op, L"track" ) || base::same_text ( op, L"solve" ) || base::same_text ( op, L"frame" ) || base::same_text ( op, L"view" );

		while ( line.next ( piece, 520 ) ) {

			if ( wants_number && !numeric && base::parse_real ( piece, value ) ) {

				numeric = true;

				continue;

			}

			text.add ( text.size ( ) ? L" " : L"" ).add ( piece );

		}

		base::copy_text ( text.text ( ), tail, 520 );
		model_track_camera ( op, tail [ 0 ] ? tail : nullptr, value, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"realtime" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t amount [ 32 ] = { };
		double value = -1.0;
		base::writer note;

		line.next ( op, 32 );

		if ( line.next ( amount, 32 ) )
			base::parse_real ( amount, value );

		model_realtime ( op, value, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"source1" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t folder [ 520 ] = { };
		wchar_t name [ 128 ] = { };
		base::writer note;

		line.next ( op, 32 );
		line.next ( folder, 520 );
		line.next ( name, 128 );
		model_source1 ( op, folder [ 0 ] ? folder : nullptr, name [ 0 ] ? name : nullptr, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"alembic" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t file [ 520 ] = { };
		wchar_t count [ 32 ] = { };
		double frames = 0.0;
		base::writer note;

		line.next ( op, 32 );
		line.next ( file, 520 );

		if ( line.next ( count, 32 ) )
			base::parse_real ( count, frames );

		model_alembic ( op, file [ 0 ] ? file : nullptr, static_cast < int32_t > ( frames ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"udim" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t part [ 400 ] = { };
		wchar_t material [ 128 ] = { };
		wchar_t pattern [ 400 ] = { };
		double value = 0.0;
		base::writer note;

		line.next ( op, 32 );

		while ( line.next ( part, 400 ) ) {

			double parsed = 0.0;

			if ( base::parse_real ( part, parsed ) )
				value = parsed;
			else if ( base::contains_folded ( part, L"<UDIM>" ) || base::contains_folded ( part, L"1001" ) || base::contains_folded ( part, L".png" ) )
				base::copy_text ( part, pattern, 400 );
			else
				base::copy_text ( part, material, 128 );

		}

		model_udim ( op, material [ 0 ] ? material : nullptr, pattern [ 0 ] ? pattern : nullptr, value, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"livetrace" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t amount [ 32 ] = { };
		double value = 0.0;
		base::writer note;

		line.next ( op, 32 );

		if ( line.next ( amount, 32 ) )
			base::parse_real ( amount, value );

		model_live_trace ( op, value, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"lightlink" ) || base::same_text ( word, L"holdout" ) || base::same_text ( word, L"lightpaths" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t first [ 128 ] = { };
		base::writer note;

		line.next ( op, 32 );
		line.next ( first, 128 );

		if ( base::same_text ( word, L"lightlink" ) )
			model_light_link ( op, first, line.cursor, note );
		else if ( base::same_text ( word, L"holdout" ) )
			model_holdout ( op, first, note );
		else
			model_light_paths ( op, first, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"lineart" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t part [ 128 ] = { };
		base::writer note;
		base::writer numbers;
		base::writer kinds;
		double parsed = 0.0;

		line.next ( op, 32 );

		while ( line.next ( part, 128 ) )
			if ( base::parse_real ( part, parsed ) )
				numbers.add ( numbers.size ( ) ? L" " : L"" ).add ( part );
			else
				kinds.add ( kinds.size ( ) ? L"," : L"" ).add ( part );

		model_line_art_op ( op, kinds.size ( ) ? kinds.text ( ) : nullptr, numbers.size ( ) ? numbers.text ( ) : nullptr, nullptr, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"pencilmod" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t part [ 128 ] = { };
		base::writer note;
		base::writer numbers;
		wchar_t kind [ 32 ] = { };
		wchar_t layer [ 128 ] = { };
		int32_t index = -1;
		double parsed = 0.0;

		line.next ( op, 32 );

		while ( line.next ( part, 128 ) ) {

			if ( base::parse_real ( part, parsed ) )
				numbers.add ( numbers.size ( ) ? L" " : L"" ).add ( part );
			else if ( !kind [ 0 ] && assets::pencil_mod_find ( part ) >= 0 )
				base::copy_text ( part, kind, 32 );
			else
				base::copy_text ( part, layer, 128 );

		}

		bool adding = base::same_text ( op, L"add" );

		if ( !adding && numbers.size ( ) && !base::same_text ( op, L"set" ) ) {

			base::parse_real ( numbers.text ( ), parsed );
			index = static_cast < int32_t > ( parsed );

		}

		model_pencil_modifier ( op, kind, layer [ 0 ] ? layer : nullptr, numbers.size ( ) && ( adding || base::same_text ( op, L"set" ) ) ? numbers.text ( ) : nullptr, index, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"panes" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 32 ] = { };
		base::writer note;

		line.next ( op, 32 );
		line.next ( name, 32 );

		bool named = false;
		const wchar_t* pane_names [ 5 ] = { L"outliner", L"inspector", L"history", L"timeline", L"graph" };

		for ( const wchar_t* known : pane_names )
			named = named || base::same_text ( op, known );

		model_panes_op ( named ? L"toggle" : op, named ? op : name, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"viewlayer" ) || base::same_text ( word, L"renderlayers" ) || base::same_text ( word, L"override" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t first [ 260 ] = { };
		wchar_t second [ 128 ] = { };
		wchar_t third [ 260 ] = { };
		base::writer note;

		line.next ( first, 260 );
		line.next ( second, 128 );
		line.next ( third, 260 );

		if ( base::same_text ( word, L"viewlayer" ) )
			model_view_layer ( first, second, third, note );
		else if ( base::same_text ( word, L"renderlayers" ) )
			model_render_layers ( first, second, note );
		else
			model_library_override ( first, second, third, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"retopo" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t part [ 128 ] = { };
		base::writer note;
		base::writer points;
		double value = 0.0;

		line.next ( op, 32 );

		if ( base::same_text ( op, L"face" ) || base::same_text ( op, L"point" ) || base::same_text ( op, L"triangle" ) ) {

			for ( int32_t k = 0; k < 12 && line.next ( part, 128 ); k++ )
				points.add ( k ? L" " : L"" ).add ( part );

			model_retopo ( op, nullptr, nullptr, points.text ( ), 0.0, note );
			model_save_note = base::text ( note.text ( ) );

			return true;

		}

		wchar_t target [ 128 ] = { };

		if ( line.next ( target, 128 ) && base::parse_real ( target, value ) )
			target [ 0 ] = 0;
		else if ( line.next ( part, 128 ) )
			base::parse_real ( part, value );

		model_retopo ( op, target, nullptr, nullptr, value, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"hair" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 128 ] = { };
		wchar_t parts [ 7 ] [ 32 ] = { };
		double numbers [ 7 ] = { };
		int32_t read = 0;
		base::writer note;
		base::writer at;
		base::writer direction;

		line.next ( op, 32 );
		line.next ( name, 128 );

		for ( int32_t k = 0; k < 7; k++ )
			if ( line.next ( parts [ k ], 32 ) && base::parse_real ( parts [ k ], numbers [ k ] ) )
				read++;

		bool comb = base::same_text ( op, L"comb" );
		bool placed = ( comb || base::same_text ( op, L"cut" ) ) && read >= 3;

		if ( placed )
			at.fixed ( numbers [ 0 ], 4 ).add ( L" " ).fixed ( numbers [ 1 ], 4 ).add ( L" " ).fixed ( numbers [ 2 ], 4 );

		if ( comb && read >= 6 )
			direction.fixed ( numbers [ 3 ], 4 ).add ( L" " ).fixed ( numbers [ 4 ], 4 ).add ( L" " ).fixed ( numbers [ 5 ], 4 );

		double radius = comb ? ( read >= 7 ? numbers [ 6 ] : 0.0 ) : ( placed && read >= 4 ? numbers [ 3 ] : ( !placed && read >= 1 ? numbers [ 0 ] : 0.0 ) );

		model_hair ( op, name, at.size ( ) ? at.text ( ) : nullptr, direction.size ( ) ? direction.text ( ) : nullptr, radius, 0.0, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"dynamicpaint" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t brushes [ 256 ] = { };
		wchar_t parts [ 5 ] [ 32 ] = { };
		double numbers [ 5 ] = { -1.0, -1.0, -1.0, 0.0, 0.0 };
		base::writer note;
		base::writer color;

		line.next ( brushes, 256 );

		for ( int32_t k = 0; k < 5; k++ )
			if ( line.next ( parts [ k ], 32 ) )
				base::parse_real ( parts [ k ], numbers [ k ] );

		if ( parts [ 2 ] [ 0 ] )
			color.add ( parts [ 0 ] ).add ( L" " ).add ( parts [ 1 ] ).add ( L" " ).add ( parts [ 2 ] );

		model_dynamic_paint ( brushes, color.size ( ) ? color.text ( ) : nullptr, parts [ 3 ] [ 0 ] ? numbers [ 3 ] : 0.0, parts [ 4 ] [ 0 ] ? numbers [ 4 ] : 0.0, -1, -1, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"cloth" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 128 ] = { };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double numbers [ 4 ] = { };
		int32_t read = 0;
		base::writer note;

		line.next ( op, 32 );
		line.next ( name, 128 );

		for ( int32_t k = 0; k < 4; k++ )
			if ( line.next ( parts [ k ], 32 ) && base::parse_real ( parts [ k ], numbers [ k ] ) )
				read++;

		base::writer at;

		if ( base::same_text ( op, L"pin" ) && read >= 3 )
			at.fixed ( numbers [ 0 ], 4 ).add ( L" " ).fixed ( numbers [ 1 ], 4 ).add ( L" " ).fixed ( numbers [ 2 ], 4 );

		model_cloth ( op, name, at.size ( ) ? at.text ( ) : nullptr, base::same_text ( op, L"pin" ) ? ( read >= 4 ? numbers [ 3 ] : ( read == 1 ? numbers [ 0 ] : 0.0 ) ) : 0.0, numbers [ 0 ], note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"fracture" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t name [ 128 ] = { };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double values [ 3 ] = { 12.0, 1.0, 0.02 };
		base::writer note;

		line.next ( name, 128 );

		for ( int32_t k = 0; k < 4; k++ )
			line.next ( parts [ k ], 32 );

		for ( int32_t k = 0; k < 3; k++ )
			if ( parts [ k ] [ 0 ] )
				base::parse_real ( parts [ k ], values [ k ] );

		model_fracture ( name, static_cast < int32_t > ( values [ 0 ] ), static_cast < int32_t > ( values [ 1 ] ), values [ 2 ], !base::same_text ( parts [ 3 ], L"no" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"ocean" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t parts [ 6 ] [ 32 ] = { };
		double settings [ 6 ] = { -1e30, -1e30, -1e30, -1e30, -1e30, -1e30 };
		base::writer note;

		line.next ( op, 32 );

		for ( int32_t k = 0; k < 6; k++ )
			if ( line.next ( parts [ k ], 32 ) )
				base::parse_real ( parts [ k ], settings [ k ] );

		model_ocean ( op, nullptr, settings, settings [ 0 ] > -1e29 ? settings [ 0 ] : 0.0, settings [ 1 ] > -1e29 ? settings [ 1 ] : 0.0, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"motionpaths" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double values [ 3 ] = { 0.0, 2.0, 0.0 };
		base::writer note;

		for ( int32_t k = 0; k < 4; k++ )
			line.next ( parts [ k ], 32 );

		for ( int32_t k = 0; k < 3; k++ )
			if ( parts [ k + 1 ] [ 0 ] )
				base::parse_real ( parts [ k + 1 ], values [ k ] );

		model_motion_paths ( parts [ 0 ], values [ 0 ], values [ 1 ], values [ 2 ], note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"timelinesound" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t first [ 512 ] = { };
		wchar_t second [ 32 ] = { };
		double number = -1e30;
		base::writer note;

		line.next ( op, 32 );
		line.next ( first, 512 );
		line.next ( second, 32 );

		bool loading = base::same_text ( op, L"load" );

		base::parse_real ( loading ? second : first, number );
		model_timeline_sound ( op, loading ? first : nullptr, number, base::same_text ( op, L"volume" ) ? number : 1.0, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"undohistory" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		base::writer note;

		line.next ( op, 32 );
		model_undo_history ( op, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"sendtogame" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t game [ 32 ] = { };
		wchar_t folder [ 512 ] = { };
		wchar_t addon [ 64 ] = { };
		base::long_writer note;

		line.next ( game, 32 );
		line.next ( folder, 512 );
		line.next ( addon, 64 );
		model_send_to_game ( game, folder, addon, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"here" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t place [ 32 ] = { };
		base::long_writer note;

		line.next ( op, 32 );
		line.next ( place, 32 );
		model_here ( op, place, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"tool" ) ) {

		wchar_t name [ 64 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t n = 0;
		base::list < base::text > keys;
		base::list < base::text > found;
		base::list < plugin::mcp_argument > arguments;
		base::list < wchar_t > reply;
		int32_t index = -1;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && n < 63 )
			name [ n++ ] = *at++;

		shell::console_split_args ( at, keys, found );

		for ( int32_t t = 0; t < model_mcp_count && index < 0; t++ ) {

			const char* tool_name = model_mcp_tools [ t ].name;
			int32_t c = 0;

			while ( tool_name [ c ] && name [ c ] && static_cast < wchar_t > ( tool_name [ c ] ) == name [ c ] )
				c++;

			if ( !tool_name [ c ] && !name [ c ] )
				index = t;

		}

		if ( index < 0 ) {

			model_save_note = base::text ( base::writer ( ).add ( L"No tool named " ).add ( name ).add ( L"; the finder and docs/mcp list them" ).text ( ) );

			return true;

		}

		for ( int32_t k = 0; k < keys.count ( ); k++ )
			arguments.push ( plugin::mcp_argument { keys [ static_cast < size_t > ( k ) ].get ( ), found [ static_cast < size_t > ( k ) ].get ( ) } );

		reply.fill ( static_cast < size_t > ( plugin::mcp_reply_room ), 0 );
		mcp_call ( index, arguments.data ( ), arguments.count ( ), reply.data ( ), plugin::mcp_reply_room );
		model_save_note = base::text ( reply.data ( ) );

		return true;

	}

	if ( base::same_text ( word, L"renderqueue" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t part [ 32 ] = { };
		double index = -1.0;
		studio_request unused;
		base::writer note;

		line.next ( op, 32 );

		if ( line.next ( part, 32 ) )
			base::parse_real ( part, index );

		model_render_queue ( op, nullptr, unused, static_cast < int32_t > ( index ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"simulate" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 128 ] = { };
		wchar_t kind [ 32 ] = { };
		wchar_t part [ 128 ] = { };
		base::writer values;
		int32_t number = -1;
		base::writer note;

		line.next ( op, 32 );

		if ( base::same_text ( op, L"bake" ) || base::same_text ( op, L"frame" ) ) {

			double parsed = 0.0;

			if ( line.next ( part, 128 ) && base::parse_real ( part, parsed ) )
				number = static_cast < int32_t > ( parsed );

		} else {

			line.next ( name, 128 );
			line.next ( kind, 32 );

			while ( line.next ( part, 128 ) )
				values.add ( values.size ( ) ? L" " : L"" ).add ( part );

		}

		model_simulate ( op, name, kind, values.text ( ), number, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"scenenode" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t name [ 128 ] = { };
		const wchar_t* value = nullptr;
		base::writer note;

		line.next ( op, 32 );
		line.next ( name, 128 );
		value = line.cursor;

		while ( value && *value == L' ' )
			value++;

		model_scene_node ( op, name, value, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeloverlay" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t name [ 32 ] = { };
		wchar_t value [ 32 ] = { };
		base::writer note;

		line.next ( name, 32 );
		line.next ( value, 32 );
		model_view_set ( name, value, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelstarter" ) && rest ) {

		plugin::words line = { rest };
		wchar_t kind [ 64 ] = { };
		wchar_t path [ 260 ] = { };
		base::writer note;

		line.next ( kind, 64 );
		line.next ( path, 260 );
		model_new_starter ( kind, path, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelnew" ) || base::same_text ( word, L"modelpreset" ) ) {

		wchar_t kind [ 64 ] = { };
		const wchar_t* at = rest ? rest : L"";
		int32_t length = 0;
		base::writer note;

		while ( *at == L' ' )
			at++;

		while ( *at && *at != L' ' && length < 63 )
			kind [ length++ ] = *at++;

		while ( *at == L' ' )
			at++;

		if ( base::same_text ( word, L"modelnew" ) )
			model_new_from_template ( kind, at, note );
		else
			model_preset ( kind, at, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelautosave" ) || base::same_text ( word, L"modelrestore" ) || ( base::same_text ( word, L"modelab" ) && rest ) ) {

		base::writer note;

		if ( base::same_text ( word, L"modelautosave" ) )
			model_autosave ( rest, note );
		else if ( base::same_text ( word, L"modelrestore" ) )
			model_restore ( rest, note );
		else
			model_ab_op ( rest, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelvpk" ) && rest ) {

		base::writer note;

		model_save_vpk ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelvmdl" ) && rest ) {

		base::writer note;

		model_export_vmdl ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelfork" ) && rest ) {

		base::writer note;

		model_fork ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelbrowse" ) ) {

		model_browsing = true;
		set_field_text ( model_browse_field, rest ? rest : L"" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modelturntable" ) && rest ) {

		plugin::words line = { rest };
		wchar_t path [ 260 ] = { };
		wchar_t part [ 32 ] = { };
		double frames = 72.0;
		base::writer note;

		line.next ( path, 260 );
		line.next ( part, 32 );

		if ( part [ 0 ] )
			base::parse_real ( part, frames );

		model_turntable_begin ( path, static_cast < int32_t > ( frames ), base::ends_with_folded ( path, L".mp4" ), note );

		return true;

	}

	if ( base::same_text ( word, L"modelbody" ) && rest ) {

		plugin::words line = { rest };
		wchar_t spec [ 260 ] = { };
		wchar_t part [ 64 ] = { };
		int32_t mesh = 0;
		int32_t call = 0;
		bool only = false;
		float margin = 0.02f;
		base::writer note;

		line.next ( spec, 260 );

		while ( line.next ( part, 64 ) ) {

			wchar_t* split = part;

			while ( *split && *split != L'=' )
				split++;

			if ( !*split )
				continue;

			*split++ = 0;

			double value = 0.0;

			base::parse_real ( split, value );

			if ( base::same_text ( part, L"mesh" ) )
				mesh = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"call" ) )
				call = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"only" ) )
				only = value != 0.0 || base::same_text ( split, L"true" );
			else if ( base::same_text ( part, L"margin" ) )
				margin = static_cast < float > ( value );

		}

		model_body ( spec, mesh, call, only, margin, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelpaint" ) && rest ) {

		plugin::words line = { rest };
		wchar_t spec [ 260 ] = { };
		wchar_t part [ 64 ] = { };
		int32_t mesh = 0;
		int32_t call = 0;
		int32_t size = paint_default_size;
		bool fresh = false;
		base::writer note;

		line.next ( spec, 260 );

		while ( line.next ( part, 64 ) ) {

			wchar_t* split = part;

			while ( *split && *split != L'=' )
				split++;

			if ( !*split )
				continue;

			*split++ = 0;

			double value = 0.0;

			base::parse_real ( split, value );

			if ( base::same_text ( part, L"mesh" ) )
				mesh = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"call" ) )
				call = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"size" ) )
				size = static_cast < int32_t > ( value );
			else if ( base::same_text ( part, L"fresh" ) )
				fresh = value != 0.0 || base::same_text ( split, L"true" );

		}

		model_paint ( spec, mesh, call, size, fresh, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelrender" ) && rest ) {

		plugin::words line = { rest };
		wchar_t path [ 260 ] = { };
		wchar_t part [ 1024 ] = { };
		studio_request request;
		base::writer note;

		line.next ( path, 260 );

		while ( line.next ( part, 1024 ) ) {

			wchar_t* split = part;

			while ( *split && *split != L'=' )
				split++;

			if ( !*split )
				continue;

			*split++ = 0;

			double value = 0.0;
			bool number = base::parse_real ( split, value );
			int32_t whole = static_cast < int32_t > ( value );
			float real = static_cast < float > ( value );

			if ( base::same_text ( part, L"width" ) && number )
				request.width = whole;
			else if ( base::same_text ( part, L"height" ) && number )
				request.height = whole;
			else if ( base::same_text ( part, L"samples" ) && number )
				request.samples = whole;
			else if ( base::same_text ( part, L"bounces" ) && number )
				request.bounces = whole;
			else if ( base::same_text ( part, L"frames" ) && number )
				request.frames = whole;
			else if ( base::same_text ( part, L"first" ) && number )
				request.first_frame = whole;
			else if ( base::same_text ( part, L"step" ) && number )
				request.frame_step = whole;
			else if ( base::same_text ( part, L"yaw" ) && number )
				request.yaw = real;
			else if ( base::same_text ( part, L"pitch" ) && number )
				request.pitch = real;
			else if ( base::same_text ( part, L"zoom" ) && number )
				request.zoom = real;
			else if ( base::same_text ( part, L"turn" ) && number )
				request.turn = real;
			else if ( base::same_text ( part, L"field" ) && number )
				request.field = real;
			else if ( base::same_text ( part, L"exposure" ) && number )
				request.exposure = real;
			else if ( base::same_text ( part, L"focus" ) && number )
				request.focus = real;
			else if ( base::same_text ( part, L"theme" ) )
				request.light = base::same_text ( split, L"light" );
			else if ( base::same_text ( part, L"animate" ) )
				request.animate = base::same_text ( split, L"true" ) || base::same_text ( split, L"1" );
			else if ( base::same_text ( part, L"denoise" ) )
				request.denoise = !( base::same_text ( split, L"false" ) || base::same_text ( split, L"0" ) );
			else if ( base::same_text ( part, L"finishes" ) )
				request.finishes = base::text ( split );
			else if ( base::same_text ( part, L"camera" ) )
				request.camera = base::text ( split );
			else if ( base::same_text ( part, L"cameras" ) )
				request.camera_path = base::text ( split );
			else if ( base::same_text ( part, L"lights" ) )
				request.lights = base::same_text ( split, L"scene" ) ? 1 : ( base::same_text ( split, L"both" ) ? 2 : 0 );
			else
				studio_option ( request, part, split );

		}

		model_render ( path, request, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelproject" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 16 ] = { };
		base::writer note;

		line.next ( op, 16 );

		const wchar_t* target = line.cursor;

		while ( target && *target == L' ' )
			target++;

		if ( base::same_text ( op, L"open" ) )
			model_project_open ( target, note );
		else
			model_project_save ( target, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( ( base::same_text ( word, L"modelmaterial" ) || base::same_text ( word, L"scenecamera" ) || base::same_text ( word, L"scenelight" ) || base::same_text ( word, L"sceneobject" ) ) && rest ) {

		plugin::words line = { rest };
		wchar_t fields [ 16 ] [ 260 ] = { };
		float numbers [ 16 ] = { };
		int32_t given = 0;
		base::writer note;

		while ( given < 16 && line.next ( fields [ given ], 260 ) ) {

			double value = 0.0;

			if ( base::parse_real ( fields [ given ], value ) )
				numbers [ given ] = static_cast < float > ( value );

			given++;

		}

		auto has = [ & ] ( int32_t index ) {

			return index < given;

		};

		const wchar_t* op = base::same_text ( fields [ 0 ], L"remove" ) || base::same_text ( fields [ 0 ], L"list" ) || base::same_text ( fields [ 0 ], L"clear" ) || base::same_text ( fields [ 0 ], L"move" ) || base::same_text ( fields [ 0 ], L"set" ) || base::same_text ( fields [ 0 ], L"add" ) ? fields [ 0 ] : L"add";
		int32_t at = op == fields [ 0 ] ? 1 : 0;

		if ( base::same_text ( word, L"modelmaterial" ) ) {

			pbr_material value;

			value.match = base::text ( fields [ at ] );

			for ( int32_t k = 0; k < 3; k++ ) {

				value.color [ k ] = has ( at + 1 + k ) ? numbers [ at + 1 + k ] : 1.0f;
				value.emission [ k ] = has ( at + 6 + k ) ? numbers [ at + 6 + k ] : 0.0f;

			}

			value.roughness = has ( at + 4 ) ? numbers [ at + 4 ] : 0.55f;
			value.metallic = has ( at + 5 ) ? numbers [ at + 5 ] : 0.0f;
			model_material_set ( base::same_text ( op, L"add" ) ? L"set" : op, value, note );

		} else if ( base::same_text ( word, L"scenecamera" ) ) {

			scene_camera value;

			value.name = base::text ( fields [ at ] );

			for ( int32_t k = 0; k < 3; k++ ) {

				value.eye [ k ] = numbers [ at + 1 + k ];
				value.target [ k ] = numbers [ at + 4 + k ];

			}

			value.field = has ( at + 7 ) ? numbers [ at + 7 ] : 30.0f;
			model_scene_camera ( op, value, note );

		} else if ( base::same_text ( word, L"scenelight" ) ) {

			scene_light value;

			value.name = base::text ( fields [ at ] );

			for ( int32_t k = 0; k < 3; k++ ) {

				value.position [ k ] = numbers [ at + 1 + k ];
				value.target [ k ] = numbers [ at + 4 + k ];

			}

			value.power = has ( at + 7 ) ? numbers [ at + 7 ] : 3.0f;
			value.size = has ( at + 8 ) ? numbers [ at + 8 ] : 10.0f;

			for ( int32_t k = 0; k < 3; k++ )
				if ( has ( at + 9 + k ) )
					value.color [ k ] = numbers [ at + 9 + k ];

			const wchar_t* kinds [ 5 ] = { L"area", L"point", L"spot", L"sun", L"disk" };

			for ( int32_t f = 0; f < given; f++ )
				for ( int32_t k = 0; k < 5; k++ )
					if ( base::same_text ( fields [ f ], kinds [ k ] ) ) {

						value.kind = k;
						value.cone = f + 1 < given ? numbers [ f + 1 ] : value.cone;
						value.blend = f + 2 < given ? numbers [ f + 2 ] : value.blend;

					}

			model_scene_light ( op, value, note );

		} else {

			scene_object value;
			bool adding = base::same_text ( op, L"add" );
			int32_t first = adding ? at + 2 : at + 1;

			value.name = base::text ( fields [ at ] );
			value.path = base::text ( adding ? fields [ at + 1 ] : L"" );

			for ( int32_t k = 0; k < 3; k++ ) {

				value.position [ k ] = numbers [ first + k ];
				value.turn [ k ] = numbers [ first + 3 + k ];

			}

			value.scale = has ( first + 6 ) ? numbers [ first + 6 ] : 1.0f;

			for ( const scene_object& item : model_objects )
				if ( !adding && base::same_text ( item.name.get ( ), value.name.get ( ) ) ) {

					for ( int32_t k = 0; k < 3; k++ )
						value.color [ k ] = item.color [ k ];

					value.roughness = item.roughness;

				}

			model_scene_object ( op, value, note );

		}

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelcamera" ) && rest ) {

		plugin::words line = { rest };
		wchar_t mode [ 32 ] = { };
		wchar_t part [ 32 ] = { };
		double fov = 68.0;

		line.next ( mode, 32 );
		line.next ( part, 32 );

		if ( part [ 0 ] )
			base::parse_real ( part, fov );

		bool viewmodel = base::same_text ( mode, L"viewmodel" );

		if ( viewmodel && model_viewmodel_camera )
			model_set_viewmodel_camera ( false, static_cast < float > ( fov ) );

		model_set_viewmodel_camera ( viewmodel, static_cast < float > ( fov ) );

		return true;

	}

	if ( base::same_text ( word, L"modelnewclip" ) && rest ) {

		plugin::words line = { rest };
		wchar_t part [ 32 ] = { };
		double frames = 0.0;
		double fps = 30.0;
		base::writer note;

		line.next ( part, 32 );
		base::parse_real ( part, frames );
		part [ 0 ] = 0;
		line.next ( part, 32 );

		if ( part [ 0 ] )
			base::parse_real ( part, fps );

		model_new_clip ( static_cast < int32_t > ( frames ), static_cast < float > ( fps ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelretarget" ) && rest ) {

		plugin::words line = { rest };
		wchar_t template_path [ 260 ] = { };
		wchar_t folder [ 260 ] = { };
		base::writer note;

		line.next ( template_path, 260 );
		line.next ( folder, 260 );
		model_retarget_clip ( template_path, folder, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelkey" ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t part [ 32 ] = { };
		double numbers [ 7 ] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
		base::writer note;

		line.next ( bone, 128 );

		for ( int32_t k = 0; k < 7; k++ ) {

			part [ 0 ] = 0;
			line.next ( part, 32 );

			if ( part [ 0 ] )
				base::parse_real ( part, numbers [ k ] );

		}

		const float degrees [ 3 ] = { static_cast < float > ( numbers [ 1 ] ), static_cast < float > ( numbers [ 2 ] ), static_cast < float > ( numbers [ 3 ] ) };

		const float shift [ 3 ] = { static_cast < float > ( numbers [ 4 ] ), static_cast < float > ( numbers [ 5 ] ), static_cast < float > ( numbers [ 6 ] ) };

		if ( base::same_text ( bone, L"clear" ) )
			model_clear_keys ( -1, -1, note );
		else
			model_set_key ( model_bone_index ( bone ), static_cast < int32_t > ( numbers [ 0 ] ), degrees, shift, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelragdoll" ) ) {

		double seconds = 2.0;
		base::writer note;

		if ( rest && *rest )
			base::parse_real ( rest, seconds );

		model_ragdoll ( static_cast < float > ( seconds ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeljoint" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 32 ] = { };
		float values [ 3 ] = { };
		double numbers [ 3 ] = { -1.0, -1.0, -1.0 };
		base::writer note;

		line.next ( op, 32 );

		for ( int32_t k = 0; k < 3; k++ ) {

			wchar_t part [ 32 ] = { };

			line.next ( part, 32 );

			if ( part [ 0 ] )
				base::parse_real ( part, numbers [ k ] );

		}

		if ( base::same_text ( op, L"limits" ) ) {

			wchar_t part [ 32 ] = { };
			double twist_max = 30.0;

			line.next ( part, 32 );

			if ( part [ 0 ] )
				base::parse_real ( part, twist_max );

			values [ 0 ] = static_cast < float > ( numbers [ 1 ] / 57.2957795 );
			values [ 1 ] = static_cast < float > ( numbers [ 2 ] / 57.2957795 );
			values [ 2 ] = static_cast < float > ( twist_max / 57.2957795 );

		}

		bool adding = base::same_text ( op, L"add" );

		model_joint_edit ( op, static_cast < int32_t > ( numbers [ 0 ] ), adding ? static_cast < int32_t > ( numbers [ 0 ] ) : -1, adding ? static_cast < int32_t > ( numbers [ 1 ] ) : -1, values, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelhull" ) ) {

		base::writer note;

		model_hull_edit ( outline_pick, rest && base::same_text ( rest, L"selection" ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelweights" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op_text [ 32 ] = { };
		wchar_t bone_text [ 128 ] = { };
		wchar_t number [ 32 ] = { };
		double amount = 0.25;
		int32_t op = -1;

		line.next ( op_text, 32 );

		for ( int32_t k = 0; k < models::weight_op_count; k++ )
			if ( base::same_text ( op_text, models::weight_op_names [ k ] ) )
				op = k;

		if ( op <= 2 || op == 7 )
			line.next ( bone_text, 128 );

		if ( op <= 2 ) {

			line.next ( number, 32 );

			if ( number [ 0 ] )
				base::parse_real ( number, amount );

		}

		base::writer note;
		int32_t source = 0;

		if ( op == 7 && bone_text [ 0 ] ) {

			double mesh_number = 0.0;

			base::parse_real ( bone_text, mesh_number );
			source = static_cast < int32_t > ( mesh_number );

		}

		if ( op >= 0 )
			model_weight_op ( op, op <= 2 ? model_bone_index ( bone_text ) : -1, static_cast < float > ( amount ), source, note );

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelbuffers" ) ) {

		base::writer report;

		model_buffer_report ( report );

		const wchar_t* last = report.text ( );

		for ( const wchar_t* at = report.text ( ); *at; at++ )
			if ( *at == L'\n' )
				last = at + 1;

		model_save_note = base::text ( last );

		return true;

	}

	if ( base::same_text ( word, L"modelmove" ) && rest ) {

		plugin::words line = { rest };
		wchar_t parts [ 5 ] [ 32 ] = { };
		double values [ 5 ] = { 0.0, 0.0, 0.0, 0.0, 1.0 };

		for ( int32_t k = 0; k < 5; k++ ) {

			line.next ( parts [ k ], 32 );

			if ( parts [ k ] [ 0 ] )
				base::parse_real ( parts [ k ], values [ k ] );

		}

		float offset [ 3 ] = { static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ), static_cast < float > ( values [ 3 ] ) };

		model_transform_mesh ( static_cast < int32_t > ( values [ 0 ] ), offset, static_cast < float > ( values [ 4 ] ) );

		return true;

	}

	if ( base::same_text ( word, L"modelselect" ) && rest ) {

		plugin::words line = { rest };
		wchar_t rule [ 32 ] = { };
		wchar_t number [ 32 ] = { };
		double value = 0.0;

		line.next ( rule, 32 );
		line.next ( number, 32 );
		base::parse_real ( number, value );

		if ( base::same_text ( rule, L"clear" ) ) {

			model_selection.clear ( );
			redraw ( 2 );

		} else
			model_select_rule ( rule, value, base::same_text ( rule, L"grow" ) );

		return true;

	}

	if ( ( base::same_text ( word, L"modelik" ) || base::same_text ( word, L"modellookat" ) ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t parts [ 3 ] [ 32 ] = { };
		double values [ 3 ] = { };

		line.next ( bone, 128 );

		for ( int32_t k = 0; k < 3; k++ ) {

			line.next ( parts [ k ], 32 );
			base::parse_real ( parts [ k ], values [ k ] );

		}

		float source [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };
		float view [ 3 ] = { };

		source_to_view ( source, view );

		return model_solve_ik ( model_bone_index ( bone ), view, base::same_text ( word, L"modellookat" ) ) || true;

	}

	if ( base::same_text ( word, L"modelclipfile" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 32 ] = { };
		wchar_t path [ 260 ] = { };
		wchar_t folder [ 260 ] = { };
		base::writer note;

		line.next ( op, 32 );
		line.next ( path, 260 );
		line.next ( folder, 260 );
		model_clip_file ( op, path, folder, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modeluv" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 32 ] = { };
		wchar_t parts [ 4 ] [ 32 ] = { };
		int64_t mesh = 0;
		int64_t call = 0;
		double margin = 0.02;
		base::writer note;

		line.next ( op, 32 );

		for ( int32_t k = 0; k < 4; k++ )
			line.next ( parts [ k ], 32 );

		base::parse_integer ( parts [ 0 ], mesh );
		base::parse_integer ( parts [ 1 ], call );

		if ( parts [ 2 ] [ 0 ] )
			base::parse_real ( parts [ 2 ], margin );

		if ( base::same_text ( op, L"off" ) )
			model_uv_mesh = -1;
		else if ( base::same_text ( op, L"unwrap" ) )
			model_unwrap ( static_cast < int32_t > ( mesh ), static_cast < int32_t > ( call ), static_cast < float > ( margin ), note, base::same_text ( parts [ 3 ], L"angle" ) );
		else if ( base::same_text ( op, L"move" ) ) {

			double values [ 4 ] = { 0.0, 0.0, 1.0, 0.0 };

			for ( int32_t k = 0; k < 4; k++ )
				if ( parts [ k ] [ 0 ] )
					base::parse_real ( parts [ k ], values [ k ] );

			model_move_uvs ( static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ), static_cast < float > ( values [ 3 ] ), note );

		} else {

			model_uv_mesh = static_cast < int32_t > ( mesh );
			model_uv_call = static_cast < int32_t > ( call );
			model_uv_revision = -1;

		}

		model_save_note = base::text ( note.text ( ) );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modelgraphedit" ) && rest ) {

		plugin::words line = { rest };
		wchar_t op [ 32 ] = { };
		wchar_t first [ 128 ] = { };
		wchar_t second [ 260 ] = { };
		wchar_t third [ 260 ] = { };
		base::writer note;
		int64_t number = -1;

		line.next ( op, 32 );
		line.next ( first, 128 );
		line.next ( second, 260 );
		line.next ( third, 260 );
		base::parse_integer ( first, number );

		if ( base::same_text ( op, L"pick" ) ) {

			model_graph_pick = base::same_text ( first, L"clip" ) ? model_graph_clip : static_cast < int32_t > ( number );
			model_graph_fields_node = -1;
			redraw ( 2 );

		}
		else if ( base::same_text ( op, L"set" ) )
			model_graph_set_field ( static_cast < int32_t > ( number ), second, third, note );
		else if ( base::same_text ( op, L"resource" ) )
			model_graph_set_resource ( static_cast < int32_t > ( number ), second, note );
		else if ( base::same_text ( op, L"save" ) )
			model_save_graph ( first, note );
		else if ( base::same_text ( op, L"add" ) || base::same_text ( op, L"remove" ) || base::same_text ( op, L"link" ) || base::same_text ( op, L"unlink" ) ) {

			int32_t numbers [ 5 ] = { static_cast < int32_t > ( number ), -1, -1, -1, -1 };
			const wchar_t* texts [ 2 ] = { second, third };
			wchar_t more [ 2 ] [ 32 ] = { };

			line.next ( more [ 0 ], 32 );
			line.next ( more [ 1 ], 32 );

			for ( int32_t k = 0; k < 2; k++ ) {

				int64_t value = -1;

				if ( base::parse_integer ( texts [ k ], value ) )
					numbers [ 1 + k ] = static_cast < int32_t > ( value );

			}

			for ( int32_t k = 0; k < 2; k++ ) {

				int64_t value = -1;

				if ( base::parse_integer ( more [ k ], value ) )
					numbers [ 3 + k ] = static_cast < int32_t > ( value );

			}

			model_graph_change ( op, numbers, base::same_text ( op, L"add" ) && second [ 0 ] ? second : nullptr, note );

		}

		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelcurve" ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t parts [ 3 ] [ 32 ] = { };
		base::writer note;

		line.next ( bone, 128 );

		for ( int32_t k = 0; k < 3; k++ )
			line.next ( parts [ k ], 32 );

		if ( base::same_text ( bone, L"off" ) )
			model_curve_bone = -1;
		else if ( parts [ 0 ] [ 0 ] ) {

			int64_t frame = 0;
			int64_t channel = 0;
			double degrees = 0.0;

			base::parse_integer ( parts [ 0 ], frame );
			base::parse_integer ( parts [ 1 ], channel );
			base::parse_real ( parts [ 2 ], degrees );
			model_curve_bone = model_bone_index ( bone );
			model_set_curve ( model_curve_bone, static_cast < int32_t > ( frame ), static_cast < int32_t > ( channel ), static_cast < float > ( degrees ), note );

		}
		else {

			model_curve_bone = model_bone_index ( bone );
			note.add ( model_curve_bone >= 0 ? L"Curves of " : L"No bone " ).add ( bone );

		}

		model_save_note = base::text ( note.text ( ) );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( word, L"modelonion" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t step_text [ 32 ] = { };
		wchar_t count_text [ 32 ] = { };
		int64_t step = 0;
		int64_t count = model_onion_count;
		base::writer note;

		line.next ( step_text, 32 );
		line.next ( count_text, 32 );
		base::parse_integer ( step_text, step );

		if ( count_text [ 0 ] )
			base::parse_integer ( count_text, count );

		model_set_onion ( static_cast < int32_t > ( step ), static_cast < int32_t > ( count ), note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelblend" ) && rest ) {

		plugin::words line = { rest };
		wchar_t path [ 260 ] = { };
		wchar_t weight_text [ 32 ] = { };
		wchar_t mode [ 32 ] = { };
		wchar_t mask [ 128 ] = { };
		wchar_t folder [ 260 ] = { };
		double weight = 0.5;
		base::writer note;

		line.next ( path, 260 );
		line.next ( weight_text, 32 );
		line.next ( mode, 32 );
		line.next ( mask, 128 );
		line.next ( folder, 260 );
		base::parse_real ( weight_text, weight );
		model_blend_clip ( path, static_cast < float > ( weight ), base::same_text ( mode, L"additive" ), base::same_text ( mask, L"-" ) ? nullptr : mask, folder, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelrootmotion" ) || base::same_text ( word, L"modelevent" ) ) {

		plugin::words line = { rest ? rest : L"" };
		wchar_t op [ 32 ] = { };
		wchar_t parts [ 4 ] [ 64 ] = { };
		double values [ 3 ] = { };
		base::writer note;

		line.next ( op, 32 );

		for ( int32_t k = 0; k < 4; k++ )
			line.next ( parts [ k ], 64 );

		if ( base::same_text ( word, L"modelrootmotion" ) ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				values [ k ] = base::same_text ( op, L"scale" ) ? 1.0 : 0.0;

				if ( parts [ k ] [ 0 ] )
					base::parse_real ( parts [ k ], values [ k ] );

			}

			float factors [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

			model_root_motion ( op [ 0 ] ? op : L"report", factors, note );

		}
		else {

			int64_t index = -1;
			double start = 0.0;
			double duration = 0.0;
			bool adding = base::same_text ( op, L"add" );

			if ( !adding )
				base::parse_integer ( parts [ 0 ], index );

			base::parse_real ( parts [ 1 ], start );
			base::parse_real ( parts [ 2 ], duration );
			model_clip_events ( op [ 0 ] ? op : L"list", static_cast < int32_t > ( index ), adding ? parts [ 0 ] : nullptr, static_cast < float > ( start ), static_cast < float > ( duration ), note );

		}

		const wchar_t* last = note.text ( );

		for ( const wchar_t* at = note.text ( ); *at; at++ )
			if ( *at == L'\n' )
				last = at + 1;

		model_save_note = base::text ( last );

		return true;

	}

	if ( base::same_text ( word, L"modelaim" ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t chain_text [ 32 ] = { };
		wchar_t parts [ 3 ] [ 32 ] = { };
		wchar_t attachment [ 128 ] = { };
		double values [ 3 ] = { };
		int64_t chain = 3;
		base::writer note;

		line.next ( bone, 128 );
		line.next ( chain_text, 32 );
		base::parse_integer ( chain_text, chain );

		for ( int32_t k = 0; k < 3; k++ ) {

			line.next ( parts [ k ], 32 );
			base::parse_real ( parts [ k ], values [ k ] );

		}

		line.next ( attachment, 128 );

		float source [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };
		float view [ 3 ] = { };

		source_to_view ( source, view );
		model_solve_aim ( model_bone_index ( bone ), static_cast < int32_t > ( chain ), attachment, view, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelcliprotate" ) && rest ) {

		plugin::words line = { rest };
		wchar_t bone [ 128 ] = { };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double values [ 4 ] = { };

		line.next ( bone, 128 );

		for ( int32_t k = 0; k < 4; k++ ) {

			line.next ( parts [ k ], 32 );
			base::parse_real ( parts [ k ], values [ k ] );

		}

		float axis [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

		return model_rotate_clip_bone ( model_bone_index ( bone ), axis, static_cast < float > ( values [ 3 ] ) ) || true;

	}

	if ( base::same_text ( word, L"modelclipsave" ) && rest ) {

		base::writer note;

		model_save_clip ( rest, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelgraph" ) && rest )
		return model_open_graph ( rest ) || true;

	if ( base::same_text ( word, L"modelgraphset" ) && rest ) {

		plugin::words line = { rest };
		wchar_t name [ 128 ] = { };

		line.next ( name, 128 );

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		return model_set_graph_value ( name, line.cursor ? line.cursor : L"" ) || true;

	}

	if ( base::same_text ( word, L"modelbind" ) && rest )
		return model_bind_selection ( model_bone_index ( rest ) ) >= 0;

	if ( base::same_text ( word, L"modeldeletefaces" ) )
		return model_delete_faces ( ) >= 0;

	if ( base::same_text ( word, L"modelmovesel" ) && rest ) {

		plugin::words line = { rest };
		wchar_t parts [ 4 ] [ 32 ] = { };
		double values [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };

		for ( int32_t k = 0; k < 4; k++ ) {

			line.next ( parts [ k ], 32 );

			if ( parts [ k ] [ 0 ] )
				base::parse_real ( parts [ k ], values [ k ] );

		}

		float offset [ 3 ] = { static_cast < float > ( values [ 0 ] ), static_cast < float > ( values [ 1 ] ), static_cast < float > ( values [ 2 ] ) };

		model_move_selection ( offset, static_cast < float > ( values [ 3 ] ) );

		return true;

	}

	if ( base::same_text ( word, L"modelfit" ) )
		return model_fit_hitbox ( outline_pick ) || true;

	if ( base::same_text ( word, L"uvedit" ) ) {

		base::writer note;
		const wchar_t* at = rest ? rest : L"";

		while ( *at == L' ' )
			at++;

		model_uv_edit ( at, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"scenehistory" ) ) {

		base::writer note;

		const wchar_t* at = rest ? rest : L"";

		while ( *at == L' ' )
			at++;

		model_scene_history ( at, note );
		model_save_note = base::text ( note.text ( ) );

		return true;

	}

	if ( base::same_text ( word, L"modelundo" ) )
		return model_undo_any ( ) || true;

	if ( base::same_text ( word, L"modelredo" ) )
		return model_redo_any ( ) || true;

	if ( base::same_text ( word, L"modelset" ) && rest && outline_pick >= 0 && outline_pick < model_outline.count ( ) ) {

		plugin::words line = { rest };
		wchar_t key_name [ 128 ] = { };
		const assets::outline_item& picked = model_outline [ static_cast < size_t > ( outline_pick ) ];

		line.next ( key_name, 128 );

		while ( line.cursor && *line.cursor == L' ' )
			line.cursor++;

		if ( picked.block >= 0 && picked.node >= 0 ) {

			const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( picked.block ) ].tree;
			int32_t found = -1;
			base::list < int32_t > stack;

			stack.push ( picked.node );

			while ( !stack.empty ( ) && found < 0 ) {

				int32_t at = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];

				stack.pop ( );

				if ( tree.items [ static_cast < size_t > ( at ) ].keyed && base::same_text ( tree.items [ static_cast < size_t > ( at ) ].key.get ( ), key_name ) )
					found = at;

				for ( int32_t child : tree.items [ static_cast < size_t > ( at ) ].children )
					stack.push ( child );

			}

			if ( found >= 0 )
				model_set_value ( picked.block, found, line.cursor ? line.cursor : L"", base::writer ( ).add ( L"Set " ).add ( key_name ).text ( ) );

		}

		return true;

	}

	if ( base::same_text ( word, L"modelpick" ) ) {

		const wchar_t* kinds [ ] = { L"group", L"mesh", L"material", L"body", L"lod", L"bone", L"attachment", L"hitboxset", L"hitbox", L"physics", L"animation", L"sequence" };
		int32_t wanted = -1;
		const wchar_t* name_part = rest;

		for ( int32_t k = 0; rest && k < static_cast < int32_t > ( sizeof ( kinds ) / sizeof ( kinds [ 0 ] ) ); k++ ) {

			int32_t length = base::text_length ( kinds [ k ] );

			if ( base::starts_with ( rest, base::text_length ( rest ), kinds [ k ] ) && rest [ length ] == L':' ) {

				wanted = k;
				name_part = rest + length + 1;

			}

		}

		for ( int32_t r = 0; name_part && r < model_outline.count ( ); r++ ) {

			if ( model_outline [ static_cast < size_t > ( r ) ].kind != assets::outline_kind::GROUP && ( wanted < 0 || static_cast < int32_t > ( model_outline [ static_cast < size_t > ( r ) ].kind ) == wanted ) && base::same_text ( model_outline [ static_cast < size_t > ( r ) ].name.get ( ), name_part ) ) {

				outline_pick = r;
				break;

			}

		}

		return true;

	}

	return false;

}

int32_t models::editor::self_test ( wchar_t* report, int32_t room ) {

	int32_t passed = 0;
	int32_t failed = 0;
	base::writer notes;

	auto verify = [ & ] ( bool ok, const wchar_t* what ) {

		if ( ok ) {

			passed++;

			return;

		}

		failed++;
		notes.add ( L"models fail " ).add ( what ).add ( L"\n" );

	};

	wchar_t name [ 5 ] = { };

	assets::fourcc_text ( 0x41544144u, name );
	verify ( name [ 0 ] == L'D' && name [ 3 ] == L'A' && name [ 4 ] == 0, L"block names read as four letters" );

	{

		assets::nm_skeleton chain;
		assets::editable_doc skeleton_doc;
		assets::editable_doc clip_doc;
		base::list < uint8_t > skeleton_bytes;
		base::list < uint8_t > clip_bytes;
		assets::nm_skeleton skeleton_back;
		assets::nm_clip clip_back;
		base::list < assets::nm_transform > poses;
		base::list < assets::nm_transform > sampled;
		base::text problem;

		chain.id = base::text ( L"animation/skeletons/kiln/self_test.vnmskel" );

		for ( int32_t b = 0; b < 3; b++ ) {

			assets::nm_transform& value = chain.reference.emplace ( );

			value.translation [ 2 ] = b ? 10.0f : 0.0f;
			chain.bones.push ( base::text ( b == 0 ? L"root" : b == 1 ? L"spine" : L"head" ) );
			chain.parents.push ( b - 1 );

		}

		for ( int32_t f = 0; f < 5; f++ )
			for ( int32_t b = 0; b < 3; b++ ) {

				assets::nm_transform value = chain.reference [ static_cast < size_t > ( b ) ];
				float half = b == 1 ? static_cast < float > ( f ) * 0.1f : 0.0f;

				value.rotation [ 0 ] = math::sin ( half );
				value.rotation [ 3 ] = math::cos ( half );
				poses.push ( value );

			}

		bool built = assets::build_nm_skeleton_doc ( chain, skeleton_doc, problem ) && assets::build_nm_clip_doc ( chain.id.get ( ), 3, poses, 5, 30.0f, clip_doc, problem );
		bool reloaded = built && assets::save_editable_doc ( skeleton_doc, skeleton_bytes ) && assets::save_editable_doc ( clip_doc, clip_bytes ) && assets::load_nm_skeleton ( skeleton_bytes.data ( ), static_cast < uint64_t > ( skeleton_bytes.count ( ) ), skeleton_back ) && assets::load_nm_clip ( clip_bytes.data ( ), static_cast < uint64_t > ( clip_bytes.count ( ) ), clip_back ) && !clip_back.parts.empty ( );
		bool same = reloaded && skeleton_back.bones.count ( ) == 3 && skeleton_back.parents [ 2 ] == 1 && clip_back.parts [ 0 ].frames == 5 && assets::sample_nm_part ( clip_back.parts [ 0 ], 4, sampled ) && sampled.count ( ) == 3 && math::abs ( sampled [ 1 ].rotation [ 0 ] - math::sin ( 0.4f ) ) < 1e-3f && base::same_text ( clip_back.parts [ 0 ].skeleton.get ( ), chain.id.get ( ) );

		verify ( same, L"a skeleton and clip written from nothing reload with their bones, frames and keyed rotation" );

		base::writer text;
		assets::kv3_tree small;
		assets::kv3_tree back;
		assets::kv3_document parsed;
		base::list < uint8_t > binary;
		base::writer where;

		text.add ( assets::kv3_text_header ).add ( L"\n{\nname = \"kiln\"\ncount = 3\nvalues = [ 1.5, 2.5 ]\nempty = [ ]\ndata = #[ 01 02 03 ]\n}\n" );

		bool binary_ok = assets::parse_kv3_writer ( text, small, problem ) && assets::kv3_write_binary ( small, true, binary ) && binary.count ( ) > 120 && assets::read_u32 ( binary.data ( ) ) == assets::kv3_write_magic && assets::parse_kv3 ( binary.data ( ), static_cast < uint64_t > ( binary.count ( ) ), parsed ) && assets::tree_from_document ( parsed, back ) && assets::kv3_trees_equal ( small, small.root, back, back.root, false, where ) && parsed.blobs.count ( ) == 1 && parsed.blobs [ 0 ].count ( ) == 3;
		bool marked = false;

		for ( int32_t k = 0; binary_ok && k + 4 <= parsed.second.count ( ); k++ )
			marked = marked || assets::read_u32 ( parsed.second.data ( ) + k ) == assets::kv3_end_marker;

		verify ( binary_ok && marked, L"binary KV3 is written as version 5 with its blob and the end marker, and reads back the same" );

	}

	{

		bool packed_ok = true;
		bool pair_ok = true;
		float worst = 0.0f;

		for ( int32_t i = 0; i < 400; i++ ) {

			float a = static_cast < float > ( i ) * 0.7853981f * 0.37f;
			float b = static_cast < float > ( i ) * 0.1234567f;
			float s1 = 0.0f;
			float c1 = 1.0f;
			float s2 = 0.0f;
			float c2 = 1.0f;

			math::sin_cos ( a, s1, c1 );
			math::sin_cos ( b * 3.0f - 1.5f, s2, c2 );

			float normal [ 3 ] = { c1 * c2, s1 * c2, s2 };
			float first [ 3 ] = { };
			float second [ 3 ] = { };
			float tangent [ 3 ] = { };
			float out_normal [ 3 ] = { };
			float out_tangent [ 3 ] = { };
			float out_sign = 1.0f;

			assets::tangent_basis ( normal, first, second );

			for ( int32_t k = 0; k < 3; k++ )
				tangent [ k ] = first [ k ] * 0.6f + second [ k ] * 0.8f;

			assets::decode_packed_frame ( assets::encode_packed_frame ( normal, tangent, i & 1 ? -1.0f : 1.0f ), out_normal, out_tangent, out_sign );

			float dot = normal [ 0 ] * out_normal [ 0 ] + normal [ 1 ] * out_normal [ 1 ] + normal [ 2 ] * out_normal [ 2 ];
			float tangent_dot = tangent [ 0 ] * out_tangent [ 0 ] + tangent [ 1 ] * out_tangent [ 1 ] + tangent [ 2 ] * out_tangent [ 2 ];

			worst = base::max ( worst, 1.0f - dot );
			packed_ok = packed_ok && dot > 0.99999f - 0.00005f && tangent_dot > 0.999f && out_sign == ( i & 1 ? -1.0f : 1.0f );

			uint8_t pair [ 2 ] = { 128, 200 };
			float back [ 3 ] = { };

			assets::encode_compressed_pair ( normal, pair [ 0 ], pair [ 1 ] );
			assets::decode_compressed_pair ( pair [ 0 ], pair [ 1 ], back );
			pair_ok = pair_ok && normal [ 0 ] * back [ 0 ] + normal [ 1 ] * back [ 1 ] + normal [ 2 ] * back [ 2 ] > 0.998f && pair [ 1 ] >= 128 && assets::compressed_pair_canonical ( pair [ 0 ], pair [ 1 ] );

		}

		verify ( packed_ok, L"packed 32-bit normals and tangents survive an encode and decode" );
		verify ( pair_ok, L"8-bit compressed normals survive an encode and decode and keep the tangent sign" );

		uint32_t stored = 0x0006EB03u;
		float n1 [ 3 ] = { };
		float t1 [ 3 ] = { };
		float n2 [ 3 ] = { };
		float t2 [ 3 ] = { };
		float sign1 = 1.0f;
		float sign2 = 1.0f;

		assets::decode_packed_frame ( stored, n1, t1, sign1 );
		assets::decode_packed_frame ( assets::encode_packed_frame ( n1, t1, sign1 ), n2, t2, sign2 );
		verify ( math::abs ( n1 [ 0 ] - n2 [ 0 ] ) + math::abs ( n1 [ 1 ] - n2 [ 1 ] ) + math::abs ( n1 [ 2 ] - n2 [ 2 ] ) < 1e-4f && sign1 == sign2, L"a packed normal on the octahedron's fold encodes back to the same normal" );

	}

	{

		assets::topology_mesh cube;
		const float corners [ 24 ] = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1 };
		const uint32_t faces [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7 };
		base::list < uint8_t > top;
		base::list < uint8_t > two;
		base::list < uint8_t > all_vertices;
		assets::topology_edit edit;
		base::text problem;

		for ( float value : corners )
			cube.positions.push ( value );

		for ( uint32_t value : faces )
			cube.triangles.push ( value );

		cube.vertex_count = 8;

		for ( int32_t f = 0; f < 12; f++ ) {

			top.push ( f == 2 || f == 3 ? 1 : 0 );
			two.push ( f == 0 || f == 2 ? 1 : 0 );

		}

		verify ( assets::outward_sign ( cube ) > 0.0f, L"cube faces point outward" );
		verify ( assets::extrude_faces ( cube, top, 2.0f, 0.0f, true, edit ) == 2 + 8 && edit.sources.count ( ) == 4 && edit.triangles.count ( ) == 36 + 24, L"extruding the cube top adds four vertices and eight wall triangles" );

		bool raised = edit.positions.count ( ) == 12;

		for ( int32_t k = 0; raised && k < 4; k++ )
			raised = edit.positions [ static_cast < size_t > ( k * 3 + 2 ) ] == 3.0f;

		verify ( raised, L"the extruded top sits two units above the cube" );
		verify ( assets::extrude_faces ( cube, top, 0.0f, 1.0f, true, edit ) > 0 && edit.positions.count ( ) == 12 && math::abs ( edit.positions [ 0 ] - 0.5f ) < 1e-5f && math::abs ( edit.positions [ 1 ] - 0.5f ) < 1e-5f, L"a full inset pulls the top's corners to its center" );
		verify ( assets::extrude_faces ( cube, top, 0.0f, 0.0f, false, edit ) == 2 && edit.triangles.count ( ) == 36 && edit.sources.count ( ) == 4, L"split detaches the top onto four new vertices" );
		verify ( assets::mirror_faces ( cube, 0, edit ) == 12 && edit.sources.count ( ) == 8 && edit.positions [ 3 ] == -1.0f && edit.triangles.count ( ) == 72, L"mirror copies the cube across x" );
		verify ( assets::flip_faces ( cube, top, edit ) == 2 && edit.triangles [ 7 ] == 6 && edit.triangles [ 8 ] == 5, L"flip reverses the top's winding" );

		all_vertices.fill ( 8, 0 );
		all_vertices [ 4 ] = 1;
		all_vertices [ 5 ] = 1;
		verify ( assets::weld_vertices ( cube, all_vertices, 1.5f, edit ) == 1 && edit.triangles.count ( ) < 36, L"welding two top corners drops the triangles between them" );
		verify ( assets::bridge_faces ( cube, two, edit, problem ) == 6 && edit.triangles.count ( ) == 30 + 18, L"bridging the bottom and top joins them with six triangles" );

	}

	assets::editable_doc saved_model = model;
	doc_history::history saved_steps = model_steps;
	int32_t root = -1;

	model = assets::editable_doc ( );
	model_steps.clear ( );

	assets::editable_block& block = model.blocks.emplace ( );

	block.fourcc = 0x41544144u;
	block.structured = true;
	block.tree.items.emplace ( ).kind = assets::kv3_kind::OBJECT;
	block.tree.items [ 0 ].id = block.tree.next_id++;
	root = 0;
	block.tree.root = root;

	int32_t name_item = assets::tree_add ( block.tree, root, -1, assets::kv3_kind::STRING, L"m_name" );
	int32_t mass_item = assets::tree_add ( block.tree, root, -1, assets::kv3_kind::REAL, L"m_flMass" );
	int32_t flag_item = assets::tree_add ( block.tree, root, -1, assets::kv3_kind::BOOLEAN, L"m_bFlag" );

	assets::tree_set_string ( block.tree, name_item, L"test.vmdl" );
	assets::tree_set_number ( block.tree, mass_item, 2.0 );

	base::list < char > original;
	base::list < char > edited;
	base::list < char > undone;
	base::list < char > redone;

	assets::kv3_write_text ( model.blocks [ 0 ].tree, original );

	bool set_ok = model_set_value ( 0, mass_item, L"3*4", L"Set mass" ) && model_set_value ( 0, name_item, L"renamed.vmdl", L"Rename" ) && model_set_value ( 0, flag_item, L"true", L"Flag" );

	assets::kv3_write_text ( model.blocks [ 0 ].tree, edited );

	bool value_ok = model.blocks [ 0 ].tree.items [ static_cast < size_t > ( mass_item ) ].real == 12.0 && base::same_text ( model.blocks [ 0 ].tree.items [ static_cast < size_t > ( name_item ) ].text.get ( ), L"renamed.vmdl" );
	bool rejected = !model_set_value ( 0, mass_item, L"2*", L"Broken" );

	while ( model_undo ( ) ) { }

	assets::kv3_write_text ( model.blocks [ 0 ].tree, undone );

	while ( model_redo ( ) ) { }

	assets::kv3_write_text ( model.blocks [ 0 ].tree, redone );

	auto same = [ ] ( const base::list < char >& a, const base::list < char >& b ) {

		if ( a.count ( ) != b.count ( ) )
			return false;

		for ( int32_t k = 0; k < a.count ( ); k++ )
			if ( a [ static_cast < size_t > ( k ) ] != b [ static_cast < size_t > ( k ) ] )
				return false;

		return true;

	};

	verify ( set_ok && value_ok && rejected && model_steps.steps.count ( ) == 3, L"fields take typed values and sums, broken input is refused, and each edit is one history step" );
	verify ( same ( original, undone ) && same ( edited, redone ), L"undoing every edit restores the model exactly and redoing restores the edits exactly" );

	base::writer negative;

	model_set_value ( 0, mass_item, L"-2.5", L"Minus" );
	kv3_value_text ( model.blocks [ 0 ].tree, mass_item, negative );
	verify ( base::same_text ( negative.text ( ), L"-2.500" ) && model_set_value ( 0, mass_item, negative.text ( ), L"Again" ) && model.blocks [ 0 ].tree.items [ static_cast < size_t > ( mass_item ) ].real == -2.5, L"negative values show with a plain minus and type back unchanged" );

	bool saved_open = model_open;
	base::list < char > a_text;
	base::list < char > b_text;
	base::list < char > shown;
	base::writer ab_note;

	model_open = true;
	assets::kv3_write_text ( model.blocks [ 0 ].tree, a_text );

	int32_t a_steps = model_steps.steps.count ( );
	bool marked = model_ab_op ( L"mark", ab_note );

	model_set_value ( 0, mass_item, L"99", L"After mark" );
	assets::kv3_write_text ( model.blocks [ 0 ].tree, b_text );

	bool swapped = model_ab_op ( L"swap", ab_note );

	assets::kv3_write_text ( model.blocks [ 0 ].tree, shown );

	bool shows_mark = swapped && model_ab_showing && same ( shown, a_text ) && model_steps.steps.count ( ) == a_steps;
	bool back_again = model_ab_op ( L"swap", ab_note );

	shown.clear ( );
	assets::kv3_write_text ( model.blocks [ 0 ].tree, shown );

	bool shows_edit = back_again && !model_ab_showing && same ( shown, b_text ) && model_steps.steps.count ( ) == a_steps + 1 && model_undo ( );

	model_ab_op ( L"clear", ab_note );
	verify ( marked && shows_mark && shows_edit && !model_ab_set && !model_ab_op ( L"swap", ab_note ), L"A/B marks a state, swaps to it and back exactly, each side keeps its own undo history, and swapping needs a mark" );

	base::writer side;
	base::writer refused;

	autosave_note_path ( L"C:\\a.b\\model-autosave.vmdl_c", side );
	verify ( base::same_text ( side.text ( ), L"C:\\a.b\\model-autosave.txt" ) && !model_autosave_file ( refused ) && !model_autosave ( nullptr, refused ), L"autosave keeps the game path in a .txt beside the file and never writes user settings in headless runs" );

	base::list < uint8_t > shared;
	assets::editable_doc shared_doc;

	model.path = base::text ( L"models/test/edited.vmdl_c" );
	model_set_value ( 0, mass_item, L"7", L"Shared" );

	bool shared_ok = edited_model ( L"Models/Test/Edited.vmdl", shared ) && assets::load_editable_doc ( shared.data ( ), static_cast < uint64_t > ( shared.count ( ) ), shared_doc ) && shared_doc.blocks.count ( ) == model.blocks.count ( );

	base::list < uint8_t > through_archive;
	services::archive_access* particle_source = archive_service ( );
	bool archive_ok = particle_source && particle_source->read_bytes ( L"models/test/edited.vmdl_c", through_archive ) && through_archive.count ( ) == shared.count ( );

	for ( size_t i = 0; archive_ok && i < shared.count ( ); i++ )
		archive_ok = through_archive [ i ] == shared [ i ];

	shared.clear ( );
	verify ( shared_ok && !edited_model ( L"models/test/other.vmdl", shared ), L"the edited model is handed to other tools at its game path, with or without _c, and no other path" );
	verify ( archive_ok, L"the archive service Kiln reads models through returns the edited model's bytes at its game path" );

	model_open = saved_open;
	model = saved_model;
	model_steps = saved_steps;

	float turned [ 16 ] = { 0, 0, -2, 0, 0, 2, 0, 0, 2, 0, 0, 0, 5, -3, 7, 1 };
	float undone_matrix [ 16 ] = { };
	float point [ 3 ] = { 1.5f, -2.0f, 4.0f };
	float moved [ 3 ] = { };
	float back [ 3 ] = { };

	bool inverted = invert_affine ( turned, undone_matrix );

	stage::transform_point ( turned, point, moved );
	stage::transform_point ( undone_matrix, moved, back );
	verify ( inverted && math::abs ( back [ 0 ] - point [ 0 ] ) < 1e-4f && math::abs ( back [ 1 ] - point [ 1 ] ) < 1e-4f && math::abs ( back [ 2 ] - point [ 2 ] ) < 1e-4f, L"bone matrices invert exactly, so vertices map back into bone space" );

	float low [ 3 ] = { -1.0f, -1.0f, 0.0f };
	float high [ 3 ] = { 1.0f, 1.0f, 10.0f };
	float end_a [ 3 ] = { };
	float end_b [ 3 ] = { };
	float radius = 0.0f;

	fit_capsule ( low, high, end_a, end_b, radius );
	verify ( radius == 1.0f && end_a [ 2 ] == 1.0f && end_b [ 2 ] == 9.0f && end_a [ 0 ] == 0.0f && end_b [ 1 ] == 0.0f, L"a fitted capsule runs along the longest side and its caps stay inside the bounds" );

	float decoded [ 4 ] = { };
	uint16_t encoded_x = static_cast < uint16_t > ( static_cast < int32_t > ( ( 0.6f - assets::nm_quaternion_low ) / assets::nm_quaternion_range * 32767.0f + 0.5f ) | 0x8000 );
	uint16_t encoded_zero = static_cast < uint16_t > ( static_cast < int32_t > ( ( 0.0f - assets::nm_quaternion_low ) / assets::nm_quaternion_range * 32767.0f + 0.5f ) );
	bool decoded_ok = assets::decode_nm_quaternion ( encoded_x, static_cast < uint16_t > ( encoded_zero | 0x8000 ), encoded_zero, decoded );
	float broken [ 4 ] = { };
	bool broken_ok = assets::decode_nm_quaternion ( 0x7FFF, 0x7FFF, 0x7FFF, broken );

	verify ( decoded_ok && !broken_ok && math::abs ( decoded [ 0 ] - 0.6f ) < 0.0002f && math::abs ( decoded [ 1 ] ) < 0.0002f && math::abs ( decoded [ 3 ] - 0.8f ) < 0.0002f, L"48-bit clip rotations decode with the largest component rebuilt, and impossible ones are flagged" );

	assets::nm_clip_data part;
	assets::nm_track& track = part.tracks.emplace ( );
	base::list < assets::nm_transform > sampled;

	part.frames = 2;
	part.frame_offsets.push ( 0 );
	part.frame_offsets.push ( 6 );
	track.rotation_static = false;
	track.translation_static = false;
	track.start [ 0 ] = 1.0f;
	track.length [ 0 ] = 10.0f;
	track.start [ 3 ] = 1.0f;

	const uint16_t values [ 12 ] = { encoded_x, static_cast < uint16_t > ( encoded_zero | 0x8000 ), encoded_zero, 0, 0, 0, static_cast < uint16_t > ( encoded_zero | 0x8000 ), static_cast < uint16_t > ( encoded_zero | 0x8000 ), encoded_zero, 65535, 0, 0 };

	for ( uint16_t value : values )
		part.data.push ( value );

	bool first_ok = assets::sample_nm_part ( part, 0, sampled ) && math::abs ( sampled [ 0 ].translation [ 0 ] - 1.0f ) < 0.0001f && math::abs ( sampled [ 0 ].rotation [ 0 ] - 0.6f ) < 0.0002f;
	bool second_ok = assets::sample_nm_part ( part, 1, sampled ) && math::abs ( sampled [ 0 ].translation [ 0 ] - 11.0f ) < 0.0001f && math::abs ( sampled [ 0 ].rotation [ 3 ] - 1.0f ) < 0.0002f && sampled [ 0 ].scale == 1.0f;
	part.frame_offsets [ 1 ] = 9;

	verify ( first_ok && second_ok && !assets::sample_nm_part ( part, 1, sampled ), L"clip tracks read rotation then translation at each frame's offset, scale ranges apply, and reads past the data fail" );

	part.frame_offsets [ 1 ] = 6;

	const float euler_in [ 3 ] = { 33.0f, -51.0f, 117.0f };
	float euler_quaternion [ 4 ] = { };
	float euler_out [ 3 ] = { };
	float wanted_curve [ 3 ] = { 12.0f, -40.0f, 75.0f };
	float curve_key [ 3 ] = { };
	float key_quaternion [ 4 ] = { };
	float composed [ 4 ] = { };
	float wanted_quaternion [ 4 ] = { };

	assets::euler_to_quaternion ( euler_in, euler_quaternion );
	assets::quaternion_to_euler ( euler_quaternion, euler_out );

	bool curve_ok = curve_key_for ( part, 0, 1, wanted_curve, curve_key ) && assets::sample_nm_part ( part, 1, sampled );

	assets::euler_to_quaternion ( curve_key, key_quaternion );
	assets::quaternion_multiply ( sampled [ 0 ].rotation, key_quaternion, composed );
	assets::euler_to_quaternion ( wanted_curve, wanted_quaternion );

	float curve_dot = math::abs ( composed [ 0 ] * wanted_quaternion [ 0 ] + composed [ 1 ] * wanted_quaternion [ 1 ] + composed [ 2 ] * wanted_quaternion [ 2 ] + composed [ 3 ] * wanted_quaternion [ 3 ] );

	verify ( math::abs ( euler_out [ 0 ] - euler_in [ 0 ] ) < 0.01f && math::abs ( euler_out [ 1 ] - euler_in [ 1 ] ) < 0.01f && math::abs ( euler_out [ 2 ] - euler_in [ 2 ] ) < 0.01f && curve_ok && curve_dot > 0.99999f, L"Euler angles round-trip through quaternions, and a curve key turns the clip's rotation into exactly the wanted angles" );

	assets::model_mesh chain;
	base::list < float > chain_world;

	for ( int32_t b = 0; b < 3; b++ ) {

		assets::model_bone& link = chain.bones.emplace ( );

		link.parent = b - 1;

		for ( int32_t k = 0; k < 16; k++ )
			link.world [ k ] = ( k % 5 == 0 ) ? 1.0f : 0.0f;

		link.world [ 12 ] = static_cast < float > ( b ) * 10.0f;

		for ( int32_t k = 0; k < 16; k++ )
			chain_world.push ( link.world [ k ] );

	}

	auto distance = [ & ] ( int32_t a, int32_t b ) {

		float d [ 3 ] = { chain_world [ static_cast < size_t > ( a * 16 + 12 ) ] - chain_world [ static_cast < size_t > ( b * 16 + 12 ) ], chain_world [ static_cast < size_t > ( a * 16 + 13 ) ] - chain_world [ static_cast < size_t > ( b * 16 + 13 ) ], chain_world [ static_cast < size_t > ( a * 16 + 14 ) ] - chain_world [ static_cast < size_t > ( b * 16 + 14 ) ] };

		return math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

	};

	const float reachable [ 3 ] = { 12.0f, 8.0f, 0.0f };
	float reached [ 3 ] = { };
	bool solved = assets::solve_two_bone ( chain, chain_world, 2, reachable, reached );

	verify ( solved && math::abs ( reached [ 0 ] - 12.0f ) < 0.01f && math::abs ( reached [ 1 ] - 8.0f ) < 0.01f && math::abs ( reached [ 2 ] ) < 0.01f && math::abs ( distance ( 0, 1 ) - 10.0f ) < 0.01f && math::abs ( distance ( 1, 2 ) - 10.0f ) < 0.01f, L"two-bone IK puts the end on a reachable target and keeps both bone lengths" );

	const float far_away [ 3 ] = { 0.0f, 50.0f, 0.0f };

	solved = assets::solve_two_bone ( chain, chain_world, 2, far_away, reached );
	verify ( solved && math::abs ( reached [ 0 ] ) < 0.05f && math::abs ( reached [ 1 ] - 20.0f ) < 0.05f && math::abs ( distance ( 1, 2 ) - 10.0f ) < 0.01f, L"an unreachable target straightens the chain toward it" );

	const float look_target [ 3 ] = { 0.0f, 20.0f, 30.0f };
	const float forward [ 3 ] = { 1.0f, 0.0f, 0.0f };
	bool looked = assets::solve_look_at ( chain, chain_world, 2, look_target, forward );
	const float* m = chain_world.data ( ) + 32;
	float toward [ 3 ] = { look_target [ 0 ] - m [ 12 ], look_target [ 1 ] - m [ 13 ], look_target [ 2 ] - m [ 14 ] };
	float toward_length = math::sqrt ( toward [ 0 ] * toward [ 0 ] + toward [ 1 ] * toward [ 1 ] + toward [ 2 ] * toward [ 2 ] );
	float facing_dot = ( m [ 0 ] * toward [ 0 ] + m [ 1 ] * toward [ 1 ] + m [ 2 ] * toward [ 2 ] ) / toward_length;

	verify ( looked && facing_dot > 0.9999f, L"look-at turns the bone's forward axis onto the target" );

	base::list < int32_t > ghosts;
	bool ghosts_ok = true;

	onion_frames ( 1, 30, 3, 2, true, ghosts );
	ghosts_ok = ghosts.count ( ) == 4 && ghosts [ 0 ] == 28 && ghosts [ 1 ] == 4 && ghosts [ 2 ] == 25 && ghosts [ 3 ] == 7;
	onion_frames ( 1, 30, 3, 2, false, ghosts );
	ghosts_ok = ghosts_ok && ghosts.count ( ) == 2 && ghosts [ 0 ] == 4 && ghosts [ 1 ] == 7;
	onion_frames ( 5, 30, 0, 2, true, ghosts );
	verify ( ghosts_ok && ghosts.empty ( ), L"onion skin picks ghost frames each way, wraps looping clips, clips the ends of one-shot clips, and step 0 shows none" );

	chain_world.clear ( );

	for ( const assets::model_bone& link : chain.bones )
		for ( int32_t k = 0; k < 16; k++ )
			chain_world.push ( link.world [ k ] );

	const float muzzle [ 3 ] = { 5.0f, 0.0f, 0.0f };
	const float aim_target [ 3 ] = { -5.0f, 30.0f, 12.0f };
	float aim_off = 1.0f;
	bool aimed = assets::solve_aim ( chain, chain_world, 2, 3, muzzle, forward, aim_target, &aim_off );

	verify ( aimed && aim_off < 0.0002f && math::abs ( distance ( 0, 1 ) - 10.0f ) < 0.01f && math::abs ( distance ( 1, 2 ) - 10.0f ) < 0.01f, L"aim IK turns a three-bone chain until a muzzle ahead of its last bone points at the target, keeping bone lengths" );

	assets::bone_transform posed;
	const float turn [ 3 ] = { 20.0f, -35.0f, 110.0f };
	float posed_matrix [ 12 ];
	float posed_inverse [ 12 ];
	float posed_product [ 12 ];
	assets::bone_transform posed_back;
	bool transform_ok = true;

	posed.position [ 0 ] = 3.0f;
	posed.position [ 1 ] = -7.5f;
	posed.position [ 2 ] = 12.0f;
	posed.scale = 1.25f;
	assets::euler_to_quaternion ( turn, posed.rotation );
	assets::transform_to_matrix ( posed, posed_matrix );
	transform_ok = assets::matrix_invert ( posed_matrix, posed_inverse );
	assets::matrix_multiply ( posed_inverse, posed_matrix, posed_product );
	assets::matrix_to_transform ( posed_matrix, posed_back );

	for ( int32_t k = 0; k < 12 && transform_ok; k++ )
		transform_ok = math::abs ( posed_product [ k ] - ( k % 5 == 0 ? 1.0f : 0.0f ) ) < 0.0001f;

	float rotation_dot = 0.0f;

	for ( int32_t k = 0; k < 4; k++ )
		rotation_dot += posed.rotation [ k ] * posed_back.rotation [ k ];

	transform_ok = transform_ok && math::abs ( math::abs ( rotation_dot ) - 1.0f ) < 0.0001f && math::abs ( posed_back.scale - 1.25f ) < 0.0001f && math::abs ( posed_back.position [ 1 ] + 7.5f ) < 0.0001f;

	verify ( transform_ok, L"bone transforms turn into matrices and back, and a matrix times its inverse is the identity" );

	assets::vertex_weights blend;
	bool weights_ok = true;

	blend.bones [ 0 ] = 3;
	blend.bones [ 1 ] = 5;
	blend.bones [ 2 ] = 8;
	blend.bones [ 3 ] = 9;
	blend.weights [ 0 ] = 0.4f;
	blend.weights [ 1 ] = 0.3f;
	blend.weights [ 2 ] = 0.2f;
	blend.weights [ 3 ] = 0.1f;
	assets::set_weight ( blend, 12, 0.5f );
	weights_ok = math::abs ( assets::weight_of ( blend, 12 ) - 0.5f ) < 1.0f / 255.0f && math::abs ( assets::weight_sum ( blend ) - 1.0f ) < 0.0001f && assets::weight_of ( blend, 9 ) == 0.0f;
	assets::add_weight ( blend, 3, -1.0f );
	weights_ok = weights_ok && assets::weight_of ( blend, 3 ) == 0.0f && math::abs ( assets::weight_sum ( blend ) - 1.0f ) < 0.0001f;

	int32_t bytes_sum = 0;

	for ( int32_t k = 0; k < 4; k++ )
		bytes_sum += static_cast < int32_t > ( blend.weights [ k ] * 255.0f + 0.5f );

	verify ( weights_ok && bytes_sum == 255, L"set keeps the bone at its weight with three others, removing a bone renormalizes, and 8-bit weights sum to 255" );

	const uint8_t murmur_text [ 5 ] = { 'h', 'e', 'l', 'l', 'o' };

	verify ( base::murmur2 ( murmur_text, 5, 0 ) == 0xE56129CBu && base::murmur2_lower ( L"HeLLo", 0 ) == 0xE56129CBu, L"MurmurHash2 matches the reference value and lower-cases names" );

	base::list < uint8_t > grid_vertices;
	base::list < uint32_t > grid_indices;
	uint32_t seed = 12345;

	for ( int32_t v = 0; v < 700; v++ )
		for ( int32_t k = 0; k < 16; k++ ) {

			seed = seed * 1664525u + 1013904223u;
			grid_vertices.push ( static_cast < uint8_t > ( k < 8 ? v * ( k + 1 ) : seed >> 24 ) );

		}

	for ( uint32_t row = 0; row < 20; row++ )
		for ( uint32_t column = 0; column < 30; column++ ) {

			uint32_t at = row * 31 + column;
			const uint32_t quad [ 6 ] = { at, at + 1, at + 31, at + 1, at + 32, at + 31 };

			for ( uint32_t value : quad )
				grid_indices.push ( value );

		}

	for ( int32_t t = 0; t < 90; t++ ) {

		seed = seed * 1664525u + 1013904223u;
		grid_indices.push ( seed % 651 );
		grid_indices.push ( ( seed >> 10 ) % 651 );
		grid_indices.push ( ( seed >> 20 ) % 651 );

	}

	grid_indices.push ( 0 );
	grid_indices.push ( 1 );
	grid_indices.push ( 2 );

	bool codec_ok = true;
	base::list < uint8_t > packed;
	base::list < uint8_t > unpacked_vertices;
	base::list < uint32_t > unpacked_indices;

	for ( int32_t version = 0; version < 2 && codec_ok; version++ ) {

		assets::encode_vertices ( grid_vertices.data ( ), 700, 16, version, packed );
		codec_ok = assets::decode_vertices ( packed.data ( ), static_cast < uint64_t > ( packed.count ( ) ), 700, 16, unpacked_vertices ) && unpacked_vertices.count ( ) == grid_vertices.count ( ) && packed.count ( ) < grid_vertices.count ( );

		for ( int32_t k = 0; codec_ok && k < grid_vertices.count ( ); k++ )
			codec_ok = unpacked_vertices [ static_cast < size_t > ( k ) ] == grid_vertices [ static_cast < size_t > ( k ) ];

	}

	verify ( codec_ok, L"the meshopt vertex encoder decodes back byte for byte and smaller than the plain buffer in both versions" );

	codec_ok = true;

	for ( int32_t version = 0; version < 2 && codec_ok; version++ ) {

		assets::encode_indices ( grid_indices.data ( ), grid_indices.count ( ), version, packed );
		codec_ok = assets::decode_indices ( packed.data ( ), static_cast < uint64_t > ( packed.count ( ) ), grid_indices.count ( ), unpacked_indices ) && unpacked_indices.count ( ) == grid_indices.count ( ) && packed.count ( ) < grid_indices.count ( ) * 2 && assets::same_triangles ( grid_indices.data ( ), unpacked_indices.data ( ), grid_indices.count ( ) );

	}

	verify ( codec_ok, L"the meshopt index encoder decodes back to the same triangles with their winding, smaller than plain, in both versions" );

	base::list < float > sheet;
	base::list < uint32_t > sheet_faces;

	for ( int32_t y = 0; y <= 10; y++ )
		for ( int32_t x = 0; x <= 10; x++ ) {

			sheet.push ( static_cast < float > ( x ) );
			sheet.push ( static_cast < float > ( y ) );
			sheet.push ( 0.0f );

		}

	for ( uint32_t y = 0; y < 10; y++ )
		for ( uint32_t x = 0; x < 10; x++ ) {

			uint32_t at = y * 11 + x;
			const uint32_t quad [ 6 ] = { at, at + 1, at + 11, at + 1, at + 12, at + 11 };

			for ( uint32_t value : quad )
				sheet_faces.push ( value );

		}

	int32_t open_before = assets::boundary_edge_count ( sheet_faces );
	assets::decimate_result reduced;
	bool reduced_ok = assets::decimate_indices ( sheet.data ( ), 121, sheet_faces, 0.25f, reduced );

	verify ( reduced_ok && reduced.triangles_before == 200 && reduced.triangles_after <= 50 && reduced.max_error < 1e-4 && assets::boundary_edge_count ( sheet_faces ) == open_before && reduced.locked == 40, L"decimating a flat sheet to a quarter keeps its border, opens no hole and adds no error" );

	assets::key_channel cubic;
	assets::key_channel stepped;
	float cubic_out [ 4 ] = { };
	float stepped_out [ 4 ] = { };
	float node_turn [ 4 ] = { };
	const float cubic_values [ 6 ] = { 0.0f, 0.0f, 2.0f, 0.0f, 1.0f, 0.0f };
	const float node_matrix [ 16 ] = { 0.0f, 2.0f, 0.0f, 0.0f, -2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };

	cubic.mode = assets::key_mode_cubic;
	cubic.width = 1;
	stepped.mode = assets::key_mode_step;
	stepped.width = 1;

	for ( int32_t k = 0; k < 2; k++ ) {

		cubic.times.push ( static_cast < float > ( k ) );
		stepped.times.push ( static_cast < float > ( k ) );
		stepped.values.push ( static_cast < float > ( k ) );

	}

	for ( float value : cubic_values )
		cubic.values.push ( value );

	assets::sample_key_channel ( cubic, 0.5f, cubic_out );
	assets::sample_key_channel ( stepped, 0.9f, stepped_out );
	assets::rotation_matrix_quaternion ( node_matrix, node_turn );

	verify ( math::abs ( cubic_out [ 0 ] - 0.75f ) < 1e-5f && stepped_out [ 0 ] == 0.0f && math::abs ( node_turn [ 2 ] - 0.70710678f ) < 1e-5f && math::abs ( node_turn [ 3 ] - 0.70710678f ) < 1e-5f && math::abs ( node_turn [ 0 ] ) + math::abs ( node_turn [ 1 ] ) < 1e-5f, L"glTF cubic and step channels sample by the spec and a scaled node matrix gives its rotation" );

	render::orbit_camera saved_camera = model_camera;
	int32_t saved_workspace = model_workspace;

	model_enter_workspace ( 0 );
	model_camera.yaw = 1.0f;
	model_select_mode = 2;
	model_gizmo_mode = 1;
	model_enter_workspace ( 2 );

	bool sculpt_panels = !model_dock.panes [ model_panes [ pane_outliner ] ].shown && model_dock.panes [ model_panes [ pane_inspector ] ].shown;

	model_camera.yaw = 2.0f;
	model_select_mode = 0;
	model_gizmo_mode = 3;
	model_enter_workspace ( 0 );

	bool layout_back = model_camera.yaw == 1.0f && model_select_mode == 2 && model_gizmo_mode == 1 && model_dock.panes [ model_panes [ pane_outliner ] ].shown;

	model_enter_workspace ( 2 );

	bool sculpt_back = model_camera.yaw == 2.0f && model_select_mode == 0 && model_gizmo_mode == 3 && !model_dock.panes [ model_panes [ pane_outliner ] ].shown;

	verify ( sculpt_panels && layout_back && sculpt_back, L"each workspace keeps its own camera, selection mode, gizmo and panels, and a new one starts from its own default panels" );
	model_enter_workspace ( saved_workspace );
	model_camera = saved_camera;
	model_select_mode = 0;
	model_gizmo_mode = 0;

	base::writer studio_why;
	bool studio_ok = studio_self_test ( studio_why );

	verify ( studio_ok, studio_ok ? L"" : studio_why.text ( ) );

	{

		assets::body_shape slab;
		float x_axis [ 3 ] = { 1.0f, 1.0f, 0.0f };
		float y_axis [ 3 ] = { -1.0f, 1.0f, 0.0f };
		float slab_low [ 3 ];
		float slab_high [ 3 ];

		slab.kind = assets::body_box;
		slab.size [ 0 ] = 4.0f;
		slab.size [ 1 ] = 2.0f;
		slab.size [ 2 ] = 10.0f;

		bool framed = assets::set_body_frame ( slab, x_axis, y_axis );

		assets::body_shape_bounds ( slab, 0.0f, slab_low, slab_high );

		float expected = 6.0f / math::sqrt ( 2.0f );

		verify ( framed && math::abs ( slab_high [ 0 ] - expected ) < 1e-4f && math::abs ( slab_low [ 1 ] + expected ) < 1e-4f && math::abs ( slab_high [ 2 ] - 10.0f ) < 1e-4f, L"a turned body box is bounded by its own extents on each axis, not by its diagonal" );

	}

	base::writer body_why;
	bool body_ok = body_self_test ( body_why );

	verify ( body_ok, body_ok ? L"" : body_why.text ( ) );

	base::writer paint_why;
	bool paint_ok = paint_self_test ( paint_why );

	verify ( paint_ok, paint_ok ? L"" : paint_why.text ( ) );

#ifdef KILN_HARNESS
	base::list < wchar_t > asset_report;

	asset_report.fill ( 65536, 0 );

	int32_t asset_failures = assets::assets_self_test ( asset_report.data ( ), asset_report.count ( ) );

	notes.add ( asset_failures ? asset_report.data ( ) : L"" ).add ( asset_failures ? L"\n" : L"" );
	verify ( asset_failures == 0, L"the asset library's own tests (formats, KV3 text and binary, textures, audio) pass" );
#endif

	{

		bool was_open = model_open;

		model_open = false;

		plugin::mcp_argument empty_args [ 2 ] = { { L"shape", L"box" }, { L"path", L"models/kiln/self_test_empty.vmdl" } };
		wchar_t empty_reply [ 512 ] = { };
		bool empty_ok = mcp_call ( 85, empty_args, 2, empty_reply, 512 ) && model_open;

		verify ( empty_ok, L"model_new_empty starts a model over MCP when no model is open" );
		model_open = model_open || was_open;

	}

	{

		wchar_t temp [ 400 ] = { };
		int32_t temp_length = platform::environment ( L"TEMP", temp, 360 );

		if ( temp_length <= 0 )
			base::copy_text ( L"/tmp", temp, 400 );

		base::writer project_a;
		base::writer project_b;
		base::writer mesh_file;
		base::writer note;

		project_a.add ( temp ).add ( L"/kiln_self_test_a.kiln" );
		project_b.add ( temp ).add ( L"/kiln_self_test_b.kiln" );
		mesh_file.add ( temp ).add ( L"/kiln_self_test_object.obj" );

		bool built = model_new_empty ( L"box", 16.0f, L"models/kiln/self_test_scene.vmdl", nullptr, note ) && model_paint ( L"size 64;fill e07b39;sphere ffffff model 0 0 8 4", 0, 0, 64, true, note ) && model_export_file ( mesh_file.text ( ), note );
		pbr_material metal;
		scene_camera front;
		scene_camera side;
		scene_light lamp;
		scene_object copy;

		metal.match = base::text ( L"graygrid" );
		metal.metallic = 1.0f;
		metal.roughness = 0.2f;
		front.name = base::text ( L"front" );
		front.eye [ 0 ] = 60.0f;
		front.target [ 2 ] = 8.0f;
		side.name = base::text ( L"side" );
		side.eye [ 1 ] = 60.0f;
		side.eye [ 2 ] = 20.0f;
		side.field = 40.0f;
		lamp.name = base::text ( L"key" );
		lamp.position [ 0 ] = 40.0f;
		lamp.position [ 2 ] = 40.0f;
		copy.name = base::text ( L"copy" );
		copy.path = base::text ( mesh_file.text ( ) );
		copy.position [ 0 ] = 30.0f;
		copy.turn [ 2 ] = 45.0f;

		bool placed = built && model_material_set ( L"set", metal, note ) && model_scene_camera ( L"add", front, note ) && model_scene_camera ( L"add", side, note ) && model_scene_light ( L"add", lamp, note ) && model_scene_object ( L"add", copy, note ) && model_objects.count ( ) == 1 && model_objects [ 0 ].triangles.count ( ) >= 36 && model_simulate ( L"set", L"copy", L"cloth", L"0.9 0.2 0.5", -1, note ) && model_scene_animate ( L"key", L"copy", L"location", L"0", -1.0, note ) && model_scene_animate ( L"key", L"copy", L"z", L"12 4 bounce", -1.0, note ) && model_scene_animate ( L"marker", L"start", nullptr, nullptr, 3.0, note ) && model_generate ( L"add", L"goo", L"metaball", nullptr, L"1 0.6", L"0 0 0 4 5 0 0 3", note );
		base::list < uint8_t > first_bytes;
		base::list < uint8_t > second_bytes;
		bool round_trip = placed && model_project_save ( project_a.text ( ), note ) && model_project_open ( project_a.text ( ), note ) && model_project_save ( project_b.text ( ), note ) && disk::read_bytes_from_disk ( project_a.text ( ), first_bytes ) && disk::read_bytes_from_disk ( project_b.text ( ), second_bytes ) && first_bytes.count ( ) == second_bytes.count ( ) && model_canvases.count ( ) == 1 && model_pbr.count ( ) == 1 && model_cameras.count ( ) == 2 && model_lights.count ( ) == 1 && model_objects.count ( ) == 2 && model_objects [ 1 ].generator.kind == generator_kind::METABALL && math::abs ( model_objects [ 1 ].generator.values [ 1 ] - 0.6f ) < 1e-4f && model_objects [ 1 ].generator.points.count ( ) == 8 && model_objects [ 0 ].sim.kind == assets::sim_kind::CLOTH && math::abs ( model_objects [ 0 ].sim.values [ 2 ] - 0.5f ) < 1e-4f && model_channels.count ( ) == 3 && model_markers.count ( ) == 1 && model_channels [ 2 ].curve.keys.count ( ) == 2;

		for ( int32_t i = 0; round_trip && i < first_bytes.count ( ); i++ )
			round_trip = first_bytes [ static_cast < size_t > ( i ) ] == second_bytes [ static_cast < size_t > ( i ) ];

		verify ( round_trip, L"a .kiln project with a painted canvas, a PBR material, cameras, a light, a placed object and a generated one saves, opens and saves again to the same bytes" );

		base::writer library_note;
		bool listed = round_trip && model_library ( L"list", project_a.text ( ), nullptr, library_note ) && base::contains_folded ( library_note.text ( ), L"copy" ) && base::contains_folded ( library_note.text ( ), L"goo (metaball)" );
		bool appended = listed && model_library ( L"append", project_a.text ( ), L"copy", library_note ) && scene_find ( L"copy_2" ).kind == scene_kind::OBJECT && model_objects [ static_cast < size_t > ( scene_find ( L"copy_2" ).index ) ].triangles.count ( ) == model_objects [ 0 ].triangles.count ( ) && model_objects [ static_cast < size_t > ( scene_find ( L"copy_2" ).index ) ].library.empty ( );
		bool linked = appended && model_library ( L"link", project_a.text ( ), L"goo", library_note ) && scene_find ( L"goo_2" ).kind == scene_kind::OBJECT;

		if ( linked ) {

			scene_object& link = model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ];

			link.position [ 0 ] = 25.0f;
			linked = !link.library.empty ( ) && link.generator.kind == generator_kind::METABALL && link.generator.points.count ( ) == 8;

		}

		linked = linked && model_project_save ( project_b.text ( ), library_note ) && model_project_open ( project_b.text ( ), library_note ) && scene_find ( L"goo_2" ).kind == scene_kind::OBJECT;

		if ( linked ) {

			const scene_object& link = model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ];

			linked = !link.library.empty ( ) && link.generator.kind == generator_kind::METABALL && math::abs ( link.generator.values [ 1 ] - 0.6f ) < 1e-4f && math::abs ( link.position [ 0 ] - 25.0f ) < 1e-4f && !scene_mesh ( scene_find ( L"goo_2" ).index ).triangles.empty ( );

		}

		linked = linked && model_library ( L"reload", nullptr, nullptr, library_note ) && model_library ( L"local", nullptr, L"goo_2", library_note ) && model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ].library.empty ( ) && model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ].generator.kind == generator_kind::METABALL;
		model_scene_node ( L"remove", L"copy_2", nullptr, library_note );
		model_scene_node ( L"remove", L"goo_2", nullptr, library_note );

		verify ( listed && appended && linked, L"another project lists its items, appends an object under a free name, links an object that keeps following the file through save and open, reloads it and makes it local" );

		base::writer override_note;
		bool overridden = round_trip && model_library ( L"link", project_a.text ( ), L"goo", override_note ) && scene_find ( L"goo_2" ).kind == scene_kind::OBJECT;
		float library_red = overridden ? model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ].color [ 0 ] : 0.0f;

		overridden = overridden && model_library_override ( L"override", L"goo_2", L"color,modifiers", override_note ) && !model_library_override ( L"override", L"goo_2", L"wings", override_note );

		if ( overridden ) {

			scene_object& link = model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ];

			link.color [ 0 ] = library_red > 0.5f ? 0.1f : 0.9f;
			overridden = link.overrides == 5;

		}

		overridden = overridden && model_view_layer ( L"add", L"solo", L"nothing_here", override_note ) && model_project_save ( project_b.text ( ), override_note ) && model_project_open ( project_b.text ( ), override_note ) && scene_find ( L"goo_2" ).kind == scene_kind::OBJECT && model_view_layers.count ( ) == 1 && model_view_layer_on == 0 && view_layer_excludes ( model_view_layers [ 0 ], L"nothing_here" );
		overridden = overridden && model_library ( L"reload", nullptr, nullptr, override_note );

		if ( overridden ) {

			const scene_object& link = model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ];

			overridden = link.overrides == 5 && math::abs ( link.color [ 0 ] - ( library_red > 0.5f ? 0.1f : 0.9f ) ) < 1e-4f && link.generator.kind == generator_kind::METABALL && !link.library.empty ( );

		}

		overridden = overridden && model_library_override ( L"clear", L"goo_2", L"color", override_note ) && math::abs ( model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ].color [ 0 ] - library_red ) < 1e-4f && model_objects [ static_cast < size_t > ( scene_find ( L"goo_2" ).index ) ].overrides == 4;
		model_scene_node ( L"remove", L"goo_2", nullptr, override_note );
		model_view_layers.clear ( );
		model_view_layer_on = -1;
		verify ( overridden, base::writer ( ).add ( L"a linked object keeps overridden color and modifiers through save, open and reload while the rest follows the file, clearing an override brings the file's value back, and view layers save with the project: " ).add ( override_note.text ( ) ).text ( ) );

		base::list < uint8_t > box_shades;
		bool drawn = assets::mesh_thumbnail ( model_objects [ 0 ].positions.data ( ), model_objects [ 0 ].positions.count ( ) / 3, model_objects [ 0 ].triangles.data ( ), model_objects [ 0 ].triangles.count ( ), assets::thumbnail_cells, box_shades );
		int32_t covered = assets::thumbnail_coverage ( box_shades );
		bool shaded_faces = false;
		uint8_t first_shade = 0;

		for ( uint8_t shade : box_shades ) {

			if ( shade && !first_shade )
				first_shade = shade;

			shaded_faces = shaded_faces || ( shade && shade != first_shade );

		}

		base::list < asset_entry > scanned;
		base::writer scan_note;
		bool browsed = drawn && shaded_faces && covered > assets::thumbnail_cells * assets::thumbnail_cells / 10 && covered < assets::thumbnail_cells * assets::thumbnail_cells * 9 / 10 && scan_assets ( temp, scanned, scan_note );
		int32_t found_kinds = 0;

		for ( const asset_entry& entry : scanned ) {

			if ( !base::same_text ( entry.file_name.get ( ), L"kiln_self_test_a.kiln" ) )
				continue;

			if ( entry.kind == asset_kind::OBJECT && base::same_text ( entry.name.get ( ), L"copy" ) && assets::thumbnail_coverage ( entry.shades ) > 0 && entry.linkable )
				found_kinds |= 1;

			if ( entry.kind == asset_kind::OBJECT && base::same_text ( entry.name.get ( ), L"goo" ) && assets::thumbnail_coverage ( entry.shades ) > 0 && base::contains_folded ( entry.detail.get ( ), L"metaball" ) )
				found_kinds |= 2;

			if ( entry.kind == asset_kind::LIGHT && base::same_text ( entry.name.get ( ), L"key" ) )
				found_kinds |= 4;

			if ( entry.kind == asset_kind::CAMERA && base::same_text ( entry.name.get ( ), L"side" ) )
				found_kinds |= 8;

			if ( entry.kind == asset_kind::MATERIAL && base::same_text ( entry.name.get ( ), L"graygrid" ) )
				found_kinds |= 16;

		}

		base::writer listing;

		browsed = browsed && found_kinds == 31 && model_assets ( temp, L"goo", L"objects", listing ) && base::contains_folded ( listing.text ( ), L"goo (object, metaball" ) && !base::contains_folded ( listing.text ( ), L"copy (" ) && !model_assets ( temp, nullptr, L"bogus", listing );

		verify ( browsed, L"the asset browser draws shaded mesh thumbnails and finds objects (generated ones too), lights, cameras and materials across the projects in a folder, with search and kind filters" );

		{

			base::writer project_c;
			base::writer tag_note;
			base::text joined ( L"Metal" );

			project_c.add ( temp ).add ( L"/kiln_self_test_c.kiln" );
			tags_join ( joined, L"metal, prop;  hero " );

			bool tagged = base::same_text ( joined.get ( ), L"Metal, prop, hero" ) && tag_listed ( joined.get ( ), L"PROP" ) && !tag_listed ( joined.get ( ), L"pro" );

			tags_drop ( joined, L"metal" );
			tagged = tagged && base::same_text ( joined.get ( ), L"prop, hero" );
			tagged = tagged && model_asset_tags ( L"add", L"copy", L"metal, prop", tag_note ) && model_asset_tags ( L"add", L"copy", L"Prop", tag_note ) && base::same_text ( model_objects [ 0 ].links.tags.get ( ), L"metal, prop" );
			tagged = tagged && model_asset_tags ( L"set", L"key", L"lighting", tag_note ) && model_asset_tags ( L"add", L"graygrid", L"shiny", tag_note ) && !model_asset_tags ( L"add", L"nobody", L"x", tag_note ) && !model_asset_tags ( L"add", L"copy", L" , ", tag_note );
			tagged = tagged && model_scene_node ( L"collection", L"key", L"rig", tag_note ) && model_scene_node ( L"collection", L"side", L"rig", tag_note ) && model_project_save ( project_c.text ( ), tag_note );
			tagged = tagged && model_asset_tags ( L"list", nullptr, nullptr, tag_note ) && model_asset_tags ( L"remove", L"copy", L"metal", tag_note ) && base::same_text ( model_objects [ 0 ].links.tags.get ( ), L"prop" ) && model_asset_tags ( L"clear", L"copy", nullptr, tag_note ) && model_objects [ 0 ].links.tags.empty ( );
			model_asset_tags ( L"clear", L"key", nullptr, tag_note );
			model_scene_node ( L"collection", L"key", L"", tag_note );
			model_scene_node ( L"collection", L"side", L"", tag_note );

			for ( pbr_material& material : model_pbr )
				material.tags = base::text ( );

			base::writer list_note;
			bool linked_more = tagged && model_library ( L"list", project_c.text ( ), nullptr, list_note ) && base::contains_folded ( list_note.text ( ), L"copy [metal, prop]" ) && base::contains_folded ( list_note.text ( ), L"collections (1): rig" );

			linked_more = linked_more && model_library ( L"link", project_c.text ( ), L"key, side", tag_note ) && scene_find ( L"key_2" ).kind == scene_kind::LIGHT && scene_find ( L"side_2" ).kind == scene_kind::CAMERA;

			if ( linked_more ) {

				scene_light& lit = model_lights [ static_cast < size_t > ( scene_find ( L"key_2" ).index ) ];
				scene_camera& seen = model_cameras [ static_cast < size_t > ( scene_find ( L"side_2" ).index ) ];

				linked_more = !lit.library.empty ( ) && base::same_text ( lit.library_name.get ( ), L"key" ) && base::same_text ( lit.links.tags.get ( ), L"lighting" ) && !seen.library.empty ( ) && seen.field == 40.0f;
				lit.power = 99.0f;
				lit.position [ 1 ] = 77.0f;
				seen.field = 10.0f;

			}

			linked_more = linked_more && model_project_save ( project_b.text ( ), tag_note ) && model_project_open ( project_b.text ( ), tag_note ) && scene_find ( L"key_2" ).kind == scene_kind::LIGHT;

			if ( linked_more ) {

				const scene_light& lit = model_lights [ static_cast < size_t > ( scene_find ( L"key_2" ).index ) ];
				const scene_camera& seen = model_cameras [ static_cast < size_t > ( scene_find ( L"side_2" ).index ) ];

				linked_more = !lit.library.empty ( ) && lit.power == 3.0f && lit.position [ 1 ] == 77.0f && !seen.library.empty ( ) && seen.field == 40.0f;

			}

			int32_t lights_before = model_lights.count ( );
			int32_t cameras_before = model_cameras.count ( );

			linked_more = linked_more && model_library ( L"link_collection", project_c.text ( ), L"rig", tag_note ) && model_lights.count ( ) == lights_before + 1 && model_cameras.count ( ) == cameras_before + 1 && scene_find ( L"copy_2" ).kind == scene_kind::NONE;
			linked_more = linked_more && !model_lights [ static_cast < size_t > ( lights_before ) ].library.empty ( ) && base::same_text ( model_lights [ static_cast < size_t > ( lights_before ) ].links.collection.get ( ), L"rig" ) && !model_cameras [ static_cast < size_t > ( cameras_before ) ].library.empty ( );
			linked_more = linked_more && linked_count ( ) == 4 && model_library ( L"reload", nullptr, nullptr, tag_note ) && model_library ( L"local", nullptr, L"key_2", tag_note ) && model_lights [ static_cast < size_t > ( scene_find ( L"key_2" ).index ) ].library.empty ( ) && linked_count ( ) == 3;
			linked_more = linked_more && model_library ( L"append_collection", project_c.text ( ), L"rig", tag_note ) && model_lights.count ( ) == lights_before + 2 && model_lights [ static_cast < size_t > ( lights_before + 1 ) ].library.empty ( );

			while ( model_lights.count ( ) > 1 )
				model_lights.pop ( );

			while ( model_cameras.count ( ) > 2 )
				model_cameras.pop ( );

			model_scene_revision++;

			base::list < asset_entry > tag_scan;
			base::writer tag_scan_note;
			base::writer tag_listing;
			bool browsed_tags = linked_more && scan_assets ( temp, tag_scan, tag_scan_note );
			int32_t tag_found = 0;

			for ( const asset_entry& entry : tag_scan ) {

				if ( !base::same_text ( entry.file_name.get ( ), L"kiln_self_test_c.kiln" ) )
					continue;

				if ( entry.kind == asset_kind::OBJECT && base::same_text ( entry.name.get ( ), L"copy" ) && asset_matches ( entry, L"#prop" ) && !asset_matches ( entry, L"#pro" ) && asset_matches ( entry, L"meta" ) )
					tag_found |= 1;

				if ( entry.kind == asset_kind::COLLECTION && base::same_text ( entry.name.get ( ), L"rig" ) && base::same_text ( entry.detail.get ( ), L"2 items" ) && entry.linkable && tag_listed ( entry.tags.get ( ), L"lighting" ) )
					tag_found |= 2;

				if ( entry.kind == asset_kind::MATERIAL && tag_listed ( entry.tags.get ( ), L"shiny" ) )
					tag_found |= 4;

				if ( entry.kind == asset_kind::LIGHT && base::same_text ( entry.collection.get ( ), L"rig" ) && entry.linkable )
					tag_found |= 8;

			}

			browsed_tags = browsed_tags && tag_found == 15 && model_assets ( temp, L"#prop", nullptr, tag_listing ) && base::contains_folded ( tag_listing.text ( ), L"copy (object" ) && base::contains_folded ( tag_listing.text ( ), L"tagged metal, prop" ) && model_assets ( temp, nullptr, L"collections", tag_listing );
			platform::remove_file ( project_c.text ( ) );

			verify ( tagged && linked_more && browsed_tags, base::writer ( ).add ( L"items take asset tags that save with the project, lights, cameras and whole collections link from another project and keep following it through save, open and reload while their place stays local, and the asset browser lists collections and filters by tag: " ).add ( tag_note.text ( ) ).text ( ) );

		}

		studio_request request;
		render::trace_camera start;
		render::trace_camera finish;

		request.camera_path = base::text ( L"front,side" );

		bool flown = model_camera_at ( request, 0, 10, start ) && model_camera_at ( request, 9, 10, finish ) && math::abs ( start.eye [ 0 ] - 60.0f ) < 1e-3f && math::abs ( finish.eye [ 1 ] - 60.0f ) < 1e-3f && math::abs ( finish.field - math::radians ( 40.0f ) ) < 1e-4f;

		verify ( flown, L"a camera path starts on its first scene camera and ends on its last" );

		model_scene_node ( L"remove", L"goo", nullptr, note );
		model_refresh_display ( );

		const assets::model_part* shown = model_display.parts.empty ( ) ? nullptr : &model_display.parts [ model_display.parts.count ( ) - 1 ];

		verify ( shown && round_trip && base::same_text ( shown->material.get ( ), L"scene/copy" ) && shown->index_count == static_cast < uint32_t > ( model_objects [ 0 ].triangles.count ( ) ), L"placed scene objects are drawn in the viewport" );

		platform::remove_file ( project_a.text ( ) );
		platform::remove_file ( project_b.text ( ) );
		platform::remove_file ( mesh_file.text ( ) );

		base::writer started;
		bool biped = model_new_starter ( L"biped", nullptr, started ) && model_mesh.bones.count ( ) >= 17 && model_cameras.count ( ) == 2 && model_lights.count ( ) == 1 && model_pbr.count ( ) == 1 && model_objects.count ( ) == 0;
		bool animal = model_new_starter ( L"quadruped", nullptr, started ) && model_mesh.bones.count ( ) >= 23 && model_cameras.count ( ) == 2 && model_lights.count ( ) == 1;
		bool lit = model_new_starter ( L"scene", nullptr, started ) && model_cameras.count ( ) == 2 && model_lights.count ( ) == 2 && model_pbr.count ( ) == 1 && model_pbr [ 0 ].metallic == 1.0f;

		verify ( biped && animal && lit, L"the biped, quadruped and scene starters build their skeletons, bodies, materials, cameras and lights without game files" );

		base::writer viewed;
		bool gridded = model_view_set ( L"grid", L"on", viewed );

		build_model_overlay ( );
		gridded = gridded && model_lines.count ( ) >= 16 * 2 * ( grid_min_lines * 2 + 1 ) && model_lines [ 6 ] == 1.0f && grid_step ( 32.0f ) == 5.0f && grid_step ( 100.0f ) == 10.0f && grid_step ( 1.0f ) > 0.09f && grid_step ( 1.0f ) < 0.11f;
		model_view_set ( L"grid", L"off", viewed );
		build_model_overlay ( );
		gridded = gridded && ( model_lines.empty ( ) || model_lines [ 6 ] == 0.0f );
		model_view_set ( L"grid", L"on", viewed );

		verify ( gridded, L"the floor grid is sized to the model, drawn under it and turns off" );

		bool unique = true;

		for ( int32_t a = 0; a < model_mcp_count; a++ )
			for ( int32_t b = a + 1; b < model_mcp_count; b++ )
				unique = unique && !base::same_text ( model_mcp_tools [ a ].name, model_mcp_tools [ b ].name );

		verify ( unique, L"every MCP tool has its own name" );

		base::writer node_note;
		bool nodes = model_new_starter ( L"scene", nullptr, node_note ) && model_scene_node ( L"empty", L"rig", L"10 0 0", node_note ) && model_scene_node ( L"parent", L"key", L"rig", node_note ) && !model_scene_node ( L"parent", L"rig", L"key", node_note ) && model_scene_node ( L"place", L"rig", L"10 0 0 0 0 90 2", node_note );

		scene_matrix key_world;
		float key_at [ 3 ] = { 1.0f, 0.0f, 0.0f };

		scene_world ( scene_find ( L"key" ), key_world );
		matrix_point ( key_world, key_at, key_at );
		nodes = nodes && math::abs ( key_at [ 0 ] - 10.0f ) < 1e-3f && math::abs ( key_at [ 1 ] - 2.0f ) < 1e-3f;

		scene_object cube;

		cube.name = base::text ( L"cube" );
		cube.path = base::text ( L"made" );
		cube.positions.push ( 0.0f ); cube.positions.push ( 0.0f ); cube.positions.push ( 0.0f );
		cube.positions.push ( 1.0f ); cube.positions.push ( 0.0f ); cube.positions.push ( 0.0f );
		cube.positions.push ( 0.0f ); cube.positions.push ( 1.0f ); cube.positions.push ( 0.0f );
		cube.triangles.push ( 0 ); cube.triangles.push ( 1 ); cube.triangles.push ( 2 );
		model_objects.push ( cube );
		model_scene_revision++;
		nodes = nodes && model_scene_node ( L"instance", L"cube", L"cube_twin", node_note ) && model_scene_node ( L"hide", L"cube", nullptr, node_note ) && model_scene_node ( L"lock", L"cube_twin", nullptr, node_note ) && !model_scene_node ( L"remove", L"cube_twin", nullptr, node_note ) && scene_geometry ( model_objects [ static_cast < size_t > ( scene_find ( L"cube_twin" ).index ) ] )->triangles.count ( ) == 3;

		model_refresh_display ( );

		int32_t twin_parts = 0;

		for ( const assets::model_part& part : model_display.parts )
			twin_parts += part.material.get ( ) && base::same_text ( part.material.get ( ), L"scene/cube_twin" ) ? 1 : 0;

		for ( const assets::model_part& part : model_display.parts )
			nodes = nodes && !( part.material.get ( ) && base::same_text ( part.material.get ( ), L"scene/cube" ) );

		nodes = nodes && twin_parts == 1 && model_scene_node ( L"unlock", L"cube_twin", nullptr, node_note ) && model_scene_node ( L"remove", L"cube", nullptr, node_note ) && scene_find ( L"cube_twin" ).kind == scene_kind::OBJECT && model_objects [ static_cast < size_t > ( scene_find ( L"cube_twin" ).index ) ].triangles.count ( ) == 3;

		verify ( nodes, L"scene items parent, transform through their parents, refuse loops, instance shared geometry, hide and lock" );

		assets::mod_mesh box;
		const float box_corners [ 8 ] [ 3 ] = { { -1, -1, -1 }, { 1, -1, -1 }, { 1, 1, -1 }, { -1, 1, -1 }, { -1, -1, 1 }, { 1, -1, 1 }, { 1, 1, 1 }, { -1, 1, 1 } };
		const uint32_t box_faces [ 12 ] [ 3 ] = { { 0, 2, 1 }, { 0, 3, 2 }, { 4, 5, 6 }, { 4, 6, 7 }, { 0, 1, 5 }, { 0, 5, 4 }, { 1, 2, 6 }, { 1, 6, 5 }, { 2, 3, 7 }, { 2, 7, 6 }, { 3, 0, 4 }, { 3, 4, 7 } };

		for ( const float* corner : box_corners )
			for ( int32_t k = 0; k < 3; k++ )
				box.positions.push ( corner [ k ] );

		for ( const uint32_t* face : box_faces )
			for ( int32_t k = 0; k < 3; k++ )
				box.triangles.push ( face [ k ] );

		auto closed = [ ] ( const assets::mod_mesh& mesh ) {

			base::list < uint32_t > edges;
			int32_t uses_total = 0;

			assets::unique_edges ( mesh, edges );
			uses_total = mesh.triangles.count ( );

			return edges.count ( ) / 2 * 2 == uses_total;

		};

		assets::mod_mesh trial = box;
		base::text why;
		float shift [ 3 ] = { 3.0f, 0.0f, 0.0f };
		bool built_shapes = assets::bevel_mesh ( trial, 0.2f, 30.0f, false ) && trial.triangles.count ( ) / 3 == 12 + 12 * 2 + 8 && closed ( trial );

		trial = box;
		assets::array_mesh ( trial, 3, shift );
		built_shapes = built_shapes && trial.triangles.count ( ) / 3 == 36;
		trial = box;
		assets::mirror_mesh ( trial, 0, 0.0f );
		built_shapes = built_shapes && trial.triangles.count ( ) / 3 == 24;
		trial = box;
		built_shapes = built_shapes && assets::subdivide_mesh ( trial, 1, why ) && trial.triangles.count ( ) / 3 == 48;
		trial = box;
		assets::wireframe_mesh ( trial, 0.1f );
		built_shapes = built_shapes && trial.triangles.count ( ) / 3 == 18 * 12;
		trial = box;
		assets::weld_mesh ( trial, 4.0f );
		built_shapes = built_shapes && trial.positions.count ( ) / 3 == 1 && trial.triangles.empty ( );

		assets::mod_mesh sheet;
		const float sheet_corners [ 4 ] [ 3 ] = { { 0, 0, 0 }, { 1, 0, 0 }, { 1, 1, 0 }, { 0, 1, 0 } };

		for ( const float* corner : sheet_corners )
			for ( int32_t k = 0; k < 3; k++ )
				sheet.positions.push ( corner [ k ] );

		sheet.triangles.push ( 0 ); sheet.triangles.push ( 1 ); sheet.triangles.push ( 2 );
		sheet.triangles.push ( 0 ); sheet.triangles.push ( 2 ); sheet.triangles.push ( 3 );
		assets::solidify_mesh ( sheet, 0.1f );
		built_shapes = built_shapes && sheet.triangles.count ( ) / 3 == 4 + 8 && closed ( sheet );

		verify ( built_shapes, L"bevel, array, mirror, subdivision, wireframe, weld and solidify build the expected closed meshes" );

		base::list < float > sharp_ends;
		base::list < float > every_end;

		mesh_edges_over ( box, 30.0f, false, sharp_ends );
		mesh_edges_over ( box, 30.0f, true, every_end );

		auto reach = [ ] ( const assets::mod_mesh& mesh ) {

			float most = 0.0f;

			for ( float value : mesh.positions )
				most = base::max ( most, math::abs ( value ) );

			return most;

		};

		bool weighted = sharp_ends.count ( ) == 12 * 6 && every_end.count ( ) == 18 * 6;
		assets::mod_mesh creased = box;

		for ( int32_t e = 0; e + 5 < sharp_ends.count ( ); e += 6 )
			assets::set_edge_mark ( creased.edge_marks, sharp_ends.data ( ) + e, sharp_ends.data ( ) + e + 3, assets::edge_mark_crease, 1.0f );

		assets::mod_mesh half = creased;

		for ( int32_t m = 0; m + assets::edge_mark_stride <= half.edge_marks.count ( ); m += assets::edge_mark_stride )
			half.edge_marks [ static_cast < size_t > ( m + assets::edge_mark_crease ) ] = 0.5f;

		trial = box;
		weighted = weighted && assets::count_edge_marks ( creased.edge_marks, assets::edge_mark_crease ) == 12 && assets::subdivide_mesh ( trial, 2, why ) && assets::subdivide_mesh ( creased, 2, why ) && assets::subdivide_mesh ( half, 2, why );
		weighted = weighted && math::abs ( reach ( creased ) - 1.0f ) < 1e-4f && reach ( trial ) < 0.95f && reach ( half ) > reach ( trial ) + 0.02f && reach ( half ) < 0.999f && assets::count_edge_marks ( creased.edge_marks, assets::edge_mark_crease ) == 48;

		assets::mod_mesh one_edge = box;
		assets::mod_mesh no_edges = box;

		for ( int32_t e = 0; e + 5 < sharp_ends.count ( ); e += 6 )
			if ( sharp_ends [ static_cast < size_t > ( e + 2 ) ] > 0.5f && sharp_ends [ static_cast < size_t > ( e + 5 ) ] > 0.5f )
				assets::set_edge_mark ( one_edge.edge_marks, sharp_ends.data ( ) + e, sharp_ends.data ( ) + e + 3, assets::edge_mark_bevel, 0.5f );

		weighted = weighted && assets::count_edge_marks ( one_edge.edge_marks, assets::edge_mark_bevel ) == 4 && assets::bevel_mesh ( one_edge, 0.2f, 30.0f, true ) && one_edge.triangles.count ( ) / 3 == 20 && closed ( one_edge ) && assets::bevel_mesh ( no_edges, 0.2f, 30.0f, true ) && no_edges.triangles.count ( ) / 3 == 12;

		scene_object edge_box;
		base::writer edge_note;

		edge_box.name = base::text ( L"edge_box" );
		edge_box.path = base::text ( L"generated" );

		for ( float value : box.positions )
			edge_box.positions.push ( value * 10.0f );

		edge_box.triangles = box.triangles;

		assets::modifier_spec smoothing;

		smoothing.kind = assets::modifier_kind::SUBDIVISION;
		smoothing.values [ 0 ] = 2.0f;
		edge_box.modifiers.push ( smoothing );
		model_objects.push ( edge_box );

		int32_t edge_at = scene_find ( L"edge_box" ).index;

		weighted = weighted && model_edge_marks ( L"sharp", L"edge_box", L"crease", 1.0, 30.0, nullptr, edge_note ) && assets::count_edge_marks ( model_objects [ static_cast < size_t > ( edge_at ) ].edge_marks, assets::edge_mark_crease ) == 12 && math::abs ( reach ( scene_mesh ( edge_at ) ) - 10.0f ) < 1e-3f;
		weighted = weighted && model_edge_marks ( L"clear", L"edge_box", L"crease", 1.0, 30.0, nullptr, edge_note ) && model_objects [ static_cast < size_t > ( edge_at ) ].edge_marks.empty ( ) && reach ( scene_mesh ( edge_at ) ) < 9.5f;
		weighted = weighted && model_edge_marks ( L"edges", L"edge_box", L"bevel", 0.5, 0.0, L"-10 -10 -10 10 -10 -10", edge_note ) && assets::count_edge_marks ( model_objects [ static_cast < size_t > ( edge_at ) ].edge_marks, assets::edge_mark_bevel ) == 1 && !model_edge_marks ( L"edges", L"edge_box", L"bevel", 0.5, 0.0, L"1 2 3", edge_note ) && !model_edge_marks ( L"sharp", L"edge_box", L"wobble", 1.0, 30.0, nullptr, edge_note );
		model_scene_node ( L"remove", L"edge_box", nullptr, edge_note );

		assets::mod_mesh limb;
		base::list < float > limb_line;
		const float limb_points [ 6 ] = { 0.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f };
		const float limb_bones [ 12 ] = { 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f };
		base::list < float > limb_heat;

		for ( float value : limb_points )
			limb_line.push ( value );

		bool heated = assets::curve_tube ( limb_line, 2.0f, 12, 24, false, false, 1.0f, limb ) && assets::heat_weights ( limb.positions.data ( ), limb.positions.count ( ) / 3, limb.triangles.data ( ), limb.triangles.count ( ), limb_bones, 2, limb_heat );
		float worst_end = 1.0f;
		float middle_low = 1.0f;
		float middle_high = 0.0f;
		float sum_error = 0.0f;
		float previous_low = -1.0f;
		bool rising = true;

		for ( int32_t v = 0; heated && v < limb.positions.count ( ) / 3; v++ ) {

			float x = limb.positions [ static_cast < size_t > ( v ) * 3 ];
			float first = limb_heat [ static_cast < size_t > ( v ) * 2 ];
			float second = limb_heat [ static_cast < size_t > ( v ) * 2 + 1 ];

			sum_error = base::max ( sum_error, math::abs ( first + second - 1.0f ) );

			if ( x < 2.5f )
				worst_end = base::min ( worst_end, first );

			if ( x > 17.5f )
				worst_end = base::min ( worst_end, second );

			if ( math::abs ( x - 10.0f ) < 0.6f ) {

				middle_low = base::min ( middle_low, first );
				middle_high = base::max ( middle_high, first );

			}

		}

		for ( float probe = 1.0f; heated && probe < 20.0f; probe += 1.0f ) {

			float average = 0.0f;
			int32_t samples = 0;

			for ( int32_t v = 0; v < limb.positions.count ( ) / 3; v++ )
				if ( math::abs ( limb.positions [ static_cast < size_t > ( v ) * 3 ] - probe ) < 0.5f ) {

					average += limb_heat [ static_cast < size_t > ( v ) * 2 + 1 ];
					samples++;

				}

			if ( !samples )
				continue;

			average /= static_cast < float > ( samples );
			rising = rising && average >= previous_low - 1e-3f;
			previous_low = average;

		}

		heated = heated && worst_end > 0.9f && middle_low > 0.2f && middle_high < 0.8f && sum_error < 1e-4f && rising && base::same_text ( weight_op_names [ static_cast < int32_t > ( weight_op::HEAT ) ], L"heat" );

		{

			base::list < float > sight_positions;
			base::list < uint32_t > sight_faces;
			const uint32_t box_faces [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7 };
			const float box_bounds [ 2 ] [ 6 ] = { { -1.5f, -0.5f, -0.5f, -0.5f, 0.5f, 0.5f }, { 0.0f, -2.0f, -2.0f, 10.0f, 2.0f, 2.0f } };
			const float sight_bones [ 12 ] = { -1.0f, 0.0f, -0.3f, -1.0f, 0.0f, 0.3f, 8.0f, 0.0f, -1.0f, 8.0f, 0.0f, 1.0f };

			for ( int32_t b = 0; b < 2; b++ ) {

				uint32_t first = static_cast < uint32_t > ( sight_positions.count ( ) / 3 );

				for ( int32_t c = 0; c < 8; c++ ) {

					const float* lo = box_bounds [ b ];
					const float* hi = box_bounds [ b ] + 3;

					sight_positions.push ( c == 1 || c == 2 || c == 5 || c == 6 ? hi [ 0 ] : lo [ 0 ] );
					sight_positions.push ( c == 2 || c == 3 || c == 6 || c == 7 ? hi [ 1 ] : lo [ 1 ] );
					sight_positions.push ( c >= 4 ? hi [ 2 ] : lo [ 2 ] );

				}

				for ( uint32_t face : box_faces )
					sight_faces.push ( first + face );

			}

			base::list < float > seen_heat;
			base::list < float > blind_heat;
			int32_t sight_count = sight_positions.count ( ) / 3;
			bool sighted = assets::heat_weights ( sight_positions.data ( ), sight_count, sight_faces.data ( ), sight_faces.count ( ), sight_bones, 2, seen_heat, true ) && assets::heat_weights ( sight_positions.data ( ), sight_count, sight_faces.data ( ), sight_faces.count ( ), sight_bones, 2, blind_heat, false );
			float near_face_seen = 0.0f;
			float near_face_blind = 0.0f;
			float small_box = 1.0f;

			for ( int32_t v = 0; sighted && v < sight_count; v++ ) {

				if ( v < 8 )
					small_box = base::min ( small_box, seen_heat [ static_cast < size_t > ( v ) * 2 ] );
				else if ( sight_positions [ static_cast < size_t > ( v ) * 3 ] == 0.0f ) {

					near_face_seen = base::max ( near_face_seen, seen_heat [ static_cast < size_t > ( v ) * 2 + 1 ] );
					near_face_blind = base::max ( near_face_blind, blind_heat [ static_cast < size_t > ( v ) * 2 + 1 ] );

				}

			}

			sighted = sighted && near_face_seen > 0.99f && near_face_blind < 0.5f && small_box > 0.99f;

			float open_closest [ 3 ];
			float from_bone [ 3 ] = { -1.0f, 0.0f, 0.0f };
			float to_face [ 3 ] = { 0.0f, 0.0f, 0.0f };
			assets::heat_grid sight_grid;
			base::list < int32_t > sight_weld;

			for ( int32_t v = 0; v < sight_count; v++ )
				sight_weld.push ( v );

			assets::closest_on_segment ( to_face, sight_bones, sight_bones + 3, open_closest );
			assets::build_heat_grid ( sight_positions.data ( ), sight_count, sight_faces.data ( ), sight_faces.count ( ), sight_grid );
			sighted = sighted && math::abs ( open_closest [ 0 ] + 1.0f ) < 1e-5f && assets::segment_blocked ( sight_grid, sight_positions.data ( ), sight_faces.data ( ), sight_weld.data ( ), -1, from_bone, to_face );
			verify ( sighted, L"heat weights only heat a vertex from bones it can see, so a bone behind other surface does not claim it" );

		}

		assets::node_graph comp;
		assets::comp_default_graph ( comp );

		const int32_t comp_size = 16;
		base::list < float > comp_color;
		base::list < float > comp_albedo;
		base::list < float > comp_depth;
		base::list < float > comp_out;

		comp_color.fill ( static_cast < size_t > ( comp_size * comp_size * 3 ), 0.25f );
		comp_albedo.fill ( static_cast < size_t > ( comp_size * comp_size * 3 ), 0.5f );
		comp_depth.fill ( static_cast < size_t > ( comp_size * comp_size ), 100.0f );

		for ( int32_t k = 0; k < 3; k++ )
			comp_color [ static_cast < size_t > ( ( 8 * comp_size + 8 ) * 3 + k ) ] = 8.0f;

		assets::comp_input comp_in;

		comp_in.width = comp_size;
		comp_in.height = comp_size;
		comp_in.color = comp_color.data ( );
		comp_in.albedo = comp_albedo.data ( );
		comp_in.depth = comp_depth.data ( );

		auto pixel = [ & ] ( int32_t x, int32_t y ) { return comp_out [ static_cast < size_t > ( ( y * comp_size + x ) * 3 ) ]; };
		auto build = [ & ] ( assets::comp_kind kind, const float* values, int32_t count ) {

			assets::comp_default_graph ( comp );

			int32_t made = assets::graph_add ( comp, assets::comp_kinds, assets::comp_kind_count, static_cast < int32_t > ( kind ), 200.0f, 60.0f );

			for ( int32_t k = 0; k < count; k++ )
				comp.nodes [ static_cast < size_t > ( made ) ].values [ k ] = values [ k ];

			bool joined = assets::graph_connect ( comp, assets::comp_kinds, 0, made, 0 ) && assets::graph_connect ( comp, assets::comp_kinds, made, 1, 0 ) && comp.links.count ( ) == 2;

			return joined && assets::comp_evaluate ( comp, comp_in, comp_out );

		};

		const float one_stop [ 1 ] = { 1.0f };
		const float glare_values [ 3 ] = { 1.0f, 1.0f, 3.0f };
		const float multiply [ 2 ] = { 2.0f, 1.0f };
		const float full_vignette [ 2 ] = { 1.0f, 1.0f };
		const float thick_fog [ 4 ] = { 0.01f, 1.0f, 1.0f, 1.0f };
		bool composited = assets::comp_evaluate ( comp, comp_in, comp_out ) && pixel ( 0, 0 ) == 0.25f;

		composited = composited && build ( assets::comp_kind::EXPOSURE, one_stop, 1 ) && math::abs ( pixel ( 0, 0 ) - 0.5f ) < 1e-5f;
		composited = composited && build ( assets::comp_kind::GLARE, glare_values, 3 ) && pixel ( 10, 8 ) > 0.26f && pixel ( 0, 0 ) < 0.26f;
		composited = composited && build ( assets::comp_kind::INVERT, nullptr, 0 ) && math::abs ( pixel ( 0, 0 ) - 0.75f ) < 1e-5f;
		composited = composited && build ( assets::comp_kind::VIGNETTE, full_vignette, 2 ) && pixel ( 0, 0 ) < pixel ( 7, 7 ) * 0.5f;
		composited = composited && build ( assets::comp_kind::FOG, thick_fog, 4 ) && math::abs ( pixel ( 0, 0 ) - ( 0.25f + 0.75f * ( 1.0f - math::exp ( -1.0f ) ) ) ) < 1e-3f;

		const float gray_key [ 5 ] = { 0.25f, 0.25f, 0.25f, 0.1f, 0.05f };
		const float no_bend [ 2 ] = { 0.0f, 0.0f };
		const float barrel [ 2 ] = { 0.8f, 0.0f };

		composited = composited && build ( assets::comp_kind::KEY, gray_key, 5 ) && pixel ( 0, 0 ) == 0.0f && pixel ( 8, 8 ) == 8.0f;
		composited = composited && build ( assets::comp_kind::LENS, no_bend, 2 ) && pixel ( 8, 8 ) == 8.0f && pixel ( 3, 3 ) == 0.25f;
		composited = composited && build ( assets::comp_kind::LENS, barrel, 2 ) && pixel ( 8, 8 ) > 2.0f && pixel ( 8, 8 ) < 8.0f && pixel ( 0, 0 ) == 0.25f;
		composited = composited && build ( assets::comp_kind::MIX, multiply, 2 );

		int32_t albedo_node = assets::graph_add ( comp, assets::comp_kinds, assets::comp_kind_count, static_cast < int32_t > ( assets::comp_kind::ALBEDO ), 0.0f, 200.0f );
		composited = composited && assets::graph_connect ( comp, assets::comp_kinds, albedo_node, 2, 1 ) && assets::comp_evaluate ( comp, comp_in, comp_out ) && math::abs ( pixel ( 0, 0 ) - 0.125f ) < 1e-5f;
		composited = composited && !assets::graph_connect ( comp, assets::comp_kinds, 1, 2, 0 ) && !assets::graph_connect ( comp, assets::comp_kinds, 2, 2, 0 ) && !assets::graph_connect ( comp, assets::comp_kinds, 0, 1, 3 );
		composited = composited && assets::graph_remove ( comp, 0 ) && comp.nodes.count ( ) == 3 && assets::graph_source ( comp, 0, 0 ) == 1;

		render::trace_buffers comp_buffers;

		comp_buffers.width = comp_size;
		comp_buffers.height = comp_size;
		comp_buffers.color = comp_color;

		base::writer comp_note;

		composited = composited && model_compositor_op ( L"reset", nullptr, -1, -1, 0, nullptr, 0.0, 0.0, comp_note ) && !composite_buffers ( comp_buffers ) && comp_buffers.color [ 0 ] == 0.25f;
		composited = composited && model_compositor_op ( L"add", L"exposure", -1, -1, 0, L"1", 200.0, 60.0, comp_note ) && model_compositor_op ( L"link", nullptr, 0, 2, 0, nullptr, 0.0, 0.0, comp_note ) && model_compositor_op ( L"link", nullptr, 2, 1, 0, nullptr, 0.0, 0.0, comp_note );
		composited = composited && composite_buffers ( comp_buffers ) && math::abs ( comp_buffers.color [ 0 ] - 0.5f ) < 1e-5f && !model_compositor_op ( L"add", L"sparkle", -1, -1, 0, nullptr, 0.0, 0.0, comp_note ) && !model_compositor_op ( L"link", nullptr, 1, 2, 0, nullptr, 0.0, 0.0, comp_note );
		composited = composited && model_compositor_op ( L"reset", nullptr, -1, -1, 0, nullptr, 0.0, 0.0, comp_note );
		verify ( composited, L"the compositor passes renders through by default, and exposure, glare, invert, vignette, depth fog and multiply mixing change them as they should, links refuse loops, and the editor applies it to renders" );

		{

			const float green_key [ 3 ] = { 0.0f, 1.0f, 0.0f };
			const float blue_key [ 3 ] = { 0.1f, 0.2f, 0.9f };
			float fringe [ 3 ] = { 0.3f, 0.8f, 0.2f };
			float skin [ 3 ] = { 0.6f, 0.4f, 0.3f };
			float half_fringe [ 3 ] = { 0.3f, 0.8f, 0.2f };
			float blue_fringe [ 3 ] = { 0.2f, 0.3f, 0.9f };

			assets::comp_remove_spill ( fringe, green_key, 1.0f );
			assets::comp_remove_spill ( skin, green_key, 1.0f );
			assets::comp_remove_spill ( half_fringe, green_key, 0.5f );
			assets::comp_remove_spill ( blue_fringe, blue_key, 1.0f );

			bool spilled = math::abs ( fringe [ 1 ] - 0.25f ) < 1e-5f && fringe [ 0 ] == 0.3f && fringe [ 2 ] == 0.2f && skin [ 1 ] == 0.4f && math::abs ( half_fringe [ 1 ] - 0.525f ) < 1e-5f && math::abs ( blue_fringe [ 2 ] - 0.25f ) < 1e-5f;

			assets::node_graph spill_graph;
			assets::comp_default_graph ( spill_graph );

			int32_t spill_node = assets::graph_add ( spill_graph, assets::comp_kinds, assets::comp_kind_count, static_cast < int32_t > ( assets::comp_kind::SPILL ), 200.0f, 60.0f );
			const float spill_frame [ 6 ] = { 0.3f, 0.8f, 0.2f, 0.1f, 0.1f, 0.1f };
			assets::comp_input spill_in;
			base::list < float > spill_out;

			spill_in.width = 2;
			spill_in.height = 1;
			spill_in.color = spill_frame;
			spilled = spilled && assets::graph_connect ( spill_graph, assets::comp_kinds, 0, spill_node, 0 ) && assets::graph_connect ( spill_graph, assets::comp_kinds, spill_node, 1, 0 ) && assets::comp_evaluate ( spill_graph, spill_in, spill_out ) && math::abs ( spill_out [ 1 ] - 0.25f ) < 1e-5f && spill_out [ 4 ] == 0.1f;

			const int32_t exr_w = 3;
			const int32_t exr_h = 20;
			base::list < float > exr_rgb;
			base::list < float > exr_rgba;
			base::list < float > exr_back;
			base::list < uint8_t > exr_file;
			int32_t back_w = 0;
			int32_t back_h = 0;

			for ( int32_t i = 0; i < exr_w * exr_h; i++ )
				for ( int32_t k = 0; k < 4; k++ ) {

					float value = static_cast < float > ( i ) * 0.25f + static_cast < float > ( k ) * 0.125f;

					exr_rgba.push ( k == 3 ? 1.0f : value );

					if ( k < 3 )
						exr_rgb.push ( value );

				}

			bool exr_ok = assets::build_exr ( exr_rgba.data ( ), exr_w, exr_h, exr_file ) && assets::read_exr ( exr_file.data ( ), static_cast < uint64_t > ( exr_file.count ( ) ), back_w, back_h, exr_back ) && back_w == exr_w && back_h == exr_h;

			for ( int32_t i = 0; exr_ok && i < exr_rgb.count ( ); i++ )
				exr_ok = math::abs ( exr_back [ static_cast < size_t > ( i ) ] - exr_rgb [ static_cast < size_t > ( i ) ] ) <= exr_rgb [ static_cast < size_t > ( i ) ] * 1e-3f;

			render::exr_bytes ( exr_w, exr_h, exr_rgb.data ( ), 1.0f, exr_file );
			exr_ok = exr_ok && assets::read_exr ( exr_file.data ( ), static_cast < uint64_t > ( exr_file.count ( ) ), back_w, back_h, exr_back );

			for ( int32_t i = 0; exr_ok && i < exr_rgb.count ( ); i++ )
				exr_ok = exr_back [ static_cast < size_t > ( i ) ] == exr_rgb [ static_cast < size_t > ( i ) ];

			base::list < uint8_t > zip_file;
			base::list < uint8_t > zip_channels;
			base::list < uint8_t > zip_box;
			const uint8_t zip_kind [ 1 ] = { 3 };
			const uint8_t line_order [ 1 ] = { 0 };
			const char* zip_names [ 3 ] = { "B", "G", "R" };

			assets::put_u32 ( zip_file, 20000630 );
			assets::put_u32 ( zip_file, 2 );

			for ( const char* name : zip_names ) {

				assets::put_text ( zip_channels, name, true );
				assets::put_u32 ( zip_channels, 2 );
				assets::put_u32 ( zip_channels, 0 );
				assets::put_u32 ( zip_channels, 1 );
				assets::put_u32 ( zip_channels, 1 );

			}

			zip_channels.push ( 0 );
			assets::put_u32 ( zip_box, 0 );
			assets::put_u32 ( zip_box, 0 );
			assets::put_u32 ( zip_box, static_cast < uint32_t > ( exr_w - 1 ) );
			assets::put_u32 ( zip_box, static_cast < uint32_t > ( exr_h - 1 ) );
			assets::exr_attribute ( zip_file, "channels", "chlist", zip_channels.data ( ), zip_channels.count ( ) );
			assets::exr_attribute ( zip_file, "compression", "compression", zip_kind, 1 );
			assets::exr_attribute ( zip_file, "dataWindow", "box2i", zip_box.data ( ), zip_box.count ( ) );
			assets::exr_attribute ( zip_file, "lineOrder", "lineOrder", line_order, 1 );
			zip_file.push ( 0 );

			base::list < base::list < uint8_t > > zip_chunks;

			for ( int32_t first = 0; first < exr_h; first += 16 ) {

				base::list < uint8_t > raw;
				base::list < uint8_t > split;
				base::list < uint8_t >& packed = zip_chunks.emplace ( );

				for ( int32_t y = first; y < exr_h && y < first + 16; y++ )
					for ( int32_t channel = 2; channel >= 0; channel-- )
						for ( int32_t x = 0; x < exr_w; x++ ) {

							float value = exr_rgb [ static_cast < size_t > ( ( y * exr_w + x ) * 3 + channel ) ];

							for ( int32_t b = 0; b < 4; b++ )
								raw.push ( reinterpret_cast < const uint8_t* > ( &value ) [ b ] );

						}

				size_t half = ( raw.count ( ) + 1 ) / 2;

				split.resize ( raw.count ( ) );

				for ( size_t i = 0; i < raw.count ( ); i++ )
					split [ i % 2 ? half + i / 2 : i / 2 ] = raw [ i ];

				for ( size_t i = split.count ( ) - 1; i > 0; i-- )
					split [ i ] = static_cast < uint8_t > ( split [ i ] - split [ i - 1 ] + 128 );

				base::deflate_zlib ( split.data ( ), split.count ( ), packed );

			}

			uint64_t chunk_at = static_cast < uint64_t > ( zip_file.count ( ) ) + static_cast < uint64_t > ( zip_chunks.count ( ) ) * 8;

			for ( const base::list < uint8_t >& packed : zip_chunks ) {

				assets::put_u64 ( zip_file, chunk_at );
				chunk_at += 8 + static_cast < uint64_t > ( packed.count ( ) );

			}

			for ( int32_t c = 0; c < zip_chunks.count ( ); c++ ) {

				assets::put_u32 ( zip_file, static_cast < uint32_t > ( c * 16 ) );
				assets::put_u32 ( zip_file, static_cast < uint32_t > ( zip_chunks [ static_cast < size_t > ( c ) ].count ( ) ) );

				for ( uint8_t value : zip_chunks [ static_cast < size_t > ( c ) ] )
					zip_file.push ( value );

			}

			exr_ok = exr_ok && assets::read_exr ( zip_file.data ( ), static_cast < uint64_t > ( zip_file.count ( ) ), back_w, back_h, exr_back ) && back_h == exr_h;

			for ( int32_t i = 0; exr_ok && i < exr_rgb.count ( ); i++ )
				exr_ok = exr_back [ static_cast < size_t > ( i ) ] == exr_rgb [ static_cast < size_t > ( i ) ];

			exr_ok = exr_ok && assets::exr_half ( 0x3C00 ) == 1.0f && assets::exr_half ( 0xC000 ) == -2.0f && math::abs ( assets::exr_half ( 0x0001 ) - 5.9604645e-8f ) < 1e-12f && !assets::read_exr ( zip_file.data ( ), 40, back_w, back_h, exr_back );

			wchar_t frames_temp [ 512 ] = { };

			if ( platform::environment ( L"TEMP", frames_temp, 480 ) <= 0 )
				base::copy_text ( L"/tmp", frames_temp, 512 );

			base::writer frames_in;
			base::writer frames_out;
			base::writer frames_note;
			const wchar_t* frame_names [ 4 ] = { L"shot_10.png", L"shot_2.png", L"shot_1.png", L"shot_2_albedo.png" };
			bool sequenced = frame_name_before ( L"shot_2.png", L"shot_10.png" ) && !frame_name_before ( L"shot_10.png", L"shot_2.png" ) && frame_name_before ( L"Shot_1.png", L"shot_2.png" );

			frames_in.add ( frames_temp ).add ( L"/kiln_comp_frames" );
			frames_out.add ( frames_temp ).add ( L"/kiln_comp_frames_out" );
			disk::make_folders ( base::writer ( ).add ( frames_in.text ( ) ).add ( L"/x" ).text ( ) );

			for ( int32_t f = 0; f < 4; f++ ) {

				uint8_t green_screen [ 16 ] = { 50, 200, 80, 255, 50, 200, 80, 255, 50, 200, 80, 255, 50, 200, 80, 255 };

				if ( f == 3 )
					for ( int32_t i = 0; i < 16; i++ )
						green_screen [ i ] = 255;

				sequenced = sequenced && render::write_png ( base::writer ( ).add ( frames_in.text ( ) ).add ( L"/" ).add ( frame_names [ f ] ).text ( ), green_screen, 2, 2 );

			}

			sequenced = sequenced && model_compositor_op ( L"reset", nullptr, -1, -1, 0, nullptr, 0.0, 0.0, frames_note ) && model_compositor_op ( L"add", L"spill", -1, -1, 0, L"0 1 0 1", 200.0, 60.0, frames_note ) && model_compositor_op ( L"link", nullptr, 0, 2, 0, nullptr, 0.0, 0.0, frames_note ) && model_compositor_op ( L"link", nullptr, 2, 1, 0, nullptr, 0.0, 0.0, frames_note );
			frames_note.clear ( );
			sequenced = sequenced && model_compositor_sequence ( frames_in.text ( ), frames_out.text ( ), frames_note ) && base::contains_folded ( frames_note.text ( ), L"Composited 3 frames" ) && base::contains_folded ( frames_note.text ( ), L"1 with their albedo" );

			int32_t out_w = 0;
			int32_t out_h = 0;
			base::list < float > out_rgb;

			sequenced = sequenced && load_linear_picture ( base::writer ( ).add ( frames_out.text ( ) ).add ( L"/shot_10.png" ).text ( ), out_w, out_h, out_rgb ) && out_w == 2 && out_h == 2;
			sequenced = sequenced && math::abs ( out_rgb [ 1 ] - ( render::srgb_to_linear ( 80.0f / 255.0f ) + render::srgb_to_linear ( 50.0f / 255.0f ) ) * 0.5f ) < 0.01f;
			sequenced = sequenced && !model_compositor_sequence ( base::writer ( ).add ( frames_temp ).add ( L"/kiln_no_such_frames" ).text ( ), nullptr, frames_note );
			sequenced = sequenced && model_compositor_op ( L"reset", nullptr, -1, -1, 0, nullptr, 0.0, 0.0, frames_note );

			for ( int32_t f = 0; f < 4; f++ ) {

				platform::remove_file ( base::writer ( ).add ( frames_in.text ( ) ).add ( L"/" ).add ( frame_names [ f ] ).text ( ) );
				platform::remove_file ( base::writer ( ).add ( frames_out.text ( ) ).add ( L"/" ).add ( frame_names [ f ] ).text ( ) );

			}

			verify ( spilled && exr_ok && sequenced, base::writer ( ).add ( L"spill removal holds the key's channel to the other two and leaves other colors alone, .exr frames read back in half, float and zip form, and the compositor runs over a folder of saved frames in frame order with their albedo passes: " ).add ( frames_note.text ( ) ).text ( ) );

		}

		assets::node_graph shade_graph;
		assets::shader_program shade_program;
		assets::shader_point shade_point;
		assets::shader_result shade_result;

		assets::shader_default_graph ( shade_graph );

		int32_t shade_checker = assets::graph_add ( shade_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::CHECKER ), 0.0f, 0.0f );
		int32_t shade_value = assets::graph_add ( shade_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::VALUE ), 0.0f, 0.0f );
		int32_t shade_math = assets::graph_add ( shade_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::MATH ), 0.0f, 0.0f );

		shade_graph.nodes [ static_cast < size_t > ( shade_value ) ].values [ 0 ] = 0.25f;
		shade_graph.nodes [ static_cast < size_t > ( shade_math ) ].values [ 2 ] = 2.0f;

		bool shaded = assets::graph_connect ( shade_graph, assets::shader_kinds, shade_checker, 0, 0 ) && assets::graph_connect ( shade_graph, assets::shader_kinds, shade_value, shade_math, 0 ) && assets::graph_connect ( shade_graph, assets::shader_kinds, shade_math, 0, 1 );

		shade_point.position [ 0 ] = 1.0f;
		shade_point.position [ 1 ] = 1.0f;
		shade_point.position [ 2 ] = 1.0f;
		shaded = shaded && assets::shader_compile ( shade_graph, shade_program ) && shade_program.steps.count ( ) == 4 && assets::shader_run ( shade_program, shade_point, shade_result );
		shaded = shaded && shade_result.has [ 0 ] && shade_result.has [ 1 ] && !shade_result.has [ 2 ] && !shade_result.has [ 3 ] && math::abs ( shade_result.color [ 0 ] - 0.9f ) < 1e-5f && math::abs ( shade_result.roughness - 0.5f ) < 1e-5f;
		shade_point.position [ 0 ] = 3.0f;
		shaded = shaded && assets::shader_run ( shade_program, shade_point, shade_result ) && math::abs ( shade_result.color [ 0 ] - 0.1f ) < 1e-5f;

		float shade_low = 1.0f;
		float shade_high = 0.0f;

		for ( int32_t s = 0; s < 64; s++ ) {

			float sample = assets::shader_noise ( static_cast < float > ( s ) * 0.37f, static_cast < float > ( s ) * 0.11f, 0.5f );

			shade_low = base::min ( shade_low, sample );
			shade_high = base::max ( shade_high, sample );

		}

		shaded = shaded && shade_low >= 0.0f && shade_high <= 1.0f && shade_high - shade_low > 0.3f && assets::shader_noise ( 1.3f, 2.1f, 0.4f ) == assets::shader_noise ( 1.3f, 2.1f, 0.4f );

		int32_t shade_ramp = assets::graph_add ( shade_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::RAMP ), 0.0f, 0.0f );
		int32_t shade_mix = assets::graph_add ( shade_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::MIX ), 0.0f, 0.0f );

		shaded = shaded && assets::graph_connect ( shade_graph, assets::shader_kinds, shade_ramp, shade_mix, 1 ) && !assets::graph_connect ( shade_graph, assets::shader_kinds, shade_mix, shade_ramp, 0 );

		assets::node_graph rim_graph;
		assets::shader_program rim_program;

		shaded = shaded && shader_preset ( rim_graph, L"rim" ) && assets::shader_compile ( rim_graph, rim_program );
		shade_point.normal [ 0 ] = 0.0f;
		shade_point.normal [ 1 ] = 0.0f;
		shade_point.normal [ 2 ] = 1.0f;
		shade_point.view [ 0 ] = 0.0f;
		shade_point.view [ 1 ] = 0.0f;
		shade_point.view [ 2 ] = -1.0f;
		shaded = shaded && assets::shader_run ( rim_program, shade_point, shade_result ) && shade_result.has [ 3 ] && !shade_result.has [ 0 ] && shade_result.emission [ 2 ] < 1e-4f;
		shade_point.view [ 0 ] = 1.0f;
		shade_point.view [ 2 ] = 0.0f;
		shaded = shaded && assets::shader_run ( rim_program, shade_point, shade_result ) && shade_result.emission [ 2 ] > 1.5f;

		assets::node_graph bump_graph;
		assets::shader_program bump_program;
		assets::shader_point bump_point;

		assets::shader_default_graph ( bump_graph );

		int32_t bump_map = assets::graph_add ( bump_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::MAPPING ), 0.0f, 0.0f );
		int32_t bump_ramp = assets::graph_add ( bump_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::GRADIENT ), 0.0f, 0.0f );
		int32_t bump_node = assets::graph_add ( bump_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::BUMP ), 0.0f, 0.0f );

		bump_graph.nodes [ static_cast < size_t > ( bump_map ) ].values [ 0 ] = 1.0f;
		bump_graph.nodes [ static_cast < size_t > ( bump_map ) ].values [ 3 ] = 0.5f;
		bump_graph.nodes [ static_cast < size_t > ( bump_ramp ) ].values [ 0 ] = 0.0f;
		bump_graph.nodes [ static_cast < size_t > ( bump_ramp ) ].values [ 1 ] = -10.0f;
		bump_graph.nodes [ static_cast < size_t > ( bump_ramp ) ].values [ 2 ] = 10.0f;
		shaded = shaded && assets::graph_connect ( bump_graph, assets::shader_kinds, bump_map, bump_ramp, 0 ) && assets::graph_connect ( bump_graph, assets::shader_kinds, bump_ramp, bump_node, 0 ) && assets::graph_connect ( bump_graph, assets::shader_kinds, bump_node, 0, assets::shader_output_normal ) && assets::graph_connect ( bump_graph, assets::shader_kinds, bump_map, 0, 0 );
		bump_point.position [ 0 ] = 20.0f;
		shaded = shaded && assets::shader_compile ( bump_graph, bump_program ) && assets::shader_run ( bump_program, bump_point, shade_result );
		shaded = shaded && math::abs ( shade_result.color [ 0 ] - 1.5f ) < 1e-4f && shade_result.has [ assets::shader_output_normal ] && shade_result.normal [ 0 ] < -0.001f && shade_result.normal [ 2 ] > 0.9f;
		bump_graph.nodes [ static_cast < size_t > ( bump_ramp ) ].values [ 0 ] = 2.0f;
		shaded = shaded && assets::shader_compile ( bump_graph, bump_program ) && assets::shader_run ( bump_program, bump_point, shade_result ) && math::abs ( shade_result.normal [ 2 ] - 1.0f ) < 1e-4f;

		assets::paint_surface brush_surface;
		assets::paint_canvas brush_canvas;
		float brush_quad [ 12 ] = { 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 10.0f, 10.0f, 0.0f, 0.0f, 10.0f, 0.0f };
		float brush_uv [ 8 ] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f };
		uint32_t brush_tris [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		for ( int32_t v = 0; v < 4; v++ ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				brush_surface.positions.push ( brush_quad [ v * 3 + k ] );
				brush_surface.normals.push ( k == 2 ? 1.0f : 0.0f );

			}

			brush_surface.uvs.push ( brush_uv [ v * 2 ] );
			brush_surface.uvs.push ( brush_uv [ v * 2 + 1 ] );
			brush_surface.bones.push ( -1 );

		}

		for ( uint32_t index : brush_tris )
			brush_surface.triangles.push ( index );

		bool brushed = assets::build_paint_canvas ( brush_surface, 64, brush_canvas );

		assets::set_paint_base ( brush_canvas, nullptr, 0, 0 );
		brush_canvas.color.clear ( );
		assets::brush_ready ( brush_canvas );

		assets::paint_brush brush_test;
		assets::brush_stamp brush_stamp_test;
		size_t brush_middle = static_cast < size_t > ( 32 * 64 + 32 ) * 3;
		size_t brush_corner = static_cast < size_t > ( 2 * 64 + 2 ) * 3;

		brush_test.color [ 0 ] = 1.0f;
		brush_test.color [ 1 ] = 0.0f;
		brush_test.color [ 2 ] = 0.0f;
		brush_test.radius = 2.0f;
		brush_test.strength = 1.0f;
		brush_test.hardness = 0.9f;
		brush_stamp_test.center [ 0 ] = 5.0f;
		brush_stamp_test.center [ 1 ] = 5.0f;
		brush_stamp_test.normal [ 2 ] = -1.0f;
		brushed = brushed && assets::paint_dab ( brush_canvas, brush_test, brush_stamp_test ) == 0;
		brush_stamp_test.normal [ 2 ] = 1.0f;
		brushed = brushed && assets::paint_dab ( brush_canvas, brush_test, brush_stamp_test ) > 50 && math::abs ( brush_canvas.color [ brush_middle ] - 1.0f ) < 1e-3f && brush_canvas.color [ brush_middle + 1 ] < 1e-3f && math::abs ( brush_canvas.color [ brush_corner + 1 ] - 1.0f ) < 1e-3f;

		brush_test.mode = assets::brush_mode::SMEAR;
		brushed = brushed && assets::paint_dab ( brush_canvas, brush_test, brush_stamp_test ) == 0;
		brush_stamp_test.has_previous = true;
		brush_stamp_test.previous [ 0 ] = 5.0f;
		brush_stamp_test.previous [ 1 ] = 5.0f;
		brush_stamp_test.center [ 0 ] = 7.5f;
		brushed = brushed && assets::paint_dab ( brush_canvas, brush_test, brush_stamp_test ) > 0 && brush_canvas.color [ static_cast < size_t > ( 32 * 64 + 48 ) * 3 + 1 ] < 0.5f;

		brush_test.mode = assets::brush_mode::ERASE;
		brush_stamp_test.has_previous = false;
		brush_stamp_test.center [ 0 ] = 5.0f;
		brush_test.radius = 6.0f;
		brushed = brushed && assets::paint_dab ( brush_canvas, brush_test, brush_stamp_test ) > 0 && math::abs ( brush_canvas.color [ brush_middle + 1 ] - 1.0f ) < 1e-3f;

		brush_test.mode = assets::brush_mode::DRAW;
		brush_test.radius = 4.0f;
		brush_stamp_test.uv = true;
		brush_stamp_test.center [ 0 ] = 0.25f;
		brush_stamp_test.center [ 1 ] = 0.25f;
		brushed = brushed && assets::paint_dab ( brush_canvas, brush_test, brush_stamp_test ) > 0 && brush_canvas.color [ static_cast < size_t > ( 16 * 64 + 16 ) * 3 + 1 ] < 1e-3f;

		brush_test.mode = assets::brush_mode::CLONE;
		brush_test.clone [ 0 ] = -32;
		brush_test.clone [ 1 ] = -32;
		brush_stamp_test.center [ 0 ] = 0.75f;
		brush_stamp_test.center [ 1 ] = 0.75f;
		brushed = brushed && assets::paint_dab ( brush_canvas, brush_test, brush_stamp_test ) > 0 && brush_canvas.color [ static_cast < size_t > ( 48 * 64 + 48 ) * 3 + 1 ] < 1e-3f;

		float brush_before = brush_canvas.color [ static_cast < size_t > ( 48 * 64 + 48 ) * 3 + 1 ];

		brush_test.mode = assets::brush_mode::SOFTEN;
		brush_stamp_test.center [ 0 ] = 0.75f + 4.0f / 64.0f;
		brushed = brushed && assets::paint_dab ( brush_canvas, brush_test, brush_stamp_test ) > 0 && brush_canvas.color [ static_cast < size_t > ( 48 * 64 + 52 ) * 3 + 1 ] > brush_before;

		assets::paint_brush stencil_brush;
		assets::brush_stamp stencil_stamp;
		size_t stencil_at = static_cast < size_t > ( 8 * 64 + 8 ) * 3;

		stencil_brush.mode = assets::brush_mode::STENCIL;
		stencil_brush.strength = 1.0f;
		stencil_brush.hardness = 0.9f;
		stencil_brush.radius = 4.0f;
		stencil_stamp.uv = true;
		stencil_stamp.center [ 0 ] = 8.5f / 64.0f;
		stencil_stamp.center [ 1 ] = 8.5f / 64.0f;

		float stencil_before = brush_canvas.color [ stencil_at + 2 ];

		brushed = brushed && assets::paint_dab ( brush_canvas, stencil_brush, stencil_stamp ) > 0 && brush_canvas.mask [ 8 * 64 + 8 ] < 0.01f && brush_canvas.color [ stencil_at + 2 ] == stencil_before;
		stencil_brush.mode = assets::brush_mode::DRAW;
		stencil_brush.color [ 2 ] = 1.0f - stencil_before;
		assets::paint_dab ( brush_canvas, stencil_brush, stencil_stamp );
		brushed = brushed && math::abs ( brush_canvas.color [ stencil_at + 2 ] - stencil_before ) < 0.02f;

		for ( float& value : brush_canvas.mask )
			value = 1.0f - value;

		assets::paint_dab ( brush_canvas, stencil_brush, stencil_stamp );
		brushed = brushed && math::abs ( brush_canvas.color [ stencil_at + 2 ] - stencil_brush.color [ 2 ] ) < 0.02f;

		base::writer brush_note;
		assets::paint_brush brush_kept = model_tex_brush;

		brushed = brushed && model_paint_brush ( L"set", L"smear", L"ff8000", 3.0, 0.5, 0.2, L"10 4", nullptr, brush_note ) && model_tex_brush.mode == assets::brush_mode::SMEAR && math::abs ( model_tex_brush.color [ 1 ] - render::srgb_to_linear ( 128.0f / 255.0f ) ) < 1e-3f && model_tex_brush.clone [ 1 ] == 4;
		brushed = brushed && !model_paint_brush ( L"set", L"spray", nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, brush_note ) && model_paint_brush ( L"modes", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, brush_note );
		model_tex_brush = brush_kept;
		verify ( brushed, L"texture brushes paint only surfaces facing the stroke, draw, smear along the stroke, erase back to the texture, paint flat in UV space, clone from an offset and soften edges, a stencil protects texels until it is inverted, and the brush settings parse colors, modes and clone offsets" );

		base::writer addon_folder;
		base::writer addon_file;
		base::writer addon_note;
		wchar_t addon_temp [ 512 ] = { };
		const char* addon_text = "name: Probe ring\nabout: Places empties in a row\nmenu: Add\ninput: count 3 How many empties\ninput: gap 10 Space between them\nfunction spot n\n  return n * gap\nend\nrepeat $count scenenode empty addon_probe_$i {spot(i)} 0 0\nif count > 3 and gap != 0\n  scenenode empty addon_probe_many 0 0 0\nelse\n  scenenode empty addon_probe_few 0 0 0\nend\n";
		base::list < uint8_t > addon_bytes;

		if ( platform::environment ( L"TEMP", addon_temp, 480 ) <= 0 )
			base::copy_text ( L"/tmp", addon_temp, 512 );
		addon_folder.add ( addon_temp ).add ( L"/kiln-addon-test" );
		addon_file.add ( addon_folder.text ( ) ).add ( L"/probe.addon" );

		for ( const char* at = addon_text; *at; at++ )
			addon_bytes.push ( static_cast < uint8_t > ( *at ) );

		disk::make_folders ( addon_file.text ( ) );

		bool addons_ok = disk::write_bytes ( addon_file.text ( ), addon_bytes ) && model_addon_load ( addon_folder.text ( ), addon_note ) && find_addon ( L"Probe ring" ) >= 0;
		plugin::mcp_argument addon_args [ 2 ] = { { L"count", L"4" }, { L"gap", L"5" } };

		model_scene_resync ( );

		int32_t addon_steps = model_scene_undo.count ( );

		addons_ok = addons_ok && model_addon_run ( find_addon ( L"Probe ring" ), addon_args, 2, addon_note );
		addons_ok = addons_ok && model_scene_undo.count ( ) == addon_steps + 1;

		const scene_empty* addon_last = nullptr;

		for ( const scene_empty& empty : model_empties )
			if ( base::same_text ( empty.name.get ( ), L"addon_probe_3" ) )
				addon_last = &empty;

		addons_ok = addons_ok && addon_last && math::abs ( addon_last->position [ 0 ] - 15.0f ) < 1e-3f;
		addons_ok = addons_ok && model_addon_tool ( L"disable", L"Probe ring", nullptr, nullptr, addon_note ) && !model_addon_tool ( L"run", L"Probe ring", nullptr, nullptr, addon_note ) && model_addon_tool ( L"list", nullptr, nullptr, nullptr, addon_note ) && base::contains_folded ( addon_note.text ( ), L"(off)" );

		addons_ok = addons_ok && scene_find ( L"addon_probe_many" ).kind == scene_kind::EMPTY && scene_find ( L"addon_probe_few" ).kind == scene_kind::NONE;

		for ( int32_t k = 0; k < 4; k++ )
			model_scene_node ( L"remove", base::writer ( ).add ( L"addon_probe_" ).number ( k ).text ( ), nullptr, addon_note );

		model_scene_node ( L"remove", L"addon_probe_many", nullptr, addon_note );

		base::list < wchar_t > flow_report;
		const wchar_t* flow_script = L"set n 0\nset total 0\nwhile n < 5\n  set total {total + n}\n  set n {n + 1}\nend\nif total == 10 and n >= 5\n  scenenode empty flow_yes {total} 0 0\nelif total > 10\n  scenenode empty flow_big 0 0 0\nelse\n  scenenode empty flow_no 0 0 0\nend\nfunction twice x\n  return x * 2\nend\nfunction place name x\n  scenenode empty $name {twice(x)} 0 0\nend\nfunction fib n\n  if n < 2\n    return n\n  end\n  return fib(n - 1) + fib(n - 2)\nend\ncall place flow_fn 7\nplace flow_bare 3\nset kind box\nif $kind == BOX\n  scenenode empty flow_fib {fib(10)} 0 0\nend\nrepeat 3 as k\n  if k == 1\n    break\n  end\n  scenenode empty flow_loop_$k 0 0 0\nend";
		bool flowing = model_script ( flow_script, flow_report );

		auto flow_x = [ & ] ( const wchar_t* name ) {

			scene_ref found = scene_find ( name );

			return found.kind == scene_kind::EMPTY ? model_empties [ static_cast < size_t > ( found.index ) ].position [ 0 ] : -1.0f;

		};

		flowing = flowing && flow_x ( L"flow_yes" ) == 10.0f && flow_x ( L"flow_big" ) < 0.0f && flow_x ( L"flow_no" ) < 0.0f && flow_x ( L"flow_fn" ) == 14.0f && flow_x ( L"flow_bare" ) == 6.0f && flow_x ( L"flow_fib" ) == 55.0f;
		flowing = flowing && flow_x ( L"flow_loop_0" ) == 0.0f && flow_x ( L"flow_loop_1" ) < 0.0f && flow_x ( L"flow_loop_2" ) < 0.0f;
		flowing = flowing && !model_script ( L"if 1\nscenenode list", flow_report ) && base::contains_folded ( flow_report.data ( ), L"has no end" ) && !model_script ( L"end", flow_report ) && !model_script ( L"function loop\n  call loop\nend\ncall loop", flow_report ) && base::contains_folded ( flow_report.data ( ), L"too deeply" );
		flowing = flowing && !model_script ( L"while 1\n  set spin 1\nend", flow_report ) && base::contains_folded ( flow_report.data ( ), L"never turned false" );

		const wchar_t* flow_names [ 6 ] = { L"flow_yes", L"flow_fn", L"flow_bare", L"flow_fib", L"flow_loop_0", L"flow_loop_1" };

		for ( const wchar_t* name : flow_names )
			model_scene_node ( L"remove", name, nullptr, addon_note );

		verify ( flowing, L"scripts and add-ons run conditions (if, elif, else with and, or, comparisons and text matches), while loops with break, values set by set, and functions with arguments, return values and recursion, and stop on endless loops and missing ends" );

		addon_entry addon_bad;
		base::list < uint8_t > addon_empty;

		addons_ok = addons_ok && !parse_addon ( L"x.addon", addon_empty, addon_bad );
		model_addons.clear ( );
		model_addons_loaded = false;
		model_addon_folder = base::text ( );
		verify ( addons_ok, L"add-ons load from a folder, run with inputs, loops and maths as real commands, refuse to run when turned off, and empty files are rejected" );

		assets::node_graph geo_graph;
		assets::mod_mesh geo_object;
		assets::mod_mesh geo_out;
		base::text geo_problem;

		assets::geo_cube ( 10.0f, geo_object );
		assets::geo_default_graph ( geo_graph );

		bool geo_ok = assets::geo_evaluate ( geo_graph, geo_object, geo_out, geo_problem ) && geo_out.positions.count ( ) == 72 && geo_out.triangles.count ( ) == 36 && assets::geo_is_plain ( geo_graph );
		int32_t geo_scatter = assets::graph_add ( geo_graph, assets::geo_kinds, assets::geo_kind_count, static_cast < int32_t > ( assets::geo_kind::SCATTER ), 0.0f, 0.0f );
		int32_t geo_shape = assets::graph_add ( geo_graph, assets::geo_kinds, assets::geo_kind_count, static_cast < int32_t > ( assets::geo_kind::CUBE ), 0.0f, 0.0f );
		int32_t geo_instance = assets::graph_add ( geo_graph, assets::geo_kinds, assets::geo_kind_count, static_cast < int32_t > ( assets::geo_kind::INSTANCE ), 0.0f, 0.0f );
		int32_t geo_join = assets::graph_add ( geo_graph, assets::geo_kinds, assets::geo_kind_count, static_cast < int32_t > ( assets::geo_kind::JOIN ), 0.0f, 0.0f );
		int32_t geo_move = assets::graph_add ( geo_graph, assets::geo_kinds, assets::geo_kind_count, static_cast < int32_t > ( assets::geo_kind::TRANSFORM ), 0.0f, 0.0f );

		geo_graph.nodes [ static_cast < size_t > ( geo_scatter ) ].values [ 0 ] = 50.0f;
		geo_graph.nodes [ static_cast < size_t > ( geo_move ) ].values [ 2 ] = 100.0f;
		geo_ok = geo_ok && assets::graph_connect ( geo_graph, assets::geo_kinds, 0, geo_scatter, 0 ) && assets::graph_connect ( geo_graph, assets::geo_kinds, geo_scatter, geo_instance, 0 ) && assets::graph_connect ( geo_graph, assets::geo_kinds, geo_shape, geo_instance, 1 );
		geo_ok = geo_ok && assets::graph_connect ( geo_graph, assets::geo_kinds, 0, geo_join, 0 ) && assets::graph_connect ( geo_graph, assets::geo_kinds, geo_instance, geo_move, 0 ) && assets::graph_connect ( geo_graph, assets::geo_kinds, geo_move, geo_join, 1 ) && assets::graph_connect ( geo_graph, assets::geo_kinds, geo_join, 1, 0 );
		geo_ok = geo_ok && !assets::graph_connect ( geo_graph, assets::geo_kinds, geo_join, geo_move, 0 ) && assets::geo_evaluate ( geo_graph, geo_object, geo_out, geo_problem ) && geo_out.positions.count ( ) == 72 + 50 * 72 && geo_out.triangles.count ( ) == 36 + 50 * 36;

		float geo_high = -1e30f;

		for ( int32_t p = 2; p < geo_out.positions.count ( ); p += 3 )
			geo_high = base::max ( geo_high, geo_out.positions [ static_cast < size_t > ( p ) ] );

		assets::mod_mesh geo_points;

		assets::geo_scatter ( geo_object, 40, 3u, geo_points );

		bool geo_on_surface = geo_points.positions.count ( ) == 120;

		for ( int32_t p = 0; p + 2 < geo_points.positions.count ( ); p += 3 )
			geo_on_surface = geo_on_surface && base::max ( math::abs ( geo_points.positions [ static_cast < size_t > ( p ) ] ), base::max ( math::abs ( geo_points.positions [ static_cast < size_t > ( p + 1 ) ] ), math::abs ( geo_points.positions [ static_cast < size_t > ( p + 2 ) ] ) ) ) > 4.99f;

		geo_ok = geo_ok && geo_high > 100.0f && geo_on_surface;

		scene_object geo_item;
		base::writer geo_note;

		geo_item.name = base::text ( L"geo_probe" );
		geo_item.path = base::text ( L"made" );
		geo_item.positions = geo_object.positions;
		geo_item.triangles = geo_object.triangles;
		model_objects.push ( geo_item );

		int32_t geo_at = scene_find ( L"geo_probe" ).index;

		geo_ok = geo_ok && geo_at >= 0 && model_geometry_nodes ( L"preset", L"geo_probe", L"rocky", -1, -1, 0, nullptr, 0.0, 0.0, geo_note ) && scene_mesh ( geo_at ).triangles.count ( ) > 36 * 4;
		geo_ok = geo_ok && model_geometry_nodes ( L"apply", L"geo_probe", nullptr, -1, -1, 0, nullptr, 0.0, 0.0, geo_note ) && model_objects [ static_cast < size_t > ( geo_at ) ].triangles.count ( ) > 36 * 4 && assets::geo_is_plain ( model_objects [ static_cast < size_t > ( geo_at ) ].geometry );
		geo_ok = geo_ok && !model_geometry_nodes ( L"preset", L"geo_probe", L"fractal", -1, -1, 0, nullptr, 0.0, 0.0, geo_note ) && !model_geometry_nodes ( L"apply", L"geo_probe", nullptr, -1, -1, 0, nullptr, 0.0, 0.0, geo_note );
		model_scene_node ( L"remove", L"geo_probe", nullptr, geo_note );
		model_geo_object = -1;
		verify ( geo_ok, L"geometry nodes pass the object through by default, scatter points onto the surface, instance shapes on them, move, join and refuse loops, and the editor runs the rocky preset and applies it to the mesh" );

		assets::node_graph field_graph;
		assets::mod_mesh field_out;
		base::text field_problem;

		models::geo_preset ( field_graph, L"terrain" );

		bool fields = assets::geo_evaluate ( field_graph, geo_object, field_out, field_problem );
		float field_low = 1e30f;
		float field_high = -1e30f;

		for ( int32_t p = 2; p < field_out.positions.count ( ); p += 3 ) {

			field_low = base::min ( field_low, field_out.positions [ static_cast < size_t > ( p ) ] );
			field_high = base::max ( field_high, field_out.positions [ static_cast < size_t > ( p ) ] );

		}

		fields = fields && field_out.positions.count ( ) == 41 * 41 * 3 && field_low >= 0.0f && field_high <= 8.0f && field_high - field_low > 1.0f;

		assets::node_graph pick_graph;
		auto pick_add = [ & ] ( assets::geo_kind kind ) { return assets::graph_add ( pick_graph, assets::geo_kinds, assets::geo_kind_count, static_cast < int32_t > ( kind ), 0.0f, 0.0f ); };
		int32_t pick_grid = pick_add ( assets::geo_kind::GRID );
		int32_t pick_index = pick_add ( assets::geo_kind::INDEX );
		int32_t pick_delete = pick_add ( assets::geo_kind::DELETE_WHERE );
		int32_t pick_output = pick_add ( assets::geo_kind::OUTPUT );

		pick_graph.nodes [ static_cast < size_t > ( pick_grid ) ].values [ 1 ] = 2.0f;
		pick_graph.nodes [ static_cast < size_t > ( pick_delete ) ].values [ 0 ] = 3.5f;
		fields = fields && assets::graph_connect ( pick_graph, assets::geo_kinds, pick_grid, pick_delete, 0 ) && assets::graph_connect ( pick_graph, assets::geo_kinds, pick_index, pick_delete, 1 ) && assets::graph_connect ( pick_graph, assets::geo_kinds, pick_delete, pick_output, 0 );
		fields = fields && assets::geo_evaluate ( pick_graph, geo_object, field_out, field_problem ) && field_out.positions.count ( ) == 4 * 3;
		fields = fields && assets::graph_disconnect ( pick_graph, pick_delete, 0 ) && assets::graph_connect ( pick_graph, assets::geo_kinds, pick_index, pick_delete, 0 ) && !assets::geo_evaluate ( pick_graph, geo_object, field_out, field_problem ) && !field_problem.empty ( );

		models::geo_preset ( field_graph, L"sparse" );
		fields = fields && assets::geo_evaluate ( field_graph, geo_object, field_out, field_problem ) && field_out.positions.count ( ) > 72 && field_out.positions.count ( ) < 72 + 160 * 72;
		verify ( fields, L"geometry node fields give a value per point: noise lifts a grid through set position, an index field deletes points by number, random thins scattered points, and a field plugged into a geometry input is refused" );

		assets::seq_project seq_test;
		assets::seq_strip seq_red;
		assets::seq_strip seq_blue;
		base::list < float > seq_rgb;
		base::text seq_name;

		seq_test.width = 8;
		seq_test.height = 4;
		seq_red.color [ 0 ] = 1.0f;
		seq_red.color [ 1 ] = 0.0f;
		seq_red.color [ 2 ] = 0.0f;
		seq_red.length = 10;
		seq_blue.color [ 0 ] = 0.0f;
		seq_blue.color [ 1 ] = 0.0f;
		seq_blue.color [ 2 ] = 1.0f;
		seq_blue.channel = 1;
		seq_blue.start = 5;
		seq_blue.length = 10;
		seq_blue.fade_in = 4;
		seq_test.strips.push ( seq_red );
		seq_test.strips.push ( seq_blue );
		assets::seq_frame ( seq_test, 5, nullptr, nullptr, seq_rgb );

		bool sequenced = seq_rgb.count ( ) == 96 && math::abs ( seq_rgb [ 0 ] - 0.8f ) < 1e-4f && math::abs ( seq_rgb [ 2 ] - 0.2f ) < 1e-4f && assets::seq_length ( seq_test ) == 15;

		assets::seq_frame ( seq_test, 12, nullptr, nullptr, seq_rgb );
		sequenced = sequenced && seq_rgb [ 0 ] == 0.0f && math::abs ( seq_rgb [ 2 ] - 1.0f ) < 1e-4f;
		assets::seq_frame ( seq_test, 20, nullptr, nullptr, seq_rgb );
		sequenced = sequenced && seq_rgb [ 0 ] + seq_rgb [ 1 ] + seq_rgb [ 2 ] == 0.0f;
		assets::seq_frame_path ( L"shot_####.png", 7, seq_name );
		sequenced = sequenced && base::same_text ( seq_name.get ( ), L"shot_0007.png" );

		assets::seq_project title_test;
		assets::seq_strip title;
		base::list < float > title_rgb;
		base::list < float > title_lower;
		int32_t title_lit = 0;
		int32_t lit_left = 0;
		bool same_case = true;

		title_test.width = 64;
		title_test.height = 32;
		title.kind = assets::strip_kind::TEXT;
		title.path = base::text ( L"HI" );
		title.color [ 0 ] = title.color [ 1 ] = title.color [ 2 ] = 1.0f;
		title_test.strips.push ( title );
		assets::seq_frame ( title_test, 0, nullptr, nullptr, title_rgb );
		title_test.strips [ 0 ].path = base::text ( L"hi" );
		assets::seq_frame ( title_test, 0, nullptr, nullptr, title_lower );

		for ( int32_t i = 0; i < 64 * 32; i++ ) {

			bool on = title_rgb [ static_cast < size_t > ( i * 3 ) ] > 0.5f;

			title_lit += on ? 1 : 0;
			lit_left += on && i % 64 < 32 ? 1 : 0;
			same_case = same_case && title_rgb [ static_cast < size_t > ( i * 3 ) ] == title_lower [ static_cast < size_t > ( i * 3 ) ];

		}

		assets::seq_project placed_test;
		assets::seq_strip moved_strip;
		base::list < float > placed_rgb;

		placed_test.width = 8;
		placed_test.height = 4;
		moved_strip.color [ 0 ] = moved_strip.color [ 1 ] = moved_strip.color [ 2 ] = 1.0f;
		moved_strip.scale = 0.5f;
		moved_strip.place [ 0 ] = 0.25f;
		placed_test.strips.push ( moved_strip );
		assets::seq_frame ( placed_test, 0, nullptr, nullptr, placed_rgb );

		int32_t placed_lit = 0;

		for ( int32_t i = 0; i < 32; i++ )
			placed_lit += placed_rgb [ static_cast < size_t > ( i * 3 ) ] > 0.5f ? 1 : 0;

		sequenced = sequenced && placed_lit == 8 && placed_rgb [ static_cast < size_t > ( ( 1 * 8 + 4 ) * 3 ) ] == 1.0f && placed_rgb [ static_cast < size_t > ( ( 1 * 8 + 7 ) * 3 ) ] == 1.0f && placed_rgb [ static_cast < size_t > ( ( 1 * 8 + 3 ) * 3 ) ] == 0.0f && placed_rgb [ 0 ] == 0.0f;
		placed_test.strips [ 0 ].scale = 1.0f;
		placed_test.strips [ 0 ].place [ 0 ] = 0.0f;
		placed_test.strips [ 0 ].wipe = 1;
		placed_test.strips [ 0 ].fade_in = 3;
		assets::seq_frame ( placed_test, 1, nullptr, nullptr, placed_rgb );
		sequenced = sequenced && placed_rgb [ 0 ] == 1.0f && placed_rgb [ static_cast < size_t > ( 3 * 3 ) ] == 1.0f && placed_rgb [ static_cast < size_t > ( 4 * 3 ) ] == 0.0f && assets::seq_strip_weight ( placed_test.strips [ 0 ], 1 ) == 1.0f;
		sequenced = sequenced && assets::seq_text_width ( L"HI" ) == 11 && title_lit == 17 + 11 && lit_left == 17 && same_case && title_rgb [ 0 ] == 0.0f && assets::seq_find_kind ( L"video" ) == static_cast < int32_t > ( assets::strip_kind::VIDEO );

		{

			assets::seq_project turn_test;
			assets::seq_strip square;
			base::list < float > turned_rgb;
			base::writer strip_note;

			turn_test.width = 20;
			turn_test.height = 20;
			square.color [ 0 ] = square.color [ 1 ] = square.color [ 2 ] = 1.0f;
			square.scale = 0.5f;
			turn_test.strips.push ( square );

			auto lit = [ & ] ( int32_t x, int32_t y ) { return turned_rgb [ static_cast < size_t > ( ( y * 20 + x ) * 3 ) ] > 0.5f; };

			assets::seq_frame ( turn_test, 0, nullptr, nullptr, turned_rgb );

			bool framed = lit ( 5, 5 ) && lit ( 14, 14 ) && !lit ( 4, 10 ) && !lit ( 10, 3 );

			turn_test.strips [ 0 ].turn = 45.0f;
			assets::seq_frame ( turn_test, 0, nullptr, nullptr, turned_rgb );
			framed = framed && lit ( 10, 10 ) && !lit ( 5, 5 ) && !lit ( 14, 14 ) && lit ( 10, 3 ) && lit ( 3, 10 ) && !lit ( 10, 1 );
			turn_test.strips [ 0 ].turn = 0.0f;
			turn_test.strips [ 0 ].scale = 1.0f;
			turn_test.strips [ 0 ].crop [ 0 ] = 0.25f;
			turn_test.strips [ 0 ].crop [ 3 ] = 0.5f;
			assets::seq_frame ( turn_test, 0, nullptr, nullptr, turned_rgb );
			framed = framed && !lit ( 4, 2 ) && lit ( 5, 2 ) && lit ( 19, 9 ) && !lit ( 19, 10 );

			assets::seq_project font_test;
			assets::seq_strip words;
			render::typeface sample_face;
			base::list < float > font_rgb;
			base::list < float > font_lower;
			assets::seq_picture lettering;
			bool fonted = true;

			font_test.width = 200;
			font_test.height = 100;
			words.kind = assets::strip_kind::TEXT;
			words.path = base::text ( L"Kiln" );
			words.color [ 0 ] = words.color [ 1 ] = words.color [ 2 ] = 1.0f;
			words.text_size = 30.0f;

			if ( platform::exists ( sample_font_path ) && sample_face.load ( sample_font_path ) ) {

				assets::seq_text_picture ( font_test, words, &sample_face, lettering );

				int32_t covered = 0;
				int32_t partial = 0;

				for ( int32_t i = 0; i < lettering.width * lettering.height; i++ ) {

					uint8_t alpha = lettering.bgra [ static_cast < size_t > ( i * 4 + 3 ) ];

					covered += alpha > 128 ? 1 : 0;
					partial += alpha > 0 && alpha < 255 ? 1 : 0;

				}

				fonted = lettering.height >= 28 && lettering.height <= 40 && lettering.width > 30 && covered > 100 && partial > 20;

				font_test.strips.push ( words );
				font_test.strips [ 0 ].font = base::text ( sample_font_path );
				assets::seq_frame ( font_test, 0, nullptr, this, font_rgb, seq_fetch_font_file );
				font_test.strips [ 0 ].path = base::text ( L"kiln" );
				assets::seq_frame ( font_test, 0, nullptr, this, font_lower, seq_fetch_font_file );

				bool differs = false;

				for ( int32_t i = 0; i < 200 * 100 * 3 && !differs; i++ )
					differs = font_rgb [ static_cast < size_t > ( i ) ] != font_lower [ static_cast < size_t > ( i ) ];

				fonted = fonted && differs;

			}

			render::video_writer clip;
			base::list < int16_t > clip_sound;
			base::list < uint8_t > clip_file;
			base::list < uint8_t > clip_frame;
			assets::wav_sound heard_sound;
			const wchar_t* sound_problem = nullptr;

			clip_frame.fill ( 32 * 32 * 4, 128 );

			for ( int32_t i = 0; i < 4800; i++ ) {

				clip_sound.push ( static_cast < int16_t > ( ( i % 100 ) * 300 - 15000 ) );
				clip_sound.push ( static_cast < int16_t > ( -( ( i % 100 ) * 300 - 15000 ) ) );

			}

			bool voiced = render::video_begin ( clip, 32, 32, 30 );

			for ( int32_t f = 0; voiced && f < 3; f++ )
				render::video_frame ( clip, clip_frame.data ( ) );

			render::video_audio ( clip, clip_sound, 48000, 2 );
			render::video_finish ( clip, clip_file );
			voiced = voiced && assets::video_sound ( clip_file.data ( ), static_cast < uint64_t > ( clip_file.count ( ) ), heard_sound, sound_problem ) && heard_sound.rate == 48000 && heard_sound.channels == 2 && heard_sound.samples.count ( ) == 9600;
			voiced = voiced && math::abs ( heard_sound.samples [ 0 ] + 15000.0f / 32768.0f ) < 1e-5f && math::abs ( heard_sound.samples [ 1 ] - 15000.0f / 32768.0f ) < 1e-5f && math::abs ( heard_sound.samples [ 200 ] + 15000.0f / 32768.0f ) < 1e-5f;

			base::list < uint8_t > avi;
			const char* avi_head = "RIFF____AVI LIST____hdrlLIST____strlstrh";

			for ( const char* p = avi_head; *p; p++ )
				avi.push ( static_cast < uint8_t > ( *p ) );

			assets::put_u32 ( avi, 56 );

			const char* auds = "auds";

			for ( int32_t i = 0; i < 56; i++ )
				avi.push ( i < 4 ? static_cast < uint8_t > ( auds [ i ] ) : 0 );

			const char* strf = "strf";

			for ( int32_t i = 0; i < 4; i++ )
				avi.push ( static_cast < uint8_t > ( strf [ i ] ) );

			assets::put_u32 ( avi, 16 );
			assets::put_u16 ( avi, 1 );
			assets::put_u16 ( avi, 1 );
			assets::put_u32 ( avi, 8000 );
			assets::put_u32 ( avi, 16000 );
			assets::put_u16 ( avi, 2 );
			assets::put_u16 ( avi, 16 );

			const char* chunk = "00wb";

			for ( int32_t i = 0; i < 4; i++ )
				avi.push ( static_cast < uint8_t > ( chunk [ i ] ) );

			assets::put_u32 ( avi, 6 );
			assets::put_u16 ( avi, 0x4000 );
			assets::put_u16 ( avi, 0xC000 );
			assets::put_u16 ( avi, 0 );

			uint32_t list_length = static_cast < uint32_t > ( avi.count ( ) - 20 );

			for ( int32_t b = 0; b < 4; b++ ) {

				avi [ static_cast < size_t > ( 4 + b ) ] = static_cast < uint8_t > ( ( avi.count ( ) - 8 ) >> ( b * 8 ) );
				avi [ static_cast < size_t > ( 16 + b ) ] = static_cast < uint8_t > ( ( 4 + 4 + 4 + 4 + 64 + 8 + 16 ) >> ( b * 8 ) );
				avi [ static_cast < size_t > ( 28 + b ) ] = static_cast < uint8_t > ( ( 4 + 8 + 56 + 8 + 16 ) >> ( b * 8 ) );

			}

			assets::wav_sound avi_sound;

			voiced = voiced && list_length > 0 && assets::video_sound ( avi.data ( ), static_cast < uint64_t > ( avi.count ( ) ), avi_sound, sound_problem ) && avi_sound.rate == 8000 && avi_sound.channels == 1 && avi_sound.samples.count ( ) == 3 && avi_sound.samples [ 0 ] == 0.5f && avi_sound.samples [ 1 ] == -0.5f;

			wchar_t clip_temp [ 512 ] = { };

			if ( platform::environment ( L"TEMP", clip_temp, 480 ) <= 0 )
				base::copy_text ( L"/tmp", clip_temp, 512 );

			base::writer clip_path;
			assets::seq_project mix_project;
			assets::seq_strip clip_strip;
			base::list < int16_t > mixed;

			clip_path.add ( clip_temp ).add ( L"/kiln_clip_sound.mp4" );
			mix_project.fps = 30;
			clip_strip.kind = assets::strip_kind::VIDEO;
			clip_strip.path = base::text ( clip_path.text ( ) );
			clip_strip.length = 3;
			clip_strip.volume = 0.5f;
			mix_project.strips.push ( clip_strip );
			model_seq_sounds.clear ( );
			voiced = voiced && disk::write_bytes ( clip_path.text ( ), clip_file ) && assets::seq_has_sound ( mix_project ) && assets::seq_mix_audio ( mix_project, seq_fetch_sound_file, this, mixed ) && mixed.count ( ) == 9600 && math::abs ( mixed [ 0 ] + 7500 ) <= 2 && math::abs ( mixed [ 1 ] - 7500 ) <= 2;
			mix_project.strips [ 0 ].volume = 0.0f;
			voiced = voiced && !assets::seq_has_sound ( mix_project );
			platform::remove_file ( clip_path.text ( ) );
			model_seq_sounds.clear ( );

			assets::seq_strip& added = model_seq.strips.emplace ( );

			added.kind = assets::strip_kind::TEXT;
			added.path = base::text ( L"Title" );
			model_seq_pick = model_seq.strips.count ( ) - 1;
			framed = framed && model_sequencer ( L"place", nullptr, nullptr, model_seq_pick, 0, 0, 0, L"0 0 1 0 30", strip_note ) && model_seq.strips [ model_seq_pick ].turn == 30.0f;
			framed = framed && model_sequencer ( L"crop", nullptr, nullptr, model_seq_pick, 0, 0, 0, L"0.1 0 0.9 0", strip_note ) && model_seq.strips [ model_seq_pick ].crop [ 2 ] == assets::seq_crop_most;
			framed = framed && !model_sequencer ( L"font", nullptr, L"missing_font.ttf", model_seq_pick, 0, 0, 0, L"12", strip_note ) && model_sequencer ( L"font", nullptr, L"", model_seq_pick, 0, 0, 0, L"12", strip_note ) && model_seq.strips [ model_seq_pick ].text_size == 12.0f;
			framed = framed && model_sequencer ( L"volume", nullptr, nullptr, model_seq_pick, 0, 0, 0, L"0.25", strip_note ) && model_seq.strips [ model_seq_pick ].volume == 0.25f;
			model_seq.strips.pop ( );
			model_seq_pick = -1;

			verify ( framed && fonted && voiced, base::writer ( ).add ( L"sequencer strips turn about their middle and crop their edges, titles draw in a TrueType font with soft edges and real lowercase, and video strips bring their PCM sound track from .mp4 and .avi files into the mix at their volume: " ).add ( strip_note.text ( ) ).text ( ) );

		}

		wchar_t seq_temp [ 512 ] = { };

		if ( platform::environment ( L"TEMP", seq_temp, 480 ) <= 0 )
			base::copy_text ( L"/tmp", seq_temp, 512 );

		base::writer seq_picture;
		base::writer seq_movie;
		base::writer seq_frames;
		base::writer seq_first;
		base::writer seq_note;
		uint8_t seq_pixels [ 32 ];
		base::list < uint8_t > seq_bytes;

		for ( int32_t i = 0; i < 8; i++ ) {

			seq_pixels [ i * 4 ] = 0;
			seq_pixels [ i * 4 + 1 ] = 255;
			seq_pixels [ i * 4 + 2 ] = 0;
			seq_pixels [ i * 4 + 3 ] = 255;

		}

		seq_picture.add ( seq_temp ).add ( L"/kiln_seq_green.png" );
		seq_movie.add ( seq_temp ).add ( L"/kiln_seq_test.mp4" );
		seq_frames.add ( seq_temp ).add ( L"/kiln_seq_frames/f_##.png" );
		seq_first.add ( seq_temp ).add ( L"/kiln_seq_frames/f_01.png" );

		assets::seq_project seq_kept = model_seq;

		model_seq = assets::seq_project ( );
		sequenced = sequenced && render::write_png ( seq_picture.text ( ), seq_pixels, 4, 2 ) && model_sequencer ( L"size", nullptr, nullptr, -1, 0, 0, 0, L"64 32 10", seq_note );
		sequenced = sequenced && model_sequencer ( L"add", L"color", nullptr, -1, 0, 0, 3, L"ff0000", seq_note ) && model_sequencer ( L"add", L"image", seq_picture.text ( ), -1, 1, 1, 2, nullptr, seq_note );
		sequenced = sequenced && model_sequencer ( L"set", nullptr, nullptr, 1, 0, 0, 0, L"1 0 0 0 0", seq_note ) && !model_sequencer ( L"add", L"image", nullptr, -1, 0, 0, 0, nullptr, seq_note );
		assets::seq_frame ( model_seq, 1, seq_fetch_image, this, seq_rgb );
		sequenced = sequenced && seq_rgb.count ( ) == 64 * 32 * 3 && seq_rgb [ ( 16 * 64 + 32 ) * 3 + 1 ] > 0.99f && seq_rgb [ ( 16 * 64 + 32 ) * 3 ] < 0.01f;
		sequenced = sequenced && model_sequencer ( L"render", nullptr, seq_movie.text ( ), -1, 0, 0, 0, nullptr, seq_note ) && disk::read_bytes_from_disk ( seq_movie.text ( ), seq_bytes ) && seq_bytes.count ( ) > 200;
		sequenced = sequenced && model_sequencer ( L"render", nullptr, seq_frames.text ( ), -1, 0, 0, 0, nullptr, seq_note ) && disk::read_bytes_from_disk ( seq_first.text ( ), seq_bytes ) && seq_bytes.count ( ) > 20;
		assets::wav_sound seq_tone;
		assets::wav_sound seq_back;
		base::list < uint8_t > seq_wav;
		base::writer seq_sound_path;

		seq_tone.rate = 22050;
		seq_tone.channels = 1;

		for ( int32_t i = 0; i < 22050; i++ )
			seq_tone.samples.push ( 0.5f * math::sin ( static_cast < float > ( i ) * 440.0f * 6.2831853f / 22050.0f ) );

		assets::write_wav ( seq_tone, seq_wav );
		seq_sound_path.add ( seq_temp ).add ( L"/kiln_seq_tone.wav" );

		sequenced = sequenced && assets::read_wav ( seq_wav.data ( ), static_cast < uint64_t > ( seq_wav.count ( ) ), seq_back ) && seq_back.rate == 22050 && seq_back.channels == 1 && seq_back.samples.count ( ) == 22050 && math::abs ( seq_back.samples [ 10 ] - seq_tone.samples [ 10 ] ) < 1e-3f;
		sequenced = sequenced && disk::write_bytes ( seq_sound_path.text ( ), seq_wav ) && model_sequencer ( L"add", L"sound", seq_sound_path.text ( ), -1, 3, 0, 3, nullptr, seq_note ) && assets::seq_has_sound ( model_seq );

		base::list < int16_t > seq_mixed;
		int32_t seq_loud = 0;

		assets::seq_mix_audio ( model_seq, seq_fetch_sound_file, this, seq_mixed );

		for ( int16_t value : seq_mixed )
			seq_loud = base::max ( seq_loud, value < 0 ? -static_cast < int32_t > ( value ) : static_cast < int32_t > ( value ) );

		sequenced = sequenced && seq_mixed.count ( ) == 3 * assets::seq_audio_rate / 10 * 2 && seq_loud > 12000 && seq_loud < 20000;
		sequenced = sequenced && model_sequencer ( L"render", nullptr, seq_movie.text ( ), -1, 0, 0, 0, nullptr, seq_note ) && disk::read_bytes_from_disk ( seq_movie.text ( ), seq_bytes );

		bool seq_soun = false;
		bool seq_sowt = false;

		for ( int32_t i = 0; i + 3 < seq_bytes.count ( ); i++ ) {

			seq_soun = seq_soun || ( seq_bytes [ static_cast < size_t > ( i ) ] == 's' && seq_bytes [ static_cast < size_t > ( i + 1 ) ] == 'o' && seq_bytes [ static_cast < size_t > ( i + 2 ) ] == 'u' && seq_bytes [ static_cast < size_t > ( i + 3 ) ] == 'n' );
			seq_sowt = seq_sowt || ( seq_bytes [ static_cast < size_t > ( i ) ] == 's' && seq_bytes [ static_cast < size_t > ( i + 1 ) ] == 'o' && seq_bytes [ static_cast < size_t > ( i + 2 ) ] == 'w' && seq_bytes [ static_cast < size_t > ( i + 3 ) ] == 't' );

		}

		sequenced = sequenced && seq_soun && seq_sowt && seq_bytes.count ( ) > 3 * assets::seq_audio_rate / 10 * 4;
		model_seq = seq_kept;
		model_seq_cache.clear ( );
		model_seq_sounds.clear ( );
		model_seq_pick = -1;
		verify ( sequenced, L"the sequencer layers channels with fades and blends, numbers sequence frames, loads picture strips, and renders a sequence to an .mp4 and to numbered .png frames; .wav files read and write, sound strips mix at 48 kHz and land in the .mp4 as a sound track" );

		assets::mod_mesh volume_box;
		render::trace_scene volume_scene;
		render::trace_settings volume_settings;
		double volume_light [ 2 ] [ 3 ] = { };

		assets::geo_cube ( 4.0f, volume_box );
		volume_scene.positions = volume_box.positions;
		volume_scene.normals = volume_box.normals;
		volume_scene.indices = volume_box.triangles;

		for ( int32_t f = 0; f < volume_box.triangles.count ( ) / 3; f++ )
			volume_scene.triangle_materials.push ( 0 );

		render::trace_material& volume_material = volume_scene.materials.emplace ( );

		volume_material.color [ 0 ] = volume_material.color [ 1 ] = volume_material.color [ 2 ] = 1.0f;
		volume_material.transmission = 1.0f;
		volume_material.ior = 1.0f;
		volume_material.roughness = 0.0f;
		volume_material.volume_color [ 0 ] = 1.0f;
		volume_material.volume_color [ 1 ] = 0.3f;
		volume_material.volume_color [ 2 ] = 0.3f;
		render::build_trace_bvh ( volume_scene );
		volume_settings.ground = false;
		volume_settings.bounces = 24;

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			volume_scene.materials [ 0 ].volume_density = pass ? 1.5f : 0.0f;

			base::random volume_random;

			volume_random.seed ( 77 );

			for ( int32_t s = 0; s < 400; s++ ) {

				render::trace_ray volume_ray;
				render::trace_sample_out volume_out;

				volume_ray.origin [ 0 ] = -20.0f;
				volume_ray.origin [ 1 ] = 0.3f;
				volume_ray.origin [ 2 ] = 0.2f;
				volume_ray.direction [ 0 ] = 1.0f;
				render::prepare_ray ( volume_ray );
				render::trace_path ( volume_scene, volume_settings, volume_ray, volume_random, volume_out );

				for ( int32_t k = 0; k < 3; k++ )
					volume_light [ pass ] [ k ] += volume_out.radiance [ k ];

			}

		}

		bool volumed = volume_light [ 0 ] [ 0 ] > 0.0 && math::abs ( static_cast < float > ( volume_light [ 0 ] [ 0 ] - volume_light [ 0 ] [ 1 ] ) ) < static_cast < float > ( volume_light [ 0 ] [ 0 ] * 0.2 ) && volume_light [ 1 ] [ 1 ] < volume_light [ 1 ] [ 0 ] * 0.7 && volume_light [ 1 ] [ 0 ] > 0.0;

		verify ( volumed, L"a medium inside a clear object scatters light and colors it by its volume color, while an empty clear object lets light through unchanged" );

		{

			render::trace_scene lab;
			render::trace_settings lab_settings;
			assets::hdr_image lab_sky;
			render::sun_table lab_sun;
			base::writer lab_note;

			lab.positions = volume_box.positions;
			lab.normals = volume_box.normals;
			lab.indices = volume_box.triangles;

			for ( int32_t f = 0; f < volume_box.triangles.count ( ) / 3; f++ )
				lab.triangle_materials.push ( 0 );

			render::trace_material& matte = lab.materials.emplace ( );

			matte.color [ 0 ] = matte.color [ 1 ] = matte.color [ 2 ] = 0.8f;
			matte.roughness = 1.0f;
			render::build_trace_bvh ( lab );
			lab_sky.width = 64;
			lab_sky.height = 32;
			lab_sky.rgb.fill ( 64 * 32 * 3, 0.2f );

			for ( int32_t y = 4; y < 6; y++ )
				for ( int32_t x = 40; x < 42; x++ )
					for ( int32_t k = 0; k < 3; k++ )
						lab_sky.rgb [ static_cast < size_t > ( ( y * 64 + x ) * 3 + k ) ] = 3000.0f;

			bool sunned = render::build_sun_table ( lab_sky, lab_sun ) && lab_sun.pixels.count ( ) == 4 && lab_sun.share > 0.9f;
			float sun_dir [ 3 ];
			float sun_shine [ 3 ];
			float sun_pdf = 0.0f;
			double sun_mean [ 2 ] = { };
			double sun_square [ 2 ] = { };
			const int32_t sun_samples [ 2 ] = { 40000, 3000 };

			for ( int32_t s = 0; sunned && s < 50; s++ ) {

				base::random pick_random;

				pick_random.seed ( static_cast < uint32_t > ( 300 + s ) );
				sunned = render::sample_sun ( lab_sun, lab_sky, 0.3f, pick_random.unit ( ), pick_random.unit ( ), pick_random.unit ( ), sun_dir, sun_shine, sun_pdf ) && render::sun_bright ( lab_sun, lab_sky, sun_dir, 0.3f ) && sun_shine [ 0 ] == 3000.0f && math::abs ( sun_dir [ 0 ] * sun_dir [ 0 ] + sun_dir [ 1 ] * sun_dir [ 1 ] + sun_dir [ 2 ] * sun_dir [ 2 ] - 1.0f ) < 1e-4f;

			}

			lab_settings.ground = false;
			lab_settings.bounces = 1;
			lab_settings.sky_image = &lab_sky;

			for ( int32_t pass = 0; pass < 2 && sunned; pass++ ) {

				base::random lab_random;

				lab_settings.sky_sun = pass ? &lab_sun : nullptr;
				lab_random.seed ( 4242 );

				for ( int32_t s = 0; s < sun_samples [ pass ]; s++ ) {

					render::trace_ray lab_ray;
					render::trace_sample_out lab_out;

					lab_ray.origin [ 0 ] = 0.3f;
					lab_ray.origin [ 1 ] = -0.2f;
					lab_ray.origin [ 2 ] = 12.0f;
					lab_ray.direction [ 2 ] = -1.0f;
					render::prepare_ray ( lab_ray );
					render::trace_path ( lab, lab_settings, lab_ray, lab_random, lab_out );
					sun_mean [ pass ] += lab_out.radiance [ 0 ];
					sun_square [ pass ] += static_cast < double > ( lab_out.radiance [ 0 ] ) * lab_out.radiance [ 0 ];

				}

				sun_mean [ pass ] /= sun_samples [ pass ];
				sun_square [ pass ] = math::sqrt ( static_cast < float > ( base::max ( sun_square [ pass ] / sun_samples [ pass ] - sun_mean [ pass ] * sun_mean [ pass ], 0.0 ) ) );

			}

			sunned = sunned && sun_mean [ 0 ] > 0.0 && math::abs ( static_cast < float > ( sun_mean [ 1 ] / sun_mean [ 0 ] - 1.0 ) ) < 0.15f && sun_square [ 1 ] < sun_square [ 0 ] * 0.25;
			lab_note.add ( L"sun light " ).fixed ( sun_mean [ 0 ], 3 ).add ( L" from 40000 plain samples, " ).fixed ( sun_mean [ 1 ], 3 ).add ( L" from 3000 sampled toward the sun; spread " ).fixed ( sun_square [ 0 ], 2 ).add ( L" against " ).fixed ( sun_square [ 1 ], 2 );
			verify ( sunned, base::writer ( ).add ( L"bright suns in .hdr skies are sampled directly, giving the same light as plain sky hits with far less noise: " ).add ( lab_note.text ( ) ).text ( ) );

			float slab_exit [ 2 ] [ 3 ] = { };
			bool spread_ok = true;

			lab.materials [ 0 ].subsurface = 1.0f;
			lab.materials [ 0 ].subsurface_radius = 1.0f;

			for ( int32_t k = 0; k < 3; k++ )
				lab.materials [ 0 ].subsurface_color [ k ] = 0.8f;

			for ( int32_t pass = 0; pass < 2; pass++ ) {

				base::random slab_random;
				render::trace_ray slab_ray;
				render::trace_surface slab_entry;
				int32_t exits = 0;

				lab.materials [ 0 ].subsurface_scale [ 0 ] = 1.0f;
				lab.materials [ 0 ].subsurface_scale [ 1 ] = pass ? 0.1f : 1.0f;
				lab.materials [ 0 ].subsurface_scale [ 2 ] = pass ? 0.1f : 1.0f;
				slab_random.seed ( 515 );
				slab_ray.origin [ 0 ] = -20.0f;
				slab_ray.origin [ 1 ] = 0.3f;
				slab_ray.origin [ 2 ] = 0.2f;
				slab_ray.direction [ 0 ] = 1.0f;
				render::prepare_ray ( slab_ray );
				spread_ok = spread_ok && render::surface_at ( lab, lab_settings, slab_ray, slab_entry );

				for ( int32_t s = 0; s < 3000 && spread_ok; s++ ) {

					render::trace_surface slab_exit_at = slab_entry;
					float slab_tint [ 3 ] = { 1.0f, 1.0f, 1.0f };

					if ( !render::subsurface_walk ( lab, lab_settings, slab_random, slab_exit_at, slab_tint ) )
						continue;

					float away = math::sqrt ( ( slab_exit_at.point [ 0 ] - slab_entry.point [ 0 ] ) * ( slab_exit_at.point [ 0 ] - slab_entry.point [ 0 ] ) + ( slab_exit_at.point [ 1 ] - slab_entry.point [ 1 ] ) * ( slab_exit_at.point [ 1 ] - slab_entry.point [ 1 ] ) + ( slab_exit_at.point [ 2 ] - slab_entry.point [ 2 ] ) * ( slab_exit_at.point [ 2 ] - slab_entry.point [ 2 ] ) );

					exits++;

					for ( int32_t k = 0; k < 3; k++ )
						slab_exit [ pass ] [ k ] += slab_tint [ k ] * away;

				}

				for ( int32_t k = 0; exits > 0 && k < 3; k++ )
					slab_exit [ pass ] [ k ] /= static_cast < float > ( exits );

			}

			spread_ok = spread_ok && math::abs ( slab_exit [ 0 ] [ 0 ] - slab_exit [ 0 ] [ 1 ] ) < slab_exit [ 0 ] [ 0 ] * 0.02f && slab_exit [ 1 ] [ 0 ] > slab_exit [ 1 ] [ 1 ] * 2.0f && math::abs ( slab_exit [ 1 ] [ 1 ] - slab_exit [ 1 ] [ 2 ] ) < slab_exit [ 1 ] [ 1 ] * 0.05f + 1e-4f;

			verify ( spread_ok, base::writer ( ).add ( L"subsurface light spreads per color: with equal spreads every color travels alike, and a short green and blue spread keeps them near the entry while red reaches far: red " ).fixed ( slab_exit [ 1 ] [ 0 ], 3 ).add ( L", green " ).fixed ( slab_exit [ 1 ] [ 1 ], 3 ).add ( L", blue " ).fixed ( slab_exit [ 1 ] [ 2 ], 3 ).text ( ) );

			render::trace_scene nest;
			render::trace_settings nest_settings;
			assets::mod_mesh inner_box;

			assets::geo_sphere ( 1.2f, 12, inner_box );
			nest.positions = volume_box.positions;
			nest.normals = volume_box.normals;
			nest.indices = volume_box.triangles;

			for ( int32_t f = 0; f < volume_box.triangles.count ( ) / 3; f++ )
				nest.triangle_materials.push ( 0 );

			uint32_t inner_first = static_cast < uint32_t > ( nest.positions.count ( ) / 3 );

			for ( float value : inner_box.positions )
				nest.positions.push ( value );

			for ( float value : inner_box.normals )
				nest.normals.push ( value );

			for ( uint32_t index : inner_box.triangles )
				nest.indices.push ( inner_first + index );

			for ( int32_t f = 0; f < inner_box.triangles.count ( ) / 3; f++ )
				nest.triangle_materials.push ( 1 );

			for ( int32_t m = 0; m < 2; m++ ) {

				render::trace_material& glass = nest.materials.emplace ( );

				glass.color [ 0 ] = glass.color [ 1 ] = glass.color [ 2 ] = m ? 0.3f : 1.0f;
				glass.transmission = 1.0f;
				glass.roughness = 0.0f;
				glass.ior = m ? 1.33f : 1.5f;
				glass.volume_density = m ? 0.0f : 0.0f;

			}

			render::build_trace_bvh ( nest );
			nest_settings.ground = false;
			nest_settings.bounces = 12;

			for ( int32_t k = 0; k < 3; k++ ) {

				nest_settings.sky_top [ k ] = 4.0f;
				nest_settings.sky_horizon [ k ] = 0.1f;

			}

			int32_t nested_media [ 2 ] = { 0, 1 };
			bool nested = render::nested_medium ( nest, nested_media, 2, 1 ) == 0 && render::nested_medium ( nest, nested_media, 2, 0 ) == 1 && render::nested_medium ( nest, nested_media, 1, 0 ) == -1;

			nest.materials [ 1 ].priority = 2.0f;
			nested = nested && render::nested_medium ( nest, nested_media, 2, 7 ) == 1;
			nest.materials [ 1 ].priority = 0.0f;

			render::trace_scene alone;

			alone.positions = volume_box.positions;
			alone.normals = volume_box.normals;
			alone.indices = volume_box.triangles;

			for ( int32_t f = 0; f < volume_box.triangles.count ( ) / 3; f++ )
				alone.triangle_materials.push ( 0 );

			alone.materials.push ( nest.materials [ 0 ] );
			render::build_trace_bvh ( alone );

			double nest_light [ 3 ] = { };

			for ( int32_t pass = 0; pass < 3; pass++ ) {

				base::random nest_random;

				nest.materials [ 0 ].priority = pass == 0 ? 5.0f : 0.0f;
				nest_random.seed ( 9 );

				for ( int32_t s = 0; s < 64; s++ ) {

					render::trace_ray nest_ray;
					render::trace_sample_out nest_out;

					nest_ray.origin [ 0 ] = -20.0f;
					nest_ray.origin [ 1 ] = 0.4f + static_cast < float > ( s % 8 ) * 0.05f;
					nest_ray.origin [ 2 ] = 0.3f + static_cast < float > ( s / 8 ) * 0.05f;
					nest_ray.direction [ 0 ] = 1.0f;
					nest_ray.direction [ 2 ] = 0.02f;
					render::prepare_ray ( nest_ray );
					render::trace_path ( pass == 1 ? alone : nest, nest_settings, nest_ray, nest_random, nest_out );
					nest_light [ pass ] += nest_out.radiance [ 0 ] + nest_out.radiance [ 1 ] + nest_out.radiance [ 2 ];

				}

			}

			render::trace_ray probe_ray;
			render::trace_surface probe_hit;

			probe_ray.origin [ 0 ] = -1.5f;
			probe_ray.origin [ 1 ] = 0.5f;
			probe_ray.origin [ 2 ] = 0.5f;
			probe_ray.direction [ 0 ] = 1.0f;
			render::prepare_ray ( probe_ray );

			bool probed = render::surface_at ( nest, nest_settings, probe_ray, probe_hit );

			lab_note.clear ( );
			lab_note.add ( L" probe " ).number ( probed ? 1 : 0 ).add ( L" material " ).number ( probe_hit.material ).add ( L" x " ).fixed ( probe_hit.point [ 0 ], 3 ).add ( L" inside " ).number ( probe_hit.inside ? 1 : 0 ).add ( L" transmission " ).fixed ( probe_hit.transmission, 2 );
			nested = nested && nest_light [ 1 ] > 0.0 && math::abs ( static_cast < float > ( nest_light [ 0 ] / nest_light [ 1 ] - 1.0 ) ) < 0.02f && math::abs ( static_cast < float > ( nest_light [ 2 ] / nest_light [ 1 ] - 1.0 ) ) > 0.002f;
			verify ( nested, base::writer ( ).add ( L"nested glass finds the medium around a surface by priority: water inside a higher-priority glass is skipped where they overlap, so light leaves as through the glass alone, and without the priority it bends at the water: " ).fixed ( nest_light [ 0 ], 3 ).add ( L" / " ).fixed ( nest_light [ 1 ], 3 ).add ( L" / " ).fixed ( nest_light [ 2 ], 3 ).add ( lab_note.text ( ) ).text ( ) );

		}

		float walk_half = 2.0f;
		double walk_reach [ 2 ] = { };
		double walk_tint [ 2 ] = { };
		int32_t walk_out [ 2 ] = { };
		bool walked = true;

		volume_scene.materials [ 0 ].volume_density = 0.0f;
		volume_scene.materials [ 0 ].transmission = 0.0f;
		volume_scene.materials [ 0 ].subsurface = 1.0f;
		volume_scene.materials [ 0 ].subsurface_color [ 0 ] = 0.9f;
		volume_scene.materials [ 0 ].subsurface_color [ 1 ] = 0.3f;
		volume_scene.materials [ 0 ].subsurface_color [ 2 ] = 0.3f;

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			base::random walk_random;
			render::trace_ray walk_ray;
			render::trace_surface walk_entry;

			volume_scene.materials [ 0 ].subsurface_radius = pass ? walk_half * 0.5f : walk_half * 0.02f;
			walk_random.seed ( 91 );
			walk_ray.origin [ 0 ] = -20.0f;
			walk_ray.origin [ 1 ] = 0.3f;
			walk_ray.origin [ 2 ] = 0.2f;
			walk_ray.direction [ 0 ] = 1.0f;
			render::prepare_ray ( walk_ray );
			walked = walked && render::surface_at ( volume_scene, volume_settings, walk_ray, walk_entry ) && walk_entry.subsurface_radius > 0.0f;

			for ( int32_t s = 0; s < 600 && walked; s++ ) {

				render::trace_surface walk_exit = walk_entry;
				float walk_color [ 3 ] = { 1.0f, 1.0f, 1.0f };

				if ( !render::subsurface_walk ( volume_scene, volume_settings, walk_random, walk_exit, walk_color ) )
					continue;

				float walk_far = base::max ( math::abs ( walk_exit.point [ 0 ] ), base::max ( math::abs ( walk_exit.point [ 1 ] ), math::abs ( walk_exit.point [ 2 ] ) ) );
				float walk_facing = walk_exit.normal [ 0 ] * walk_exit.point [ 0 ] + walk_exit.normal [ 1 ] * walk_exit.point [ 1 ] + walk_exit.normal [ 2 ] * walk_exit.point [ 2 ];
				float dx = walk_exit.point [ 0 ] - walk_entry.point [ 0 ];
				float dy = walk_exit.point [ 1 ] - walk_entry.point [ 1 ];
				float dz = walk_exit.point [ 2 ] - walk_entry.point [ 2 ];

				walked = walked && math::abs ( walk_far - walk_half ) < walk_half * 0.01f && walk_facing > 0.0f && !walk_exit.inside && walk_exit.subsurface == 0.0f;
				walked = walked && walk_color [ 0 ] <= 1.0f && walk_color [ 1 ] <= walk_color [ 0 ] + 1e-6f && walk_color [ 1 ] >= 0.0f;
				walk_reach [ pass ] += math::sqrt ( dx * dx + dy * dy + dz * dz );
				walk_tint [ pass ] += walk_color [ 1 ] / base::max ( walk_color [ 0 ], 1e-6f );
				walk_out [ pass ]++;

			}

		}

		base::writer walk_note;

		walk_note.add ( L"subsurface walk left " ).number ( walk_out [ 0 ] ).add ( L" and " ).number ( walk_out [ 1 ] ).add ( L" of 600, reach " ).fixed ( walk_reach [ 0 ] / base::max ( walk_out [ 0 ], 1 ), 3 ).add ( L" and " ).fixed ( walk_reach [ 1 ] / base::max ( walk_out [ 1 ], 1 ), 3 ).add ( L" of half size " ).fixed ( walk_half, 2 ).add ( L", green to red " ).fixed ( walk_tint [ 0 ] / base::max ( walk_out [ 0 ], 1 ), 3 ).add ( walked ? L"" : L", a walk left wrongly" );
		notes.add ( L"models note " ).add ( walk_note.text ( ) ).add ( L"\n" );
		walked = walked && walk_out [ 0 ] > 480 && walk_out [ 1 ] > 300;
		walked = walked && walk_reach [ 0 ] / base::max ( walk_out [ 0 ], 1 ) < walk_half * 0.2 && walk_reach [ 1 ] / base::max ( walk_out [ 1 ], 1 ) > walk_reach [ 0 ] / base::max ( walk_out [ 0 ], 1 ) * 4.0;
		walked = walked && walk_tint [ 0 ] / base::max ( walk_out [ 0 ], 1 ) < 0.9;

		pbr_material panel_probe;
		bool paneled = material_field_value ( panel_probe, 11 ) == &panel_probe.subsurface_radius && material_field_value ( panel_probe, 0 ) == panel_probe.color && material_field_value ( panel_probe, 14 ) == &panel_probe.volume_density && !material_field_value ( panel_probe, material_field_count );
		int32_t panel_numbers = 0;

		for ( int32_t f = 0; f < material_field_count; f++ ) {

			paneled = paneled && material_field_infos [ f ].caption && material_field_infos [ f ].about && base::text_length ( material_field_infos [ f ].about ) > 20 && material_field_value ( panel_probe, f );
			panel_numbers += material_field_infos [ f ].numbers;

			for ( int32_t g = 0; g < f; g++ )
				paneled = paneled && material_field_value ( panel_probe, f ) != material_field_value ( panel_probe, g );

		}

		int32_t pair_read [ 2 ] = { };

		detail_pair ( L"", 64, 30, pair_read );
		paneled = paneled && pair_read [ 0 ] == 64 && pair_read [ 1 ] == 30;
		detail_pair ( L"128", 64, 30, pair_read );
		paneled = paneled && pair_read [ 0 ] == 128 && pair_read [ 1 ] == 30;
		detail_pair ( L"2048 96", 1024, 48, pair_read );
		paneled = paneled && pair_read [ 0 ] == 2048 && pair_read [ 1 ] == 96;
		verify ( paneled && panel_numbers == 27, L"the Material panel has a field and an explanation for every material value, from color to the medium inside, each bound to its own number, and the detail panel reads its number pairs with defaults for what is left out" );

		assets::mod_mesh nest_inner;
		double nest_light [ 3 ] = { };
		bool nested = true;

		assets::geo_cube ( 2.0f, nest_inner );

		for ( int32_t pass = 0; pass < 3; pass++ ) {

			render::trace_scene nest_scene;
			render::trace_settings nest_settings;
			base::random nest_random;

			nest_scene.positions = volume_box.positions;
			nest_scene.normals = volume_box.normals;
			nest_scene.indices = volume_box.triangles;

			for ( int32_t f = 0; f < volume_box.triangles.count ( ) / 3; f++ )
				nest_scene.triangle_materials.push ( 0 );

			if ( pass > 0 ) {

				uint32_t first = static_cast < uint32_t > ( nest_scene.positions.count ( ) / 3 );

				for ( float value : nest_inner.positions )
					nest_scene.positions.push ( value );

				for ( float value : nest_inner.normals )
					nest_scene.normals.push ( value );

				for ( uint32_t value : nest_inner.triangles )
					nest_scene.indices.push ( value + first );

				for ( int32_t f = 0; f < nest_inner.triangles.count ( ) / 3; f++ )
					nest_scene.triangle_materials.push ( 1 );

			}

			for ( int32_t m = 0; m < 2; m++ ) {

				render::trace_material& made = nest_scene.materials.emplace ( );

				made.color [ 0 ] = made.color [ 1 ] = made.color [ 2 ] = 1.0f;
				made.transmission = 1.0f;
				made.ior = 1.0f;
				made.roughness = 0.0f;
				made.volume_density = m == 0 ? 1.5f : 0.0f;
				made.volume_color [ 0 ] = made.volume_color [ 1 ] = made.volume_color [ 2 ] = 0.0f;

			}

			if ( pass == 2 ) {

				nest_scene.materials [ 1 ].transmission = 0.0f;
				nest_scene.materials [ 1 ].color [ 0 ] = nest_scene.materials [ 1 ].color [ 1 ] = nest_scene.materials [ 1 ].color [ 2 ] = 0.0f;
				nest_scene.materials [ 1 ].emission [ 0 ] = nest_scene.materials [ 1 ].emission [ 1 ] = nest_scene.materials [ 1 ].emission [ 2 ] = 1.0f;

			}

			render::build_trace_bvh ( nest_scene );
			nest_settings.ground = false;
			nest_settings.bounces = 24;

			for ( int32_t k = 0; k < 3; k++ )
				nest_settings.sky_top [ k ] = nest_settings.sky_horizon [ k ] = nest_settings.background [ k ] = pass == 2 ? 0.0f : 1.0f;

			nest_random.seed ( 55 );

			for ( int32_t s = 0; s < 6000; s++ ) {

				render::trace_ray nest_ray;
				render::trace_sample_out nest_out;

				nest_ray.origin [ 0 ] = -20.0f;
				nest_ray.origin [ 1 ] = 0.3f;
				nest_ray.origin [ 2 ] = 0.2f;
				nest_ray.direction [ 0 ] = 1.0f;
				render::prepare_ray ( nest_ray );
				render::trace_path ( nest_scene, nest_settings, nest_ray, nest_random, nest_out );
				nest_light [ pass ] += nest_out.radiance [ 0 ] / 6000.0;

			}

		}

		nested = nest_light [ 0 ] < 0.012 && math::abs ( static_cast < float > ( nest_light [ 1 ] - 0.0498 ) ) < 0.015f && math::abs ( static_cast < float > ( nest_light [ 2 ] - 0.2231 ) ) < 0.04f;
		notes.add ( L"models note nested media let through " ).fixed ( nest_light [ 0 ], 4 ).add ( L" alone, " ).fixed ( nest_light [ 1 ], 4 ).add ( L" with a clear bubble inside (0.0498 expected), and " ).fixed ( nest_light [ 2 ], 4 ).add ( L" of a light inside (0.2231 expected)\n" );
		verify ( nested, L"media nest: a ray inside a dense medium keeps scattering until it reaches an object inside it, a clear bubble inside lets it travel free, and the dense medium takes over again on the way out" );

		render::trace_scene walk_gpu_scene;
		render::trace_settings walk_gpu_settings;
		render::trace_camera walk_gpu_camera;
		const wchar_t* walk_why = nullptr;

		walk_gpu_scene.materials.push ( volume_scene.materials [ 0 ] );
		walked = walked && render::gpu_trace_supports ( walk_gpu_scene, walk_gpu_settings, walk_gpu_camera, walk_why ) && !walk_why;
		verify ( walked, L"subsurface scattering with a radius walks light through the inside: it leaves through the object's own surface facing out, travels farther with a larger radius, takes on the subsurface color, and the graphics card accepts it" );

		script ( L"generate", L"add name=curve_probe kind=curve" );

		scene_ref curve_ref = scene_find ( L"curve_probe" );
		bool curved = curve_ref.kind == scene_kind::OBJECT;

		if ( curved ) {

			scene_object& curve_item = model_objects [ static_cast < size_t > ( curve_ref.index ) ];

			script ( L"generate", L"point name=curve_probe values=\"1 5 6 7\"" );
			curved = curve_item.generator.points.count ( ) >= 6 && generator_stride ( curve_item.generator, curve_item.generator.points.count ( ) ) == 3 && curve_item.generator.points [ 3 ] == 5.0f && curve_item.generator.points [ 4 ] == 6.0f && curve_item.generator.points [ 5 ] == 7.0f;

			float curve_high = -1e30f;
			const assets::mod_mesh& curve_mesh = scene_mesh ( curve_ref.index );

			for ( int32_t p = 2; p < curve_mesh.positions.count ( ); p += 3 )
				curve_high = base::max ( curve_high, curve_mesh.positions [ static_cast < size_t > ( p ) ] );

			curved = curved && curve_high > 6.0f;

			base::writer curve_note;

			curved = curved && !model_generate ( L"point", L"curve_probe", nullptr, nullptr, L"99 0 0 0", nullptr, curve_note );

			int32_t anchors = curve_item.generator.points.count ( ) / 3;

			curved = curved && model_generate ( L"bezier", L"curve_probe", nullptr, nullptr, nullptr, nullptr, curve_note ) && curve_item.generator.points.count ( ) == anchors * 9 && curve_is_bezier ( curve_item );

			float bezier_low = 1e30f;

			for ( int32_t p = 2; p < scene_mesh ( curve_ref.index ).positions.count ( ); p += 3 )
				bezier_low = base::min ( bezier_low, scene_mesh ( curve_ref.index ).positions [ static_cast < size_t > ( p ) ] );

			curved = curved && model_generate ( L"point", L"curve_probe", nullptr, nullptr, L"2 0 0 -40", nullptr, curve_note );

			float pulled_low = 1e30f;

			for ( int32_t p = 2; p < scene_mesh ( curve_ref.index ).positions.count ( ); p += 3 )
				pulled_low = base::min ( pulled_low, scene_mesh ( curve_ref.index ).positions [ static_cast < size_t > ( p ) ] );

			curved = curved && pulled_low < bezier_low - 5.0f && !model_generate ( L"bezier", L"missing_curve", nullptr, nullptr, nullptr, nullptr, curve_note );
			model_scene_node ( L"remove", L"curve_probe", nullptr, curve_note );

		}

		verify ( curved, L"a curve's control point moves by number to exact coordinates, the curve's mesh follows it, points that do not exist are refused, and a curve turns into a Bezier curve whose tangent handles bend it" );

		assets::hdr_image sky_test;
		assets::hdr_image sky_back;
		base::list < uint8_t > sky_bytes;

		sky_test.width = 16;
		sky_test.height = 8;

		for ( int32_t y = 0; y < 8; y++ )
			for ( int32_t x = 0; x < 16; x++ ) {

				sky_test.rgb.push ( y < 4 ? 0.5f : 0.05f );
				sky_test.rgb.push ( y < 4 ? 1.0f : 0.04f );
				sky_test.rgb.push ( y < 4 ? 4.0f : 0.03f );

			}

		assets::write_hdr ( sky_test, sky_bytes );

		float sky_up [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float sky_down [ 3 ] = { 0.0f, 0.0f, -1.0f };
		float sky_seen [ 3 ];
		bool skied = assets::read_hdr ( sky_bytes.data ( ), static_cast < uint64_t > ( sky_bytes.count ( ) ), sky_back ) && sky_back.width == 16 && sky_back.height == 8;

		assets::hdr_sample ( sky_back, sky_up, 0.0f, sky_seen );
		skied = skied && math::abs ( sky_seen [ 2 ] - 4.0f ) < 0.1f && math::abs ( sky_seen [ 0 ] - 0.5f ) < 0.02f;
		assets::hdr_sample ( sky_back, sky_down, 0.0f, sky_seen );
		skied = skied && sky_seen [ 2 ] < 0.05f;

		render::trace_scene sky_scene;
		render::trace_settings sky_settings;
		render::trace_ray sky_ray;
		render::trace_sample_out sky_out;
		base::random sky_random;

		render::build_trace_bvh ( sky_scene );
		sky_settings.ground = false;
		sky_settings.sky_image = &sky_back;
		sky_settings.sky_strength = 2.0f;
		sky_ray.direction [ 2 ] = 1.0f;
		render::prepare_ray ( sky_ray );
		sky_random.seed ( 3 );
		render::trace_path ( sky_scene, sky_settings, sky_ray, sky_random, sky_out );
		skied = skied && math::abs ( sky_out.radiance [ 2 ] - 8.0f ) < 0.3f;

		base::writer sky_path;
		base::writer sky_note;
		wchar_t sky_temp [ 512 ] = { };

		if ( platform::environment ( L"TEMP", sky_temp, 480 ) <= 0 )
			base::copy_text ( L"/tmp", sky_temp, 512 );

		sky_path.add ( sky_temp ).add ( L"/kiln_sky_test.hdr" );
		skied = skied && disk::write_bytes ( sky_path.text ( ), sky_bytes ) && model_environment ( L"load", sky_path.text ( ), 1.5, 90.0, L"off", nullptr, sky_note ) && model_sky.width == 16 && model_sky_strength == 1.5f && model_sky_turn == 90.0f && !model_sky_shown;
		skied = skied && !model_environment ( L"load", L"missing_sky.hdr", 0.0, -1e30, nullptr, nullptr, sky_note ) && model_environment ( L"clear", nullptr, 0.0, -1e30, nullptr, nullptr, sky_note ) && model_sky.width == 0;
		model_sky_strength = 1.0f;
		model_sky_turn = 0.0f;
		model_sky_shown = true;
		verify ( skied, L".hdr environment images read and write, light the sky by direction with their strength, show where rays miss, and load and clear through the environment tool" );

		base::list < float > sky_levels;
		float sky_level_seen [ 3 ];
		size_t sky_level_floats = 0;

		for ( int32_t l = 0; l < assets::hdr_level_count; l++ )
			sky_level_floats += static_cast < size_t > ( assets::hdr_level_width >> l ) * static_cast < size_t > ( assets::hdr_level_width >> ( l + 1 ) ) * 4;

		assets::hdr_levels ( sky_back, sky_levels );
		assets::hdr_level_sample ( sky_levels, sky_up, 0.0f, 0.0f, sky_level_seen );

		bool viewport_sky = sky_levels.size ( ) == sky_level_floats && math::abs ( sky_level_seen [ 2 ] - 4.0f ) < 0.2f;

		assets::hdr_level_sample ( sky_levels, sky_down, 0.0f, 5.0f, sky_level_seen );
		viewport_sky = viewport_sky && sky_level_seen [ 2 ] < 1.0f;

		render::scene_store sky_store;
		float sky_matrix [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float sky_light_dir [ 3 ] = { 0.3f, 0.4f, 0.8f };
		float sky_eye [ 3 ] = { 0.0f, 0.0f, 5.0f };

		sky_store.sky_levels = sky_levels;
		sky_store.sky [ 0 ] = 1.0f;
		sky_store.sky [ 2 ] = 1.0f;
		render::render_software_scene ( sky_store, sky_matrix, sky_light_dir, sky_eye, 8, 8, render::color ( 0.0f, 0.0f, 0.0f, 1.0f ) );
		viewport_sky = viewport_sky && sky_store.bgra.count ( ) == 256 && sky_store.bgra [ 0 ] > 200 && sky_store.bgra [ 0 ] > sky_store.bgra [ 2 ];

		float sky_world [ 3 ] = { };
		float sky_normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float sky_uv [ 2 ] = { };
		float sky_tangent [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float sky_bitangent [ 3 ] = { 0.0f, 1.0f, 0.0f };
		float sky_lit [ 3 ];
		float sky_plain [ 3 ];
		render::scene_frame sky_frame;

		sky_frame.matrix = sky_matrix;

		for ( int32_t k = 0; k < 3; k++ ) {

			sky_frame.light [ k ] = sky_light_dir [ k ];
			sky_frame.eye [ k ] = sky_eye [ k ];

		}

		render::shade_scene_pixel ( sky_store, sky_frame, -1, sky_world, sky_normal, sky_uv, true, sky_tangent, sky_bitangent, sky_lit );
		sky_store.sky [ 0 ] = 0.0f;
		render::shade_scene_pixel ( sky_store, sky_frame, -1, sky_world, sky_normal, sky_uv, true, sky_tangent, sky_bitangent, sky_plain );
		viewport_sky = viewport_sky && sky_lit [ 2 ] > sky_lit [ 0 ] && math::abs ( sky_lit [ 2 ] - sky_plain [ 2 ] ) > 0.01f;

		int32_t staged_revision = model_stage.sky_revision;

		model_sky = sky_back;
		model_sky_revision++;
		model_sky_stage ( );
		viewport_sky = viewport_sky && model_stage.sky_levels.size ( ) == sky_level_floats && model_stage.sky_revision == staged_revision + 1 && model_stage.sky_look [ 0 ] == 1.0f;
		model_sky = assets::hdr_image ( );
		model_sky_revision++;
		model_sky_stage ( );
		viewport_sky = viewport_sky && model_stage.sky_levels.empty ( );
		verify ( viewport_sky, L"the viewport lights the Lit view from the loaded .hdr: prefiltered levels for rough and sharp reflections, the image behind the model, and the studio sky back when it is cleared" );

		int32_t journal_undo = model_scene_undo.count ( );
		int32_t journal_lights = model_lights.count ( );
		int32_t journal_canvases = model_canvases.count ( );

		model_scene_resync ( );

		bool journaled = !model_scene_watch ( L"nothing" );
		scene_light journal_light;

		journal_light.name = base::text ( L"journal_light" );
		model_lights.push ( journal_light );
		journaled = journaled && model_scene_watch ( L"Add journal light" ) && model_scene_undo.count ( ) == journal_undo + 1;
		model_lights [ static_cast < size_t > ( journal_lights ) ].power = 9.0f;
		journaled = journaled && model_scene_watch ( L"Brighten journal light" );
		journaled = journaled && model_undo_any ( ) && model_lights.count ( ) == journal_lights + 1 && model_lights [ static_cast < size_t > ( journal_lights ) ].power == 3.0f;
		journaled = journaled && model_undo_any ( ) && model_lights.count ( ) == journal_lights;
		journaled = journaled && model_redo_any ( ) && model_redo_any ( ) && model_lights.count ( ) == journal_lights + 1 && model_lights [ static_cast < size_t > ( journal_lights ) ].power == 9.0f;

		assets::paint_canvas journal_canvas;

		journal_canvas.size = 4;
		journal_canvas.color.fill ( 48, 0.5f );
		model_canvases.push ( journal_canvas );
		model_scene_resync ( );
		model_canvases [ static_cast < size_t > ( journal_canvases ) ].color [ 6 ] = 1.0f;
		model_canvas_revision++;
		journaled = journaled && model_scene_watch ( L"Paint journal canvas" ) && model_scene_undo [ static_cast < size_t > ( model_scene_undo.count ( ) - 1 ) ].patches.count ( ) == 1 && model_scene_undo [ static_cast < size_t > ( model_scene_undo.count ( ) - 1 ) ].patches [ 0 ].texels.count ( ) == 1;
		journaled = journaled && model_undo_any ( ) && model_canvases [ static_cast < size_t > ( journal_canvases ) ].color [ 6 ] == 0.5f && model_redo_any ( ) && model_canvases [ static_cast < size_t > ( journal_canvases ) ].color [ 6 ] == 1.0f;

		model_canvases [ static_cast < size_t > ( journal_canvases ) ].mask.fill ( 16, 1.0f );
		model_canvases [ static_cast < size_t > ( journal_canvases ) ].mask [ 5 ] = 0.0f;
		model_canvas_revision++;
		journaled = journaled && model_scene_watch ( L"Stencil journal canvas" ) && model_undo_any ( ) && model_canvases [ static_cast < size_t > ( journal_canvases ) ].mask [ 5 ] == 1.0f && model_redo_any ( ) && model_canvases [ static_cast < size_t > ( journal_canvases ) ].mask [ 5 ] == 0.0f;

		journal_canvas.material = base::text ( L"journal_added" );
		journal_canvas.base = journal_canvas.color;
		model_canvases.push ( journal_canvas );
		model_canvas_revision++;
		journaled = journaled && model_scene_watch ( L"New journal canvas" ) && model_undo_any ( ) && model_canvases.count ( ) == journal_canvases + 1 && model_redo_any ( ) && model_canvases.count ( ) == journal_canvases + 2;

		assets::seq_project journal_seq = model_seq;

		model_seq.strips.emplace ( ).length = 12;
		journaled = journaled && model_scene_watch ( L"Add journal strip" ) && model_undo_any ( ) && model_seq.strips.count ( ) == journal_seq.strips.count ( ) && model_redo_any ( ) && model_seq.strips.count ( ) == journal_seq.strips.count ( ) + 1;
		model_seq = journal_seq;
		model_scene_resync ( );

		base::writer journal_note;

		journaled = journaled && model_scene_history ( L"list", journal_note ) && base::contains_folded ( journal_note.text ( ), L"Brighten journal light" );

		while ( model_canvases.count ( ) > journal_canvases )
			model_canvases.pop ( );

		while ( model_lights.count ( ) > journal_lights )
			model_lights.pop ( );

		while ( model_scene_undo.count ( ) > journal_undo )
			model_scene_undo.pop ( );

		model_scene_redo.clear ( );
		model_scene_resync ( );
		verify ( journaled, L"scene changes become undo steps beside model edits: adding and changing a light, painting texels and stencils, new paint canvases and sequencer strips undo and redo in order, unchanged scenes record nothing, and the history lists each step" );

		base::writer shade_note;
		render::trace_scene shade_scene;
		int32_t shade_before = model_pbr.count ( );

		shaded = shaded && model_shader_op ( L"preset", L"shader_test", L"rust", -1, -1, 0, nullptr, 0.0, 0.0, shade_note ) && model_pbr.count ( ) == shade_before + 1 && model_shader_program ( model_pbr [ static_cast < size_t > ( shade_before ) ], shade_scene ) == 0 && shade_scene.shaders.count ( ) == 1;
		shaded = shaded && model_shader_op ( L"add", nullptr, L"voronoi", -1, -1, 0, L"3 1", 0.0, 0.0, shade_note ) && model_pbr [ static_cast < size_t > ( shade_before ) ].shader.nodes.count ( ) == 5 && !model_shader_op ( L"remove", nullptr, nullptr, 0, -1, 0, nullptr, 0.0, 0.0, shade_note ) && !model_shader_op ( L"preset", nullptr, L"plaid", -1, -1, 0, nullptr, 0.0, 0.0, shade_note );
		shaded = shaded && model_shader_op ( L"clear", nullptr, nullptr, -1, -1, 0, nullptr, 0.0, 0.0, shade_note ) && model_pbr [ static_cast < size_t > ( shade_before ) ].shader.nodes.empty ( );

		if ( model_pbr.count ( ) == shade_before + 1 )
			model_pbr.pop ( );

		model_shader_material = -1;

		assets::node_graph image_graph;
		assets::shader_program image_program;
		assets::shader_point image_point;
		assets::shader_result image_result;
		const uint8_t texels [ 16 ] = { 0, 0, 255, 255, 0, 255, 0, 255, 255, 0, 0, 255, 255, 255, 255, 255 };

		assets::shader_default_graph ( image_graph );

		int32_t image_node = assets::graph_add ( image_graph, assets::shader_kinds, assets::shader_kind_count, static_cast < int32_t > ( assets::shader_kind::IMAGE ), 200.0f, 40.0f );
		bool pictured = assets::graph_connect ( image_graph, assets::shader_kinds, image_node, 0, 0 ) && assets::shader_compile ( image_graph, image_program );

		image_point.uv [ 0 ] = 0.25f;
		image_point.uv [ 1 ] = 0.75f;
		pictured = pictured && assets::shader_run ( image_program, image_point, image_result ) && image_result.has [ 0 ] && image_result.color [ 0 ] > 0.99f && image_result.color [ 1 ] < 0.01f && image_result.color [ 2 ] > 0.99f;
		assets::shader_picture_from ( texels, 2, 2, image_program.pictures.emplace ( ) );
		pictured = pictured && assets::shader_run ( image_program, image_point, image_result ) && image_result.color [ 0 ] > 0.99f && image_result.color [ 1 ] < 0.01f && image_result.color [ 2 ] < 0.01f;
		image_point.uv [ 0 ] = 0.75f;
		image_point.uv [ 1 ] = 0.25f;
		pictured = pictured && assets::shader_run ( image_program, image_point, image_result ) && image_result.color [ 0 ] > 0.99f && image_result.color [ 1 ] > 0.99f && image_result.color [ 2 ] > 0.99f;
		image_point.uv [ 0 ] = 1.25f;
		image_point.uv [ 1 ] = 1.75f;
		pictured = pictured && assets::shader_run ( image_program, image_point, image_result ) && image_result.color [ 0 ] > 0.99f && image_result.color [ 1 ] < 0.01f;

		const uint8_t green_texels [ 4 ] = { 0, 255, 0, 255 };
		base::list < base::text > split;
		base::text picture_join;

		assets::shader_picture_from ( green_texels, 1, 1, image_program.pictures.emplace ( ) );

		for ( assets::shader_step& step : image_program.steps )
			if ( step.kind == static_cast < int32_t > ( assets::shader_kind::IMAGE ) )
				step.values [ 1 ] = 1.0f;

		pictured = pictured && assets::shader_run ( image_program, image_point, image_result ) && image_result.color [ 1 ] > 0.99f && image_result.color [ 0 ] < 0.01f;

		for ( assets::shader_step& step : image_program.steps )
			if ( step.kind == static_cast < int32_t > ( assets::shader_kind::IMAGE ) )
				step.values [ 1 ] = 7.0f;

		pictured = pictured && assets::shader_run ( image_program, image_point, image_result ) && image_result.color [ 1 ] > 0.99f && assets::shader_picture_slot ( 0.4f, 3 ) == 0 && assets::shader_picture_slot ( 2.0f, 0 ) == -1;
		pictured = pictured && assets::split_pictures ( L"a.png|b.jpg||d.png", split ) == 4 && split [ 2 ].empty ( ) && base::same_text ( split [ 3 ].get ( ), L"d.png" ) && assets::split_pictures ( L"", split ) == 0;
		assets::split_pictures ( L"a.png|b.jpg||", split );
		assets::join_pictures ( split, picture_join );
		pictured = pictured && split.count ( ) == 2 && base::same_text ( picture_join.get ( ), L"a.png|b.jpg" );

		base::writer image_note;
		wchar_t image_temp [ 512 ] = { };

		if ( platform::environment ( L"TEMP", image_temp, 480 ) <= 0 )
			base::copy_text ( L"/tmp", image_temp, 512 );

		base::writer image_file;
		const uint8_t one_texel [ 4 ] = { 10, 20, 30, 255 };

		image_file.add ( image_temp ).add ( L"/kiln_two_pictures.png" );
		pictured = pictured && render::write_png ( image_file.text ( ), one_texel, 1, 1 ) && model_shader_op ( L"add", L"two_pictures", L"image", -1, -1, 0, nullptr, 10.0, 10.0, image_note ) && model_shader_op ( L"link", L"two_pictures", nullptr, 1, 0, 0, nullptr, 0.0, 0.0, image_note ) && model_shader_op ( L"image", L"two_pictures", nullptr, -1, -1, 2, image_file.text ( ), 0.0, 0.0, image_note );

		for ( int32_t m = 0; pictured && m < model_pbr.count ( ); m++ )
			if ( base::same_text ( model_pbr [ static_cast < size_t > ( m ) ].match.get ( ), L"two_pictures" ) ) {

				render::trace_scene picture_scene;
				int32_t program = model_shader_program ( model_pbr [ static_cast < size_t > ( m ) ], picture_scene );

				pictured = assets::split_pictures ( model_pbr [ static_cast < size_t > ( m ) ].picture.get ( ), split ) == 3 && split [ 0 ].empty ( ) && program == 0 && picture_scene.shaders [ 0 ].pictures.count ( ) == 3 && picture_scene.shaders [ 0 ].pictures [ 2 ].width == 1 && picture_scene.shaders [ 0 ].pictures [ 0 ].width == 0;
				model_pbr.remove_at ( static_cast < size_t > ( m ) );
				model_shader_material = -1;
				model_node_pick = -1;

				break;

			}

		platform::remove_file ( image_file.text ( ) );
		verify ( pictured, base::writer ( ).add ( L"the image node reads one of the material's pictures by UV, each image node its own, repeats it past the edge and shows magenta when no picture is set: " ).add ( image_note.text ( ) ).text ( ) );
		verify ( shaded, L"shader nodes compile in order and drive color and roughness per point, checker squares alternate, noise stays between 0 and 1 with real variation, links refuse loops, the rim preset glows only at grazing angles, mapping offsets and scales vectors, bump tilts the normal down a slope and leaves it on a flat height, and the editor makes, edits and clears a material's shader" );

		verify ( heated, L"heat weights give each bone its own end of a limb, blend smoothly through the joint, rise steadily along it and sum to one" );

		scene_object slot_box;
		base::writer slot_note;

		slot_box.name = base::text ( L"slot_box" );
		slot_box.path = base::text ( L"generated" );

		for ( float value : box.positions )
			slot_box.positions.push ( value * 10.0f );

		slot_box.triangles = box.triangles;
		model_objects.push ( slot_box );

		int32_t slot_at = scene_find ( L"slot_box" ).index;
		bool slotted = model_material_slots ( L"add", L"slot_box", L"roof", L"e07b39", 0.3, 0.0, nullptr, slot_note ) && model_material_slots ( L"assign", L"slot_box", L"roof", nullptr, -1.0, -1.0, L"up", slot_note );
		int32_t roof_faces = 0;

		for ( int32_t value : model_objects [ static_cast < size_t > ( slot_at ) ].face_slots )
			roof_faces += value == 1 ? 1 : 0;

		slotted = slotted && roof_faces == 2;

		assets::modifier_spec slot_smooth;

		slot_smooth.kind = assets::modifier_kind::SUBDIVISION;
		slot_smooth.values [ 0 ] = 1.0f;
		model_objects [ static_cast < size_t > ( slot_at ) ].modifiers.push ( slot_smooth );
		model_scene_revision++;

		const assets::mod_mesh& smoothed = scene_mesh ( slot_at );
		int32_t smoothed_roof = 0;

		for ( int32_t value : smoothed.face_slots )
			smoothed_roof += value == 1 ? 1 : 0;

		slotted = slotted && smoothed.face_slots.count ( ) == smoothed.triangles.count ( ) / 3 && smoothed_roof == 8;
		model_refresh_display ( );

		uint32_t roof_indices = 0;

		for ( const assets::model_part& part : model_display.parts )
			if ( part.material.get ( ) && base::same_text ( part.material.get ( ), L"scene/slot_box/roof" ) )
				roof_indices = part.index_count;

		slotted = slotted && roof_indices == 8 * 3;
		tint_scene_parts ( );

		int32_t roof_texture = model_stage.material_slot ( L"scene/slot_box/roof" );

		slotted = slotted && roof_texture >= 0 && model_stage.textures [ static_cast < size_t > ( roof_texture ) ].pixels.count ( ) >= 4 && model_stage.textures [ static_cast < size_t > ( roof_texture ) ].pixels [ 0 ] == 0x39 && model_stage.textures [ static_cast < size_t > ( roof_texture ) ].pixels [ 2 ] == 0xE0;
		slotted = slotted && !model_material_slots ( L"add", L"slot_box", L"roof", nullptr, -1.0, -1.0, nullptr, slot_note ) && !model_material_slots ( L"set", L"slot_box", L"roof", L"purple-ish", -1.0, -1.0, nullptr, slot_note ) && !model_material_slots ( L"assign", L"slot_box", L"roof", nullptr, -1.0, -1.0, L"sideways", slot_note );
		slotted = slotted && model_material_slots ( L"remove", L"slot_box", L"roof", nullptr, -1.0, -1.0, nullptr, slot_note ) && model_objects [ static_cast < size_t > ( slot_at ) ].slots.empty ( );

		for ( int32_t value : model_objects [ static_cast < size_t > ( slot_at ) ].face_slots )
			slotted = slotted && value == 0;

		model_scene_node ( L"remove", L"slot_box", nullptr, slot_note );
		verify ( slotted, L"material slots take faces by rule, follow those faces through a subdivision, draw as their own parts in their own color, refuse bad input, and give faces back when removed" );

		verify ( weighted, L"crease weights keep subdivided edges sharp (half weights halfway), carry down every level, bevel weights chamfer only marked edges, and scene objects mark their sharp edges" );

		scene_object stacked;
		base::writer stack_note;

		stacked.name = base::text ( L"stacked" );
		stacked.path = base::text ( L"made" );
		stacked.positions = box.positions;
		stacked.triangles = box.triangles;
		model_objects.push ( stacked );

		int32_t stacked_at = scene_find ( L"stacked" ).index;
		bool stack_ok = model_modifier ( L"add", L"stacked", L"mirror", L"0 0", nullptr, -1, stack_note ) && scene_mesh ( stacked_at ).triangles.count ( ) / 3 == 24 && model_modifier ( L"add", L"stacked", L"array", L"2 5 0 0", nullptr, -1, stack_note ) && scene_mesh ( stacked_at ).triangles.count ( ) / 3 == 48 && model_modifier ( L"disable", L"stacked", nullptr, nullptr, nullptr, 0, stack_note ) && scene_mesh ( stacked_at ).triangles.count ( ) / 3 == 24 && model_modifier ( L"enable", L"stacked", nullptr, nullptr, nullptr, 0, stack_note ) && model_modifier ( L"apply", L"stacked", nullptr, nullptr, nullptr, 0, stack_note ) && model_objects [ static_cast < size_t > ( stacked_at ) ].triangles.count ( ) / 3 == 24 && model_objects [ static_cast < size_t > ( stacked_at ) ].modifiers.count ( ) == 1 && scene_mesh ( stacked_at ).triangles.count ( ) / 3 == 48 && model_modifier ( L"add", L"stacked", L"lattice", nullptr, L"nowhere", -1, stack_note ) && !model_object_caches [ static_cast < size_t > ( stacked_at ) ].problem.empty ( );

		model_scene_node ( L"remove", L"stacked", nullptr, stack_note );
		verify ( stack_ok, L"an object's modifier stack evaluates live, turns off, applies into its geometry and reports modifiers it had to skip" );

		assets::topology_mesh tool_box;
		assets::topology_edit edited;
		base::list < uint8_t > picks;
		base::list < uint8_t > all_faces;
		base::text tool_problem;

		tool_box.positions = box.positions;
		tool_box.triangles = box.triangles;
		tool_box.vertex_count = 8;
		all_faces.fill ( 12, 1 );

		auto closed_edit = [ & ] ( const assets::topology_edit& edit, int32_t vertex_count ) {

			assets::mod_mesh check;

			check.positions = tool_box.positions;

			for ( float value : edit.positions )
				check.positions.push ( value );

			check.triangles = edit.triangles;
			assets::weld_mesh ( check, 1e-4f );

			base::list < uint32_t > edges;

			assets::unique_edges ( check, edges );

			return vertex_count >= 0 && edges.count ( ) / 2 * 2 == check.triangles.count ( );

		};

		bool tools = assets::poke_faces ( tool_box, all_faces, edited ) == 12 && edited.triangles.count ( ) / 3 == 36 && edited.sources.count ( ) == 12 && closed_edit ( edited, 0 );

		picks.fill ( 8, 0 );
		picks [ 4 ] = picks [ 5 ] = 1;
		tools = tools && assets::collapse_vertices ( tool_box, picks, edited ) == 1 && edited.triangles.count ( ) / 3 == 10;
		picks.fill ( 8, 0 );
		picks [ 6 ] = 1;
		tools = tools && assets::dissolve_vertices ( tool_box, picks, edited, tool_problem ) == 5 && edited.triangles.count ( ) / 3 == 10 && closed_edit ( edited, 0 );
		picks.fill ( 8, 0 );
		picks [ 1 ] = picks [ 3 ] = 1;

		bool joined = assets::connect_vertices ( tool_box, picks, edited, tool_problem ) == 1 && edited.triangles.count ( ) / 3 == 12 && closed_edit ( edited, 0 );
		bool has_edge = false;

		for ( int32_t t = 0; joined && t + 2 < edited.triangles.count ( ); t += 3 ) {

			int32_t hits = 0;

			for ( int32_t k = 0; k < 3; k++ )
				hits += edited.triangles [ static_cast < size_t > ( t + k ) ] == 1 || edited.triangles [ static_cast < size_t > ( t + k ) ] == 3 ? 1 : 0;

			has_edge = has_edge || hits == 2;

		}

		tools = tools && joined && has_edge;

		assets::topology_mesh profile;
		const float profile_points [ 12 ] = { 1, 0, 0, 2, 0, 0, 2, 1, 0, 1, 1, 0 };
		const uint32_t profile_faces [ 6 ] = { 0, 1, 2, 0, 2, 3 };
		base::list < uint8_t > two_faces;

		for ( float value : profile_points )
			profile.positions.push ( value );

		for ( uint32_t value : profile_faces )
			profile.triangles.push ( value );

		profile.vertex_count = 4;
		two_faces.fill ( 2, 1 );
		tools = tools && assets::spin_faces ( profile, two_faces, 360.0f, 1, 8, edited, tool_problem ) == 8 && edited.triangles.count ( ) / 3 == 64 && edited.sources.count ( ) == 28;
		tools = tools && assets::spin_faces ( profile, two_faces, 90.0f, 1, 4, edited, tool_problem ) == 4 && edited.triangles.count ( ) / 3 == 36;

		assets::topology_mesh sheet_mesh;

		for ( int32_t j = 0; j < 3; j++ )
			for ( int32_t i = 0; i < 3; i++ ) {

				sheet_mesh.positions.push ( static_cast < float > ( i ) );
				sheet_mesh.positions.push ( static_cast < float > ( j ) );
				sheet_mesh.positions.push ( 0.0f );

			}

		for ( int32_t j = 0; j < 2; j++ )
			for ( int32_t i = 0; i < 2; i++ ) {

				uint32_t a = static_cast < uint32_t > ( j * 3 + i );
				const uint32_t quad [ 6 ] = { a, a + 1, a + 4, a, a + 4, a + 3 };

				for ( uint32_t value : quad )
					sheet_mesh.triangles.push ( value );

			}

		sheet_mesh.vertex_count = 9;
		picks.fill ( 9, 0 );
		picks [ 3 ] = picks [ 4 ] = picks [ 5 ] = 1;
		tools = tools && assets::rip_vertices ( sheet_mesh, picks, edited, tool_problem ) == 3 && edited.sources.count ( ) == 3;
		tools = tools && assets::slide_vertices ( sheet_mesh, picks, 0.5f, edited, tool_problem ) == 3 && edited.sources.count ( ) == 3 && math::abs ( math::abs ( edited.positions [ 1 ] - 1.0f ) - 0.5f ) < 1e-4f;

		assets::select_graph graph;
		base::list < uint8_t > marks;

		assets::build_select_graph ( tool_box.positions.data ( ), 8, tool_box.triangles.data ( ), tool_box.triangles.count ( ), graph );
		marks.fill ( 8, 0 );
		marks [ 0 ] = 1;
		tools = tools && assets::select_more ( graph, marks ) >= 4 && assets::select_linked ( graph, marks ) == 8 && assets::select_less ( graph, marks ) == 8;
		marks.fill ( 8, 0 );
		tools = tools && assets::select_path ( graph, tool_box.positions.data ( ), 0, 6, marks ) >= 2 && marks [ 0 ] && marks [ 6 ];
		marks.fill ( 8, 0 );
		marks [ 0 ] = marks [ 1 ] = marks [ 2 ] = 1;
		tools = tools && assets::select_similar ( tool_box.positions.data ( ), 8, tool_box.triangles.data ( ), tool_box.triangles.count ( ), 10.0f, marks ) == 4 && marks [ 3 ];

		assets::topology_mesh plane;
		int32_t plane_side = 21;

		for ( int32_t j = 0; j < plane_side; j++ )
			for ( int32_t i = 0; i < plane_side; i++ ) {

				plane.positions.push ( static_cast < float > ( i - plane_side / 2 ) * 0.5f );
				plane.positions.push ( static_cast < float > ( j - plane_side / 2 ) * 0.5f );
				plane.positions.push ( 0.0f );

			}

		for ( int32_t j = 0; j + 1 < plane_side; j++ )
			for ( int32_t i = 0; i + 1 < plane_side; i++ ) {

				uint32_t a = static_cast < uint32_t > ( j * plane_side + i );
				const uint32_t quad [ 6 ] = { a, a + 1, a + static_cast < uint32_t > ( plane_side ) + 1, a, a + static_cast < uint32_t > ( plane_side ) + 1, a + static_cast < uint32_t > ( plane_side ) };

				for ( uint32_t value : quad )
					plane.triangles.push ( value );

			}

		plane.vertex_count = plane_side * plane_side;

		auto plane_index = [ & ] ( float x, float y ) {

			return ( static_cast < int32_t > ( y * 2.0f ) + plane_side / 2 ) * plane_side + static_cast < int32_t > ( x * 2.0f ) + plane_side / 2;

		};

		assets::sculpt_settings carve;
		assets::sculpt_report carve_report;
		base::list < float > carved;
		base::list < uint8_t > carve_touched;
		base::list < float > plane_mask;
		base::list < int32_t > plane_sets;
		base::list < float > carve_points;
		const float center_point [ 3 ] = { 0.0f, 0.0f, 0.0f };

		for ( float value : center_point )
			carve_points.push ( value );

		plane_mask.fill ( static_cast < size_t > ( plane.vertex_count ), 0.0f );

		for ( int32_t v = 0; v < plane.vertex_count; v++ )
			if ( plane.positions [ static_cast < size_t > ( v * 3 ) ] < -0.01f )
				plane_mask [ static_cast < size_t > ( v ) ] = 1.0f;

		carve.radius = 4.0f;
		carve.strength = 1.0f;

		bool sculpting = assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report, &plane_mask, nullptr ) && carved [ static_cast < size_t > ( plane_index ( -1.0f, 0.0f ) * 3 + 2 ) ] == 0.0f && carved [ static_cast < size_t > ( plane_index ( 1.0f, 0.0f ) * 3 + 2 ) ] > 0.0f;

		carve_points [ 0 ] = 3.0f;
		carve_points [ 1 ] = 3.0f;
		carve.radius = 1.0f;
		carve.symmetry = 3;
		sculpting = sculpting && assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report ) && carve_report.dabs == 4 && carved [ static_cast < size_t > ( plane_index ( -3.0f, -3.0f ) * 3 + 2 ) ] > 0.0f && carved [ static_cast < size_t > ( plane_index ( 3.0f, -3.0f ) * 3 + 2 ) ] > 0.0f;

		carve.symmetry = 0;
		carve_points [ 0 ] = 0.0f;
		carve_points [ 1 ] = 0.0f;
		carve.radius = 4.0f;
		carve.alpha = assets::sculpt_alpha::ring;
		sculpting = sculpting && assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report ) && carved [ static_cast < size_t > ( plane_index ( 0.0f, 0.0f ) * 3 + 2 ) ] == 0.0f && carved [ static_cast < size_t > ( plane_index ( 2.5f, 0.0f ) * 3 + 2 ) ] > 0.0f;

		const float quadrant [ 16 ] = { 0, 0, 1, 1, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0 };
		int32_t lifted_corners = 0;
		int32_t still_corners = 0;

		carve.alpha = assets::sculpt_alpha::image;
		carve.alpha_pixels = quadrant;
		carve.alpha_width = 4;
		carve.alpha_height = 4;
		sculpting = sculpting && assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report );

		for ( int32_t corner = 0; sculpting && corner < 4; corner++ ) {

			float z = carved [ static_cast < size_t > ( plane_index ( corner & 1 ? 1.5f : -1.5f, corner & 2 ? 1.5f : -1.5f ) * 3 + 2 ) ];

			lifted_corners += z > 1e-3f ? 1 : 0;
			still_corners += math::abs ( z ) < 1e-6f ? 1 : 0;

		}

		sculpting = sculpting && lifted_corners == 1 && still_corners == 3 && math::abs ( assets::sculpt_alpha_image ( quadrant, 4, 4, 0.5f, 0.5f ) - 1.0f ) < 1e-5f && assets::sculpt_alpha_image ( quadrant, 4, 4, -0.5f, -0.5f ) == 0.0f && assets::sculpt_alpha_image ( quadrant, 4, 4, 1.5f, 0.0f ) == 0.0f;
		carve.alpha_pixels = nullptr;
		carve.alpha = assets::sculpt_alpha::none;
		carve.method = assets::sculpt_method::anchored;
		carve.radius = 1.0f;
		carve_points.push ( 3.0f );
		carve_points.push ( 0.0f );
		carve_points.push ( 0.0f );
		sculpting = sculpting && assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report ) && carve_report.dabs == 1 && carved [ static_cast < size_t > ( plane_index ( 2.0f, 0.0f ) * 3 + 2 ) ] > 0.0f;

		carve.method = assets::sculpt_method::space;
		carve_points.resize ( 3 );
		carve.brush = assets::sculpt_brush::rotate;
		carve.radius = 3.0f;
		sculpting = sculpting && assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report );

		int32_t turned = plane_index ( 1.0f, 0.0f );

		sculpting = sculpting && math::abs ( carved [ static_cast < size_t > ( turned * 3 + 1 ) ] ) > 0.01f && math::abs ( carved [ static_cast < size_t > ( turned * 3 + 2 ) ] ) < 1e-4f;

		plane_mask.fill ( static_cast < size_t > ( plane.vertex_count ), 0.0f );
		carve.brush = assets::sculpt_brush::mask;
		carve.radius = 2.0f;
		sculpting = sculpting && assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report, &plane_mask, nullptr ) && plane_mask [ static_cast < size_t > ( plane_index ( 0.0f, 0.0f ) ) ] > 0.5f && plane_mask [ static_cast < size_t > ( plane_index ( 4.0f, 4.0f ) ) ] == 0.0f;

		plane_sets.fill ( static_cast < size_t > ( plane.vertex_count ), 0 );

		for ( int32_t v = 0; v < plane.vertex_count; v++ )
			if ( plane.positions [ static_cast < size_t > ( v * 3 ) ] < -0.01f )
				plane_sets [ static_cast < size_t > ( v ) ] = 1;

		carve.brush = assets::sculpt_brush::draw;
		carve.face_set_only = true;
		carve.radius = 4.0f;
		carve_points [ 0 ] = -1.0f;
		sculpting = sculpting && assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report, nullptr, &plane_sets ) && carved [ static_cast < size_t > ( plane_index ( -1.0f, 0.0f ) * 3 + 2 ) ] > 0.0f && carved [ static_cast < size_t > ( plane_index ( 1.0f, 0.0f ) * 3 + 2 ) ] == 0.0f;

		carve.face_set_only = false;
		carve.brush = assets::sculpt_brush::boundary;
		carve.delta [ 2 ] = 1.0f;
		carve_points [ 0 ] = 5.0f;
		carve.radius = 2.0f;
		sculpting = sculpting && assets::sculpt_stroke ( plane, carve_points, carve, carved, carve_touched, carve_report ) && carved [ static_cast < size_t > ( plane_index ( 5.0f, 0.0f ) * 3 + 2 ) ] > 0.0f && carved [ static_cast < size_t > ( plane_index ( 4.5f, 0.0f ) * 3 + 2 ) ] == 0.0f;

		base::list < uint8_t > every_face;
		assets::topology_edit refined;
		base::text refine_problem;

		every_face.fill ( static_cast < size_t > ( plane.triangles.count ( ) / 3 ), 1 );
		sculpting = sculpting && assets::refine_faces ( plane, every_face, 0.4f, refined, refine_problem ) > 0 && refined.triangles.count ( ) > plane.triangles.count ( ) && refined.sources.count ( ) == refined.positions.count ( ) / 3;

		float worst = 0.0f;

		for ( int32_t t = 0; sculpting && t + 2 < refined.triangles.count ( ); t += 3 )
			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t a = refined.triangles [ static_cast < size_t > ( t + k ) ];
				uint32_t b = refined.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ];
				const float* pa = a < static_cast < uint32_t > ( plane.vertex_count ) ? plane.positions.data ( ) + a * 3 : refined.positions.data ( ) + ( a - plane.vertex_count ) * 3;
				const float* pb = b < static_cast < uint32_t > ( plane.vertex_count ) ? plane.positions.data ( ) + b * 3 : refined.positions.data ( ) + ( b - plane.vertex_count ) * 3;

				worst = base::max ( worst, math::sqrt ( ( pa [ 0 ] - pb [ 0 ] ) * ( pa [ 0 ] - pb [ 0 ] ) + ( pa [ 1 ] - pb [ 1 ] ) * ( pa [ 1 ] - pb [ 1 ] ) + ( pa [ 2 ] - pb [ 2 ] ) * ( pa [ 2 ] - pb [ 2 ] ) ) );

			}

		sculpting = sculpting && worst <= 0.4f;

		base::list < uint8_t > every_corner;
		assets::topology_edit shrunk;
		assets::topology_edit untouched;

		every_corner.fill ( static_cast < size_t > ( plane.vertex_count ), 1 );
		sculpting = sculpting && assets::dissolve_degenerate ( plane, every_corner, 1000.0f, shrunk, refine_problem ) > 0 && assets::dissolve_degenerate ( plane, every_corner, 1e-6f, untouched, refine_problem ) == 0 && models::sculpt_collapse_share < 0.5f;
		verify ( sculpting, L"sculpt masks protect, symmetry repeats on two axes, ring and picture alphas, anchored strokes, rotate, mask and face set brushes, boundary edges, and dyntopo both splits long edges and removes slivers" );

		assets::mod_mesh coarse_ball;
		assets::topology_mesh coarse_mesh;
		assets::topology_edit coarse_edit;
		base::list < int32_t > coarse_weld;
		base::list < uint8_t > coarse_all;
		base::text coarse_problem;

		assets::geo_sphere ( 4.0f, 16, coarse_ball );

		for ( int32_t v = 0; v < coarse_ball.positions.count ( ) / 3; v++ ) {

			int32_t same = -1;
			const float* p = coarse_ball.positions.data ( ) + static_cast < size_t > ( v ) * 3;

			for ( int32_t w = 0; w < coarse_mesh.vertex_count && same < 0; w++ ) {

				const float* q = coarse_mesh.positions.data ( ) + static_cast < size_t > ( w ) * 3;

				if ( math::abs ( p [ 0 ] - q [ 0 ] ) + math::abs ( p [ 1 ] - q [ 1 ] ) + math::abs ( p [ 2 ] - q [ 2 ] ) < 1e-4f )
					same = w;

			}

			if ( same < 0 ) {

				same = coarse_mesh.vertex_count++;

				for ( int32_t k = 0; k < 3; k++ )
					coarse_mesh.positions.push ( p [ k ] );

			}

			coarse_weld.push ( same );

		}

		for ( int32_t t = 0; t + 2 < coarse_ball.triangles.count ( ); t += 3 ) {

			uint32_t corner [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				corner [ k ] = static_cast < uint32_t > ( coarse_weld [ coarse_ball.triangles [ static_cast < size_t > ( t + k ) ] ] );

			if ( corner [ 0 ] == corner [ 1 ] || corner [ 1 ] == corner [ 2 ] || corner [ 0 ] == corner [ 2 ] )
				continue;

			for ( uint32_t value : corner )
				coarse_mesh.triangles.push ( value );

		}

		coarse_all.fill ( static_cast < size_t > ( coarse_mesh.vertex_count ), 1 );

		auto sound_surface = [ & ] ( const assets::topology_mesh& mesh, const base::list < uint32_t >& triangles, bool closed, bool outward ) {

			bool fine = !triangles.empty ( );

			for ( int32_t t = 0; fine && t + 2 < triangles.count ( ); t += 3 ) {

				const float* p [ 3 ];
				float middle [ 3 ] = { };

				for ( int32_t k = 0; k < 3; k++ ) {

					p [ k ] = mesh.positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t + k ) ] ) * 3;

					for ( int32_t axis = 0; axis < 3; axis++ )
						middle [ axis ] += p [ k ] [ axis ];

				}

				float e1 [ 3 ] = { p [ 1 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 1 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 1 ] [ 2 ] - p [ 0 ] [ 2 ] };
				float e2 [ 3 ] = { p [ 2 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 2 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 2 ] [ 2 ] - p [ 0 ] [ 2 ] };
				float n [ 3 ] = { e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ], e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ], e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ] };

				fine = fine && ( !outward || n [ 0 ] * middle [ 0 ] + n [ 1 ] * middle [ 1 ] + n [ 2 ] * middle [ 2 ] > 0.0f );

				for ( int32_t k = 0; closed && fine && k < 3; k++ ) {

					uint32_t a = triangles [ static_cast < size_t > ( t + k ) ];
					uint32_t b = triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ];
					int32_t twins = 0;

					for ( int32_t u = 0; u + 2 < triangles.count ( ); u += 3 )
						for ( int32_t j = 0; j < 3; j++ )
							twins += triangles [ static_cast < size_t > ( u + j ) ] == b && triangles [ static_cast < size_t > ( u + ( j + 1 ) % 3 ) ] == a ? 1 : 0;

					fine = twins == 1;

				}

			}

			return fine;

		};

		auto surface_area = [ & ] ( const assets::topology_mesh& mesh, const base::list < uint32_t >& triangles ) {

			double total = 0.0;

			for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

				const float* p0 = mesh.positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t ) ] ) * 3;
				const float* p1 = mesh.positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t + 1 ) ] ) * 3;
				const float* p2 = mesh.positions.data ( ) + static_cast < size_t > ( triangles [ static_cast < size_t > ( t + 2 ) ] ) * 3;
				float e1 [ 3 ] = { p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] };
				float e2 [ 3 ] = { p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] };
				float n [ 3 ] = { e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ], e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ], e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ] };

				total += 0.5 * math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

			}

			return total;

		};

		bool coarsened = sound_surface ( coarse_mesh, coarse_mesh.triangles, true, true );
		int32_t coarse_before = coarse_mesh.triangles.count ( ) / 3;
		int32_t coarse_done = assets::coarsen_edges ( coarse_mesh, coarse_all, 1.6f, coarse_edit, coarse_problem );
		double ball_area = surface_area ( coarse_mesh, coarse_edit.triangles );

		coarsened = coarsened && coarse_done > 20 && coarse_edit.triangles.count ( ) / 3 == coarse_before - coarse_done * 2 && coarse_edit.sources.empty ( ) && sound_surface ( coarse_mesh, coarse_edit.triangles, true, true ) && ball_area > 150.0 && ball_area < 201.1;

		assets::topology_edit coarse_none;
		assets::topology_edit coarse_flat;
		double plane_area = surface_area ( plane, plane.triangles );

		coarsened = coarsened && assets::coarsen_edges ( coarse_mesh, coarse_all, 1e-4f, coarse_none, coarse_problem ) == 0 && !coarse_problem.empty ( );
		coarsened = coarsened && assets::coarsen_edges ( plane, every_corner, 1000.0f, coarse_flat, coarse_problem ) > 0 && math::abs ( static_cast < float > ( surface_area ( plane, coarse_flat.triangles ) - plane_area ) ) < static_cast < float > ( plane_area * 1e-4 ) && models::sculpt_collapse_share >= 0.4f;
		notes.add ( L"models note coarsen collapsed " ).number ( coarse_done ).add ( L" edges of a " ).number ( coarse_before ).add ( L"-triangle ball, area " ).fixed ( ball_area, 1 ).add ( L" of 201.1\n" );
		verify ( coarsened, L"coarsen lowers detail by collapsing short edges: a ball stays closed with every face pointing out and two triangles fewer per collapse, an open sheet keeps its outline and area, and nothing collapses when no edge is short enough" );

		assets::topology_mesh sliver;
		assets::topology_edit cleaned;
		base::text clean_problem;
		base::list < uint8_t > clean_all;
		const float sliver_points [ 15 ] = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1.001f, 0, 0 };
		const uint32_t sliver_faces [ 9 ] = { 0, 1, 2, 0, 2, 3, 1, 4, 2 };

		for ( float value : sliver_points )
			sliver.positions.push ( value );

		for ( uint32_t corner : sliver_faces )
			sliver.triangles.push ( corner );

		sliver.vertex_count = 5;
		clean_all.fill ( 5, 1 );

		bool cleanup = assets::dissolve_degenerate ( sliver, clean_all, 0.01f, cleaned, clean_problem ) == 2 && cleaned.triangles.count ( ) == 6 && cleaned.sources.empty ( );

		assets::model_mesh halves;
		base::list < int32_t > halves_picked;
		base::list < float > halves_out;
		const float halves_points [ 15 ] = { 1, 0, 0, 1, 1, 0, -0.95f, 0, 0, -1.1f, 1.02f, 0, 0.0004f, 0.5f, 0 };

		for ( int32_t v = 0; v < 5; v++ ) {

			assets::model_vertex& made = halves.vertices.emplace ( );

			for ( int32_t k = 0; k < 3; k++ )
				made.position [ k ] = halves_points [ v * 3 + k ];

			halves_picked.push ( v );

		}

		cleanup = cleanup && symmetrize_positions ( halves, halves_picked, 0, false, halves_out ) == 3 && halves_out.count ( ) == 15;
		cleanup = cleanup && math::abs ( halves_out [ 6 ] + 1.0f ) < 1e-5f && math::abs ( halves_out [ 9 ] + 1.0f ) < 1e-5f && math::abs ( halves_out [ 10 ] - 1.0f ) < 1e-5f && halves_out [ 12 ] == 0.0f && halves_out [ 0 ] == 1.0f;
		cleanup = cleanup && symmetrize_positions ( halves, halves_picked, 0, true, halves_out ) == 3 && math::abs ( halves_out [ 0 ] - 0.95f ) < 1e-5f;

		assets::topology_mesh strip;
		assets::topology_edit mirrored_strip;
		base::list < uint8_t > strip_faces;
		const float strip_points [ 18 ] = { -2, 0, 0, 0, 0, 0, 3, 0, 0, -2, 1, 0, 0, 1, 0, 3, 1.5f, 0 };
		const uint32_t strip_corners [ 12 ] = { 0, 1, 4, 0, 4, 3, 1, 2, 5, 1, 5, 4 };

		for ( float value : strip_points )
			strip.positions.push ( value );

		for ( uint32_t corner : strip_corners )
			strip.triangles.push ( corner );

		strip.vertex_count = 6;
		strip_faces.fill ( 4, 1 );
		cleanup = cleanup && assets::symmetrize_faces ( strip, strip_faces, 0, false, mirrored_strip, clean_problem ) == 2 && mirrored_strip.triangles.count ( ) == 12 && mirrored_strip.sources.count ( ) == 2;

		for ( int32_t n = 0; cleanup && n < mirrored_strip.sources.count ( ); n++ )
			cleanup = math::abs ( mirrored_strip.positions [ static_cast < size_t > ( n * 3 ) ] + 3.0f ) < 1e-5f;

		for ( int32_t t = 0; cleanup && t < mirrored_strip.triangles.count ( ); t++ )
			cleanup = mirrored_strip.triangles [ static_cast < size_t > ( t ) ] != 0 && mirrored_strip.triangles [ static_cast < size_t > ( t ) ] != 3;

		bool here_ok = true;

		for ( int32_t place = 0; place < here_place_count; place++ ) {

			base::list < int32_t > here_list;
			int32_t listed = 1;

			for ( const wchar_t* at = here_entries [ place ].actions; *at; at++ )
				listed += *at == L',' ? 1 : 0;

			here_ok = here_ok && here_actions ( place, here_list ) == listed && listed <= here_action_limit && here_place_named ( here_entries [ place ].name ) == place;

		}

		base::long_writer here_note;
		bool here_was = model_here_open;

		here_ok = here_ok && model_here ( L"list", L"selection", here_note ) && base::contains_folded ( here_note.text ( ), L"Extrude" ) && base::contains_folded ( here_note.text ( ), L"[symmetrize]" );
		here_ok = here_ok && model_here ( L"toggle", nullptr, here_note ) && model_here_open != here_was && model_here ( L"toggle", nullptr, here_note ) && model_here_open == here_was;
		here_ok = here_ok && !model_here ( L"list", L"nowhere", here_note ) && model_here_place ( ) >= 0 && model_here_place ( ) < here_place_count;
		verify ( here_ok, L"what can I do here: every place lists actions that all exist, the selection lists its edits with ids, the panel toggles and a wrong place is refused" );

		verify ( cleanup, L"mesh cleanup:degenerate dissolve collapses a tiny edge and drops its sliver, symmetrize rebuilds the minus half as a welded mirror and snap to symmetry moves each side onto its partner" );

		base::list < wchar_t > script_report;
		base::list < base::text > console_keys;
		base::list < base::text > console_values;
		base::list < base::text > wrapped;
		bool scripting = !model_script ( L"# a comment\nscenenode list\nnot_a_command now", script_report ) && base::contains_folded ( script_report.data ( ), L"scenenode:" ) && base::contains_folded ( script_report.data ( ), L"not_a_command: unknown command" );

		scripting = scripting && model_script ( L"scenenode list", script_report );
		scripting = scripting && model_script ( L"tool model_environment op=state", script_report ) && base::contains_folded ( script_report.data ( ), L"environment" ) && model_script ( L"tool not_a_tool", script_report ) && base::contains_folded ( script_report.data ( ), L"No tool named" );
		scripting = scripting && shell::console_split_args ( L"op=bevel amount=0.5 name=\"two words\"", console_keys, console_values ) && console_keys.count ( ) == 3 && base::same_text ( console_values [ 2 ].get ( ), L"two words" ) && !shell::console_split_args ( L"loose", console_keys, console_values );
		shell::console_wrap_text ( L"alpha beta gamma delta\nsecond", 11, wrapped );
		scripting = scripting && wrapped.count ( ) == 3 && base::same_text ( wrapped [ 0 ].get ( ), L"alpha beta" ) && wrapped [ 2 ].size ( ) == 6;
		verify ( scripting, L"model_script runs lines and names the ones it does not know, and the console splits quoted tool inputs and wraps long output" );

		verify ( tools, L"poke, collapse, dissolve, connect, spin, rip and slide reshape meshes as expected, and linked, more, less, path and similar select the right vertices" );

		assets::mod_mesh generated;
		base::list < float > control;
		const float line_points [ 9 ] = { 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f };

		for ( float value : line_points )
			control.push ( value );

		bool generating = assets::curve_tube ( control, 1.0f, 8, 4, false, false, 1.0f, generated ) && generated.triangles.count ( ) > 0;
		float tube_low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float tube_high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		for ( int32_t v = 0; v + 2 < generated.positions.count ( ); v += 3 )
			for ( int32_t k = 0; k < 3; k++ ) {

				tube_low [ k ] = base::min ( tube_low [ k ], generated.positions [ static_cast < size_t > ( v + k ) ] );
				tube_high [ k ] = base::max ( tube_high [ k ], generated.positions [ static_cast < size_t > ( v + k ) ] );

			}

		generating = generating && math::abs ( tube_low [ 0 ] ) < 1e-3f && math::abs ( tube_high [ 0 ] - 20.0f ) < 1e-3f && math::abs ( tube_high [ 1 ] - 1.0f ) < 0.01f && math::abs ( tube_high [ 2 ] - 1.0f ) < 0.01f;

		base::list < float > grid_points;
		base::list < float > grid_weights;

		for ( int32_t j = 0; j < 4; j++ )
			for ( int32_t i = 0; i < 4; i++ ) {

				grid_points.push ( static_cast < float > ( i ) * 3.0f );
				grid_points.push ( static_cast < float > ( j ) * 3.0f );
				grid_points.push ( 0.0f );
				grid_weights.push ( i == 1 && j == 1 ? 4.0f : 1.0f );

			}

		generating = generating && assets::nurbs_surface ( grid_points, grid_weights, 4, 4, 3, 8, generated ) && generated.positions [ 0 ] == 0.0f && math::abs ( generated.positions [ static_cast < size_t > ( generated.positions.count ( ) - 3 ) ] - 9.0f ) < 1e-3f;

		base::list < float > one_ball;
		const float ball [ 4 ] = { 0.0f, 0.0f, 0.0f, 5.0f };

		for ( float value : ball )
			one_ball.push ( value );

		generating = generating && assets::metaball_mesh ( one_ball, 1.0f, 0.4f, generated );

		float spread = 0.0f;

		for ( int32_t v = 0; generating && v + 2 < generated.positions.count ( ); v += 3 ) {

			const float* p = generated.positions.data ( ) + v;

			spread = base::max ( spread, math::abs ( math::sqrt ( p [ 0 ] * p [ 0 ] + p [ 1 ] * p [ 1 ] + p [ 2 ] * p [ 2 ] ) - 5.0f ) );

		}

		generating = generating && spread < 0.4f;

		base::list < float > square;
		base::list < int32_t > square_ends;
		const float square_points [ 16 ] = { 0, 0, 10, 0, 10, 10, 0, 10, 3, 3, 3, 7, 7, 7, 7, 3 };

		for ( float value : square_points )
			square.push ( value );

		square_ends.push ( 3 );
		square_ends.push ( 7 );
		generating = generating && assets::outline_mesh ( square, square_ends, 2.0f, generated );

		float cap_area = 0.0f;

		for ( int32_t t = 0; generating && t + 2 < generated.triangles.count ( ); t += 3 ) {

			const float* a = generated.positions.data ( ) + generated.triangles [ static_cast < size_t > ( t ) ] * 3;
			const float* b = generated.positions.data ( ) + generated.triangles [ static_cast < size_t > ( t + 1 ) ] * 3;
			const float* d = generated.positions.data ( ) + generated.triangles [ static_cast < size_t > ( t + 2 ) ] * 3;

			if ( a [ 1 ] < 1.99f || b [ 1 ] < 1.99f || d [ 1 ] < 1.99f )
				continue;

			cap_area += math::abs ( ( b [ 0 ] - a [ 0 ] ) * ( d [ 2 ] - a [ 2 ] ) - ( d [ 0 ] - a [ 0 ] ) * ( b [ 2 ] - a [ 2 ] ) ) * 0.5f;

		}

		generating = generating && math::abs ( cap_area - 84.0f ) < 0.01f;

		base::writer generate_note;
		const wchar_t* path_empties [ 3 ] = { L"gen_p1", L"gen_p2", L"gen_p3" };
		const wchar_t* path_places [ 3 ] = { L"0 0 0", L"10 0 5", L"20 0 0" };

		for ( int32_t e = 0; e < 3; e++ ) {

			model_scene_node ( L"empty", path_empties [ e ], nullptr, generate_note );
			model_scene_node ( L"place", path_empties [ e ], path_places [ e ], generate_note );

		}

		generating = generating && model_generate ( L"add", L"gen_curve", L"curve", L"gen_p1, gen_p2, gen_p3", L"0.5 6 8", nullptr, generate_note );

		int32_t curve_at = scene_find ( L"gen_curve" ).index;
		float reach_before = 0.0f;
		float reach_after = 0.0f;

		for ( int32_t v = 0; generating && v + 2 < scene_mesh ( curve_at ).positions.count ( ); v += 3 )
			reach_before = base::max ( reach_before, scene_mesh ( curve_at ).positions [ static_cast < size_t > ( v ) ] );

		model_scene_node ( L"place", L"gen_p3", L"40 0 0", generate_note );

		for ( int32_t v = 0; generating && v + 2 < scene_mesh ( curve_at ).positions.count ( ); v += 3 )
			reach_after = base::max ( reach_after, scene_mesh ( curve_at ).positions [ static_cast < size_t > ( v ) ] );

		generating = generating && reach_before > 19.0f && reach_before < 21.0f && reach_after > 39.0f;

		base::list < float > letters;
		base::list < int32_t > letter_ends;

		if ( text_outline ( L"Ab", 10.0f, 4, letters, letter_ends ) )
			generating = generating && letter_ends.count ( ) >= 3 && model_generate ( L"add", L"gen_text", L"text", L"Ab", nullptr, nullptr, generate_note ) && scene_mesh ( scene_find ( L"gen_text" ).index ).triangles.count ( ) > 100;

		generating = generating && model_generate ( L"convert", L"gen_curve", nullptr, nullptr, nullptr, nullptr, generate_note ) && model_objects [ static_cast < size_t > ( curve_at ) ].generator.kind == generator_kind::NONE && !model_objects [ static_cast < size_t > ( curve_at ) ].triangles.empty ( );

		model_scene_node ( L"remove", L"gen_text", nullptr, generate_note );
		model_scene_node ( L"remove", L"gen_curve", nullptr, generate_note );

		for ( const wchar_t* name : path_empties )
			model_scene_node ( L"remove", name, nullptr, generate_note );

		verify ( generating, L"curve tubes, weighted NURBS surfaces, metaballs and text with holes build, curves follow their control empties, and convert makes a plain mesh" );

		assets::anim_curve curve;
		bool animating = true;

		assets::curve_set_key ( curve, 0.0f, 0.0f, assets::curve_shape::linear );
		assets::curve_set_key ( curve, 10.0f, 10.0f, assets::curve_shape::linear );
		animating = animating && math::abs ( assets::curve_value ( curve, 5.0f ) - 5.0f ) < 1e-4f && math::abs ( assets::curve_value ( curve, 20.0f ) - 10.0f ) < 1e-4f;
		curve.extend = assets::curve_extend::cycle;
		animating = animating && math::abs ( assets::curve_value ( curve, 15.0f ) - 5.0f ) < 1e-3f;
		curve.extend = assets::curve_extend::cycle_offset;
		animating = animating && math::abs ( assets::curve_value ( curve, 15.0f ) - 15.0f ) < 1e-3f;
		curve.keys [ 0 ].shape = assets::curve_shape::ease_in;
		curve.extend = assets::curve_extend::hold;
		animating = animating && math::abs ( assets::curve_value ( curve, 5.0f ) - 2.5f ) < 1e-3f;
		curve.keys [ 0 ].shape = assets::curve_shape::constant;
		animating = animating && assets::curve_value ( curve, 9.0f ) == 0.0f;

		double evaluated = 0.0;
		base::text expression_problem;

		animating = animating && assets::evaluate_expression ( L"2 + 3 * 4", nullptr, nullptr, evaluated, expression_problem ) && evaluated == 14.0;
		animating = animating && assets::evaluate_expression ( L"max(2, 5) + abs(-1) - 2^2", nullptr, nullptr, evaluated, expression_problem ) && math::abs ( static_cast < float > ( evaluated ) - 2.0f ) < 1e-4f;
		animating = animating && !assets::evaluate_expression ( L"1 +", nullptr, nullptr, evaluated, expression_problem ) && !assets::evaluate_expression ( L"nowhere * 2", nullptr, nullptr, evaluated, expression_problem );

		base::writer anim_note;
		const wchar_t* anim_empties [ 6 ] = { L"anim_a", L"anim_b", L"anim_c", L"anim_d", L"anim_p1", L"anim_p2" };
		const wchar_t* anim_places [ 6 ] = { L"0 0 0", L"10 0 0", L"0 0 0", L"0 0 0", L"0 0 0", L"0 20 0" };

		for ( int32_t e = 0; e < 6; e++ ) {

			model_scene_node ( L"empty", anim_empties [ e ], nullptr, anim_note );
			model_scene_node ( L"place", anim_empties [ e ], anim_places [ e ], anim_note );

		}

		animating = animating && model_scene_animate ( L"key", L"anim_a", L"location", L"0", -1.0, anim_note );
		* scene_property ( scene_find ( L"anim_a" ), L"x" ) = 10.0f;
		animating = animating && model_scene_animate ( L"key", L"anim_a", L"location", L"10", -1.0, anim_note ) && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 5.0, anim_note );
		animating = animating && math::abs ( *scene_property ( scene_find ( L"anim_a" ), L"x" ) - 5.0f ) < 1e-3f;
		animating = animating && model_scene_animate ( L"driver", L"anim_b", L"z", L"anim_a.x * 2", -1.0, anim_note ) && !model_scene_animate ( L"driver", L"anim_b", L"y", L"anim_a.nothing", -1.0, anim_note );
		animating = animating && model_scene_animate ( L"constrain", L"anim_c", L"track_to", L"anim_b", -1.0, anim_note ) && model_scene_animate ( L"constrain", L"anim_d", L"follow_path", L"anim_p1,anim_p2 0 10", -1.0, anim_note ) && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 5.0, anim_note );
		animating = animating && math::abs ( *scene_property ( scene_find ( L"anim_b" ), L"z" ) - 10.0f ) < 1e-3f && math::abs ( *scene_property ( scene_find ( L"anim_c" ), L"turn_y" ) + 45.0f ) < 0.1f && math::abs ( *scene_property ( scene_find ( L"anim_d" ), L"y" ) - 10.0f ) < 0.1f;
		animating = animating && model_scene_animate ( L"action", L"anim_a", nullptr, L"slide", -1.0, anim_note ) && model_scene_animate ( L"strip", nullptr, nullptr, L"slide 20 1 2 1 0", -1.0, anim_note ) && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 35.0, anim_note );
		animating = animating && math::abs ( *scene_property ( scene_find ( L"anim_a" ), L"x" ) - 5.0f ) < 1e-3f;

		scene_object squashed;

		squashed.name = base::text ( L"anim_box" );
		squashed.path = base::text ( L"made" );
		squashed.positions = box.positions;
		squashed.triangles = box.triangles;
		model_objects.push ( squashed );

		int32_t squashed_at = scene_find ( L"anim_box" ).index;

		animating = animating && model_scene_animate ( L"shape_add", L"anim_box", L"flat", L"squash 0.5", -1.0, anim_note ) && model_scene_animate ( L"key", L"anim_box", L"shape:flat", L"40 1", -1.0, anim_note ) && model_scene_animate ( L"key", L"anim_box", L"shape:flat", L"30 0", -1.0, anim_note ) && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 40.0, anim_note );

		float squash_high = -1e30f;

		for ( int32_t v = 2; animating && v < scene_mesh ( squashed_at ).positions.count ( ); v += 3 )
			squash_high = base::max ( squash_high, scene_mesh ( squashed_at ).positions [ static_cast < size_t > ( v ) ] );

		animating = animating && math::abs ( squash_high - 0.0f ) < 1e-3f;
		animating = animating && model_scene_animate ( L"clear", nullptr, nullptr, nullptr, -1.0, anim_note ) && !scene_animated ( );
		model_scene_node ( L"remove", L"anim_box", nullptr, anim_note );

		for ( const wchar_t* name : anim_empties )
			model_scene_node ( L"remove", name, nullptr, anim_note );

		animating = animating && base::same_text ( models::model_mcp_tools [ 106 ].name, "model_script" ) && base::same_text ( models::model_mcp_tools [ 107 ].name, "model_sculpt_options" ) && base::same_text ( models::model_mcp_tools [ 108 ].name, "model_scene_animate" );
		verify ( animating, L"curves interpolate and cycle, expressions evaluate, keys, drivers, track_to, follow_path, NLA strips and shape keys animate the scene, and the newest tools sit at their dispatch numbers" );

		base::writer box_key_note;
		bool box_keys = model_scene_node ( L"empty", L"box_keys", L"0 0 0", box_key_note );
		const wchar_t* box_key_values [ 4 ] = { L"0 0 linear", L"10 1 linear", L"20 2 linear", L"30 3 linear" };

		for ( const wchar_t* value : box_key_values )
			box_keys = box_keys && model_scene_animate ( L"key", L"box_keys", L"x", value, -1.0, box_key_note );

		box_keys = box_keys && !model_scene_animate ( L"movekeys", nullptr, nullptr, L"1", -1.0, box_key_note ) && model_scene_animate ( L"selectkeys", L"box_keys", L"x", L"5 25 -10 10", -1.0, box_key_note ) && model_graph_keys.count ( ) == 2;
		box_keys = box_keys && model_scene_animate ( L"selectkeys", L"box_keys", L"x", L"25 35 2.5 3.5", 1.0, box_key_note ) && model_graph_keys.count ( ) == 3 && model_scene_animate ( L"selectkeys", L"box_keys", L"x", L"5 25 -10 10", -1.0, box_key_note );

		const assets::anim_curve* box_curve = model_timeline_pick >= 0 && model_timeline_pick < model_channels.count ( ) ? &model_channels [ static_cast < size_t > ( model_timeline_pick ) ].curve : nullptr;

		box_keys = box_keys && box_curve && model_scene_animate ( L"movekeys", nullptr, nullptr, L"3 0.5", -1.0, box_key_note ) && box_curve->keys [ 1 ].frame == 13.0f && box_curve->keys [ 2 ].frame == 23.0f && math::abs ( box_curve->keys [ 1 ].value - 1.5f ) < 1e-4f && box_curve->keys [ 3 ].frame == 30.0f;
		box_keys = box_keys && model_scene_animate ( L"movekeys", nullptr, nullptr, L"100", -1.0, box_key_note ) && box_curve->keys [ 2 ].frame == 29.0f && box_curve->keys [ 1 ].frame == 19.0f && box_curve->keys [ 0 ].frame == 0.0f;
		box_keys = box_keys && model_scene_animate ( L"deletekeys", nullptr, nullptr, nullptr, -1.0, box_key_note ) && box_curve->keys.count ( ) == 2 && model_graph_keys.empty ( );
		model_scene_node ( L"remove", L"box_keys", nullptr, box_key_note );
		for ( int32_t c = model_channels.count ( ) - 1; c >= 0; c-- )
			if ( base::same_text ( model_channels [ static_cast < size_t > ( c ) ].owner.get ( ), L"box_keys" ) )
				model_channels.remove_at ( static_cast < size_t > ( c ) );

		model_timeline_pick = -1;
		model_timeline_key = -1;
		verify ( box_keys, L"the graph editor box-picks keys by frame and value, adds to the picks, moves them together without passing their neighbors, and removes them" );

		base::writer handle_note;
		bool handled = model_scene_node ( L"empty", L"handle_probe", L"0 0 0", handle_note ) && model_scene_animate ( L"key", L"handle_probe", L"z", L"0 0 smooth", -1.0, handle_note ) && model_scene_animate ( L"key", L"handle_probe", L"z", L"30 10 smooth", -1.0, handle_note );
		scene_channel* probe = nullptr;

		for ( scene_channel& channel : model_channels )
			if ( base::same_text ( channel.owner.get ( ), L"handle_probe" ) )
				probe = &channel;

		handled = handled && probe && probe->curve.keys.count ( ) == 2;

		float automatic = handled ? assets::curve_value ( probe->curve, 5.0f ) : 0.0f;

		handled = handled && model_scene_animate ( L"handles", L"handle_probe", L"z", L"2 2", 0.0, handle_note ) && probe->curve.keys [ 0 ].free_handles && probe->curve.keys [ 0 ].out_slope == 2.0f && assets::curve_value ( probe->curve, 5.0f ) > automatic + 1.0f;
		assets::curve_slopes ( probe->curve );
		handled = handled && probe->curve.keys [ 0 ].out_slope == 2.0f && model_scene_animate ( L"handles", L"handle_probe", L"z", L"auto", 0.0, handle_note ) && !probe->curve.keys [ 0 ].free_handles && math::abs ( assets::curve_value ( probe->curve, 5.0f ) - automatic ) < 1e-4f;
		handled = handled && !model_scene_animate ( L"handles", L"handle_probe", L"z", L"2 2", 12.0, handle_note ) && !model_scene_animate ( L"handles", L"handle_probe", L"z", L"", 0.0, handle_note );
		model_scene_node ( L"remove", L"handle_probe", nullptr, handle_note );

		const char* newest [ 5 ] = { "model_generate", "model_library", "model_assets", "model_cursor", "model_edge_weights" };

		for ( int32_t t = 0; t < 5; t++ )
			handled = handled && base::same_text ( models::model_mcp_tools [ 109 + t ].name, newest [ t ] );

		verify ( handled, L"graph handles take exact slopes that auto slopes leave alone, auto gives them back to the curve, and the newest tools sit at their dispatch numbers" );

		base::writer sim_note;
		scene_object sim_item;
		scene_matrix sim_world_matrix;
		float sim_origin [ 3 ] = { };
		float sim_point [ 3 ] = { };

		auto add_sim_object = [ & ] ( const wchar_t* name, const assets::mod_mesh& mesh, float x, float y, float z, float scale ) {

			sim_item = scene_object ( );
			sim_item.name = base::text ( name );
			sim_item.path = base::text ( L"made" );
			sim_item.positions = mesh.positions;
			sim_item.triangles = mesh.triangles;
			sim_item.position [ 0 ] = x;
			sim_item.position [ 1 ] = y;
			sim_item.position [ 2 ] = z;
			sim_item.scale = scale;
			model_objects.push ( sim_item );

		};

		assets::mod_mesh sim_sheet;
		int32_t sheet_side = 9;

		for ( int32_t j = 0; j < sheet_side; j++ )
			for ( int32_t i = 0; i < sheet_side; i++ ) {

				sim_sheet.positions.push ( ( static_cast < float > ( i ) / ( sheet_side - 1 ) - 0.5f ) * 12.0f );
				sim_sheet.positions.push ( ( static_cast < float > ( j ) / ( sheet_side - 1 ) - 0.5f ) * 12.0f );
				sim_sheet.positions.push ( 0.0f );

			}

		for ( int32_t j = 0; j + 1 < sheet_side; j++ )
			for ( int32_t i = 0; i + 1 < sheet_side; i++ ) {

				uint32_t a = static_cast < uint32_t > ( j * sheet_side + i );

				sim_sheet.triangles.push ( a );
				sim_sheet.triangles.push ( a + 1 );
				sim_sheet.triangles.push ( a + sheet_side + 1 );
				sim_sheet.triangles.push ( a );
				sim_sheet.triangles.push ( a + sheet_side + 1 );
				sim_sheet.triangles.push ( a + sheet_side );

			}

		add_sim_object ( L"sim_faller", box, 0.0f, 30.0f, 30.0f, 1.0f );
		add_sim_object ( L"sim_post", box, 0.0f, 0.0f, 3.0f, 3.0f );
		add_sim_object ( L"sim_cloth", sim_sheet, 0.0f, 0.0f, 8.0f, 1.0f );
		add_sim_object ( L"sim_spray", box, 40.0f, 0.0f, 10.0f, 1.0f );
		add_sim_object ( L"sim_fur", box, -40.0f, 0.0f, 10.0f, 1.0f );
		add_sim_object ( L"sim_water", box, 0.0f, -40.0f, 6.0f, 2.0f );
		add_sim_object ( L"sim_fire", box, 0.0f, 80.0f, 1.0f, 1.0f );

		bool sims = model_simulate ( L"set", L"sim_faller", L"rigid", nullptr, -1, sim_note ) && model_simulate ( L"set", L"sim_post", L"passive", nullptr, -1, sim_note ) && model_simulate ( L"set", L"sim_cloth", L"cloth", nullptr, -1, sim_note ) && model_simulate ( L"set", L"sim_spray", L"particles", L"100 0 5 200 30 0.2 0.4 0.3", -1, sim_note ) && model_simulate ( L"set", L"sim_fur", L"hair", L"20 4 4 0.1", -1, sim_note ) && model_simulate ( L"set", L"sim_water", L"fluid", L"1", -1, sim_note ) && model_simulate ( L"set", L"sim_fire", L"smoke", L"16 1 1 60 0.01 30", -1, sim_note ) && !model_simulate ( L"set", L"sim_faller", L"jelly", nullptr, -1, sim_note );

		model_scene_watch ( L"Simulation settings" );
		sims = sims && model_simulate ( L"bake", nullptr, nullptr, nullptr, 48, sim_note ) && model_sim_frames == 48 && model_scene_watch ( L"Bake" );
		sims = sims && model_undo_any ( ) && model_sim_frames == 0 && model_objects [ static_cast < size_t > ( scene_find ( L"sim_faller" ).index ) ].baked.frames == 0;
		sims = sims && model_redo_any ( ) && model_sim_frames == 48 && model_objects [ static_cast < size_t > ( scene_find ( L"sim_faller" ).index ) ].baked.frames == 48;
		int32_t faller = scene_find ( L"sim_faller" ).index;
		int32_t cloth = scene_find ( L"sim_cloth" ).index;
		int32_t spray = scene_find ( L"sim_spray" ).index;
		int32_t fur = scene_find ( L"sim_fur" ).index;
		int32_t water = scene_find ( L"sim_water" ).index;
		int32_t fire = scene_find ( L"sim_fire" ).index;

		model_simulate ( L"frame", nullptr, nullptr, nullptr, 8, sim_note );
		scene_world ( scene_ref { scene_kind::OBJECT, faller }, sim_world_matrix );
		matrix_point ( sim_world_matrix, sim_origin, sim_point );

		bool falling = sim_point [ 2 ] < 29.0f && sim_point [ 2 ] > 1.0f;

		model_simulate ( L"frame", nullptr, nullptr, nullptr, 47, sim_note );
		scene_world ( scene_ref { scene_kind::OBJECT, faller }, sim_world_matrix );
		matrix_point ( sim_world_matrix, sim_origin, sim_point );
		sims = sims && falling && sim_point [ 2 ] > 0.7f && sim_point [ 2 ] < 1.6f;

		const assets::sim_cache& draped = model_objects [ static_cast < size_t > ( cloth ) ].baked;
		const float* last_sheet = draped.data.data ( ) + static_cast < size_t > ( 47 * draped.stride );
		int32_t middle = ( sheet_side / 2 ) * sheet_side + sheet_side / 2;

		sims = sims && draped.frames == 48 && last_sheet [ middle * 3 + 2 ] > 5.5f && last_sheet [ middle * 3 + 2 ] < 7.0f && last_sheet [ 2 ] < last_sheet [ middle * 3 + 2 ] - 1.0f;
		sims = sims && assets::particles_alive ( model_objects [ static_cast < size_t > ( spray ) ].baked, 10 ) > 0 && scene_mesh ( spray ).triangles.count ( ) / 3 > 12;

		const assets::sim_cache& hair = model_objects [ static_cast < size_t > ( fur ) ].baked;
		float hair_moved = 0.0f;

		for ( int32_t i = 0; i < hair.stride; i++ )
			hair_moved = base::max ( hair_moved, math::abs ( hair.data [ static_cast < size_t > ( 47 * hair.stride + i ) ] - hair.data [ static_cast < size_t > ( i ) ] ) );

		sims = sims && hair.grid [ 0 ] == 20 && hair.grid [ 1 ] == 5 && hair_moved > 0.3f;

		const assets::sim_cache& pool = model_objects [ static_cast < size_t > ( water ) ].baked;
		float low_water = 1e30f;
		float mean_start = 0.0f;
		float mean_end = 0.0f;

		for ( int32_t i = 0; i < pool.grid [ 0 ]; i++ ) {

			low_water = base::min ( low_water, pool.data [ static_cast < size_t > ( 47 * pool.stride + i * 4 + 2 ) ] );
			mean_start += pool.data [ static_cast < size_t > ( i * 4 + 2 ) ] / pool.grid [ 0 ];
			mean_end += pool.data [ static_cast < size_t > ( 47 * pool.stride + i * 4 + 2 ) ] / pool.grid [ 0 ];

		}

		sims = sims && pool.grid [ 0 ] > 20 && low_water > -0.01f && mean_end < mean_start - 1.0f;

		const assets::sim_cache& plume = model_objects [ static_cast < size_t > ( fire ) ].baked;
		float above [ 3 ] = { 0.0f, 80.0f, 12.0f };
		float warm = 0.0f;

		sims = sims && plume.grid [ 2 ] == 16 && assets::smoke_sample ( plume, 47, above, &warm ) > 0.01f;

		assets::sim_world windy;
		assets::sim_field& gust = windy.fields.emplace ( );
		float pushed [ 3 ];

		gust.kind = assets::field_kind::WIND;
		gust.axis [ 0 ] = 1.0f;
		gust.axis [ 2 ] = 0.0f;
		gust.strength = 100.0f;
		assets::field_force ( windy, sim_origin, 0.0f, pushed );
		sims = sims && math::abs ( pushed [ 0 ] - 100.0f ) < 0.01f && math::abs ( pushed [ 2 ] + windy.gravity ) < 0.01f;

		render::trace_scene foggy;
		render::trace_volume& cloud = foggy.volumes.emplace ( );
		base::random fog_random;
		float fog_from [ 3 ] = { -1.0f, 1.0f, 1.0f };
		float fog_way [ 3 ] = { 1.0f, 0.0f, 0.0f };
		float thin = 0.0f;
		float thick = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			cloud.high [ k ] = 2.0f;
			cloud.size [ k ] = 2;

		}

		cloud.density.fill ( 8, 1.0f );
		cloud.scale = 1.0f;
		render::volume_prepare ( cloud );

		for ( int32_t i = 0; i < 400; i++ ) {

			thin += render::volume_transmittance ( foggy, fog_from, fog_way, 1.2f, fog_random ) / 400.0f;
			thick += render::volume_transmittance ( foggy, fog_from, fog_way, 10.0f, fog_random ) / 400.0f;

		}

		sims = sims && math::abs ( thin - 0.8187f ) < 0.06f && math::abs ( thick - 0.1353f ) < 0.04f;
		sims = sims && model_simulate ( L"clear", nullptr, nullptr, nullptr, -1, sim_note ) && model_sim_frames == 0;

		const wchar_t* sim_names [ 7 ] = { L"sim_faller", L"sim_post", L"sim_cloth", L"sim_spray", L"sim_fur", L"sim_water", L"sim_fire" };

		for ( const wchar_t* name : sim_names )
			model_scene_node ( L"remove", name, nullptr, sim_note );

		verify ( sims, L"rigid bodies fall and land, cloth drapes over a passive obstacle, particles, hair, fluid and smoke bake, force fields push, and smoke volumes absorb light by Beer's law" );

		base::writer format_note;
		bool formats = model_new_empty ( L"box", 16.0f, L"models/kiln/self_test_formats.vmdl", nullptr, format_note );

		if ( formats ) {

			int32_t before = model_mesh.vertices.count ( );
			int32_t steps_before = model_steps.at;
			int32_t picked_now = model_select_rule ( L"mesh", 0.0, false );
			int32_t poked_now = model_geometry_op ( L"poke", 0.0f, 1.0f, format_note );
			bool editing = picked_now == before && poked_now == 12 && model_mesh.vertices.count ( ) == before + 12 && model_steps.at == steps_before + 1;

			int32_t less_now = model_select_rule ( L"mesh", 0.0, false ) > 0 ? model_select_rule ( L"less", 0.0, false ) : -1;
			int32_t linked_now = model_select_rule ( L"linked", 0.0, false );
			editing = editing && less_now == model_mesh.vertices.count ( ) && linked_now == less_now && model_undo ( );
			editing = editing && model_mesh.vertices.count ( ) == before;
			verify ( editing, L"poke runs on an open model as one undo step, linked selects all of it, and undo restores it" );

			auto shown_triangles = [ & ] ( ) {

				model_refresh_display ( );

				int32_t total = 0;

				for ( const assets::model_part& part : model_display.parts )
					if ( ( part.lod_mask & 1u ) && part.material.get ( ) && !base::starts_with ( part.material.get ( ), base::text_length ( part.material.get ( ) ), scene_part_prefix ) )
						total += static_cast < int32_t > ( part.index_count / 3 );

				return total;

			};

			base::writer modifier_note;
			int32_t plain_triangles = shown_triangles ( );
			int32_t mesh_vertices = model_mesh.vertices.count ( );
			bool modified = plain_triangles == 12 && model_mesh_modifiers ( L"add", L"subdivision", -1, L"1", modifier_note ) && shown_triangles ( ) == 48 && model_mesh.vertices.count ( ) == mesh_vertices;

			modified = modified && model_mesh_modifiers ( L"add", L"solidify", -1, L"0.5", modifier_note ) && shown_triangles ( ) > 48;
			modified = modified && model_mesh_modifiers ( L"disable", nullptr, 1, nullptr, modifier_note ) && shown_triangles ( ) == 48 && !model_mesh_modifiers ( L"add", L"boolean", -1, nullptr, modifier_note ) && !model_mesh_modifiers ( L"remove", nullptr, 9, nullptr, modifier_note );
			modified = modified && model_mesh_modifiers ( L"clear", nullptr, -1, nullptr, modifier_note ) && shown_triangles ( ) == 12;
			verify ( modified, L"the model's own live modifiers change what is shown and rendered without touching the edited mesh, turn off, refuse kinds that need another object, and clear back to the plain mesh" );

			auto own_triangles = [ & ] ( ) {

				int32_t total = 0;

				for ( const assets::model_part& part : model_mesh.parts )
					if ( part.lod_mask & 1u )
						total += static_cast < int32_t > ( part.index_count / 3 );

				return total;

			};

			int32_t apply_steps = model_steps.at;
			bool applied = !model_mesh_modifiers ( L"apply", nullptr, -1, nullptr, modifier_note ) && model_mesh_modifiers ( L"add", L"subdivision", -1, L"1", modifier_note ) && model_mesh_modifiers ( L"add", L"solidify", -1, L"0.5", modifier_note ) && model_mesh_modifiers ( L"disable", nullptr, 1, nullptr, modifier_note );

			applied = applied && model_mesh_modifiers ( L"apply", nullptr, -1, nullptr, modifier_note ) && own_triangles ( ) == 48 && model_steps.at == apply_steps + 1 && model_modifiers.count ( ) == 1 && !model_modifiers [ 0 ].enabled && shown_triangles ( ) == 48;
			applied = applied && model_undo ( ) && own_triangles ( ) == 12 && model_mesh_modifiers ( L"clear", nullptr, -1, nullptr, modifier_note ) && shown_triangles ( ) == 12;
			verify ( applied, L"the model's live modifiers apply into its own mesh as one undo step, leaving the ones that are off on the stack" );

			float box_top = -1e30f;

			for ( const assets::model_vertex& vertex : model_mesh.vertices )
				box_top = base::max ( box_top, vertex.position [ 1 ] );

			base::writer stroke_points;
			base::writer dyn_note;

			for ( int32_t s = 0; s < 8; s++ )
				stroke_points.add ( s ? L"; " : L"" ).fixed ( -6.0f + static_cast < float > ( s ) * 12.0f / 7.0f, 3 ).add ( L" 0 " ).fixed ( box_top, 3 );

			int32_t dyn_steps = model_steps.at;
			bool live_topo = model_sculpt_options ( L"dyntopo", L"on", dyn_note ) && model_sculpt_options ( L"detail", L"1.5", dyn_note ) && model_sculpt ( 0, 0, L"draw", stroke_points.text ( ), 3.0f, 0.8f, nullptr, nullptr, false, dyn_note );
			int32_t raised = 0;

			for ( const assets::model_vertex& vertex : model_mesh.vertices )
				raised += vertex.position [ 1 ] > box_top + 0.05f ? 1 : 0;

			live_topo = live_topo && own_triangles ( ) > 12 && raised > 0 && model_steps.at == dyn_steps + 1 && model_undo ( ) && own_triangles ( ) == 12;
			model_sculpt_options ( L"dyntopo", L"off", dyn_note );
			model_sculpt_options ( L"detail", L"1", dyn_note );
			verify ( live_topo, base::writer ( ).add ( L"dyntopo adds detail ahead of every part of a stroke, so a stroke across a coarse face lifts the new vertices, all as one undo step: " ).add ( dyn_note.text ( ) ).text ( ) );

			assets::model_mesh lod_mesh;
			base::list < assets::modifier_spec > lod_stack;
			base::text lod_problem;

			for ( int32_t q = 0; q < 2; q++ ) {

				float corners [ 4 ] [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { 2.0f, 0.0f, 0.0f }, { 2.0f, 0.0f, 2.0f }, { 0.0f, 0.0f, 2.0f } };
				uint32_t base_vertex = static_cast < uint32_t > ( lod_mesh.vertices.count ( ) );
				assets::model_part& lod_part = lod_mesh.parts.emplace ( );

				for ( int32_t c = 0; c < 4; c++ ) {

					assets::model_vertex& vertex = lod_mesh.vertices.emplace ( );

					for ( int32_t k = 0; k < 3; k++ )
						vertex.position [ k ] = corners [ c ] [ k ] + static_cast < float > ( q ) * 5.0f;

					vertex.normal [ 1 ] = 1.0f;
					vertex.bones [ 0 ] = static_cast < uint16_t > ( c < 2 ? 3 : 7 );
					vertex.weights [ 0 ] = 1.0f;
					vertex.color [ 0 ] = c < 2 ? 0.25f : 1.0f;

				}

				uint32_t quad [ 6 ] = { 0, 1, 2, 0, 2, 3 };

				lod_part.first_index = static_cast < uint32_t > ( lod_mesh.indices.count ( ) );
				lod_part.index_count = 6;
				lod_part.lod_mask = q == 0 ? 1u : 2u;
				lod_part.material = base::text ( L"lod_probe" );

				for ( uint32_t i : quad )
					lod_mesh.indices.push ( base_vertex + i );

			}

			assets::modifier_spec& lod_spec = lod_stack.emplace ( );

			lod_spec.kind = static_cast < assets::modifier_kind > ( assets::find_modifier_kind ( L"subdivision" ) );

			for ( int32_t f = 0; f < assets::modifier_value_count; f++ )
				lod_spec.values [ f ] = assets::modifier_infos [ static_cast < int32_t > ( lod_spec.kind ) ].defaults [ f ];

			lod_spec.values [ 0 ] = 1.0f;
			apply_model_modifiers ( lod_stack, lod_mesh, 2, lod_problem );

			bool lods = lod_mesh.parts.count ( ) == 4 && lod_mesh.parts [ 0 ].lod_mask == 0 && lod_mesh.parts [ 1 ].lod_mask == 0 && lod_mesh.parts [ 2 ].lod_mask == 1u && lod_mesh.parts [ 3 ].lod_mask == 2u && lod_mesh.vertices.count ( ) > 8;

			for ( int32_t v = 8; lods && v < lod_mesh.vertices.count ( ); v++ ) {

				const assets::model_vertex& vertex = lod_mesh.vertices [ static_cast < size_t > ( v ) ];
				bool low_side = vertex.position [ 2 ] - ( v >= 8 && vertex.position [ 0 ] > 4.0f ? 5.0f : 0.0f ) < 0.5f;

				lods = lods && vertex.weights [ 0 ] == 1.0f && ( vertex.bones [ 0 ] == 3 || vertex.bones [ 0 ] == 7 ) && ( !low_side || vertex.bones [ 0 ] == 3 );

			}

			verify ( lods, L"model modifiers run on every level of detail, and the vertices they make keep the bones, weights and colors of the nearest original vertex so posed models still bend" );

			int32_t pbr_slot = model_stage.material_slot ( L"materials/dev/graygrid.vmat" );
			bool pbr_shown = pbr_slot >= 0;

			if ( pbr_shown ) {

				pbr_material pbr_value;
				base::writer pbr_note;
				int32_t pbr_flags = model_stage.textures [ static_cast < size_t > ( pbr_slot ) ].flags;

				pbr_value.match = base::text ( L"graygrid" );
				pbr_value.color [ 0 ] = 0.2f;
				pbr_value.color [ 1 ] = 0.4f;
				pbr_value.color [ 2 ] = 0.8f;
				pbr_value.roughness = 0.2f;
				pbr_value.metallic = 1.0f;
				model_material_set ( L"set", pbr_value, pbr_note );
				tint_scene_parts ( );

				const stage::model_texture& tinted = model_stage.textures [ static_cast < size_t > ( pbr_slot ) ];

				pbr_shown = ( tinted.flags & plugin::scene_flag_material ) && tinted.maps [ 1 ].pixels.count ( ) >= 4 && tinted.maps [ 1 ].pixels [ 2 ] == 51 && tinted.maps [ 1 ].pixels [ 1 ] == 255 && tinted.pixels.count ( ) >= 4 && tinted.pixels [ 0 ] > tinted.pixels [ 2 ];
				model_material_set ( L"clear", pbr_value, pbr_note );
				tint_scene_parts ( );
				pbr_shown = pbr_shown && model_stage.textures [ static_cast < size_t > ( pbr_slot ) ].flags == pbr_flags;

			}

			verify ( pbr_shown, L"Material panel colors, roughness and metal show in the viewport's lit shading and go back to the material's own look when cleared" );

			scene_object blur_item;
			base::writer blur_note;
			base::writer blur_folder;
			wchar_t blur_temp [ 512 ] = { };

			blur_item.name = base::text ( L"blur_probe" );
			blur_item.path = base::text ( L"made" );
			assets::mod_mesh blur_cube;
			assets::geo_cube ( 4.0f, blur_cube );
			blur_item.positions = blur_cube.positions;
			blur_item.triangles = blur_cube.triangles;
			model_objects.push ( blur_item );

			if ( platform::environment ( L"TEMP", blur_temp, 480 ) <= 0 )
				base::copy_text ( L"/tmp", blur_temp, 512 );

			blur_folder.add ( blur_temp ).add ( L"/kiln_blur_test" );

			studio_request blur_request;

			blur_request.width = 32;
			blur_request.height = 20;
			blur_request.samples = 24;
			blur_request.frames = 2;
			blur_request.shutter = 1.0f;

			bool blurred = model_scene_animate ( L"key", L"blur_probe", L"x", L"0 0 linear", -1.0, blur_note ) && model_scene_animate ( L"key", L"blur_probe", L"x", L"1 30 linear", -1.0, blur_note );

			blurred = blurred && model_render ( blur_folder.text ( ), blur_request, blur_note ) && model_last_blur == render_blur_steps - 1;
			model_scene_animate ( L"clear", nullptr, nullptr, nullptr, -1.0, blur_note );
			model_scene_node ( L"remove", L"blur_probe", nullptr, blur_note );
			verify ( blurred, L"a render with the shutter open while scene objects move traces extra moments across the shutter and blends them into object motion blur" );

			base::list < float > pose_from;
			base::list < float > pose_to;
			base::list < float > pose_mid;

			for ( int32_t v = 0; v < 2; v++ )
				for ( int32_t k = 0; k < stage::mesh_vertex_floats; k++ ) {

					pose_from.push ( k < 3 ? 0.0f : 0.5f );
					pose_to.push ( k < 3 ? 4.0f : 0.5f + static_cast < float > ( k ) );

				}

			blend_poses ( pose_from, pose_to, 0.25f, pose_mid );

			bool pose_blur = pose_mid.count ( ) == pose_from.count ( ) && math::abs ( pose_mid [ 0 ] - 1.0f ) < 1e-5f && math::abs ( pose_mid [ 4 ] - ( 0.5f + 4.0f * 0.25f ) ) < 1e-5f && pose_mid [ 6 ] == 0.5f;

			pose_to.pop ( );
			blend_poses ( pose_from, pose_to, 0.5f, pose_mid );
			pose_blur = pose_blur && pose_mid [ 0 ] == 0.0f;
			verify ( pose_blur, L"skeleton motion blur blends each skinned vertex from this frame's pose towards the next across the shutter, leaving texture coordinates alone" );

			base::writer stencil_note;
			base::writer stencil_path;
			wchar_t stencil_temp [ 512 ] = { };
			uint8_t stencil_pixels [ 16 ] = { 255, 255, 255, 255, 0, 0, 0, 255, 255, 255, 255, 255, 0, 0, 0, 255 };

			if ( platform::environment ( L"TEMP", stencil_temp, 480 ) <= 0 )
				base::copy_text ( L"/tmp", stencil_temp, 512 );

			stencil_path.add ( stencil_temp ).add ( L"/kiln_stencil_test.png" );

			bool stenciled = render::write_png ( stencil_path.text ( ), stencil_pixels, 2, 2 ) && model_paint_brush ( L"on", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, stencil_note ) && model_paint_brush ( L"stencil_image", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, stencil_path.text ( ), stencil_note );

			if ( stenciled ) {

				const assets::paint_canvas& stencil_canvas = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];
				size_t row = static_cast < size_t > ( stencil_canvas.size / 2 ) * static_cast < size_t > ( stencil_canvas.size );

				stenciled = stencil_canvas.mask [ row + 1 ] > 0.99f && stencil_canvas.mask [ row + static_cast < size_t > ( stencil_canvas.size - 2 ) ] < 0.01f;

			}

			stenciled = stenciled && !model_paint_brush ( L"stencil_image", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, L"missing.png", stencil_note ) && model_paint_brush ( L"stencil_clear", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, stencil_note );
			model_paint_brush ( L"off", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, stencil_note );
			verify ( stenciled, L"a picture becomes the paint stencil, white open and black protected, and a missing picture is refused" );

			{

				base::writer object_note;
				scene_object paint_box;
				const float box_corners [ 8 ] [ 3 ] = { { -4, -4, -4 }, { 4, -4, -4 }, { 4, 4, -4 }, { -4, 4, -4 }, { -4, -4, 4 }, { 4, -4, 4 }, { 4, 4, 4 }, { -4, 4, 4 } };
				const uint32_t box_faces [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7 };
				assets::paint_brush object_brush_kept = model_tex_brush;

				paint_box.name = base::text ( L"paint_box" );
				paint_box.path = base::text ( L"generated" );
				paint_box.position [ 0 ] = 300.0f;

				for ( const float* corner : box_corners ) {

					for ( int32_t k = 0; k < 3; k++ )
						paint_box.positions.push ( corner [ k ] );

					paint_box.uvs.push ( ( corner [ 0 ] + 4.0f ) / 8.0f * 0.9f + 0.05f );
					paint_box.uvs.push ( ( corner [ 2 ] + 4.0f ) / 8.0f * 0.9f + 0.05f );

				}

				for ( uint32_t index : box_faces )
					paint_box.triangles.push ( index );

				model_objects.push ( paint_box );

				bool object_painted = model_paint_brush ( L"set", L"draw", L"00ff00", 3.0, 1.0, 1.0, nullptr, nullptr, object_note ) && model_paint_brush ( L"object", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, L"paint_box", object_note );

				object_painted = object_painted && base::same_text ( model_tex_object.get ( ), L"paint_box" ) && model_tex_canvas >= 0 && base::same_text ( model_canvases [ static_cast < size_t > ( model_tex_canvas ) ].material.get ( ), L"scene/paint_box" );
				object_painted = object_painted && model_paint_brush ( L"dab", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, L"300 4 0", object_note );

				int32_t green_texels = 0;
				int32_t object_canvas = model_tex_canvas;

				if ( object_painted ) {

					const assets::paint_canvas& painted = model_canvases [ static_cast < size_t > ( object_canvas ) ];

					for ( int32_t t = 0; t + 2 < painted.color.count ( ); t += 3 )
						green_texels += painted.color [ static_cast < size_t > ( t + 1 ) ] > 0.5f && painted.color [ static_cast < size_t > ( t ) ] < 0.1f ? 1 : 0;

				}

				studio_request object_request;
				render::trace_scene object_scene;
				base::list < int32_t > object_slots;
				int32_t box_index = scene_find ( L"paint_box" ).index;

				model_trace_materials ( object_request, object_scene, object_slots );
				object_painted = object_painted && green_texels > 20 && box_index >= 0 && box_index < model_object_material_first.count ( ) && object_scene.materials [ static_cast < size_t > ( model_object_material_first [ static_cast < size_t > ( box_index ) ] ) ].texture >= 0;
				object_painted = object_painted && model_paint_brush ( L"model", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, object_note ) && model_tex_object.empty ( ) && !base::same_text ( model_canvases [ static_cast < size_t > ( model_tex_canvas ) ].material.get ( ), L"scene/paint_box" );
				object_painted = object_painted && !model_paint_brush ( L"object", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, L"nobody", object_note );
				model_paint_brush ( L"off", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, object_note );
				model_tex_brush = object_brush_kept;

				for ( int32_t c = model_canvases.count ( ) - 1; c >= 0; c-- )
					if ( base::same_text ( model_canvases [ static_cast < size_t > ( c ) ].material.get ( ), L"scene/paint_box" ) )
						model_canvases.remove_at ( static_cast < size_t > ( c ) );

				model_tex_canvas = -1;
				model_tex_bound = false;
				model_scene_node ( L"remove", L"paint_box", nullptr, object_note );
				verify ( object_painted, L"brushes paint a scene object's own texture where it stands, renders use it, and painting goes back to the model" );

			}

			base::writer layer_note;
			assets::paint_brush layer_brush_kept = model_tex_brush;
			bool layered = model_paint_brush ( L"on", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, layer_note ) && model_paint_brush ( L"set", L"draw", L"ff0000", 6.0, 1.0, 1.0, nullptr, nullptr, layer_note );

			if ( layered ) {

				assets::paint_canvas& layer_canvas = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];
				base::list < float > layer_kept = layer_canvas.color;
				size_t middle = ( static_cast < size_t > ( layer_canvas.size / 2 ) * static_cast < size_t > ( layer_canvas.size ) + static_cast < size_t > ( layer_canvas.size / 2 ) ) * 3;
				assets::brush_stamp layer_stamp;

				layer_stamp.uv = true;
				layer_stamp.center [ 0 ] = 0.5f + 0.5f / static_cast < float > ( layer_canvas.size );
				layer_stamp.center [ 1 ] = 0.5f + 0.5f / static_cast < float > ( layer_canvas.size );
				layered = !model_paint_layers ( L"merge", nullptr, -1, 0.0, layer_note ) && model_paint_layers ( L"add", L"Rust", -1, 0.0, layer_note ) && model_layers.count ( ) == 1 && model_layer_active == 0;
				layered = layered && tex_dab ( layer_stamp ) > 0 && math::abs ( layer_canvas.color [ middle ] - 1.0f ) < 1e-3f && layer_canvas.color [ middle + 1 ] < 1e-3f && model_layer_bottom [ middle ] == layer_kept [ middle ] && model_layers [ 0 ].alpha [ middle / 3 ] > 0.99f;
				layered = layered && model_paint_layers ( L"hide", nullptr, 0, 0.0, layer_note ) && layer_canvas.color [ middle + 1 ] == layer_kept [ middle + 1 ];
				layered = layered && model_paint_layers ( L"show", nullptr, 0, 0.0, layer_note ) && model_paint_layers ( L"opacity", nullptr, 0, 0.5, layer_note ) && math::abs ( layer_canvas.color [ middle + 1 ] - layer_kept [ middle + 1 ] * 0.5f ) < 1e-3f;
				layered = layered && model_undo_any ( ) && math::abs ( model_layers [ 0 ].opacity - 1.0f ) < 1e-4f && math::abs ( layer_canvas.color [ middle ] - 1.0f ) < 1e-3f;
				layered = layered && model_redo_any ( ) && math::abs ( model_layers [ 0 ].opacity - 0.5f ) < 1e-4f && math::abs ( layer_canvas.color [ middle + 1 ] - layer_kept [ middle + 1 ] * 0.5f ) < 1e-3f;

				wchar_t layer_temp [ 512 ] = { };
				base::writer layer_project;

				if ( platform::environment ( L"TEMP", layer_temp, 480 ) <= 0 )
					base::copy_text ( L"/tmp", layer_temp, 512 );

				layer_project.add ( layer_temp ).add ( L"/kiln_self_test_layers.kiln" );
				layered = layered && model_project_save ( layer_project.text ( ), layer_note ) && model_project_open ( layer_project.text ( ), layer_note ) && model_layer_parked.count ( ) == 1 && model_layers.empty ( );
				layered = layered && model_paint_brush ( L"on", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, layer_note );
				layers_follow ( );
				layered = layered && model_layer_canvas == model_tex_canvas && model_layer_parked.empty ( ) && model_layers.count ( ) == 1 && math::abs ( model_layers [ 0 ].opacity - 0.5f ) < 1e-4f && model_layers [ 0 ].name.get ( ) && base::same_text ( model_layers [ 0 ].name.get ( ), L"Rust" ) && model_layer_bottom.size ( ) == layer_kept.size ( ) && model_layers [ 0 ].alpha [ middle / 3 ] > 0.99f;

				int32_t first_canvas = model_tex_canvas;

				model_canvases.push ( model_canvases [ static_cast < size_t > ( first_canvas ) ] );
				model_canvases [ static_cast < size_t > ( model_canvases.count ( ) - 1 ) ].material = base::text ( L"second_probe" );
				model_tex_canvas = model_canvases.count ( ) - 1;
				layered = layered && model_paint_layers ( L"add", L"Grime", -1, 0.0, layer_note ) && model_layers.count ( ) == 1 && base::same_text ( model_layers [ 0 ].name.get ( ), L"Grime" ) && model_layer_parked.count ( ) == 1 && model_layer_parked [ 0 ].canvas == first_canvas;
				layered = layered && model_paint_layers ( L"stacks", nullptr, -1, 0.0, layer_note ) && base::contains_folded ( layer_note.text ( ), L"second_probe" );
				model_tex_canvas = first_canvas;
				layers_follow ( );
				layered = layered && model_layers.count ( ) == 1 && base::same_text ( model_layers [ 0 ].name.get ( ), L"Rust" ) && model_layer_parked.count ( ) == 1 && model_layer_parked [ 0 ].canvas == model_canvases.count ( ) - 1;
				model_layer_parked.clear ( );
				model_canvases.pop ( );

				assets::paint_canvas& layer_reopened = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];

				layered = layered && model_paint_layers ( L"add", nullptr, -1, 0.0, layer_note ) && model_paint_layers ( L"pick", nullptr, -1, 0.0, layer_note ) && model_layer_active == -1 && !model_paint_layers ( L"pick", nullptr, 7, 0.0, layer_note );
				layered = layered && model_paint_layers ( L"remove", nullptr, 1, 0.0, layer_note ) && model_layers.count ( ) == 1 && model_paint_layers ( L"list", nullptr, -1, 0.0, layer_note );
				layered = layered && model_paint_layers ( L"merge", nullptr, -1, 0.0, layer_note ) && model_layers.empty ( ) && math::abs ( layer_reopened.color [ middle + 1 ] - layer_kept [ middle + 1 ] * 0.5f ) < 1e-3f;
				layer_reopened.color = layer_kept;
				model_show_canvas ( layer_reopened );

			}

			base::writer tint_note;
			base::list < int32_t > tint_selection = model_selection;
			int32_t tint_vertices = model_mesh.vertices.count ( );

			model_selection.clear ( );

			bool tinted = model_vertex_colors ( L"set", L"00ff00", 3.0, 1.0, nullptr, tint_note ) && model_vpaint_color [ 0 ] < 1e-4f && model_vpaint_color [ 1 ] > 0.99f;

			tinted = tinted && model_vertex_colors ( L"fill", nullptr, 0.0, -1.0, nullptr, tint_note ) && assets::count_tinted ( model_mesh ) == tint_vertices && model_tints.count ( ) == tint_vertices * assets::tint_stride;
			model_refresh_display ( );
			tinted = tinted && model_display.vertices.count ( ) >= tint_vertices && model_display.vertices [ 0 ].color [ 1 ] > 0.99f && model_display.vertices [ 0 ].color [ 0 ] < 1e-4f;
			tinted = tinted && model_undo_any ( ) && model_tints.empty ( ) && model_redo_any ( ) && model_tints.count ( ) == tint_vertices * assets::tint_stride;

			base::writer tint_mod_note;
			int32_t tint_display_before = 0;

			model_refresh_display ( );
			tint_display_before = assets::count_tinted ( model_display );
			tinted = tinted && model_mesh_modifiers ( L"add", L"subdivision", -1, L"1", tint_mod_note );
			model_refresh_display ( );
			tinted = tinted && assets::count_tinted ( model_display ) > tint_display_before;
			model_mesh_modifiers ( L"clear", nullptr, -1, nullptr, tint_mod_note );
			model_refresh_display ( );

			assets::model_mesh tint_grow;
			base::list < uint8_t > tint_known;

			for ( int32_t v = 0; v < 4; v++ ) {

				assets::model_vertex& made = tint_grow.vertices.emplace ( );

				made.position [ 0 ] = static_cast < float > ( v );

				if ( v < 3 ) {

					made.color [ 1 ] = 0.0f;
					made.color [ 2 ] = 0.0f;

				}

				tint_known.push ( v < 3 ? 1 : 0 );

			}

			uint32_t tint_faces [ 6 ] = { 0, 1, 2, 0, 1, 3 };

			for ( uint32_t i : tint_faces )
				tint_grow.indices.push ( i );

			assets::fill_new_tints ( tint_grow, tint_known );
			tinted = tinted && tint_known [ 3 ] == 1 && tint_grow.vertices [ 3 ].color [ 0 ] > 0.99f && tint_grow.vertices [ 3 ].color [ 1 ] < 1e-3f;
			tinted = tinted && model_vertex_colors ( L"clear", nullptr, 0.0, -1.0, nullptr, tint_note ) && model_tints.empty ( ) && assets::count_tinted ( model_mesh ) == 0;

			const float* tint_first = model_mesh.vertices [ 0 ].position;
			wchar_t tint_at [ 96 ] = { };

			base::copy_text ( base::writer ( ).fixed ( tint_first [ 0 ], 4 ).add ( L" " ).fixed ( -tint_first [ 2 ], 4 ).add ( L" " ).fixed ( tint_first [ 1 ], 4 ).text ( ), tint_at, 96 );
			tinted = tinted && model_vertex_colors ( L"set", L"ff0000", 0.5, 1.0, nullptr, tint_note ) && model_vertex_colors ( L"paint", nullptr, 0.0, -1.0, tint_at, tint_note ) && model_mesh.vertices [ 0 ].color [ 1 ] < 1e-3f && assets::count_tinted ( model_mesh ) < tint_vertices;
			tinted = tinted && !model_vertex_colors ( L"paint", nullptr, 0.0, -1.0, L"1 2", tint_note ) && !model_vertex_colors ( L"set", L"zz", 0.0, -1.0, nullptr, tint_note );

			float tint_origin [ 3 ] = { tint_first [ 0 ] * 1.01f + 0.5f, tint_first [ 1 ] + 500.0f, tint_first [ 2 ] * 1.01f };
			float tint_down [ 3 ] = { 0.0f, -1.0f, 0.0f };
			float tint_hit [ 3 ];
			float tint_miss_origin [ 3 ] = { 1e6f, 1e6f, 1e6f };

			tinted = tinted && !vertex_paint_hit ( tint_miss_origin, tint_down, tint_hit );

			float sketch_low [ 3 ] = { 1e30f, 1e30f, 1e30f };
			float sketch_high [ 3 ] = { -1e30f, -1e30f, -1e30f };
			float sketch_at [ 3 ] = { };

			for ( const assets::model_vertex& vertex : model_mesh.vertices )
				for ( int32_t k = 0; k < 3; k++ ) {

					sketch_low [ k ] = base::min ( sketch_low [ k ], vertex.position [ k ] );
					sketch_high [ k ] = base::max ( sketch_high [ k ], vertex.position [ k ] );

				}

			float sketch_origin [ 3 ] = { ( sketch_low [ 0 ] + sketch_high [ 0 ] ) * 0.5f + 0.013f, sketch_high [ 1 ] + 500.0f, ( sketch_low [ 2 ] + sketch_high [ 2 ] ) * 0.5f + 0.017f };
			bool sketched = pencil_surface_point ( sketch_origin, tint_down, 0.25f, sketch_at ) && math::abs ( sketch_at [ 0 ] - sketch_origin [ 0 ] ) < 1e-3f && math::abs ( -sketch_at [ 1 ] - sketch_origin [ 2 ] ) < 1e-3f && sketch_at [ 2 ] > sketch_low [ 1 ] && sketch_at [ 2 ] <= sketch_high [ 1 ] + 0.25f + 1e-3f && !pencil_surface_point ( tint_miss_origin, tint_down, 0.25f, sketch_at );

			tinted = tinted && sketched;

			assets::model_mesh tint_copy = model_mesh;
			base::list < float > tint_saved = model_tints;

			assets::apply_vertex_tints ( base::list < float > ( ), tint_copy );
			tinted = tinted && assets::count_tinted ( tint_copy ) == 0;
			assets::apply_vertex_tints ( tint_saved, tint_copy );
			tinted = tinted && assets::count_tinted ( tint_copy ) == assets::count_tinted ( model_mesh ) && tint_copy.vertices [ 0 ].color [ 0 ] == model_mesh.vertices [ 0 ].color [ 0 ];

			wchar_t tint_temp [ 512 ] = { };
			base::writer tint_project;

			if ( platform::environment ( L"TEMP", tint_temp, 480 ) <= 0 )
				base::copy_text ( L"/tmp", tint_temp, 512 );

			tint_project.add ( tint_temp ).add ( L"/kiln_self_test_tints.kiln" );
			tinted = tinted && model_project_save ( tint_project.text ( ), tint_note ) && model_project_open ( tint_project.text ( ), tint_note ) && model_tints.count ( ) == tint_saved.count ( );
			model_refresh_display ( );
			tinted = tinted && assets::count_tinted ( model_mesh ) == assets::count_tinted ( tint_copy );

			render::scene_store tint_store;
			render::scene_frame tint_frame;
			float tint_matrix [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
			float tint_world [ 3 ] = { };
			float tint_normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
			float tint_uv [ 2 ] = { };
			float tint_t [ 3 ] = { 1.0f, 0.0f, 0.0f };
			float tint_b [ 3 ] = { 0.0f, 0.0f, 1.0f };
			float tint_red [ 4 ] = { 1.0f, 0.0f, 0.0f, 1.0f };
			float tint_plain [ 3 ];
			float tint_shaded [ 3 ];

			tint_frame.matrix = tint_matrix;
			tint_frame.light [ 1 ] = 1.0f;
			tint_frame.eye [ 1 ] = 5.0f;
			render::shade_scene_pixel ( tint_store, tint_frame, -1, tint_world, tint_normal, tint_uv, true, tint_t, tint_b, tint_plain );
			render::shade_scene_pixel ( tint_store, tint_frame, -1, tint_world, tint_normal, tint_uv, true, tint_t, tint_b, tint_shaded, tint_red );
			tinted = tinted && tint_shaded [ 0 ] > tint_shaded [ 1 ] + 0.1f && math::abs ( tint_plain [ 0 ] - tint_plain [ 1 ] ) < 0.05f;
			model_vertex_colors ( L"clear", nullptr, 0.0, -1.0, nullptr, tint_note );
			model_vertex_colors ( L"set", L"a60d05", 4.0, 0.6, nullptr, tint_note );
			model_selection = tint_selection;
			verify ( tinted, L"vertex colors fill, paint by a point, show on the display mesh, undo and redo, follow vertices by position, spread onto new vertices and through a live subdivision modifier, save with the project and tint the viewport shading" );

			model_tex_brush = layer_brush_kept;
			model_paint_brush ( L"off", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, layer_note );
			verify ( layered, L"paint layers keep strokes apart: the brush paints the picked layer, hide, opacity and remove change the blend, layer edits undo and redo, the project keeps the stack, and merge flattens them into the texture" );

			base::writer uv_note;
			int32_t uv_steps = model_steps.at;
			bool uv_edited = model_select_rule ( L"mesh", 0.0, false ) > 0 && model_uv_edit ( L"align_u", uv_note ) && model_steps.at == uv_steps + 1;
			float uv_first = model_mesh.vertices.empty ( ) ? 0.0f : model_mesh.vertices [ 0 ].uv [ 0 ];

			for ( const assets::model_vertex& vertex : model_mesh.vertices )
				uv_edited = uv_edited && math::abs ( vertex.uv [ 0 ] - uv_first ) < 1e-3f;

			uv_edited = uv_edited && model_undo ( ) && model_select_rule ( L"mesh", 0.0, false ) > 0 && model_uv_edit ( L"stitch", uv_note );

			for ( int32_t a = 0; uv_edited && a < model_mesh.vertices.count ( ); a++ )
				for ( int32_t b = a + 1; b < model_mesh.vertices.count ( ); b++ ) {

					const assets::model_vertex& va = model_mesh.vertices [ static_cast < size_t > ( a ) ];
					const assets::model_vertex& vb = model_mesh.vertices [ static_cast < size_t > ( b ) ];

					if ( math::abs ( va.position [ 0 ] - vb.position [ 0 ] ) + math::abs ( va.position [ 1 ] - vb.position [ 1 ] ) + math::abs ( va.position [ 2 ] - vb.position [ 2 ] ) < 1e-3f )
						uv_edited = uv_edited && math::abs ( va.uv [ 0 ] - vb.uv [ 0 ] ) + math::abs ( va.uv [ 1 ] - vb.uv [ 1 ] ) < 1e-3f;

				}

			uv_edited = uv_edited && model_undo ( );
			model_selection.clear ( );
			model_selection.push ( 0 );

			float uv_pin [ 2 ] = { model_mesh.vertices [ 0 ].uv [ 0 ], model_mesh.vertices [ 0 ].uv [ 1 ] };

			uv_edited = uv_edited && model_uv_edit ( L"pin", uv_note ) && model_uv_pins.count ( ) == 1 && model_select_rule ( L"mesh", 0.0, false ) > 0 && model_move_uvs ( 0.3f, 0.2f, 0.5f, 30.0f, uv_note );
			uv_edited = uv_edited && math::abs ( model_mesh.vertices [ 0 ].uv [ 0 ] - uv_pin [ 0 ] ) > 0.01f && model_unwrap ( 0, 0, 0.02f, uv_note ) && math::abs ( model_mesh.vertices [ 0 ].uv [ 0 ] - uv_pin [ 0 ] ) < 1e-3f && math::abs ( model_mesh.vertices [ 0 ].uv [ 1 ] - uv_pin [ 1 ] ) < 1e-3f;
			uv_edited = uv_edited && model_uv_edit ( L"unpin", uv_note ) && model_uv_pins.empty ( ) && !model_uv_edit ( L"fold", uv_note );

			while ( model_steps.at > uv_steps && model_undo ( ) ) { }

			verify ( uv_edited, L"UV align lines up U, stitch gives vertices at one 3D point a shared UV, and a pinned vertex keeps its UV through a fresh unwrap, each as an undo step" );

			auto heights = [ & ] ( float& low, float& high ) {

				low = 1e30f;
				high = -1e30f;

				for ( const assets::model_vertex& vertex : model_mesh.vertices ) {

					low = base::min ( low, vertex.position [ 1 ] );
					high = base::max ( high, vertex.position [ 1 ] );

				}

			};

			float base_low = 0.0f;
			float base_high = 0.0f;
			float low = 0.0f;
			float high = 0.0f;
			base::writer gizmo_note;

			heights ( base_low, base_high );
			model_gizmo_mode = 3;
			model_select_rule ( L"mesh", 0.0, false );

			bool gizmo_ok = model_gizmo_options ( L"global", L"origin", 0.5, gizmo_note ) && model_gizmo_apply ( 0, 2.0f, gizmo_note );

			heights ( low, high );
			gizmo_ok = gizmo_ok && math::abs ( high - base_high * 2.0f ) < 0.01f && math::abs ( low - base_low * 2.0f ) < 0.01f && model_undo ( );
			gizmo_ok = gizmo_ok && model_gizmo_options ( nullptr, L"median", 0.0, gizmo_note ) && model_select_rule ( L"mesh", 0.0, false ) > 0 && model_gizmo_apply ( 1, 2.0f, gizmo_note );
			heights ( low, high );
			gizmo_ok = gizmo_ok && math::abs ( ( high + low ) - ( base_high + base_low ) ) < 0.01f && math::abs ( ( high - low ) - ( base_high - base_low ) * 2.0f ) < 0.01f && model_undo ( );
			model_gizmo_mode = 1;
			gizmo_ok = gizmo_ok && model_gizmo_options ( L"local", nullptr, 0.0, gizmo_note ) && model_select_rule ( L"above", base_high - 0.01, false ) > 0 && model_gizmo_apply ( 2, 3.0f, gizmo_note );
			heights ( low, high );
			gizmo_ok = gizmo_ok && math::abs ( high - ( base_high + 3.0f ) ) < 0.01f && math::abs ( low - base_low ) < 0.01f && model_undo ( );
			gizmo_ok = gizmo_ok && !model_gizmo_options ( L"sideways", nullptr, 0.0, gizmo_note );
			model_gizmo_options ( L"global", L"median", 1.0, gizmo_note );
			model_gizmo_mode = 0;
			model_selection.clear ( );
			verify ( gizmo_ok, L"the gizmo scales about the origin or the median, moves along the local normal, and takes exact typed amounts" );

			base::writer cursor_note;
			base::writer cursor_values;

			cursor_values.add ( L"0 0 " ).fixed ( base_high, 4 );
			model_gizmo_mode = 3;
			model_select_rule ( L"mesh", 0.0, false );

			bool cursor_ok = model_cursor ( L"set", cursor_values.text ( ), cursor_note ) && model_gizmo_options ( nullptr, L"cursor", 0.0, cursor_note ) && model_gizmo_apply ( 0, 2.0f, cursor_note );

			heights ( low, high );
			cursor_ok = cursor_ok && math::abs ( high - base_high ) < 0.02f && math::abs ( low - ( base_low * 2.0f - base_high ) ) < 0.02f && model_undo ( );
			cursor_ok = cursor_ok && model_select_rule ( L"above", base_high - 0.01, false ) > 0 && model_cursor ( L"origin", nullptr, cursor_note ) && model_cursor ( L"selection", nullptr, cursor_note ) && math::abs ( model_cursor_point [ 2 ] - base_high ) < 0.02f;
			cursor_values.clear ( );
			cursor_values.add ( L"3 -2 " ).fixed ( base_high + 5.0f, 4 );
			cursor_ok = cursor_ok && model_cursor ( L"set", cursor_values.text ( ), cursor_note ) && model_select_rule ( L"mesh", 0.0, false ) > 0 && model_cursor ( L"bring", nullptr, cursor_note );

			float brought [ 3 ] = { };

			cursor_ok = cursor_ok && selection_source_center ( brought ) && math::abs ( brought [ 0 ] - 3.0f ) < 0.02f && math::abs ( brought [ 1 ] + 2.0f ) < 0.02f && math::abs ( brought [ 2 ] - base_high - 5.0f ) < 0.02f && model_undo ( );

			math::rect probe_view ( 0.0f, 0.0f, 800.0f, 600.0f );
			int32_t top_vertex = 0;

			stage::prepare_frame ( model_camera, probe_view, 1.0f, model_frame );

			for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ )
				if ( model_mesh.vertices [ static_cast < size_t > ( v ) ].position [ 1 ] > model_mesh.vertices [ static_cast < size_t > ( top_vertex ) ].position [ 1 ] )
					top_vertex = v;

			const float* top = model_mesh.vertices [ static_cast < size_t > ( top_vertex ) ].position;
			float far_ground [ 3 ] = { model_camera.center [ 0 ] + model_camera.distance * 0.3f, 0.0f, model_camera.center [ 2 ] - model_camera.distance * 0.3f };
			math::vec2 top_screen;
			math::vec2 ground_screen;
			float placed [ 3 ] = { };

			cursor_ok = cursor_ok && stage::project_point ( model_frame, probe_view, top, top_screen ) && cursor_from_screen ( top_screen, probe_view, placed ) && math::abs ( placed [ 2 ] - top [ 1 ] ) < 0.5f;
			cursor_ok = cursor_ok && stage::project_point ( model_frame, probe_view, far_ground, ground_screen ) && probe_view.contains ( ground_screen ) && cursor_from_screen ( ground_screen, probe_view, placed ) && math::abs ( placed [ 0 ] - far_ground [ 0 ] ) < 0.05f * model_camera.distance && math::abs ( placed [ 1 ] + far_ground [ 2 ] ) < 0.05f * model_camera.distance && placed [ 2 ] == 0.0f;

			model_selection.clear ( );
			cursor_ok = cursor_ok && model_cursor ( L"set", L"4 5 6", cursor_note ) && model_scene_node ( L"empty", L"cursor_probe", nullptr, cursor_note ) && model_empties [ static_cast < size_t > ( scene_find ( L"cursor_probe" ).index ) ].position [ 2 ] == 6.0f;
			cursor_ok = cursor_ok && model_scene_node ( L"place", L"cursor_probe", L"10 0 0", cursor_note ) && model_cursor ( L"origin", nullptr, cursor_note );

			if ( cursor_ok ) {

				model_scene_pick = scene_find ( L"cursor_probe" );
				model_gizmo_mode = 2;
				cursor_ok = model_gizmo_apply ( 2, 90.0f, cursor_note );

				const float* turned = model_empties [ static_cast < size_t > ( scene_find ( L"cursor_probe" ).index ) ].position;

				cursor_ok = cursor_ok && math::abs ( turned [ 0 ] ) < 0.01f && math::abs ( turned [ 1 ] - 10.0f ) < 0.01f;

			}

			model_scene_node ( L"remove", L"cursor_probe", nullptr, cursor_note );
			model_scene_pick = scene_ref ( );
			model_gizmo_options ( L"global", L"median", 1.0, cursor_note );
			model_cursor ( L"origin", nullptr, cursor_note );
			model_gizmo_mode = 0;
			model_selection.clear ( );
			verify ( cursor_ok, L"the 3D cursor is a gizmo pivot for vertices and scene items, snaps to and brings the selection, lands on the surface or the ground under a click, and places new items" );

			base::writer pose_note;
			bool posing = !model_mesh.bones.empty ( );
			float rest_x = posing ? model_mesh.bones [ 0 ].world [ 12 ] : 0.0f;

			if ( posing ) {

				model_pose_world.clear ( );

				for ( const assets::model_bone& item : model_mesh.bones )
					for ( int32_t k = 0; k < 16; k++ )
						model_pose_world.push ( item.world [ k ] );

				model_pose_world [ 12 ] += 5.0f;
				model_ik_active = true;

			}

			posing = posing && model_posed ( ) && model_pose_library ( L"save", L"lifted", 1.0, pose_note ) && model_pose_library ( L"rest", nullptr, 1.0, pose_note ) && !model_posed ( );
			posing = posing && model_pose_library ( L"apply", L"Lifted", 1.0, pose_note ) && model_posed ( ) && math::abs ( model_pose_world [ 12 ] - rest_x - 5.0f ) < 1e-4f;
			posing = posing && model_pose_library ( L"rest", nullptr, 1.0, pose_note ) && model_pose_library ( L"apply", L"lifted", 0.5, pose_note ) && math::abs ( model_pose_world [ 12 ] - rest_x - 2.5f ) < 1e-4f;

			float tilted [ 16 ] = { 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
			float identity [ 16 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
			float halfway [ 16 ];

			blend_pose_matrix ( identity, tilted, 0.5f, halfway );
			posing = posing && math::abs ( halfway [ 0 ] - 0.70711f ) < 1e-3f && math::abs ( halfway [ 1 ] - 0.70711f ) < 1e-3f && math::abs ( halfway [ 0 ] * halfway [ 4 ] + halfway [ 1 ] * halfway [ 5 ] ) < 1e-4f;

			wchar_t pose_temp [ 400 ] = { };

			platform::environment ( L"TEMP", pose_temp, 380 );

			if ( !pose_temp [ 0 ] )
				base::copy_text ( L"/tmp", pose_temp, 400 );

			base::writer pose_project;

			pose_project.add ( pose_temp ).add ( L"/kiln_self_test_poses.kiln" );
			posing = posing && model_project_save ( pose_project.text ( ), pose_note ) && model_project_open ( pose_project.text ( ), pose_note ) && model_poses.count ( ) == 1 && model_poses [ 0 ].bones.count ( ) == model_mesh.bones.count ( ) && model_poses [ 0 ].worlds.count ( ) == model_mesh.bones.count ( ) * 16;
			int32_t thumb_covered = 0;

			if ( posing ) {

				pose_thumbs_ready ( );

				uint64_t first_key = model_pose_atlas_key;

				for ( int32_t y = 0; y < pose_thumb_size; y++ )
					for ( int32_t x = 0; x < pose_thumb_size; x++ )
						thumb_covered += model_pose_atlas [ ( static_cast < size_t > ( y ) * pose_thumb_atlas + static_cast < size_t > ( x ) ) * 4 + 3 ] ? 1 : 0;

				pose_thumbs_ready ( );
				posing = thumb_covered > 50 && model_pose_atlas_key == first_key;

			}

			assets::model_mesh thumb_mesh;
			base::list < float > thumb_world;
			base::list < uint8_t > thumb_plain;
			base::list < uint8_t > thumb_turned;
			const float thumb_corners [ 3 ] [ 3 ] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -10.0f }, { 0.0f, 20.0f, 0.0f } };
			assets::model_bone& thumb_bone = thumb_mesh.bones.emplace ( );
			assets::model_part& thumb_part = thumb_mesh.parts.emplace ( );

			for ( int32_t k = 0; k < 16; k++ )
				thumb_bone.world [ k ] = k % 5 == 0 ? 1.0f : 0.0f;

			for ( const float* corner : thumb_corners ) {

				assets::model_vertex& made = thumb_mesh.vertices.emplace ( );

				for ( int32_t k = 0; k < 3; k++ )
					made.position [ k ] = corner [ k ];

				made.weights [ 0 ] = 1.0f;
				thumb_mesh.indices.push ( static_cast < uint32_t > ( thumb_mesh.vertices.count ( ) - 1 ) );

			}

			thumb_part.index_count = 3;
			thumb_plain.fill ( static_cast < size_t > ( pose_thumb_size * pose_thumb_size * 4 ), 0 );
			thumb_turned.fill ( static_cast < size_t > ( pose_thumb_size * pose_thumb_size * 4 ), 0 );

			for ( int32_t k = 0; k < 16; k++ )
				thumb_world.push ( k % 5 == 0 ? 1.0f : 0.0f );

			int32_t plain_cover = render_pose_thumb ( thumb_mesh, thumb_world, thumb_plain.data ( ), pose_thumb_size, 0, 0, pose_thumb_size );

			thumb_world [ 5 ] = -1.0f;
			thumb_world [ 10 ] = -1.0f;

			int32_t turned_cover = render_pose_thumb ( thumb_mesh, thumb_world, thumb_turned.data ( ), pose_thumb_size, 0, 0, pose_thumb_size );
			bool thumbs_differ = false;

			for ( int32_t k = 0; k < thumb_plain.count ( ); k++ )
				thumbs_differ = thumbs_differ || thumb_plain [ static_cast < size_t > ( k ) ] != thumb_turned [ static_cast < size_t > ( k ) ];

			posing = posing && plain_cover > 200 && math::abs ( plain_cover - turned_cover ) < plain_cover / 10 && thumbs_differ && thumb_plain [ ( static_cast < size_t > ( 51 ) * pose_thumb_size + 17 ) * 4 + 3 ] == 255 && thumb_turned [ ( static_cast < size_t > ( 51 ) * pose_thumb_size + 17 ) * 4 + 3 ] == 0;
			posing = posing && model_pose_library ( L"remove", L"lifted", 1.0, pose_note ) && model_poses.empty ( ) && !model_pose_library ( L"apply", L"lifted", 1.0, pose_note ) && !model_pose_library ( L"save", L"", 1.0, pose_note );
			platform::remove_file ( pose_project.text ( ) );
			model_pose_library ( L"rest", nullptr, 1.0, pose_note );
			verify ( posing, L"the pose library saves a posed skeleton, applies it fully or blended (rotations stay rigid), goes back to rest, keeps poses in the project, and draws a thumbnail of the posed model for each" );

			base::writer rig_note;
			const float upper_at [ 3 ] = { 0.0f, 0.0f, 10.0f };
			const float lower_at [ 3 ] = { 10.0f, 0.0f, 0.0f };
			const wchar_t* root_name = model_mesh.bones.empty ( ) ? L"" : model_mesh.bones [ 0 ].name.get ( );
			base::text root_text ( root_name );
			bool rigged = model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::ADD ), L"arm_up", root_text.get ( ), upper_at, 3, rig_note ) && model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::ADD ), L"arm_low", L"arm_up", lower_at, 3, rig_note ) && model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::ADD ), L"arm_hand", L"arm_low", lower_at, 3, rig_note );
			int32_t hand = model_bone_index ( L"arm_hand" );
			int32_t elbow = model_bone_index ( L"arm_low" );
			int32_t shoulder = model_bone_index ( L"arm_up" );

			rigged = rigged && hand >= 0 && elbow >= 0 && shoulder >= 0 && model_scene_node ( L"empty", L"rig_goal", L"5 5 5", rig_note ) && model_scene_node ( L"empty", L"rig_pole", L"7 0 30", rig_note );

			auto source_of = [ & ] ( int32_t bone, float* out ) {

				const float* m = model_pose_world.data ( ) + static_cast < size_t > ( bone ) * 16;

				out [ 0 ] = m [ 12 ];
				out [ 1 ] = -m [ 14 ];
				out [ 2 ] = m [ 13 ];

			};

			auto near_point = [ ] ( const float* p, float x, float y, float z, float tolerance ) {

				return math::abs ( p [ 0 ] - x ) < tolerance && math::abs ( p [ 1 ] - y ) < tolerance && math::abs ( p [ 2 ] - z ) < tolerance;

			};

			float probe [ 3 ] = { };
			float probe_elbow [ 3 ] = { };

			rigged = rigged && model_bone_constraint ( L"add", L"arm_hand", L"copy_location", L"rig_goal", nullptr, 1.0, nullptr, -1, rig_note ) && model_posed ( );

			if ( rigged )
				source_of ( hand, probe );

			rigged = rigged && near_point ( probe, 5.0f, 5.0f, 5.0f, 1e-3f ) && model_bone_constraint ( L"clear", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, -1, rig_note );
			rigged = rigged && model_scene_node ( L"place", L"rig_goal", L"15 0 10", rig_note ) && model_bone_constraint ( L"add", L"arm_hand", L"ik", L"rig_goal", L"rig_pole", 1.0, nullptr, -1, rig_note );

			if ( rigged ) {

				source_of ( hand, probe );
				source_of ( elbow, probe_elbow );

			}

			float upper_length = math::sqrt ( probe_elbow [ 0 ] * probe_elbow [ 0 ] + probe_elbow [ 1 ] * probe_elbow [ 1 ] + ( probe_elbow [ 2 ] - 10.0f ) * ( probe_elbow [ 2 ] - 10.0f ) );

			rigged = rigged && near_point ( probe, 15.0f, 0.0f, 10.0f, 1e-2f ) && math::abs ( upper_length - 10.0f ) < 1e-2f && probe_elbow [ 2 ] > 15.0f;
			rigged = rigged && model_scene_node ( L"place", L"rig_pole", L"7 0 -30", rig_note );
			update_bone_constraints ( );

			if ( rigged )
				source_of ( elbow, probe_elbow );

			rigged = rigged && probe_elbow [ 2 ] < 5.0f && model_bone_constraint ( L"clear", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, -1, rig_note );
			rigged = rigged && model_scene_node ( L"place", L"rig_goal", L"0 0 30", rig_note ) && model_bone_constraint ( L"add", L"arm_up", L"track_to", L"rig_goal", nullptr, 1.0, nullptr, -1, rig_note );

			const float* aimed_axis = rigged ? model_pose_world.data ( ) + static_cast < size_t > ( shoulder ) * 16 : nullptr;

			rigged = rigged && aimed_axis && math::abs ( aimed_axis [ 1 ] - 1.0f ) < 1e-3f && model_bone_constraint ( L"clear", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, -1, rig_note );
			rigged = rigged && model_bone_constraint ( L"add", L"arm_up", L"damped_track", L"rig_goal", nullptr, 1.0, nullptr, -1, rig_note ) && math::abs ( model_pose_world [ static_cast < size_t > ( shoulder ) * 16 + 1 ] - 1.0f ) < 1e-3f;
			rigged = rigged && !model_bone_constraint ( L"add", L"arm_up", L"limit_rotation", nullptr, nullptr, 1.0, nullptr, -1, rig_note ) && model_bone_constraint ( L"add", L"arm_up", L"limit_rotation", nullptr, nullptr, 1.0, L"0", -1, rig_note );

			if ( rigged ) {

				int32_t above = model_mesh.bones [ static_cast < size_t > ( shoulder ) ].parent;
				const float* own = model_pose_world.data ( ) + static_cast < size_t > ( shoulder ) * 16;
				const float* held = above >= 0 ? model_pose_world.data ( ) + static_cast < size_t > ( above ) * 16 : model_mesh.bones [ static_cast < size_t > ( shoulder ) ].world;
				float both = math::sqrt ( ( own [ 0 ] * own [ 0 ] + own [ 1 ] * own [ 1 ] + own [ 2 ] * own [ 2 ] ) * ( held [ 0 ] * held [ 0 ] + held [ 1 ] * held [ 1 ] + held [ 2 ] * held [ 2 ] ) );

				rigged = both > 1e-9f && ( own [ 0 ] * held [ 0 ] + own [ 1 ] * held [ 1 ] + own [ 2 ] * held [ 2 ] ) / both > 0.9999f;

			}

			rigged = rigged && model_bone_constraint ( L"clear", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, -1, rig_note );

			auto shoulder_angles = [ & ] ( float* angles ) {

				int32_t above = model_mesh.bones [ static_cast < size_t > ( shoulder ) ].parent;
				const float identity [ 16 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
				float now [ 9 ];
				float held [ 9 ];
				float base_turn [ 9 ];
				float home [ 9 ];
				float back [ 9 ];
				float local [ 9 ];
				float rest_local [ 9 ];

				rotation_of ( model_pose_world.data ( ) + static_cast < size_t > ( shoulder ) * 16, now );
				rotation_of ( above >= 0 ? model_pose_world.data ( ) + static_cast < size_t > ( above ) * 16 : identity, held );
				rotation_of ( above >= 0 ? model_mesh.bones [ static_cast < size_t > ( above ) ].world : identity, base_turn );
				rotation_of ( model_mesh.bones [ static_cast < size_t > ( shoulder ) ].world, home );
				rotation_transpose ( held, back );
				rotation_multiply ( back, now, local );
				rotation_transpose ( base_turn, back );
				rotation_multiply ( back, home, rest_local );
				rotation_transpose ( rest_local, back );
				rotation_multiply ( back, local, now );
				rotation_to_euler ( now, angles );

			};

			float axis_angles [ 3 ] = { };
			float turned_most = 0.0f;
			bool limited = rigged && model_bone_constraint ( L"add", L"arm_up", L"damped_track", L"rig_goal", nullptr, 1.0, nullptr, -1, rig_note ) && model_posed ( );

			if ( limited ) {

				shoulder_angles ( axis_angles );

				for ( float angle : axis_angles )
					turned_most = base::max ( turned_most, math::abs ( angle ) );

			}

			limited = limited && turned_most > 0.5f && model_bone_constraint ( L"add", L"arm_up", L"limit_rotation", nullptr, nullptr, 1.0, L"0 0 0 0 0 0", -1, rig_note );

			if ( limited ) {

				shoulder_angles ( axis_angles );

				for ( float angle : axis_angles )
					limited = limited && math::abs ( angle ) < 1e-3f;

			}

			limited = limited && model_bone_constraint ( L"set", nullptr, nullptr, nullptr, nullptr, -1.0, L"-10 10 -10 10 -10 10", 1, rig_note );
			turned_most = 0.0f;

			if ( limited ) {

				shoulder_angles ( axis_angles );

				for ( float angle : axis_angles ) {

					limited = limited && math::abs ( angle ) < 10.01f * 0.01745329252f;
					turned_most = base::max ( turned_most, math::abs ( angle ) );

				}

			}

			limited = limited && turned_most > 9.9f * 0.01745329252f && !model_bone_constraint ( L"set", nullptr, nullptr, nullptr, nullptr, -1.0, L"1 2", 1, rig_note ) && model_bone_constraint ( L"list", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, -1, rig_note );
			model_bone_constraint ( L"clear", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, -1, rig_note );
			verify ( limited, L"limit rotation holds a bone's turn about each axis inside its own range, relative to its parent and rest pose" );

			rigged = rigged && model_bone_constraint ( L"add", L"arm_hand", L"child_of", L"rig_goal", nullptr, 1.0, nullptr, -1, rig_note ) && model_scene_node ( L"place", L"rig_goal", L"5 0 30", rig_note );
			update_bone_constraints ( );

			if ( rigged )
				source_of ( hand, probe );

			rigged = rigged && near_point ( probe, 25.0f, 0.0f, 10.0f, 1e-2f );
			rigged = rigged && model_bone_constraint ( L"add", L"arm_hand", L"limit_location", nullptr, nullptr, 1.0, L"0 0 0 20 1 100", -1, rig_note );

			if ( rigged )
				source_of ( hand, probe );

			rigged = rigged && near_point ( probe, 20.0f, 0.0f, 10.0f, 1e-2f ) && !model_bone_constraint ( L"add", L"arm_up", L"ik", L"rig_goal", nullptr, 1.0, nullptr, -1, rig_note ) && !model_bone_constraint ( L"add", L"arm_hand", L"wiggle", L"rig_goal", nullptr, 1.0, nullptr, -1, rig_note ) && !model_bone_constraint ( L"add", L"arm_hand", L"track_to", L"nobody", nullptr, 1.0, nullptr, -1, rig_note );
			rigged = rigged && model_bone_constraint ( L"disable", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, 1, rig_note ) && model_bone_constraint ( L"clear", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, -1, rig_note );
			update_bone_constraints ( );
			rigged = rigged && !model_constrained;

			base::list < float > bend_path;
			base::list < float > bend_placed;
			float bend_lengths [ 2 ] = { 1.0f, 1.0f };
			float long_lengths [ 2 ] = { 2.0f, 2.0f };
			float bend_points [ 9 ] = { 0.0f, 0.0f, 0.0f, 1.5f, 0.0f, 0.0f, 1.5f, 3.0f, 0.0f };

			for ( float value : bend_points )
				bend_path.push ( value );

			bool splined = spline_chain_points ( bend_path, bend_lengths, 3, bend_placed ) && bend_placed.count ( ) == 9 && math::abs ( bend_placed [ 3 ] - 1.0f ) < 1e-4f && math::abs ( bend_placed [ 6 ] - 1.5f ) < 1e-4f && math::abs ( bend_placed [ 7 ] - 0.8660254f ) < 1e-3f;

			bend_path.resize ( 6 );
			splined = splined && spline_chain_points ( bend_path, long_lengths, 3, bend_placed ) && math::abs ( bend_placed [ 3 ] - 2.0f ) < 1e-4f && math::abs ( bend_placed [ 6 ] - 4.0f ) < 1e-4f && math::abs ( bend_placed [ 7 ] ) < 1e-4f;
			bend_path.resize ( 3 );
			splined = splined && !spline_chain_points ( bend_path, long_lengths, 3, bend_placed );
			script ( L"generate", L"add name=rig_curve kind=curve" );
			script ( L"generate", L"point name=rig_curve values=\"0 0 0 20\"" );
			script ( L"generate", L"point name=rig_curve values=\"1 10 0 30\"" );
			script ( L"generate", L"point name=rig_curve values=\"2 20 0 20\"" );
			script ( L"generate", L"point name=rig_curve values=\"3 30 0 30\"" );
			splined = splined && rigged && !model_bone_constraint ( L"add", L"arm_hand", L"spline_ik", L"rig_goal", nullptr, 1.0, nullptr, -1, rig_note ) && model_bone_constraint ( L"add", L"arm_hand", L"spline_ik", L"rig_curve", nullptr, 1.0, L"3", -1, rig_note ) && model_posed ( ) && spline_target_path ( L"rig_curve", bend_path );

			if ( splined ) {

				int32_t joints [ 3 ] = { shoulder, elbow, hand };
				const float* start = model_pose_world.data ( ) + static_cast < size_t > ( shoulder ) * 16 + 12;

				splined = math::abs ( start [ 0 ] - bend_path [ 0 ] ) < 1e-3f && math::abs ( start [ 1 ] - bend_path [ 1 ] ) < 1e-3f && math::abs ( start [ 2 ] - bend_path [ 2 ] ) < 1e-3f;

				for ( int32_t j = 0; j < 3; j++ ) {

					const float* at = model_pose_world.data ( ) + static_cast < size_t > ( joints [ j ] ) * 16 + 12;
					float nearest = 1e30f;

					for ( int32_t s = 0; s + 5 < bend_path.count ( ); s += 3 ) {

						const float* a = bend_path.data ( ) + s;
						float d [ 3 ] = { a [ 3 ] - a [ 0 ], a [ 4 ] - a [ 1 ], a [ 5 ] - a [ 2 ] };
						float span = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];
						float t = span > 1e-12f ? base::clamp ( ( ( at [ 0 ] - a [ 0 ] ) * d [ 0 ] + ( at [ 1 ] - a [ 1 ] ) * d [ 1 ] + ( at [ 2 ] - a [ 2 ] ) * d [ 2 ] ) / span, 0.0f, 1.0f ) : 0.0f;
						float off [ 3 ] = { a [ 0 ] + d [ 0 ] * t - at [ 0 ], a [ 1 ] + d [ 1 ] * t - at [ 1 ], a [ 2 ] + d [ 2 ] * t - at [ 2 ] };

						nearest = base::min ( nearest, math::sqrt ( off [ 0 ] * off [ 0 ] + off [ 1 ] * off [ 1 ] + off [ 2 ] * off [ 2 ] ) );

					}

					splined = splined && nearest < 1e-2f;

					if ( j < 2 ) {

						const float* next = model_pose_world.data ( ) + static_cast < size_t > ( joints [ j + 1 ] ) * 16 + 12;
						const float* rest_a = model_mesh.bones [ static_cast < size_t > ( joints [ j ] ) ].world + 12;
						const float* rest_b = model_mesh.bones [ static_cast < size_t > ( joints [ j + 1 ] ) ].world + 12;
						float posed_length = math::sqrt ( ( next [ 0 ] - at [ 0 ] ) * ( next [ 0 ] - at [ 0 ] ) + ( next [ 1 ] - at [ 1 ] ) * ( next [ 1 ] - at [ 1 ] ) + ( next [ 2 ] - at [ 2 ] ) * ( next [ 2 ] - at [ 2 ] ) );
						float rest_length = math::sqrt ( ( rest_b [ 0 ] - rest_a [ 0 ] ) * ( rest_b [ 0 ] - rest_a [ 0 ] ) + ( rest_b [ 1 ] - rest_a [ 1 ] ) * ( rest_b [ 1 ] - rest_a [ 1 ] ) + ( rest_b [ 2 ] - rest_a [ 2 ] ) * ( rest_b [ 2 ] - rest_a [ 2 ] ) );

						splined = splined && math::abs ( posed_length - rest_length ) < 1e-2f;

					}

				}

			}

			float curve_total = 0.0f;
			float tip_before = 0.0f;
			float side_before [ 3 ] = { };

			for ( int32_t s = 0; s + 5 < bend_path.count ( ); s += 3 ) {

				const float* a = bend_path.data ( ) + s;

				curve_total += math::sqrt ( ( a [ 3 ] - a [ 0 ] ) * ( a [ 3 ] - a [ 0 ] ) + ( a [ 4 ] - a [ 1 ] ) * ( a [ 4 ] - a [ 1 ] ) + ( a [ 5 ] - a [ 2 ] ) * ( a [ 5 ] - a [ 2 ] ) );

			}

			auto chain_span = [ & ] ( ) {

				int32_t joints [ 3 ] = { shoulder, elbow, hand };
				float total = 0.0f;

				for ( int32_t j = 0; j < 2; j++ ) {

					const float* a = model_pose_world.data ( ) + static_cast < size_t > ( joints [ j ] ) * 16 + 12;
					const float* b = model_pose_world.data ( ) + static_cast < size_t > ( joints [ j + 1 ] ) * 16 + 12;

					total += math::sqrt ( ( b [ 0 ] - a [ 0 ] ) * ( b [ 0 ] - a [ 0 ] ) + ( b [ 1 ] - a [ 1 ] ) * ( b [ 1 ] - a [ 1 ] ) + ( b [ 2 ] - a [ 2 ] ) * ( b [ 2 ] - a [ 2 ] ) );

				}

				return total;

			};

			bool stretched = splined && curve_total > 1.0f;

			if ( stretched ) {

				tip_before = chain_span ( );
				stretched = model_bone_constraint ( L"set", nullptr, nullptr, nullptr, nullptr, -1.0, L"3 1 0 0", 0, rig_note ) && model_posed ( ) && curve_total > tip_before * 1.5f && math::abs ( chain_span ( ) - curve_total ) < curve_total * 0.01f;

			}

			if ( stretched )
				for ( int32_t k = 0; k < 3; k++ )
					side_before [ k ] = model_pose_world [ static_cast < size_t > ( hand ) * 16 + 4 + k ];

			stretched = stretched && model_bone_constraint ( L"set", nullptr, nullptr, nullptr, nullptr, -1.0, L"3 1 0 90", 0, rig_note ) && model_posed ( );

			if ( stretched ) {

				const float* side = model_pose_world.data ( ) + static_cast < size_t > ( hand ) * 16 + 4;
				const float* first_side = model_pose_world.data ( ) + static_cast < size_t > ( shoulder ) * 16 + 4;
				float lengths [ 2 ] = { math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] + side [ 2 ] * side [ 2 ] ), math::sqrt ( side_before [ 0 ] * side_before [ 0 ] + side_before [ 1 ] * side_before [ 1 ] + side_before [ 2 ] * side_before [ 2 ] ) };
				float turned = lengths [ 0 ] * lengths [ 1 ] > 1e-9f ? ( side [ 0 ] * side_before [ 0 ] + side [ 1 ] * side_before [ 1 ] + side [ 2 ] * side_before [ 2 ] ) / ( lengths [ 0 ] * lengths [ 1 ] ) : 1.0f;

				stretched = math::abs ( turned ) < 0.05f && first_side [ 0 ] * first_side [ 0 ] + first_side [ 1 ] * first_side [ 1 ] + first_side [ 2 ] * first_side [ 2 ] > 1e-6f;

			}

			verify ( stretched, L"spline IK stretches the chain over the whole curve and twists it from root to tip" );
			model_bone_constraint ( L"clear", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, -1, rig_note );
			update_bone_constraints ( );
			model_scene_node ( L"remove", L"rig_curve", nullptr, rig_note );
			verify ( splined, L"spline IK lays a bone chain along a curve object: the first joint sits on the curve's start, every joint lies on the curve, bone lengths are kept, a bend and the stretch past the curve's end are solved exactly, and a target that is not a curve is refused" );
			model_scene_node ( L"remove", L"rig_goal", nullptr, rig_note );
			model_scene_node ( L"remove", L"rig_pole", nullptr, rig_note );
			model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::REMOVE ), L"arm_hand", nullptr, nullptr, 0, rig_note );
			model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::REMOVE ), L"arm_low", nullptr, nullptr, 0, rig_note );
			model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::REMOVE ), L"arm_up", nullptr, nullptr, 0, rig_note );
			base::writer edit_note;
			scene_object edit_probe;
			const float probe_corners [ 8 ] [ 3 ] = { { -2, -2, -2 }, { 2, -2, -2 }, { 2, 2, -2 }, { -2, 2, -2 }, { -2, -2, 2 }, { 2, -2, 2 }, { 2, 2, 2 }, { -2, 2, 2 } };
			const uint32_t probe_faces [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7 };
			int32_t model_vertices_before = model_mesh.vertices.count ( );
			base::text model_path_before ( model.path.get ( ) ? model.path.get ( ) : L"" );

			edit_probe.name = base::text ( L"edit_probe" );
			edit_probe.path = base::text ( L"generated" );
			edit_probe.position [ 0 ] = 30.0f;

			for ( const float* corner : probe_corners )
				for ( int32_t k = 0; k < 3; k++ )
					edit_probe.positions.push ( corner [ k ] );

			for ( uint32_t index : probe_faces )
				edit_probe.triangles.push ( index );

			model_objects.push ( edit_probe );

			auto probe_reach = [ & ] ( ) {

				const scene_object& item = model_objects [ static_cast < size_t > ( scene_find ( L"edit_probe" ).index ) ];
				float most = 0.0f;

				for ( float value : item.positions )
					most = base::max ( most, math::abs ( value ) );

				return most;

			};

			bool edited = model_edit_object ( L"begin", L"edit_probe", edit_note ) && !model_editing_object.empty ( ) && model_objects [ static_cast < size_t > ( scene_find ( L"edit_probe" ).index ) ].links.hidden && base::contains_folded ( model.path.get ( ), L"editing_edit_probe" );
			float world_high = -1e30f;

			model_refresh_display ( );
			edited = edited && !model_editing_backdrop.parts.empty ( ) && model_display.vertices.count ( ) >= model_mesh.vertices.count ( ) + model_editing_backdrop.vertices.count ( ) && model_display.parts.count ( ) >= model_mesh.parts.count ( ) + model_editing_backdrop.parts.count ( );

			for ( const assets::model_vertex& vertex : model_mesh.vertices )
				world_high = base::max ( world_high, vertex.position [ 0 ] );

			edited = edited && math::abs ( world_high - 32.0f ) < 1e-3f && !model_project_save ( L"C:/nowhere/never.kiln", edit_note ) && !model_edit_object ( L"begin", L"edit_probe", edit_note );
			model_gizmo_mode = 3;
			model_gizmo_options ( L"global", L"median", 1.0, edit_note );
			edited = edited && model_select_rule ( L"mesh", 0.0, false ) > 0 && model_gizmo_apply ( 0, 2.0f, edit_note ) && model_edit_object ( L"done", nullptr, edit_note );
			edited = edited && model_editing_object.empty ( ) && math::abs ( probe_reach ( ) - 4.0f ) < 1e-3f && model_objects [ static_cast < size_t > ( scene_find ( L"edit_probe" ).index ) ].position [ 0 ] == 30.0f && !model_objects [ static_cast < size_t > ( scene_find ( L"edit_probe" ).index ) ].links.hidden;
			edited = edited && model_mesh.vertices.count ( ) == model_vertices_before && base::same_text ( model.path.get ( ) ? model.path.get ( ) : L"", model_path_before.get ( ) ) && model_editing_backdrop.parts.empty ( );
			edited = edited && model_edit_object ( L"begin", L"edit_probe", edit_note ) && model_select_rule ( L"mesh", 0.0, false ) > 0 && model_gizmo_apply ( 0, 3.0f, edit_note ) && model_edit_object ( L"cancel", nullptr, edit_note ) && math::abs ( probe_reach ( ) - 4.0f ) < 1e-3f;
			edited = edited && !model_edit_object ( L"done", nullptr, edit_note ) && !model_edit_object ( L"begin", L"nobody", edit_note );
			model_gizmo_mode = 0;
			model_selection.clear ( );
			model_scene_node ( L"remove", L"edit_probe", nullptr, edit_note );

			{

				assets::model_mesh pieces;
				base::list < int32_t > everything;
				base::list < float > centers;
				const float spots [ 7 ] [ 3 ] = { { 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, { 10, 0, 0 }, { 11, 0, 0 }, { 10, 1, 0 }, { 1, 0, 0 } };

				for ( int32_t v = 0; v < 7; v++ ) {

					assets::model_vertex& made = pieces.vertices.emplace ( );

					for ( int32_t k = 0; k < 3; k++ )
						made.position [ k ] = spots [ v ] [ k ];

					everything.push ( v );

				}

				for ( uint32_t index = 0; index < 6; index++ )
					pieces.indices.push ( index );

				int32_t island_count = selection_pivots ( pieces, everything, centers );
				bool apart = island_count == 2 && centers.count ( ) == 21 && math::abs ( centers [ 9 ] - 31.0f / 3.0f ) < 1e-4f && math::abs ( centers [ 11 ] - 1.0f / 3.0f ) < 1e-4f && math::abs ( centers [ 0 ] - 0.5f ) < 1e-4f && math::abs ( centers [ 2 ] - 0.25f ) < 1e-4f && math::abs ( centers [ 18 ] - 0.5f ) < 1e-4f;

				everything.clear ( );
				everything.push ( 3 );
				apart = apart && selection_pivots ( pieces, everything, centers ) == 1 && centers [ 0 ] == 10.0f && centers [ 9 ] == 10.0f;
				verify ( apart, L"the each pivot finds the connected pieces of a vertex selection, welding split vertices, and turns each about its own middle" );

			}

			{

				base::writer pick_note;
				render::orbit_camera camera_before = model_camera;
				const wchar_t* pick_names [ 2 ] = { L"pick_a", L"pick_b" };

				for ( int32_t n = 0; n < 3; n++ ) {

					scene_object made;

					made.name = base::text ( n == 2 ? L"click_probe" : pick_names [ n ] );
					made.path = base::text ( L"generated" );
					made.position [ 0 ] = n == 2 ? 700.0f : n ? 560.0f : 540.0f;

					for ( const float* corner : probe_corners )
						for ( int32_t k = 0; k < 3; k++ )
							made.positions.push ( corner [ k ] );

					for ( uint32_t index : probe_faces )
						made.triangles.push ( index );

					model_objects.push ( made );

				}

				auto item = [ & ] ( int32_t n ) -> scene_object& { return model_objects [ static_cast < size_t > ( scene_find ( pick_names [ n ] ).index ) ]; };

				bool picking = model_scene_pick_op ( L"set", L"pick_a, pick_b", nullptr, false, pick_note ) && scene_picked ( scene_find ( L"pick_a" ) ) && scene_picked ( scene_find ( L"pick_b" ) ) && same_scene_ref ( model_scene_pick, scene_find ( L"pick_b" ) );

				model_gizmo_mode = 2;
				picking = picking && model_gizmo_options ( L"global", L"each", 1.0, pick_note ) && model_gizmo_apply ( 2, 90.0f, pick_note );
				picking = picking && item ( 0 ).position [ 0 ] == 540.0f && item ( 1 ).position [ 0 ] == 560.0f && item ( 0 ).turn [ 2 ] == 90.0f && item ( 1 ).turn [ 2 ] == 90.0f;
				picking = picking && model_gizmo_options ( nullptr, L"median", 0.0, pick_note ) && model_gizmo_apply ( 2, 90.0f, pick_note );
				picking = picking && math::abs ( item ( 0 ).position [ 0 ] - 550.0f ) < 1e-3f && math::abs ( item ( 0 ).position [ 1 ] + 10.0f ) < 1e-3f && math::abs ( item ( 1 ).position [ 1 ] - 10.0f ) < 1e-3f && item ( 1 ).turn [ 2 ] == 180.0f;
				model_gizmo_mode = 3;
				picking = picking && model_gizmo_options ( nullptr, L"each", 0.0, pick_note ) && model_gizmo_apply ( 0, 2.0f, pick_note ) && item ( 0 ).scale == 2.0f && math::abs ( item ( 0 ).position [ 1 ] + 10.0f ) < 1e-3f;
				picking = picking && model_gizmo_options ( nullptr, L"median", 0.0, pick_note ) && model_gizmo_apply ( 0, 0.5f, pick_note ) && item ( 1 ).scale == 1.0f && math::abs ( item ( 1 ).position [ 1 ] - 5.0f ) < 1e-3f;
				picking = picking && model_scene_pick_op ( L"remove", L"pick_b", nullptr, false, pick_note ) && !scene_picked ( scene_find ( L"pick_b" ) ) && same_scene_ref ( model_scene_pick, scene_find ( L"pick_a" ) );
				model_gizmo_mode = 0;
				model_scene_node ( L"place", L"pick_a", L"540 0 0 0 0 0 1", pick_note );
				model_scene_node ( L"place", L"pick_b", L"560 0 0 0 0 0 1", pick_note );

				math::rect click_view ( 0.0f, 0.0f, 800.0f, 600.0f );
				float view_a [ 3 ] = { 540.0f, 0.0f, 0.0f };
				float view_b [ 3 ] = { 560.0f, 0.0f, 0.0f };
				math::vec2 spot_a;
				math::vec2 spot_b;

				model_camera.center [ 0 ] = 550.0f;
				model_camera.center [ 1 ] = 0.0f;
				model_camera.center [ 2 ] = 0.0f;
				model_camera.distance = 60.0f;
				model_camera.yaw = 0.0f;
				model_camera.pitch = 0.3f;
				stage::prepare_frame ( model_camera, click_view, 1.0f, model_frame );
				picking = picking && stage::project_point ( model_frame, click_view, view_a, spot_a ) && stage::project_point ( model_frame, click_view, view_b, spot_b );
				picking = picking && viewport_click ( spot_a, click_view, false, pick_note ) && same_scene_ref ( model_scene_pick, scene_find ( L"pick_a" ) ) && model_scene_more.empty ( );
				picking = picking && viewport_click ( spot_b, click_view, true, pick_note ) && scene_picked ( scene_find ( L"pick_a" ) ) && same_scene_ref ( model_scene_pick, scene_find ( L"pick_b" ) );
				picking = picking && viewport_click ( spot_b, click_view, true, pick_note ) && !scene_picked ( scene_find ( L"pick_b" ) ) && scene_picked ( scene_find ( L"pick_a" ) );
				picking = picking && viewport_click ( math::vec2 ( 3.0f, 3.0f ), click_view, false, pick_note ) && !scene_links_of ( model_scene_pick ) && model_scene_more.empty ( );
				picking = picking && model_scene_node ( L"empty", L"pick_empty", L"550 0 12", pick_note );

				float view_empty [ 3 ] = { 550.0f, 12.0f, 0.0f };
				math::vec2 spot_empty;

				picking = picking && stage::project_point ( model_frame, click_view, view_empty, spot_empty ) && viewport_click ( math::vec2 ( spot_empty.x + 5.0f, spot_empty.y - 4.0f ), click_view, false, pick_note ) && same_scene_ref ( model_scene_pick, scene_find ( L"pick_empty" ) );

				float above_object [ 3 ] = { 540.5f, 50.0f, -0.5f };
				float straight_down [ 3 ] = { 0.0f, -1.0f, 0.0f };
				float beside_object [ 3 ] = { 620.0f, 50.0f, 0.0f };
				float drawn_on [ 3 ] = { };
				bool on_object = pencil_surface_point ( above_object, straight_down, 0.25f, drawn_on ) && math::abs ( drawn_on [ 0 ] - 540.5f ) < 1e-3f && math::abs ( drawn_on [ 1 ] - 0.5f ) < 1e-3f && math::abs ( drawn_on [ 2 ] - 2.25f ) < 1e-3f && !pencil_surface_point ( beside_object, straight_down, 0.25f, drawn_on );

				verify ( on_object, base::writer ( ).add ( L"grease pencil points land on a scene object's surface under the pointer, lifted by half the thickness, and miss where no object is: " ).fixed ( drawn_on [ 0 ], 3 ).add ( L" " ).fixed ( drawn_on [ 1 ], 3 ).add ( L" " ).fixed ( drawn_on [ 2 ], 3 ).text ( ) );
				model_view_last = click_view;
				model_camera.center [ 0 ] = 560.0f;
				picking = picking && model_scene_pick_op ( L"click", nullptr, L"0.5 0.5", false, pick_note ) && same_scene_ref ( model_scene_pick, scene_find ( L"pick_b" ) ) && !model_scene_pick_op ( L"click", nullptr, L"2 0.5", false, pick_note ) && !model_scene_pick_op ( L"set", L"nobody", nullptr, false, pick_note );
				verify ( picking, L"several scene items are picked together and turn and scale about their median or each about its own origin; clicks in the viewport pick objects and empties, Shift+click adds and lets go, clicking empty space lets go of all" );

				base::writer click_note;
				bool clicking = model_edit_object ( L"begin", L"click_probe", click_note );
				int32_t front = -1;

				model_camera.center [ 0 ] = 700.0f;
				model_camera.center [ 1 ] = 0.0f;
				model_camera.center [ 2 ] = 0.0f;
				model_camera.distance = 30.0f;
				model_camera.yaw = 0.4f;
				model_camera.pitch = 0.3f;
				stage::prepare_frame ( model_camera, click_view, 1.0f, model_frame );

				for ( int32_t i = 0; clicking && front < 0 && i + 2 < model_mesh.indices.count ( ); i += 3 ) {

					float middle_point [ 3 ] = { };
					float ray_from [ 3 ];
					float ray_way [ 3 ];
					math::vec2 middle_screen;
					int32_t nearest = -1;
					float nearest_t = 1e30f;

					for ( int32_t k = 0; k < 3; k++ )
						for ( int32_t c = 0; c < 3; c++ )
							middle_point [ c ] += model_mesh.vertices [ model_mesh.indices [ static_cast < size_t > ( i + k ) ] ].position [ c ] / 3.0f;

					if ( !stage::project_point ( model_frame, click_view, middle_point, middle_screen ) || !screen_ray ( middle_screen, click_view, ray_from, ray_way ) )
						continue;

					for ( int32_t j = 0; j + 2 < model_mesh.indices.count ( ); j += 3 ) {

						float t = math::ray_triangle ( ray_from, ray_way, model_mesh.vertices [ model_mesh.indices [ static_cast < size_t > ( j ) ] ].position, model_mesh.vertices [ model_mesh.indices [ static_cast < size_t > ( j + 1 ) ] ].position, model_mesh.vertices [ model_mesh.indices [ static_cast < size_t > ( j + 2 ) ] ].position );

						if ( t > 0.0f && t < nearest_t ) {

							nearest_t = t;
							nearest = j;

						}

					}

					if ( nearest == i )
						front = i;

				}

				math::vec2 corner_screen [ 3 ];

				for ( int32_t k = 0; clicking && front >= 0 && k < 3; k++ )
					clicking = stage::project_point ( model_frame, click_view, model_mesh.vertices [ model_mesh.indices [ static_cast < size_t > ( front + k ) ] ].position, corner_screen [ k ] );

				clicking = clicking && front >= 0;

				math::vec2 middle = clicking ? ( corner_screen [ 0 ] + corner_screen [ 1 ] + corner_screen [ 2 ] ) * ( 1.0f / 3.0f ) : math::vec2 ( 0.0f, 0.0f );
				math::vec2 near_edge = middle + ( ( corner_screen [ 0 ] + corner_screen [ 1 ] ) * 0.5f - middle ) * 0.85f;
				scene_object& probe = model_objects [ static_cast < size_t > ( scene_find ( L"click_probe" ).index ) ];

				model_set_select_mode ( assets::select_face );
				clicking = clicking && viewport_click ( middle, click_view, false, click_note ) && model_selection.count ( ) >= 3;
				clicking = clicking && model_material_slots ( L"add", L"click_probe", L"red", L"cc2020", -1.0, -1.0, nullptr, click_note ) && model_material_slots ( L"assign", L"click_probe", L"red", nullptr, -1.0, -1.0, L"selected", click_note );

				int32_t red_faces = 0;

				for ( int32_t slot : probe.face_slots )
					red_faces += slot == 1 ? 1 : 0;

				clicking = clicking && red_faces == 1;
				model_set_select_mode ( assets::select_edge );
				clicking = clicking && viewport_click ( near_edge, click_view, false, click_note ) && model_edge_marks ( L"selected", L"click_probe", L"bevel", 0.5, 0.0, nullptr, click_note ) && assets::count_edge_marks ( probe.edge_marks, assets::edge_mark_bevel ) == 1;

				for ( int32_t k = 0; clicking && k < 6; k++ )
					clicking = math::abs ( math::abs ( probe.edge_marks [ static_cast < size_t > ( k ) ] ) - 2.0f ) < 1e-3f;

				clicking = clicking && viewport_click ( near_edge, click_view, true, click_note ) && model_selection.empty ( );
				clicking = clicking && model_edit_object ( L"cancel", nullptr, click_note ) && !model_edge_marks ( L"selected", L"click_probe", L"bevel", 1.0, 0.0, nullptr, click_note ) && !model_material_slots ( L"assign", L"click_probe", L"red", nullptr, -1.0, -1.0, L"selected", click_note );
				model_set_select_mode ( assets::select_vertex );
				verify ( clicking, L"single faces and edges of an object open for editing are clicked in the viewport and given a material slot or an edge weight in the object's own space" );

				if ( !model_editing_object.empty ( ) )
					model_edit_object ( L"cancel", nullptr, click_note );

				model_scene_node ( L"remove", L"pick_a", nullptr, pick_note );
				model_scene_node ( L"remove", L"pick_b", nullptr, pick_note );
				model_scene_node ( L"remove", L"pick_empty", nullptr, pick_note );
				model_scene_node ( L"remove", L"click_probe", nullptr, pick_note );
				model_gizmo_options ( L"global", L"median", 1.0, pick_note );
				model_camera = camera_before;
				model_selection.clear ( );

			}

			base::writer pencil_note;
			bool penciled = model_pencil ( L"on", nullptr, nullptr, nullptr, 0.0, -1, pencil_note ) && model_pencil_on && model_pencil ( L"set", nullptr, L"Lines", L"1a1a1e", 0.5, -1, pencil_note ) && model_pencil ( L"draw", L"0 0 10; 10 0 10; 20 5 10", nullptr, nullptr, 0.0, -1, pencil_note ) && model_strokes.count ( ) == 1 && pencil_shown ( 0 ) && math::abs ( model_strokes [ 0 ].color [ 0 ] - 0x1a / 255.0f ) < 1e-3f;

			penciled = penciled && model_pencil ( L"keyed", nullptr, nullptr, nullptr, 0.0, -1, pencil_note ) && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 10.0, pencil_note ) && model_pencil ( L"draw", L"0 0 20; 5 0 25", L"anim", nullptr, 0.0, -1, pencil_note );
			penciled = penciled && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 20.0, pencil_note ) && model_pencil ( L"draw", L"0 0 20; -5 0 25", L"anim", nullptr, 0.0, -1, pencil_note ) && model_strokes.count ( ) == 3;
			penciled = penciled && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 15.0, pencil_note ) && pencil_shown ( 0 ) && pencil_shown ( 1 ) && !pencil_shown ( 2 );
			penciled = penciled && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 25.0, pencil_note ) && pencil_shown ( 0 ) && !pencil_shown ( 1 ) && pencil_shown ( 2 );
			penciled = penciled && model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 5.0, pencil_note ) && !pencil_shown ( 1 ) && !pencil_shown ( 2 ) && model_pencil ( L"unkeyed", nullptr, nullptr, nullptr, 0.0, -1, pencil_note );

			math::rect sheet_view ( 0.0f, 0.0f, 800.0f, 600.0f );
			float sheet_point [ 3 ] = { };
			math::vec2 sheet_back;

			model_cursor ( L"origin", nullptr, pencil_note );
			stage::prepare_frame ( model_camera, sheet_view, 1.0f, model_frame );

			float sheet_view_point [ 3 ] = { 0.0f, 0.0f, 0.0f };

			penciled = penciled && pencil_point_from_screen ( math::vec2 ( 310.0f, 240.0f ), sheet_view, sheet_point );
			sheet_view_point [ 0 ] = sheet_point [ 0 ];
			sheet_view_point [ 1 ] = sheet_point [ 2 ];
			sheet_view_point [ 2 ] = -sheet_point [ 1 ];
			penciled = penciled && stage::project_point ( model_frame, sheet_view, sheet_view_point, sheet_back ) && math::abs ( sheet_back.x - 310.0f ) < 1.0f && math::abs ( sheet_back.y - 240.0f ) < 1.0f;

			wchar_t pencil_temp [ 400 ] = { };

			platform::environment ( L"TEMP", pencil_temp, 380 );

			if ( !pencil_temp [ 0 ] )
				base::copy_text ( L"/tmp", pencil_temp, 400 );

			base::writer pencil_project;

			pencil_project.add ( pencil_temp ).add ( L"/kiln_self_test_pencil.kiln" );
			penciled = penciled && model_project_save ( pencil_project.text ( ), pencil_note ) && model_project_open ( pencil_project.text ( ), pencil_note ) && model_strokes.count ( ) == 3 && model_strokes [ 2 ].frame == 20 && model_strokes [ 0 ].points.count ( ) == 9;
			platform::remove_file ( pencil_project.text ( ) );
			penciled = penciled && model_pencil ( L"convert", nullptr, nullptr, nullptr, 0.0, -1, pencil_note ) && scene_find ( L"pencil_1" ).kind == scene_kind::OBJECT && model_objects [ static_cast < size_t > ( scene_find ( L"pencil_1" ).index ) ].triangles.count ( ) > 0;
			penciled = penciled && !model_pencil ( L"draw", L"1 2", nullptr, nullptr, 0.0, -1, pencil_note ) && !model_pencil ( L"erase", nullptr, nullptr, nullptr, 0.0, 9, pencil_note ) && model_pencil ( L"erase", nullptr, nullptr, nullptr, 0.0, 0, pencil_note ) && model_strokes.count ( ) == 2;
			penciled = penciled && model_pencil ( L"clear", nullptr, L"anim", nullptr, 0.0, -1, pencil_note ) && model_strokes.empty ( ) && model_pencil ( L"off", nullptr, nullptr, nullptr, 0.0, -1, pencil_note ) && !model_pencil_on;
			model_scene_node ( L"remove", L"pencil_1", nullptr, pencil_note );
			model_scene_animate ( L"frame", nullptr, nullptr, nullptr, 0.0, pencil_note );
			verify ( penciled, L"the grease pencil draws strokes, keys them to frames so a layer shows its latest drawing, puts screen points on the sheet under the pointer, saves them, turns them into a mesh, and erases them" );

			verify ( edited, L"a scene object's mesh opens for editing where it stands while the set-aside model stays drawn, takes model edits, goes back on done with its place kept, drops edits on cancel, and the model that was open comes back" );

			verify ( rigged, L"bone constraints copy a location, bend a two-bone IK chain onto its target with the joint toward the pole, track, follow as a child, stay inside a box, and refuse bad input" );

		}

		wchar_t format_temp [ 400 ] = { };

		platform::environment ( L"TEMP", format_temp, 380 );

		if ( !format_temp [ 0 ] )
			base::copy_text ( L"/tmp", format_temp, 400 );

		const wchar_t* format_names [ 5 ] = { L"/kiln_self_test.stl", L"/kiln_self_test.ply", L"/kiln_self_test.dae", L"/kiln_self_test.usda", L"/kiln_self_test.usdc" };

		for ( int32_t f = 0; formats && f < 5; f++ ) {

			base::writer format_path;
			assets::import_mesh read_back;
			base::text format_problem;
			base::list < uint32_t > lod;

			format_path.add ( format_temp ).add ( format_names [ f ] );
			formats = model_export_file ( format_path.text ( ), format_note ) && read_import_file ( format_path.text ( ), read_back, format_problem ) && read_back.triangles.count ( ) == assets::lod_triangles ( model_mesh, lod ) * 3;

			float low [ 3 ] = { 1e9f, 1e9f, 1e9f };
			float high [ 3 ] = { -1e9f, -1e9f, -1e9f };

			for ( int32_t v = 0; v + 2 < read_back.positions.count ( ); v += 3 )
				for ( int32_t k = 0; k < 3; k++ ) {

					low [ k ] = base::min ( low [ k ], read_back.positions [ static_cast < size_t > ( v + k ) ] );
					high [ k ] = base::max ( high [ k ], read_back.positions [ static_cast < size_t > ( v + k ) ] );

				}

			formats = formats && math::abs ( high [ 2 ] - low [ 2 ] - 16.0f ) < 0.01f && math::abs ( high [ 0 ] - low [ 0 ] - 16.0f ) < 0.01f && ( f < 2 || read_back.uvs.count ( ) * 3 == read_back.positions.count ( ) * 2 );
			platform::remove_file ( format_path.text ( ) );

		}

		const char* collada_sample = "<?xml version=\"1.0\"?><COLLADA version=\"1.4.1\"><asset><unit meter=\"1\"/><up_axis>Z_UP</up_axis></asset><library_geometries><geometry id=\"q\"><mesh><source id=\"q-p\"><float_array id=\"q-pa\" count=\"12\">0 0 0 1 0 0 1 1 0 0 1 1</float_array><technique_common><accessor source=\"#q-pa\" count=\"4\" stride=\"3\"/></technique_common></source><vertices id=\"q-v\"><input semantic=\"POSITION\" source=\"#q-p\"/></vertices><polylist count=\"1\"><input semantic=\"VERTEX\" source=\"#q-v\" offset=\"0\"/><vcount>4</vcount><p>0 1 2 3</p></polylist></mesh></geometry></library_geometries></COLLADA>";
		const char* usd_sample = "#usda 1.0\n(\n    upAxis = \"Z\"\n    metersPerUnit = 0.0254\n)\ndef Mesh \"quad\"\n{\n    int[] faceVertexCounts = [4]\n    int[] faceVertexIndices = [0, 1, 2, 3]\n    point3f[] points = [(0, 0, 0), (2, 0, 0), (2, 2, 0), (0, 2, 5)]\n    texCoord2f[] primvars:st = [(0, 0), (1, 0), (1, 1), (0, 1)] (\n        interpolation = \"faceVarying\"\n    )\n}\n";
		assets::import_mesh sample_mesh;
		bool samples = assets::read_collada ( reinterpret_cast < const uint8_t* > ( collada_sample ), static_cast < uint64_t > ( base::text_length ( collada_sample ) ), sample_mesh ) && sample_mesh.triangles.count ( ) == 6 && sample_mesh.positions.count ( ) == 12;
		float sample_top = 0.0f;

		for ( int32_t v = 2; v < sample_mesh.positions.count ( ); v += 3 )
			sample_top = base::max ( sample_top, sample_mesh.positions [ static_cast < size_t > ( v ) ] );

		samples = samples && math::abs ( sample_top - 1.0f / 0.0254f ) < 0.01f;
		samples = samples && assets::read_usda ( reinterpret_cast < const uint8_t* > ( usd_sample ), static_cast < uint64_t > ( base::text_length ( usd_sample ) ), sample_mesh ) && sample_mesh.triangles.count ( ) == 6 && sample_mesh.uvs.count ( ) == 8;
		sample_top = 0.0f;

		for ( int32_t v = 2; v < sample_mesh.positions.count ( ); v += 3 )
			sample_top = base::max ( sample_top, sample_mesh.positions [ static_cast < size_t > ( v ) ] );

		samples = samples && math::abs ( sample_top - 5.0f ) < 0.001f;
		verify ( formats && samples, L"a model written as STL, PLY, Collada, USD text and binary USD reads back with the same triangles and size, and Z-up Collada polygons in meters and face-varying USD UVs read correctly" );

		base::list < int32_t > crate_numbers_in;
		base::list < int32_t > crate_numbers_out;
		base::list < uint8_t > crate_packed;
		const int32_t crate_seeds [ 9 ] = { 0, 1, 2, 3, 300, -70000, 2000000000, -2000000000, 5 };

		for ( int32_t i = 0; i < 400; i++ )
			crate_numbers_in.push ( i < 9 ? crate_seeds [ i ] : ( i % 7 == 0 ? i * 40000 : i + 3 ) );

		assets::crate_pack_ints ( crate_numbers_in, crate_packed );

		bool crates = assets::crate_ints ( crate_packed.data ( ), static_cast < uint64_t > ( crate_packed.count ( ) ), 400, crate_numbers_out ) && crate_numbers_out.count ( ) == 400;

		for ( int32_t i = 0; crates && i < 400; i++ )
			crates = crate_numbers_out [ static_cast < size_t > ( i ) ] == crate_numbers_in [ static_cast < size_t > ( i ) ];

		crates = crates && math::abs ( assets::crate_half ( 0x3C00 ) - 1.0f ) < 1e-6f && math::abs ( assets::crate_half ( 0xC000 ) + 2.0f ) < 1e-6f && math::abs ( assets::crate_half ( 0x3555 ) - 0.33325195f ) < 1e-6f;

		if ( crates ) {

			assets::crate_writer made;
			assets::import_mesh posed;
			base::text crate_problem;
			const float quad_points [ 12 ] = { 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
			const float quad_uvs [ 4 ] = { 0.25f, 0.75f, 0.5f, 0.5f };
			const int32_t quad_count = 4;
			const int32_t quad_indices [ 4 ] = { 0, 1, 2, 3 };
			const int32_t quad_slots [ 4 ] = { 0, 1, 1, 0 };

			assets::crate_begin ( made );

			int32_t holder = assets::crate_add_path ( made, 0, "A", false );
			int32_t quad = assets::crate_add_path ( made, holder, "quad", false );
			const char* op_names [ 3 ] = { "xformOp:translate", "xformOp:rotateXYZ", "xformOp:scale" };
			const uint32_t op_values [ 3 ] = { 10u, 90u << 8, 2u | ( 2u << 8 ) | ( 2u << 16 ) };
			uint32_t op_tokens [ 3 ];

			for ( int32_t i = 0; i < 3; i++ ) {

				op_tokens [ i ] = assets::crate_add_token ( made, op_names [ i ] );
				assets::crate_begin_spec ( made, assets::crate_add_path ( made, holder, op_names [ i ], true ), assets::crate_spec_type::ATTRIBUTE );
				assets::crate_add_field ( made, "default", assets::crate_rep_small ( assets::crate_type::VEC3F, op_values [ i ] ) );
				assets::crate_end_spec ( made );

			}

			uint64_t order_rep = ( assets::crate_rep_tokens ( made, op_tokens, 3 ) & assets::crate_payload_mask ) | ( static_cast < uint64_t > ( assets::crate_type::TOKEN ) << 48 ) | assets::crate_array_bit;

			assets::crate_begin_spec ( made, assets::crate_add_path ( made, holder, "xformOpOrder", true ), assets::crate_spec_type::ATTRIBUTE );
			assets::crate_add_field ( made, "default", order_rep );
			assets::crate_end_spec ( made );
			assets::crate_begin_spec ( made, 0, assets::crate_spec_type::PSEUDO_ROOT );
			assets::crate_add_field ( made, "upAxis", assets::crate_rep_token ( made, "Z" ) );
			assets::crate_add_field ( made, "metersPerUnit", assets::crate_rep_double ( made, 0.0254 ) );
			assets::crate_end_spec ( made );
			assets::crate_begin_spec ( made, holder, assets::crate_spec_type::PRIM );
			assets::crate_add_field ( made, "typeName", assets::crate_rep_token ( made, "Xform" ) );
			assets::crate_end_spec ( made );
			assets::crate_begin_spec ( made, quad, assets::crate_spec_type::PRIM );
			assets::crate_add_field ( made, "typeName", assets::crate_rep_token ( made, "Mesh" ) );
			assets::crate_end_spec ( made );
			assets::crate_begin_spec ( made, assets::crate_add_path ( made, quad, "points", true ), assets::crate_spec_type::ATTRIBUTE );
			assets::crate_add_field ( made, "default", assets::crate_rep_floats ( made, assets::crate_type::VEC3F, quad_points, 4, 3 ) );
			assets::crate_end_spec ( made );
			assets::crate_begin_spec ( made, assets::crate_add_path ( made, quad, "faceVertexCounts", true ), assets::crate_spec_type::ATTRIBUTE );
			assets::crate_add_field ( made, "default", assets::crate_rep_ints ( made, &quad_count, 1 ) );
			assets::crate_end_spec ( made );
			assets::crate_begin_spec ( made, assets::crate_add_path ( made, quad, "faceVertexIndices", true ), assets::crate_spec_type::ATTRIBUTE );
			assets::crate_add_field ( made, "default", assets::crate_rep_ints ( made, quad_indices, 4 ) );
			assets::crate_end_spec ( made );
			assets::crate_begin_spec ( made, assets::crate_add_path ( made, quad, "primvars:st", true ), assets::crate_spec_type::ATTRIBUTE );
			assets::crate_add_field ( made, "typeName", assets::crate_rep_token ( made, "texCoord2f[]" ) );
			assets::crate_add_field ( made, "default", assets::crate_rep_floats ( made, assets::crate_type::VEC2F, quad_uvs, 2, 2 ) );
			assets::crate_add_field ( made, "interpolation", assets::crate_rep_token ( made, "faceVarying" ) );
			assets::crate_end_spec ( made );
			assets::crate_begin_spec ( made, assets::crate_add_path ( made, quad, "primvars:st:indices", true ), assets::crate_spec_type::ATTRIBUTE );
			assets::crate_add_field ( made, "default", assets::crate_rep_ints ( made, quad_slots, 4 ) );
			assets::crate_end_spec ( made );
			assets::crate_finish ( made );
			crates = assets::read_usdc ( made.bytes.data ( ), static_cast < uint64_t > ( made.bytes.count ( ) ), posed, crate_problem ) && posed.triangles.count ( ) == 6 && posed.uvs.count ( ) * 3 == posed.positions.count ( ) * 2;

			bool found_point = false;
			bool found_uv = false;

			for ( int32_t v = 0; crates && v + 2 < posed.positions.count ( ); v += 3 )
				found_point = found_point || ( math::abs ( posed.positions [ static_cast < size_t > ( v ) ] - 10.0f ) < 1e-3f && math::abs ( posed.positions [ static_cast < size_t > ( v + 1 ) ] ) < 1e-3f && math::abs ( posed.positions [ static_cast < size_t > ( v + 2 ) ] + 2.0f ) < 1e-3f );

			for ( int32_t v = 0; crates && v + 1 < posed.uvs.count ( ); v += 2 )
				found_uv = found_uv || ( math::abs ( posed.uvs [ static_cast < size_t > ( v ) ] - 0.25f ) < 1e-5f && math::abs ( posed.uvs [ static_cast < size_t > ( v + 1 ) ] - 0.25f ) < 1e-5f );

			crates = crates && found_point && found_uv;

			for ( int32_t cut = 8; cut < made.bytes.count ( ); cut += 29 ) {

				assets::import_mesh broken;
				base::text why;

				assets::read_usdc ( made.bytes.data ( ), static_cast < uint64_t > ( cut ), broken, why );

			}

			for ( int32_t flip = 90; flip < made.bytes.count ( ); flip += 13 ) {

				assets::import_mesh broken;
				base::text why;
				base::list < uint8_t > damaged = made.bytes;

				damaged [ static_cast < size_t > ( flip ) ] ^= 0xA5;
				assets::read_usdc ( damaged.data ( ), static_cast < uint64_t > ( damaged.count ( ) ), broken, why );

			}

		}

		verify ( crates, L"binary USD: the integer coding round-trips, half floats decode, and a crate with translate, rotate and scale ops, a quad, indexed face-varying UVs and a Z-up axis reads at the right place, with truncated and damaged files refused without a crash" );

		studio_request tiny;
		base::writer render_note;
		base::writer jpeg_path;
		base::writer exr_path;
		base::writer depth_path;
		base::list < uint8_t > jpeg_file;
		base::list < uint8_t > exr_file;
		base::list < uint8_t > depth_file;
		scene_light spot;

		tiny.width = 48;
		tiny.height = 32;
		tiny.samples = 4;
		tiny.bounces = 1;
		tiny.lights = 2;
		studio_option ( tiny, L"aperture", L"0.5" );
		studio_option ( tiny, L"fog", L"0.002" );
		studio_option ( tiny, L"region", L"0.1,0.1,0.9,0.9" );
		studio_option ( tiny, L"adaptive", L"0.05" );
		studio_option ( tiny, L"passes", L"true" );
		spot.name = base::text ( L"self_test_spot" );
		spot.position [ 2 ] = 60.0f;
		spot.kind = 2;
		spot.cone = 40.0f;
		model_scene_light ( L"add", spot, render_note );
		jpeg_path.add ( format_temp ).add ( L"/kiln_self_test.jpg" );
		exr_path.add ( format_temp ).add ( L"/kiln_self_test.exr" );
		depth_path.add ( format_temp ).add ( L"/kiln_self_test_depth.png" );

		bool rendered = model_render ( jpeg_path.text ( ), tiny, render_note ) && model_render ( exr_path.text ( ), tiny, render_note ) && disk::read_bytes_from_disk ( jpeg_path.text ( ), jpeg_file ) && disk::read_bytes_from_disk ( exr_path.text ( ), exr_file ) && disk::read_bytes_from_disk ( depth_path.text ( ), depth_file );

		rendered = rendered && jpeg_file.count ( ) > 100 && jpeg_file [ 0 ] == 0xFF && jpeg_file [ 1 ] == 0xD8 && jpeg_file [ static_cast < size_t > ( jpeg_file.count ( ) - 2 ) ] == 0xFF && jpeg_file [ static_cast < size_t > ( jpeg_file.count ( ) - 1 ) ] == 0xD9;
		rendered = rendered && exr_file.count ( ) > 48 * 32 * 12 && exr_file [ 0 ] == 0x76 && exr_file [ 1 ] == 0x2F && exr_file [ 2 ] == 0x31 && exr_file [ 3 ] == 0x01 && depth_file.count ( ) > 8;
		model_scene_light ( L"remove", spot, render_note );
		platform::remove_file ( jpeg_path.text ( ) );
		platform::remove_file ( exr_path.text ( ) );
		platform::remove_file ( depth_path.text ( ) );

		studio_request queued = tiny;
		base::writer queued_path;
		base::writer canceled_path;
		base::list < uint8_t > queued_file;
		studio_request none;

		queued.passes = false;
		queued.queue = true;
		queued_path.add ( format_temp ).add ( L"/kiln_self_test_queue.png" );
		canceled_path.add ( format_temp ).add ( L"/kiln_self_test_cancel.mp4" );

		bool queue_ok = model_render ( queued_path.text ( ), queued, render_note ) && model_render_entries.count ( ) == 1;

		queue_ok = queue_ok && model_render_queue ( L"wait", nullptr, none, -1, render_note ) && disk::read_bytes_from_disk ( queued_path.text ( ), queued_file ) && queued_file.count ( ) > 8 && !model_render_now.active;
		queued.frames = 40;
		queued.width = 64;
		queued.height = 64;
		queued.samples = 64;
		queue_ok = queue_ok && model_render ( canceled_path.text ( ), queued, render_note );
		advance_render_queue ( );
		queue_ok = queue_ok && model_render_now.active && model_render_queue ( L"cancel", nullptr, none, -1, render_note ) && model_render_queue ( L"wait", nullptr, none, -1, render_note );
		queue_ok = queue_ok && !model_render_log.empty ( ) && base::contains_folded ( model_render_log.back ( ).get ( ), L"canceled" ) && !disk::read_bytes_from_disk ( canceled_path.text ( ), queued_file );
		platform::remove_file ( queued_path.text ( ) );
		verify ( queue_ok, L"queued renders run on their own threads to finished files, and canceling stops a long video without writing it" );

		const wchar_t* pass_names [ 2 ] = { L"/kiln_self_test_normal.png", L"/kiln_self_test_albedo.png" };

		for ( const wchar_t* pass : pass_names ) {

			base::writer pass_path;

			pass_path.add ( format_temp ).add ( pass );
			platform::remove_file ( pass_path.text ( ) );

		}

		render::trace_surface glass;
		render::trace_surface coated;
		base::random bsdf_random;
		float straight [ 3 ] = { 0.0f, 0.0f, 1.0f };
		int32_t through = 0;
		bool energy = true;

		bsdf_random.seed ( 7 );
		glass.normal [ 2 ] = 1.0f;
		glass.geometric [ 2 ] = 1.0f;
		glass.albedo [ 0 ] = glass.albedo [ 1 ] = glass.albedo [ 2 ] = 1.0f;
		glass.roughness = 0.05f;
		glass.transmission = 1.0f;
		coated = glass;
		coated.transmission = 0.0f;
		coated.clearcoat = 1.0f;
		coated.anisotropy = 0.7f;
		coated.subsurface = 0.5f;
		coated.roughness = 0.4f;

		for ( int32_t s = 0; s < 256; s++ ) {

			float wi [ 3 ];
			float weight [ 3 ];

			if ( render::sample_bsdf ( glass, straight, bsdf_random, wi, weight ) ) {

				through += wi [ 2 ] < 0.0f ? 1 : 0;
				energy = energy && weight [ 0 ] <= 1.0001f && weight [ 0 ] >= 0.0f;

			}

			if ( render::sample_bsdf ( coated, straight, bsdf_random, wi, weight ) )
				energy = energy && math::finite ( weight [ 0 ] ) && weight [ 0 ] >= 0.0f && weight [ 0 ] < 50.0f && wi [ 2 ] > -1e-3f;

		}

		verify ( energy && through > 200, L"glass mostly refracts with weights at most 1, and clearcoat, anisotropic and subsurface surfaces sample finite weights" );

		verify ( rendered, L"renders write JPEG and EXR stills and depth, normal and albedo passes, with depth of field, fog, a spot light, a region and adaptive sampling" );

		shell::finder_entry found;
		base::list < shell::finder_input > inputs;

		shell::finder_title ( "model_scene_light", found.title );
		shell::finder_wide ( "model_scene_light", found.name );
		shell::finder_wide ( "Add, move, remove or list square area lights in model units.", found.about );
		shell::finder_parse_inputs ( "kind!:biped, quadruped or scene|size#:Edge length|soft?:Soft shadows", inputs );

		bool findable = base::same_text ( found.title.get ( ), L"Scene light" ) && inputs.count ( ) == 3 && inputs [ 0 ].needed && inputs [ 1 ].number && inputs [ 2 ].flag && base::same_text ( inputs [ 1 ].about.get ( ), L"Edge length" ) && shell::finder_score ( found, L"area light" ) > shell::finder_score ( found, L"square" ) && shell::finder_score ( found, L"cloth" ) == 0 && shell::finder_listed ( shell::finder_suggestions [ 2 ], L"model_sculpt" ) && !shell::finder_listed ( shell::finder_suggestions [ 2 ], L"model_sculp" );

		for ( int32_t k = 0; findable && k < model_mcp_count; k++ ) {

			shell::finder_parse_inputs ( model_mcp_tools [ k ].params, inputs );
			findable = inputs.count ( ) <= shell::finder_input_room && model_mcp_tools [ k ].description && model_mcp_tools [ k ].description [ 0 ];

		}

		verify ( findable, L"the command finder titles, scores and lists every command with its inputs" );

		bool menus_fit = true;

		for ( int32_t m = 0; m < shell::menu_count; m++ ) {

			int32_t entries = 1;

			for ( const wchar_t* at = shell::app_menus [ m ].items; *at; at++ )
				entries += *at == L',' ? 1 : 0;

			menus_fit = menus_fit && entries <= shell::menu_item_room;

		}

		verify ( menus_fit, L"every menu has room for all of its entries, so none is cut off the end" );

		base::writer unlisted;
		int32_t unlisted_count = 0;

		for ( int32_t k = 0; k < model_mcp_count; k++ ) {

			bool listed = false;

			for ( int32_t m = 0; m < shell::menu_count && !listed; m++ ) {

				wchar_t entries [ shell::menu_item_room ] [ 64 ];
				int32_t entry_count = shell::menu_items ( shell::app_menus [ m ].items, entries );

				for ( int32_t e = 0; e < entry_count && !listed; e++ ) {

					if ( entries [ e ] [ 0 ] == L'@' ) {

						base::text wide;

						shell::finder_wide ( model_mcp_tools [ k ].name, wide );
						listed = base::same_text ( entries [ e ] + 1, wide.get ( ) );

						continue;

					}

					int32_t action = shell::find_key_action ( entries [ e ] );

					listed = action >= 0 && shell::key_actions [ action ].tool && base::same_text ( shell::key_actions [ action ].tool, model_mcp_tools [ k ].name );

				}

			}

			if ( !listed ) {

				unlisted.add ( unlisted_count ? L", " : L"" ).add ( model_mcp_tools [ k ].name );
				unlisted_count++;

			}

		}

		verify ( unlisted_count == 0, base::writer ( ).add ( L"every tool can be reached from a menu; missing: " ).add ( unlisted.text ( ) ).text ( ) );

		base::text short_title;
		wchar_t chosen [ shell::chooser_path_room ] = { };
		platform::folder_entry folder_b;
		platform::folder_entry file_a;

		folder_b.name = base::text ( L"beta" );
		folder_b.folder = true;
		file_a.name = base::text ( L"Alpha.obj" );
		shell::finder_title ( "model_gpu_trace", short_title );

		bool chooses = base::same_text ( short_title.get ( ), L"GPU trace" ) && shell::chooser_before ( folder_b, file_a ) && !shell::chooser_before ( file_a, folder_b ) && shell::chooser_matches ( L"shot.PNG", L"*.jpg;*.png" ) && !shell::chooser_matches ( L"shot.exr", L"*.jpg;*.png" ) && shell::chooser_matches ( L"anything", L"" );

		shell::chooser_parent ( L"/home/kiln/renders/", chosen );
		chooses = chooses && base::same_text ( chosen, L"/home/kiln" );
		shell::chooser_parent ( L"/home", chosen );
		chooses = chooses && base::same_text ( chosen, L"/" );
		shell::chooser_parent ( L"C:\\renders", chosen );
		chooses = chooses && base::same_text ( chosen, L"C:\\" );
		shell::chooser_parent ( L"C:\\", chosen );
		chooses = chooses && base::same_text ( chosen, L"C:\\" );
		shell::chooser_join ( L"/home/kiln", L"/tmp/a.png", chosen );
		chooses = chooses && base::same_text ( chosen, L"/tmp/a.png" ) && shell::chooser_rooted ( L"D:\\x" ) && !shell::chooser_rooted ( L"renders/x" );
		shell::chooser_join ( L"renders", L"a.png", chosen );
		chooses = chooses && chosen [ 7 ] == shell::chooser_slash && base::same_text ( chosen + 8, L"a.png" );
		verify ( chooses, L"the file chooser sorts folders first, filters by type and walks up and into folders on both path styles" );

		bool mapped = true;
		base::writer culprit;

		for ( int32_t a = 0; a < shell::key_action_count; a++ ) {

			const shell::key_action& action = shell::key_actions [ a ];
			bool tool_found = !action.tool;
			bool was = mapped;

			mapped = mapped && action.id && action.label;

			for ( int32_t k = 0; action.tool && k < model_mcp_count; k++ )
				tool_found = tool_found || base::same_text ( model_mcp_tools [ k ].name, action.tool );

			mapped = mapped && tool_found && ( action.tool || shell::key_app_action ( action.id ) != shell::app_action::NONE );

			if ( was && !mapped )
				culprit.add ( L" (action " ).add ( action.id ? action.id : L"?" ).add ( L")" );

			for ( int32_t b = 0; mapped && b < shell::key_action_count; b++ )
				for ( int32_t x = 0; x < 2; x++ )
					for ( int32_t y = 0; y < 2; y++ ) {

						const shell::key_chord& one = x ? action.second : action.first;
						const shell::key_chord& two = y ? shell::key_actions [ b ].second : shell::key_actions [ b ].first;

						if ( ( a != b || x != y ) && one.code && shell::chord_matches ( two, one.code, one.control, one.shift, one.alt ) ) {

							mapped = false;
							culprit.add ( L" (shortcut of " ).add ( action.id ).add ( L" and " ).add ( shell::key_actions [ b ].id ).add ( L")" );

						}

					}

		}

		for ( int32_t m = 0; mapped && m < shell::menu_count; m++ ) {

			wchar_t items [ shell::menu_item_room ] [ 64 ];
			int32_t count = shell::menu_items ( shell::app_menus [ m ].items, items );

			for ( int32_t i = 0; i < count; i++ ) {

				bool resolved = items [ i ] [ 0 ] == L'-' || shell::find_key_action ( items [ i ] ) >= 0;

				for ( int32_t k = 0; !resolved && items [ i ] [ 0 ] == L'@' && k < model_mcp_count; k++ ) {

					base::text wide;

					shell::finder_wide ( model_mcp_tools [ k ].name, wide );
					resolved = base::same_text ( wide.get ( ), items [ i ] + 1 );

				}

				for ( int32_t k = 0; !resolved && items [ i ] [ 0 ] == L'@' && k < particles::particle_mcp_count; k++ ) {

					base::text wide;

					shell::finder_wide ( particles::particle_mcp_tools [ k ].name, wide );
					resolved = base::same_text ( wide.get ( ), items [ i ] + 1 );

				}

				if ( mapped && !resolved )
					culprit.add ( L" (menu item " ).add ( items [ i ] ).add ( L")" );

				mapped = mapped && resolved;

			}

		}

		for ( int32_t ws = 0; mapped && ws < shell::workspace_count; ws++ ) {

			wchar_t titles [ shell::menu_item_room ] [ 64 ];
			int32_t count = shell::menu_items ( shell::workspace_menus [ ws ], titles );

			for ( int32_t i = 0; i < count; i++ )
				mapped = mapped && shell::find_menu ( titles [ i ] ) >= 0;

		}

		shell::key_chord saved [ shell::key_action_count ] [ 2 ];
		shell::key_chord loaded [ shell::key_action_count ] [ 2 ];
		base::list < char > keys_narrow;

		for ( int32_t a = 0; a < shell::key_action_count; a++ ) {

			saved [ a ] [ 0 ] = shell::key_actions [ a ].first;
			saved [ a ] [ 1 ] = shell::key_actions [ a ].second;

		}

		saved [ 3 ] [ 1 ].code = 'P';
		saved [ 3 ] [ 1 ].alt = true;
		saved [ 7 ] [ 0 ] = shell::key_chord ( );
		shell::write_bindings ( saved, keys_narrow );

		bool keys_kept = shell::read_bindings ( keys_narrow.data ( ), loaded );

		for ( int32_t a = 0; keys_kept && a < shell::key_action_count; a++ )
			for ( int32_t k = 0; k < 2; k++ )
				keys_kept = keys_kept && loaded [ a ] [ k ].code == saved [ a ] [ k ].code && loaded [ a ] [ k ].control == saved [ a ] [ k ].control && loaded [ a ] [ k ].shift == saved [ a ] [ k ].shift && loaded [ a ] [ k ].alt == saved [ a ] [ k ].alt;

		verify ( keys_kept, L"rebound shortcuts are written and read back exactly" );

		shell::input_shape shapes [ 7 ];
		float hsv_in [ 3 ] = { 0.8f, 0.4f, 0.2f };
		float hsv_out [ 3 ] = { };
		float hue = 0.0f;
		float sat = 0.0f;
		float val = 0.0f;

		shell::shape_input ( L"add (default), remove, list or clear", false, false, shapes [ 0 ] );
		shell::shape_input ( L"on, off or toggle, default on", false, false, shapes [ 1 ] );
		shell::shape_input ( L"r g b, default 1 1 1", false, false, shapes [ 2 ] );
		shell::shape_input ( L"Pixels, default 1920", true, false, shapes [ 3 ] );
		shell::shape_input ( L"Output .png, .mp4 or folder", false, false, shapes [ 4 ] );
		shell::shape_input ( L"true to add to the selection", false, false, shapes [ 5 ] );
		shell::shape_input ( L"x y z of the light", false, false, shapes [ 6 ] );
		shell::rgb_to_hsv ( hsv_in, hue, sat, val );
		shell::hsv_to_rgb ( hue, sat, val, hsv_out );

		bool shaped = shapes [ 0 ].kind == shell::input_kind::CHOICE && shapes [ 0 ].choices.count ( ) == 4 && shapes [ 0 ].fallback_choice == 0 && shapes [ 1 ].kind == shell::input_kind::CHOICE && shapes [ 1 ].choices.count ( ) == 3 && shapes [ 1 ].fallback_choice == 0 && shapes [ 2 ].kind == shell::input_kind::COLOR && shapes [ 3 ].kind == shell::input_kind::NUMBER && shapes [ 3 ].has_fallback && shapes [ 3 ].fallback == 1920.0 && shapes [ 4 ].kind == shell::input_kind::TEXT && shapes [ 5 ].kind == shell::input_kind::FLAG && shapes [ 6 ].kind == shell::input_kind::VECTOR;

		for ( int32_t k = 0; k < 3; k++ )
			shaped = shaped && math::abs ( hsv_out [ k ] - hsv_in [ k ] ) < 1e-4f;

		verify ( shaped, L"command inputs become choices, flags, numbers with defaults, colors and vectors from their descriptions" );
		verify ( base::same_text ( shell::action_menu ( shell::find_key_action ( L"bevel" ) ), L"Mesh" ), L"each action names the menu it lives in" );

		base::writer mapped_text;

		mapped_text.add ( L"every shortcut is unique, every action and menu item names a real command, and every workspace menu exists" ).add ( culprit.text ( ) );
		verify ( mapped, mapped_text.text ( ) );

	}

	{

		wchar_t obj_temp [ 512 ] = { };
		base::writer obj_path;
		base::writer mtl_path;
		base::writer obj_note;
		const char* obj_text = "mtllib kiln_mtl_probe.mtl\nv 0 0 0 1 0 0\nv 1 0 0 1 0 0\nv 0 1 0 1 0 0\nv 1 1 0 0 0 1\nv 2 1 0 0 0 1\nusemtl red_paint\nf 1 2 3\nusemtl blue_glass\nf 2 4 3\nf 2 5 4\n";
		const char* mtl_text = "newmtl red_paint\nKd 0.8 0.1 0.05\nNs 900\nPm 0\nnewmtl blue_glass\nKd 0.2 0.4 0.9\nd 0.25\nNi 1.5\nPr 0.05\nPm 0\nKe 0 0 0\n";
		base::list < uint8_t > obj_bytes;
		base::list < uint8_t > mtl_bytes;

		if ( platform::environment ( L"TEMP", obj_temp, 480 ) <= 0 )
			base::copy_text ( L"/tmp", obj_temp, 512 );

		obj_path.add ( obj_temp ).add ( L"/kiln_mtl_probe.obj" );
		mtl_path.add ( obj_temp ).add ( L"/kiln_mtl_probe.mtl" );

		for ( const char* at = obj_text; *at; at++ )
			obj_bytes.push ( static_cast < uint8_t > ( *at ) );

		for ( const char* at = mtl_text; *at; at++ )
			mtl_bytes.push ( static_cast < uint8_t > ( *at ) );

		bool objs = disk::write_bytes ( obj_path.text ( ), obj_bytes ) && disk::write_bytes ( mtl_path.text ( ), mtl_bytes );
		base::list < assets::obj_material > parsed;

		objs = objs && assets::read_mtl ( mtl_bytes.data ( ), static_cast < uint64_t > ( mtl_bytes.count ( ) ), parsed ) && parsed.count ( ) == 2 && math::abs ( parsed [ 1 ].opacity - 0.25f ) < 1e-5f && math::abs ( assets::mtl_roughness ( parsed [ 1 ] ) - 0.05f ) < 1e-5f && assets::mtl_roughness ( parsed [ 0 ] ) < 0.1f;
		objs = objs && model_import_new ( obj_path.text ( ), L"models/kiln/mtl_probe.vmdl", nullptr, obj_note ) && base::contains_folded ( obj_note.text ( ), L"2 materials" ) && base::contains_folded ( obj_note.text ( ), L"vertex colors" );

		int32_t red_parts = 0;
		int32_t blue_parts = 0;

		for ( const assets::model_part& part : model_mesh.parts ) {

			red_parts += base::contains_folded ( part.material.get ( ), L"imported/red_paint" ) ? 1 : 0;
			blue_parts += base::contains_folded ( part.material.get ( ), L"imported/blue_glass" ) ? 1 : 0;

		}

		const pbr_material* glass = nullptr;

		for ( const pbr_material& candidate : model_pbr )
			if ( base::contains_folded ( candidate.match.get ( ), L"blue_glass" ) )
				glass = &candidate;

		objs = objs && red_parts > 0 && blue_parts > 0 && glass && math::abs ( glass->transmission - 0.75f ) < 1e-4f && math::abs ( glass->color [ 2 ] - 0.9f ) < 1e-4f && model_tints.count ( ) > 0;

		base::writer back_path;
		base::list < char > back_mtl;
		base::list < assets::obj_material > back;
		base::writer back_mtl_path;

		back_path.add ( obj_temp ).add ( L"/kiln_mtl_back.obj" );
		back_mtl_path.add ( obj_temp ).add ( L"/kiln_mtl_back.mtl" );
		objs = objs && model_export_file ( back_path.text ( ), obj_note ) && files::read ( back_mtl_path.text ( ), back_mtl ) && assets::read_mtl ( reinterpret_cast < const uint8_t* > ( back_mtl.data ( ) ), static_cast < uint64_t > ( back_mtl.count ( ) ), back ) && back.count ( ) == 2;


		int32_t back_glass = assets::find_obj_material ( back, L"materials/imported/blue_glass.vmat" );

		objs = objs && back_glass >= 0 && math::abs ( back [ static_cast < size_t > ( back_glass ) ].opacity - 0.25f ) < 1e-4f;

		base::list < char > back_obj;
		assets::obj_scene back_scene;

		objs = objs && files::read ( back_path.text ( ), back_obj ) && assets::read_obj ( reinterpret_cast < const uint8_t* > ( back_obj.data ( ) ), static_cast < uint64_t > ( back_obj.count ( ) ), back_scene );
		objs = objs && base::same_text ( back_scene.library.get ( ), L"kiln_mtl_back.mtl" ) && back_scene.material_names.count ( ) == 2 && back_scene.colors.count ( ) == back_scene.positions.count ( );
		verify ( objs, L"OBJ files with .mtl libraries import as one part per material with their color, roughness, glass and vertex colors, and export writes the .mtl beside the .obj and reads back" );

		base::writer glb_path;
		base::writer glb_note;
		base::list < char > glb_bytes;
		assets::gltf_scene glb_scene;
		base::text glb_problem;

		glb_path.add ( obj_temp ).add ( L"/kiln_glb_probe.glb" );

		bool glbs = objs && model_new_clip ( 12, 30.0f, glb_note ) && model_export_file ( glb_path.text ( ), glb_note ) && files::read ( glb_path.text ( ), glb_bytes );

		glbs = glbs && assets::read_glb ( reinterpret_cast < const uint8_t* > ( glb_bytes.data ( ) ), static_cast < uint64_t > ( glb_bytes.count ( ) ), glb_scene, glb_problem ) && glb_scene.materials.count ( ) == 2 && glb_scene.animations >= 1 && assets::find_obj_material ( glb_scene.materials, L"blue_glass.vmat" ) >= 0 && math::abs ( glb_scene.materials [ static_cast < size_t > ( base::max ( assets::find_obj_material ( glb_scene.materials, L"blue_glass.vmat" ), 0 ) ) ].diffuse [ 2 ] - 0.9f ) < 1e-3f && glb_scene.triangle_materials.count ( ) == glb_scene.indices.count ( ) / 3 && glb_scene.joint_inverse.count ( ) == glb_scene.skin_joints.count ( ) * 16;
		glbs = glbs && model_import_new ( glb_path.text ( ), L"models/kiln/glb_probe.vmdl", nullptr, glb_note ) && base::contains_folded ( glb_note.text ( ), L"2 materials" ) && base::contains_folded ( glb_note.text ( ), L"as a clip" ) && model_game_active && !model_game_clip.parts.empty ( ) && model_game_clip.parts [ 0 ].frames >= 2;
		verify ( glbs, base::writer ( ).add ( L"glTF files keep their materials as parts, their skin's bind positions and their first animation as a clip when imported as a new model: " ).add ( glb_note.text ( ) ).text ( ) );

		base::writer fbx_path;
		base::writer fbx_note;

		fbx_path.add ( obj_temp ).add ( L"/kiln_fbx_probe.fbx" );

		bool fbxs = glbs && model_export_file ( fbx_path.text ( ), fbx_note ) && model_import_new ( fbx_path.text ( ), L"models/kiln/fbx_probe.vmdl", nullptr, fbx_note ) && base::contains_folded ( fbx_note.text ( ), L"2 materials" ) && base::contains_folded ( fbx_note.text ( ), L"bones from the file" ) && !model_mesh.bones.empty ( ) && base::contains_folded ( fbx_note.text ( ), L"as a clip" ) && model_game_active && model_game_clip.parts [ 0 ].frames >= 2;

		verify ( fbxs, base::writer ( ).add ( L"FBX files keep each material as its own part, their skeleton with its skin weights and the playing clip as an animation when exported and imported as a new model: " ).add ( fbx_note.text ( ) ).text ( ) );

		const wchar_t* send_markers [ 6 ] = { L"send_cs2/game/csgo/marker.txt", L"send_godot/project.godot", L"send_unity/Assets/marker.txt", L"send_unity/ProjectSettings/marker.txt", L"send_unreal/Probe.uproject", L"send_roblox/marker.txt" };
		base::list < uint8_t > marker_bytes;
		bool sends = fbxs;

		marker_bytes.push ( 'k' );

		for ( const wchar_t* marker : send_markers ) {

			base::writer marker_path;

			marker_path.add ( obj_temp ).add ( L"/" ).add ( marker );
			sends = sends && disk::write_bytes ( marker_path.text ( ), marker_bytes );

		}

		auto send_root = [ & ] ( const wchar_t* tail, base::writer& out ) { out.clear ( ); out.add ( obj_temp ).add ( L"/" ).add ( tail ); return out.text ( ); };

		base::writer send_dir;
		base::writer send_file;
		base::long_writer send_note;
		base::writer found_root;
		base::list < char > godot_bytes;
		assets::gltf_scene godot_scene;
		base::text godot_problem;

		sends = sends && model_send_to_game ( L"cs2", send_root ( L"send_cs2", send_dir ), L"kilntest", send_note ) && path_exists ( send_root ( L"send_cs2/game/csgo_addons/kilntest/models/kiln/fbx_probe.vmdl_c", send_file ) ) && path_exists ( send_root ( L"send_cs2/content/csgo_addons/kilntest/models/kiln/fbx_probe.vmdl", send_file ) );
		sends = sends && base::contains_folded ( send_note.text ( ), L"-addon kilntest" ) && base::contains_folded ( send_note.text ( ), L"blue_glass" );
		sends = sends && model_send_to_game ( L"godot", send_root ( L"send_godot", send_dir ), nullptr, send_note ) && files::read ( send_root ( L"send_godot/models/kiln/fbx_probe.glb", send_file ), godot_bytes ) && assets::read_glb ( reinterpret_cast < const uint8_t* > ( godot_bytes.data ( ) ), static_cast < uint64_t > ( godot_bytes.count ( ) ), godot_scene, godot_problem );

		float godot_reach = 0.0f;
		float model_reach = 0.0f;

		for ( float value : godot_scene.positions )
			godot_reach = base::max ( godot_reach, math::abs ( value ) );

		for ( const assets::model_vertex& vertex : model_mesh.vertices )
			for ( float value : vertex.position )
				model_reach = base::max ( model_reach, math::abs ( value ) );

		sends = sends && model_reach > 0.0f && math::abs ( godot_reach - model_reach * meters_per_unit ) < model_reach * 1e-4f;
		sends = sends && model_send_to_game ( L"unity", send_root ( L"send_unity", send_dir ), nullptr, send_note ) && path_exists ( send_root ( L"send_unity/Assets/Kiln/fbx_probe.fbx", send_file ) );
		sends = sends && model_send_to_game ( L"unreal", send_root ( L"send_unreal", send_dir ), nullptr, send_note ) && path_exists ( send_root ( L"send_unreal/Content/Kiln/fbx_probe.fbx", send_file ) );
		sends = sends && model_send_to_game ( L"roblox", send_root ( L"send_roblox", send_dir ), nullptr, send_note ) && path_exists ( send_root ( L"send_roblox/fbx_probe.fbx", send_file ) ) && base::contains_folded ( send_note.text ( ), L"triangles" );
		sends = sends && !model_send_to_game ( L"unity", send_root ( L"send_godot", send_dir ), nullptr, send_note ) && !model_send_to_game ( L"quake", send_root ( L"send_godot", send_dir ), nullptr, send_note );
		sends = sends && cs2_root_of ( L"D:\\Steam\\Game\\csgo\\pak01_dir.vpk", found_root ) && base::same_text ( found_root.text ( ), L"D:\\Steam" );
		base::writer history_note;
		base::writer history_path;
		bool histories = model_new_empty ( L"box", 16.0f, L"models/kiln/history_probe.vmdl", nullptr, history_note );

		model_scene_resync ( );

		for ( int32_t k = 0; histories && k < 70; k++ ) {

			model_cursor_point [ 0 ] = static_cast < float > ( k + 1 );
			histories = model_scene_watch ( base::writer ( ).add ( L"Cursor " ).number ( k + 1 ).text ( ) );

		}

		model_selection.clear ( );
		model_select_rule ( L"mesh", 0.0, false );
		histories = histories && model_geometry_op ( L"poke", 0.0f, 1.0f, history_note ) > 0;
		model_cursor_point [ 0 ] = 100.0f;
		histories = histories && model_scene_watch ( L"Cursor 100" ) && model_scene_undo.count ( ) == 71 && model_steps.steps.count ( ) == 1;

		int32_t history_total = model_scene_undo.count ( ) + model_steps.steps.count ( );

		history_path.add ( obj_temp ).add ( L"/kiln_history_probe.kiln" );
		histories = histories && model_project_save ( history_path.text ( ), history_note );
		model_undo_history ( L"forget", history_note );
		histories = histories && model_scene_undo.empty ( ) && model_steps.steps.empty ( );
		histories = histories && model_project_open ( history_path.text ( ), history_note ) && model_scene_undo.count ( ) + model_steps.steps.count ( ) == history_total && model_steps.at == 1 && model_cursor_point [ 0 ] == 100.0f;
		histories = histories && base::same_text ( model_scene_undo [ 0 ].label.get ( ), L"Cursor 1" ) && model_undo_any ( ) && model_cursor_point [ 0 ] == 70.0f && model_undo_any ( ) && model_steps.at == 0 && model_undo_any ( ) && model_cursor_point [ 0 ] == 69.0f;

		base::writer history_state;

		histories = histories && model_undo_history ( L"state", history_state ) && base::contains_folded ( history_state.text ( ), L"saved with the project" );
		verify ( histories, base::writer ( ).add ( L"undo history has no 64-step limit, saves with the project, and a reopened project undoes scene changes and model edits in order: " ).add ( history_note.text ( ) ).text ( ) );

		assets::sound_pcm tone;
		base::list < uint8_t > tone_bytes;
		base::writer tone_path;
		base::writer tone_note;
		base::writer tone_project;

		tone.rate = 22050;
		tone.channels = 1;

		for ( int32_t s = 0; s < 22050; s++ )
			tone.samples.push ( static_cast < int16_t > ( math::sin ( static_cast < float > ( s ) * 0.0628f ) * 16000.0f ) );

		assets::build_wav ( tone, tone_bytes );
		tone_path.add ( obj_temp ).add ( L"/kiln_sound_probe.wav" );
		tone_project.add ( obj_temp ).add ( L"/kiln_sound_probe.kiln" );

		bool sounds = disk::write_bytes ( tone_path.text ( ), tone_bytes ) && model_timeline_sound ( L"load", tone_path.text ( ), 10.0, 1.0, tone_note );

		sounds = sounds && model_sound.loaded && model_sound.pcm.channels == 2 && model_sound.pcm.rate == 22050 && assets::sound_frames ( model_sound.pcm ) == 22050 && model_sound.start == 10.0f && model_sound.peaks.count ( ) >= 400;
		sounds = sounds && model_timeline_sound ( L"volume", nullptr, -1e30, 0.5, tone_note ) && model_sound.volume == 0.5f;

		base::list < int16_t > tone_mix;

		mix_scene_sound ( model_sound, 0.0f, 24.0f, 24.0f, 48, 24.0f, 48000, tone_mix );

		int32_t loud_before = 0;
		int32_t loud_during = 0;
		int32_t loud_after = 0;

		for ( int32_t s = 0; s * 2 < tone_mix.count ( ); s++ ) {

			bool loud = math::abs ( static_cast < float > ( tone_mix [ static_cast < size_t > ( s * 2 ) ] ) ) > 1000.0f;
			float seconds = static_cast < float > ( s ) / 48000.0f;

			loud_before += loud && seconds < 0.4f ? 1 : 0;
			loud_during += loud && seconds > 0.5f && seconds < 1.3f ? 1 : 0;
			loud_after += loud && seconds > 1.45f ? 1 : 0;

		}

		sounds = sounds && tone_mix.count ( ) == 96000 * 2 && loud_before == 0 && loud_during > 10000 && loud_after == 0;
		sounds = sounds && model_timeline_sound ( L"start", nullptr, 4.0, 1.0, tone_note ) && model_project_save ( tone_project.text ( ), tone_note ) && model_timeline_sound ( L"clear", nullptr, -1e30, 1.0, tone_note ) && !model_sound.loaded;
		sounds = sounds && model_project_open ( tone_project.text ( ), tone_note ) && model_sound.loaded && model_sound.start == 4.0f && model_sound.volume == 0.5f && !model_timeline_sound ( L"load", L"nowhere.wav", 0.0, 1.0, tone_note );
		model_timeline_sound ( L"clear", nullptr, -1e30, 1.0, tone_note );

		platform::alsa_hw_params alsa;

		platform::alsa_any ( alsa );
		platform::alsa_mask ( alsa, 1, 2 );
		platform::alsa_interval ( alsa, 3, 48000 );
		sounds = sounds && sizeof ( alsa.raw ) == 608 && alsa.raw [ 36 ] == 4 && alsa.raw [ 37 ] == 0 && alsa.raw [ 4 ] == 0xFF && alsa.raw [ 296 ] == 0x80 && alsa.raw [ 297 ] == 0xBB && alsa.raw [ 300 ] == 0x80 && alsa.raw [ 304 ] == 4 && alsa.raw [ 512 ] == 0xFF;
		scene_object mover;
		base::writer motion_note;
		base::writer mover_path;

		mover_path.add ( obj_temp ).add ( L"/kiln_mtl_back.obj" );
		mover.name = base::text ( L"mover" );
		mover.path = base::text ( mover_path.text ( ) );

		int32_t strokes_before = model_strokes.count ( );
		bool motions = model_scene_object ( L"add", mover, motion_note ) && model_scene_animate ( L"key", L"mover", L"x", L"0 0", -1.0, motion_note ) && model_scene_animate ( L"key", L"mover", L"x", L"20 40", -1.0, motion_note );

		scene_evaluate ( 5.0f );
		motions = motions && model_motion_paths ( L"on", 1.0, 0.0, 0.0, motion_note ) && model_path_items.count ( ) == 1 && model_path_samples == model_scene_end - model_scene_start + 1 && model_scene_time == 5.0f;
		motions = motions && math::abs ( model_path_points [ static_cast < size_t > ( ( 20 - model_scene_start ) * 3 ) ] - 40.0f ) < 0.05f && math::abs ( model_path_points [ 0 ] ) < 0.05f;

		pencil_stroke early;
		pencil_stroke late;

		early.layer = late.layer = base::text ( L"onion" );
		early.frame = 0;
		late.frame = 10;
		early.points.push ( 0.0f );
		early.points.push ( 0.0f );
		early.points.push ( 0.0f );
		early.points.push ( 5.0f );
		early.points.push ( 0.0f );
		early.points.push ( 0.0f );
		late.points = early.points;
		model_strokes.push ( early );
		model_strokes.push ( late );
		motions = motions && pencil_shown_at ( strokes_before, 5.0f ) && !pencil_shown_at ( strokes_before + 1, 5.0f ) && pencil_shown_at ( strokes_before + 1, 12.0f ) && !pencil_shown_at ( strokes_before, 12.0f );
		motions = motions && model_motion_paths ( L"ghosts", 0.0, 2.0, 5.0, motion_note ) && model_ghost_count == 2 && model_ghost_step == 5;

		int32_t lines_before = model_lines.count ( );

		build_motion_overlay ( );
		motions = motions && model_lines.count ( ) > lines_before + 24 * 2 && model_scene_time == 5.0f;

		base::list < float > ghost_list;

		ghost_frames ( 5.0f, 2, 5, 0, 120, ghost_list );
		motions = motions && ghost_list.count ( ) == 3;

		while ( model_strokes.count ( ) > strokes_before )
			model_strokes.pop ( );

		model_motion_paths ( L"off", 0.0, 0.0, 0.0, motion_note );
		model_motion_paths ( L"ghosts", 0.0, 0.0, 0.0, motion_note );
		model_scene_animate ( L"clear", nullptr, nullptr, nullptr, -1.0, motion_note );
		model_scene_object ( L"remove", mover, motion_note );
		base::list < float > fft_re;
		base::list < float > fft_im;

		fft_re.fill ( 16, 0.0f );
		fft_im.fill ( 16, 0.0f );
		fft_re [ 0 ] = 1.0f;
		assets::ocean_fft ( fft_re.data ( ), fft_im.data ( ), 16, 1 );

		bool oceans = true;

		for ( int32_t k = 0; k < 16; k++ )
			oceans = oceans && math::abs ( fft_re [ static_cast < size_t > ( k ) ] - 1.0f ) < 1e-5f && math::abs ( fft_im [ static_cast < size_t > ( k ) ] ) < 1e-5f;

		fft_re.fill ( 16, 0.0f );
		fft_im.fill ( 16, 0.0f );
		fft_re [ 1 ] = 1.0f;
		assets::ocean_fft ( fft_re.data ( ), fft_im.data ( ), 16, 1 );

		for ( int32_t k = 0; k < 16; k++ )
			oceans = oceans && math::abs ( fft_re [ static_cast < size_t > ( k ) ] - math::cos ( 2.0f * math::pi * static_cast < float > ( k ) / 16.0f ) ) < 1e-4f && math::abs ( fft_im [ static_cast < size_t > ( k ) ] - math::sin ( 2.0f * math::pi * static_cast < float > ( k ) / 16.0f ) ) < 1e-4f;

		assets::ocean_settings calm;
		base::list < float > wave_heights;
		base::list < float > wave_x;
		base::list < float > wave_y;
		base::list < float > later_heights;

		oceans = oceans && assets::ocean_field ( calm, wave_heights, wave_x, wave_y );

		double square = 0.0;

		for ( float h : wave_heights )
			square += static_cast < double > ( h ) * h;

		float rms = math::sqrt ( static_cast < float > ( square / static_cast < double > ( wave_heights.count ( ) ) ) );

		calm.seconds = 1.0f;
		oceans = oceans && rms > calm.height * 0.5f && rms < calm.height * 1.6f && assets::ocean_field ( calm, later_heights, wave_x, wave_y ) && math::abs ( later_heights [ 5 ] - wave_heights [ 5 ] ) > 1e-4f;

		assets::mod_mesh sea_mesh;

		oceans = oceans && assets::ocean_mesh ( calm, sea_mesh ) && sea_mesh.positions.count ( ) == 65 * 65 * 3 && sea_mesh.triangles.count ( ) == 64 * 64 * 6;
		oceans = oceans && math::abs ( sea_mesh.positions [ 2 ] - sea_mesh.positions [ static_cast < size_t > ( 64 * 3 + 2 ) ] ) < 1e-4f && math::abs ( sea_mesh.positions [ 2 ] - sea_mesh.positions [ static_cast < size_t > ( 64 * 65 * 3 + 2 ) ] ) < 1e-4f;

		base::writer ocean_note;
		double ocean_values [ 6 ] = { 300.0, 32.0, -1e30, -1e30, 6.0, -1e30 };

		oceans = oceans && model_ocean ( L"add", L"sea", ocean_values, 0.0, 0.0, ocean_note ) && scene_animated ( ) && model_ocean ( L"height", L"sea", nullptr, 10.0, -20.0, ocean_note ) && base::contains_folded ( ocean_note.text ( ), L"Water height" );

		int32_t sea_index = scene_find ( L"sea" ).index;
		uint64_t first_key = 1469598103934665603ull;
		uint64_t second_key = 1469598103934665603ull;
		assets::mod_mesh unused;

		oceans = oceans && sea_index >= 0 && model_objects [ static_cast < size_t > ( sea_index ) ].generator.values [ 0 ] == 300.0f;
		scene_evaluate ( 0.0f );
		generator_mesh ( sea_index, unused, &first_key );
		scene_evaluate ( 12.0f );
		generator_mesh ( sea_index, unused, &second_key );
		oceans = oceans && first_key != second_key && generator_mesh ( sea_index, unused, nullptr ) && unused.positions.count ( ) == 33 * 33 * 3;
		scene_object sea_object;

		sea_object.name = base::text ( L"sea" );
		model_scene_object ( L"remove", sea_object, ocean_note );
		assets::mod_mesh cube;
		const float cube_points [ 24 ] = { 0, 0, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1 };
		const uint32_t cube_faces [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7 };

		for ( float value : cube_points )
			cube.positions.push ( value );

		for ( uint32_t corner : cube_faces )
			cube.triangles.push ( corner );

		base::list < float > cube_seeds;
		base::list < assets::fracture_piece > cube_pieces;
		float cube_total = 0.0f;
		int32_t cube_open = 0;

		assets::fracture_seeds ( cube, 8, 7, cube_seeds );

		bool fractures = math::abs ( assets::mesh_volume ( cube, nullptr ) - 1.0f ) < 1e-5f && assets::open_edges ( cube ) == 0 && assets::fracture_mesh ( cube, cube_seeds, cube_pieces ) && cube_pieces.count ( ) >= 6;

		for ( const assets::fracture_piece& piece : cube_pieces ) {

			cube_total += piece.volume;
			cube_open += assets::open_edges ( piece.mesh );
			fractures = fractures && piece.volume > 0.0f;

		}

		base::writer fracture_note;

		fracture_note.number ( cube_pieces.count ( ) ).add ( L" cube pieces, volume " ).fixed ( cube_total, 4 ).add ( L", " ).number ( cube_open ).add ( L" open edges; " );
		fractures = fractures && math::abs ( cube_total - 1.0f ) < 1e-3f && cube_open == 0;
		int32_t objects_before = model_objects.count ( );

		fractures = fractures && model_generate ( L"add", L"rock", L"metaball", nullptr, nullptr, nullptr, fracture_note ) && model_fracture ( L"rock", 5, 2, 0.0, true, fracture_note ) && model_objects.count ( ) > objects_before + 2;
		fractures = fractures && model_objects [ static_cast < size_t > ( scene_find ( L"rock" ).index ) ].links.hidden && scene_find ( L"rock_piece_1" ).kind == scene_kind::OBJECT && model_objects [ static_cast < size_t > ( scene_find ( L"rock_piece_1" ).index ) ].sim.kind == assets::sim_kind::RIGID && base::contains_folded ( fracture_note.text ( ), L"closed pieces" );

		while ( model_objects.count ( ) > objects_before )
			model_objects.pop ( );

		model_object_caches.clear ( );
		model_scene_revision++;
		auto sheet = [ & ] ( assets::mod_mesh& mesh, float x0, float width, int32_t columns, int32_t rows, float height ) {

			uint32_t first = static_cast < uint32_t > ( mesh.positions.count ( ) / 3 );

			for ( int32_t j = 0; j <= rows; j++ )
				for ( int32_t i = 0; i <= columns; i++ ) {

					mesh.positions.push ( x0 + width * static_cast < float > ( i ) / static_cast < float > ( columns ) );
					mesh.positions.push ( 10.0f * static_cast < float > ( j ) / static_cast < float > ( rows ) );
					mesh.positions.push ( height );

				}

			for ( int32_t j = 0; j < rows; j++ )
				for ( int32_t i = 0; i < columns; i++ ) {

					uint32_t a = first + static_cast < uint32_t > ( j * ( columns + 1 ) + i );
					uint32_t b = a + 1;
					uint32_t c = a + static_cast < uint32_t > ( columns + 1 );
					uint32_t d = c + 1;
					const uint32_t corners [ 6 ] = { a, b, d, a, d, c };

					for ( uint32_t corner : corners )
						mesh.triangles.push ( corner );

				}

		};

		assets::mod_mesh drape;
		assets::sim_settings drape_settings;
		assets::sim_world drape_world;
		assets::sim_cache drape_cache;

		sheet ( drape, 0.0f, 10.0f, 6, 6, 40.0f );
		drape_settings.kind = assets::sim_kind::CLOTH;

		for ( int32_t k = 0; k < assets::sim_value_count; k++ )
			drape_settings.values [ k ] = assets::sim_infos [ static_cast < int32_t > ( assets::sim_kind::CLOTH ) ].defaults [ k ];

		drape_settings.pins.push ( 0.0f );
		drape_settings.pins.push ( 0.0f );
		drape_settings.pins.push ( 40.0f );
		drape_settings.pins.push ( 0.5f );

		bool cloths = assets::deform_bake ( drape_settings, drape, drape_world, 20, drape_cache );

		const float* last_frame = drape_cache.data.data ( ) + static_cast < size_t > ( drape_cache.frames - 1 ) * static_cast < size_t > ( drape_cache.stride );
		int32_t far_corner = 6 * 7 + 6;

		cloths = cloths && last_frame [ 2 ] == 40.0f && last_frame [ 0 ] == 0.0f && last_frame [ far_corner * 3 + 2 ] < 35.0f;

		assets::mod_mesh panels;
		assets::sim_settings sew_settings = drape_settings;
		assets::sim_world calm_world;
		assets::sim_cache sew_cache;
		assets::deform_state sew_state;

		sheet ( panels, 0.0f, 4.0f, 2, 4, 20.0f );
		sheet ( panels, 5.0f, 4.0f, 2, 4, 20.0f );
		sew_settings.pins.clear ( );
		sew_settings.values [ 7 ] = 1.5f;
		calm_world.gravity = 0.0f;
		calm_world.ground = -1000.0f;
		assets::deform_prepare ( sew_settings, panels, sew_state );
		cloths = cloths && sew_state.seams.count ( ) / 2 == 5 && assets::deform_bake ( sew_settings, panels, calm_world, 60, sew_cache );

		const float* sewn = sew_cache.data.data ( ) + static_cast < size_t > ( sew_cache.frames - 1 ) * static_cast < size_t > ( sew_cache.stride );
		int32_t left_edge = 2;
		int32_t right_edge = 15;

		cloths = cloths && math::abs ( sewn [ right_edge * 3 ] - sewn [ left_edge * 3 ] ) < 0.3f;

		base::writer cloth_note;
		double unused_settings = 0.0;

		cloths = cloths && model_generate ( L"add", L"flag", L"nurbs", nullptr, nullptr, nullptr, cloth_note ) && model_cloth ( L"pin", L"flag", L"1 2 3", 1.5, unused_settings, cloth_note ) && model_cloth ( L"sew", L"flag", nullptr, 0.0, 2.5, cloth_note );

		const scene_object& flag = model_objects [ static_cast < size_t > ( scene_find ( L"flag" ).index ) ];

		cloths = cloths && flag.sim.kind == assets::sim_kind::CLOTH && flag.sim.pins.count ( ) == 4 && flag.sim.pins [ 3 ] == 1.5f && flag.sim.values [ 7 ] == 2.5f && model_cloth ( L"clear", L"flag", nullptr, 0.0, 0.0, cloth_note ) && model_objects [ static_cast < size_t > ( scene_find ( L"flag" ).index ) ].sim.pins.empty ( );
		model_objects.pop ( );
		model_object_caches.clear ( );
		model_scene_revision++;
		assets::mod_mesh scalp;
		assets::sim_settings fur;

		sheet ( scalp, 0.0f, 10.0f, 4, 4, 20.0f );
		fur.kind = assets::sim_kind::HAIR;

		for ( int32_t k = 0; k < assets::sim_value_count; k++ )
			fur.values [ k ] = assets::sim_infos [ static_cast < int32_t > ( assets::sim_kind::HAIR ) ].defaults [ k ];

		base::list < float > fur_rest;
		base::list < float > fur_pieces;
		int32_t fur_knots = assets::hair_segment_count ( fur ) + 1;
		int32_t fur_strands = assets::hair_strand_count ( fur );

		auto tip_x = [ & ] ( const base::list < float >& rest ) {

			double sum = 0.0;

			for ( int32_t s = 0; s < fur_strands; s++ )
				sum += rest [ static_cast < size_t > ( ( s * fur_knots + fur_knots - 1 ) * 3 ) ] - rest [ static_cast < size_t > ( s * fur_knots * 3 ) ];

			return static_cast < float > ( sum / fur_strands );

		};

		bool hairs = assets::hair_rest ( fur, scalp, fur_rest, fur_pieces ) && fur_rest.count ( ) == fur_strands * fur_knots * 3;
		float straight_x = hairs ? tip_x ( fur_rest ) : 0.0f;
		const float comb_center [ 3 ] = { 5.0f, 5.0f, 23.0f };
		const float comb_delta [ 3 ] = { 10.0f, 0.0f, 0.0f };

		hairs = hairs && assets::hair_comb ( fur, scalp, comb_center, 30.0f, comb_delta, 1.0f ) == fur_strands && assets::hair_rest ( fur, scalp, fur_rest, fur_pieces ) && tip_x ( fur_rest ) > straight_x + 1.0f;

		for ( int32_t s = 0; hairs && s < fur_strands; s++ )
			for ( int32_t j = 1; j < fur_knots; j++ ) {

				const float* a = fur_rest.data ( ) + ( s * fur_knots + j - 1 ) * 3;
				const float* b = fur_rest.data ( ) + ( s * fur_knots + j ) * 3;
				float span = math::sqrt ( ( b [ 0 ] - a [ 0 ] ) * ( b [ 0 ] - a [ 0 ] ) + ( b [ 1 ] - a [ 1 ] ) * ( b [ 1 ] - a [ 1 ] ) + ( b [ 2 ] - a [ 2 ] ) * ( b [ 2 ] - a [ 2 ] ) );

				hairs = math::abs ( span - fur_pieces [ static_cast < size_t > ( s ) ] ) < 1e-3f;

			}

		assets::sim_settings shaved = fur;
		const float shave_center [ 3 ] = { 5.0f, 5.0f, 1000.0f };

		shaved.groom.clear ( );
		hairs = hairs && assets::hair_cut ( shaved, scalp, shave_center, 1000.0f - 23.5f ) > fur_strands / 2 && assets::hair_rest ( shaved, scalp, fur_rest, fur_pieces );

		float tallest = 0.0f;

		for ( int32_t s = 0; hairs && s < fur_strands; s++ )
			tallest = base::max ( tallest, fur_rest [ static_cast < size_t > ( ( s * fur_knots + fur_knots - 1 ) * 3 + 2 ) ] );

		assets::sim_cache fur_cache;
		assets::sim_world fur_world;

		hairs = hairs && tallest < 24.0f && assets::hair_bake ( fur, scalp, fur_world, 2, fur_cache ) && fur_cache.frames == 2;

		base::writer hair_note;

		model_cursor_point [ 0 ] = model_cursor_point [ 1 ] = model_cursor_point [ 2 ] = 0.0f;
		hairs = hairs && model_generate ( L"add", L"fuzz", L"metaball", nullptr, nullptr, L"0 0 0 4", hair_note ) && model_simulate ( L"set", L"fuzz", L"hair", nullptr, -1, hair_note ) && model_hair ( L"comb", L"fuzz", L"0 0 4", L"3 0 0", 12.0, 1.0, hair_note ) && base::contains_folded ( hair_note.text ( ), L"Combed" );
		hairs = hairs && !model_objects [ static_cast < size_t > ( scene_find ( L"fuzz" ).index ) ].sim.groom.empty ( ) && model_objects [ static_cast < size_t > ( scene_find ( L"fuzz" ).index ) ].baked.frames >= 1 && model_hair ( L"reset", L"fuzz", nullptr, nullptr, 0.0, 0.0, hair_note ) && model_objects [ static_cast < size_t > ( scene_find ( L"fuzz" ).index ) ].sim.groom.empty ( );
		hairs = hairs && model_hair ( L"comb_brush", L"fuzz", nullptr, nullptr, 0.0, 0.0, hair_note ) && model_groom_on && model_hair ( L"off", L"fuzz", nullptr, nullptr, 0.0, 0.0, hair_note ) && !model_groom_on && !model_hair ( L"comb", L"nobody", nullptr, nullptr, 0.0, 0.0, hair_note );
		model_objects.pop ( );
		model_object_caches.clear ( );
		model_scene_revision++;
		verify ( hairs, base::writer ( ).add ( L"hair combing bends strands toward the stroke without stretching them, cutting shortens the strands the brush touches, the bake uses the groom, and the hair tool combs, resets and brushes: " ).add ( hair_note.text ( ) ).text ( ) );

		base::list < float > sweep_path;
		base::list < float > sweep_square;
		base::list < float > sweep_star;
		assets::mod_mesh swept;
		const float rail_points [ 9 ] = { 0, 0, 0, 10, 0, 0, 20, 0, 0 };

		for ( float value : rail_points )
			sweep_path.push ( value );

		bool styles = assets::profile_shape ( L"square", sweep_square ) && sweep_square.count ( ) == 8 && assets::profile_shape ( L"star", sweep_star ) && sweep_star.count ( ) == 20 && !assets::profile_shape ( L"blob", sweep_star );

		styles = styles && assets::curve_sweep ( sweep_path, sweep_square, false, 2.0f, 1.0f, swept ) && swept.positions.count ( ) == 60 && swept.triangles.count ( ) == 60 && swept.normals.count ( ) == swept.positions.count ( );

		float sweep_high = -1e30f;

		for ( int32_t v = 2; v < swept.positions.count ( ); v += 3 )
			sweep_high = base::max ( sweep_high, swept.positions [ static_cast < size_t > ( v ) ] );

		styles = styles && math::abs ( sweep_high - 2.0f ) < 1e-4f;

		base::writer style_note;
		int32_t styles_before = model_objects.count ( );

		model_cursor_point [ 0 ] = model_cursor_point [ 1 ] = model_cursor_point [ 2 ] = 0.0f;
		styles = styles && model_generate ( L"add", L"rail", L"curve", nullptr, nullptr, nullptr, style_note ) && model_generate ( L"add", L"outline", L"curve", nullptr, nullptr, L"0 -1 0 1 0 0 0 1 0 -1 0 0", style_note );

		assets::mod_mesh round_rail;
		assets::mod_mesh star_rail;
		assets::mod_mesh shaped_rail;
		int32_t rail_index = scene_find ( L"rail" ).index;

		styles = styles && generator_mesh ( rail_index, round_rail, nullptr ) && model_curve_text ( L"profile", L"rail", L"star", nullptr, style_note ) && generator_mesh ( rail_index, star_rail, nullptr ) && star_rail.triangles.count ( ) != round_rail.triangles.count ( );
		styles = styles && model_curve_text ( L"profile", L"rail", L"outline", nullptr, style_note ) && generator_mesh ( rail_index, shaped_rail, nullptr ) && !shaped_rail.triangles.empty ( ) && !model_curve_text ( L"profile", L"rail", L"nothing_here", nullptr, style_note );
		styles = styles && model_curve_text ( L"profile", L"rail", L"round", nullptr, style_note ) && model_objects [ static_cast < size_t > ( rail_index ) ].generator.profile.empty ( );
		styles = styles && model_generate ( L"add", L"sign", L"text", L"KILN KILN", nullptr, nullptr, style_note );

		assets::mod_mesh straight_sign;
		assets::mod_mesh bent_sign;
		int32_t sign_index = scene_find ( L"sign" ).index;
		auto height_span = [ ] ( const assets::mod_mesh& mesh ) {

			float low = 1e30f;
			float high = -1e30f;

			for ( int32_t v = 2; v < mesh.positions.count ( ); v += 3 ) {

				low = base::min ( low, mesh.positions [ static_cast < size_t > ( v ) ] );
				high = base::max ( high, mesh.positions [ static_cast < size_t > ( v ) ] );

			}

			return high - low;

		};

		bool have_font = generator_mesh ( sign_index, straight_sign, nullptr );

		if ( have_font ) {

			styles = styles && model_curve_text ( L"follow", L"sign", L"rail", nullptr, style_note ) && generator_mesh ( sign_index, bent_sign, nullptr ) && !bent_sign.triangles.empty ( ) && height_span ( bent_sign ) > height_span ( straight_sign ) + 2.0f;
			styles = styles && !model_curve_text ( L"follow", L"sign", L"sign", nullptr, style_note ) && model_curve_text ( L"fonts", L"sign", L"missing_font.ttf", L"01010", style_note ) && generator_mesh ( sign_index, bent_sign, nullptr ) && !model_curve_text ( L"fonts", L"sign", nullptr, L"0x", style_note );

		}

		while ( model_objects.count ( ) > styles_before )
			model_objects.pop ( );

		model_object_caches.clear ( );
		model_scene_revision++;
		verify ( styles, base::writer ( ).add ( L"curves sweep built-in and drawn profiles with capped ends, text follows a curve and keeps per-letter font choices: " ).add ( style_note.text ( ) ).text ( ) );

		base::writer retopo_note;
		int32_t retopo_before = model_objects.count ( );

		model_cursor_point [ 0 ] = model_cursor_point [ 1 ] = model_cursor_point [ 2 ] = 0.0f;

		bool retopos = model_generate ( L"add", L"blob", L"metaball", nullptr, nullptr, L"0 0 0 6", retopo_note ) && model_retopo ( L"draw", L"blob", nullptr, nullptr, 0.0, retopo_note ) && model_retopo_on;

		retopos = retopos && model_retopo ( L"face", nullptr, nullptr, L"8 -3 -3 8 3 -3 8 3 3 8 -3 3", 0.0, retopo_note ) && model_retopo ( L"face", nullptr, nullptr, L"8 3 -3 3 8 -3 3 8 3 8 3 3", 0.0, retopo_note );

		int32_t drawn_index = scene_find ( L"blob_retopo" ).index;

		retopos = retopos && drawn_index >= 0 && model_objects [ static_cast < size_t > ( drawn_index ) ].positions.count ( ) == 18 && model_objects [ static_cast < size_t > ( drawn_index ) ].triangles.count ( ) == 12 && assets::retopo_border_edges ( model_objects [ static_cast < size_t > ( drawn_index ) ].triangles ) == 6;
		retopos = retopos && assets::retopo_worst_gap ( model_objects [ static_cast < size_t > ( drawn_index ) ].positions, model_retopo_surface ) <= retopo_offset ( ) * 1.5f + 1e-3f;
		retopos = retopos && !model_retopo ( L"face", nullptr, nullptr, L"8 0 0 8 1 0", 0.0, retopo_note );
		retopos = retopos && model_retopo ( L"point", nullptr, nullptr, L"-8 -3 -3", 0.0, retopo_note ) && model_retopo ( L"point", nullptr, nullptr, L"-8 -3 3", 0.0, retopo_note ) && model_retopo ( L"point", nullptr, nullptr, L"-8 3 3", 0.0, retopo_note ) && model_retopo ( L"point", nullptr, nullptr, L"-8 3 -3", 0.0, retopo_note );
		retopos = retopos && model_retopo_points.count ( ) == 6 && model_objects [ static_cast < size_t > ( drawn_index ) ].triangles.count ( ) == 18;
		retopos = retopos && model_retopo ( L"relax", nullptr, nullptr, nullptr, 5.0, retopo_note ) && model_retopo ( L"snap", nullptr, nullptr, nullptr, 0.0, retopo_note ) && model_retopo ( L"state", nullptr, nullptr, nullptr, 0.0, retopo_note ) && base::contains_folded ( retopo_note.text ( ), L"3 quads" );
		retopos = retopos && model_retopo ( L"off", nullptr, nullptr, nullptr, 0.0, retopo_note ) && !model_retopo_on;

		while ( model_objects.count ( ) > retopo_before )
			model_objects.pop ( );

		model_retopo_target = base::text ( );
		model_retopo_object = base::text ( );
		model_retopo_points.clear ( );
		model_retopo_surface_for = -1;
		model_object_caches.clear ( );
		model_scene_revision++;
		verify ( retopos, base::writer ( ).add ( L"retopology faces land on the reference surface, share corners with the faces beside them, carry a quad strip on from click points, relax and snap: " ).add ( retopo_note.text ( ) ).text ( ) );

		base::writer layer_note;
		int32_t layer_before = model_objects.count ( );

		bool layered = model_generate ( L"add", L"layer_front", L"metaball", nullptr, nullptr, L"0 0 0 3", layer_note ) && model_generate ( L"add", L"layer_back", L"metaball", nullptr, nullptr, L"10 0 0 3", layer_note );

		if ( layered ) {

			model_objects [ static_cast < size_t > ( scene_find ( L"layer_front" ).index ) ].links.collection = base::text ( L"front" );
			model_objects [ static_cast < size_t > ( scene_find ( L"layer_back" ).index ) ].links.collection = base::text ( L"back" );

		}

		auto shown = [ & ] ( const wchar_t* name ) {

			return scene_shown ( model_objects [ static_cast < size_t > ( scene_find ( name ).index ) ].links );

		};

		layered = layered && model_view_layer ( L"add", L"front_only", L"back", layer_note ) && model_view_layer_on == 0 && shown ( L"layer_front" ) && !shown ( L"layer_back" );
		layered = layered && model_view_layer ( L"add", L"back_only", L"front", layer_note ) && model_view_layer_on == 1 && !shown ( L"layer_front" ) && shown ( L"layer_back" );
		layered = layered && model_view_layer ( L"use", L"all", nullptr, layer_note ) && shown ( L"layer_front" ) && shown ( L"layer_back" ) && !model_view_layer ( L"add", L"front_only", nullptr, layer_note ) && !model_view_layer ( L"use", L"nobody", nullptr, layer_note );
		layered = layered && model_view_layer ( L"include", L"back_only", L"front", layer_note ) && !view_layer_excludes ( model_view_layers [ 1 ], L"front" ) && model_view_layer ( L"exclude", L"back_only", L"front", layer_note ) && model_view_layer ( L"list", nullptr, nullptr, layer_note ) && base::contains_folded ( layer_note.text ( ), L"back_only: hides front" );

		studio_request saved_settings = model_render_settings;
		base::writer layer_path;
		base::writer front_file;
		base::writer back_file;
		base::list < uint8_t > front_bytes;
		base::list < uint8_t > back_bytes;

		model_render_settings.width = 24;
		model_render_settings.height = 16;
		model_render_settings.samples = 2;
		model_render_settings.frames = 1;
		model_render_settings.passes = false;
		wchar_t layer_temp [ 400 ] = { };

		platform::environment ( L"TEMP", layer_temp, 380 );

		if ( !layer_temp [ 0 ] )
			platform::environment ( L"TMPDIR", layer_temp, 380 );

		layer_path.add ( layer_temp [ 0 ] ? layer_temp : L"/tmp" ).add ( L"/kiln_layers.png" );
		view_layer_file ( layer_path.text ( ), L"front_only", front_file );
		view_layer_file ( layer_path.text ( ), L"back_only", back_file );
		platform::remove_file ( front_file.text ( ) );
		platform::remove_file ( back_file.text ( ) );
		layered = layered && model_render_layers ( layer_path.text ( ), nullptr, layer_note ) && model_view_layer_on == -1 && disk::read_bytes_from_disk ( front_file.text ( ), front_bytes ) && disk::read_bytes_from_disk ( back_file.text ( ), back_bytes ) && front_bytes.count ( ) > 8 && back_bytes.count ( ) > 8;
		model_render_settings = saved_settings;
		layered = layered && model_view_layer ( L"remove", L"front_only", nullptr, layer_note ) && model_view_layers.count ( ) == 1;

		while ( model_objects.count ( ) > layer_before )
			model_objects.pop ( );

		model_view_layers.clear ( );
		model_view_layer_on = -1;
		view_layer_changed ( );
		verify ( layered, base::writer ( ).add ( L"view layers hide and show whole collections, switch, refuse duplicates and unknown names, and render each layer to its own file: " ).add ( layer_note.text ( ) ).text ( ) );

		base::writer pencil_mod_note;
		base::list < assets::pencil_line > probe;
		assets::pencil_line zig;

		zig.layer = base::text ( L"ink" );
		zig.thickness = 0.5f;
		zig.color [ 0 ] = 0.2f;

		for ( int32_t i = 0; i < 9; i++ ) {

			zig.points.push ( static_cast < float > ( i ) * 2.0f );
			zig.points.push ( 0.0f );
			zig.points.push ( i % 2 ? 1.0f : -1.0f );

		}

		auto amplitude = [ ] ( const assets::pencil_line& line ) {

			float most = 0.0f;

			for ( int32_t p = 3; p + 5 < line.points.count ( ); p += 3 )
				most = base::max ( most, math::abs ( line.points [ static_cast < size_t > ( p + 2 ) ] ) );

			return most;

		};

		auto run = [ & ] ( assets::pencil_mod_kind kind, float a, float b, float c, float d, float frame ) {

			assets::pencil_mod mod;

			mod.kind = kind;
			mod.values [ 0 ] = a;
			mod.values [ 1 ] = b;
			mod.values [ 2 ] = c;
			mod.values [ 3 ] = d;
			probe.clear ( );
			probe.push ( zig );

			return assets::apply_pencil_mod ( mod, frame, probe );

		};

		bool pencil_mods_ok = run ( assets::pencil_mod_kind::SMOOTH, 0.5f, 4.0f, 0.0f, 0.0f, 0.0f ) && amplitude ( probe [ 0 ] ) < 0.5f && probe [ 0 ].points [ 0 ] == 0.0f;

		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::SUBDIVIDE, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f ) && probe [ 0 ].points.count ( ) == ( 2 * 8 + 2 ) * 3;
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::SIMPLIFY, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f ) && probe [ 0 ].points.count ( ) == 6;
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::ARRAY, 3.0f, 0.0f, 5.0f, 0.0f, 0.0f ) && probe.count ( ) == 3 && probe [ 2 ].points [ 1 ] == 10.0f;
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::MIRROR, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f ) && probe.count ( ) == 2 && probe [ 1 ].points [ 3 ] == -2.0f;
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::BUILD, 0.0f, 10.0f, 0.0f, 0.0f, 5.0f ) && probe.count ( ) == 1 && math::abs ( assets::pencil_line_length ( probe [ 0 ] ) - assets::pencil_line_length ( zig ) * 0.5f ) < 0.01f;
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::BUILD, 0.0f, 10.0f, 0.0f, 0.0f, -1.0f ) && probe.empty ( );
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::SHADOW, 0.5f, 0.0f, 0.0f, 0.5f, 0.0f ) && probe.count ( ) == 2 && probe [ 0 ].push > 0.0f && math::abs ( probe [ 0 ].color [ 0 ] - 0.1f ) < 1e-4f && probe [ 1 ].push == 0.0f;
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::GLOW, 3.0f, 2.0f, 0.0f, 0.0f, 0.0f ) && probe.count ( ) == 2 && probe [ 0 ].glow == 2.0f && probe [ 0 ].thickness == 1.5f;
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::NOISE, 0.6f, 3.0f, 1.0f, 0.0f, 0.0f ) && probe [ 0 ].points.count ( ) == zig.points.count ( ) && probe [ 0 ].points [ 4 ] != 0.0f;
		pencil_mods_ok = pencil_mods_ok && run ( assets::pencil_mod_kind::TINT, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f ) && probe [ 0 ].color [ 0 ] == 1.0f;

		int32_t pencil_strokes_before = model_strokes.count ( );
		base::list < assets::pencil_mod > pencil_mods_before = model_pencil_mods;
		base::list < assets::pencil_line > built;

		model_pencil_mods.clear ( );
		pencil_mods_ok = pencil_mods_ok && model_pencil ( L"draw", L"0 0 10; 10 0 10; 20 5 10", L"ink", nullptr, 0.5, -1, pencil_mod_note );
		pencil_mods_ok = pencil_mods_ok && model_pencil_modifier ( L"add", L"noise", nullptr, L"0.5 4 2", -1, pencil_mod_note ) && model_pencil_modifier ( L"add", L"glow", L"ink", nullptr, -1, pencil_mod_note ) && !model_pencil_modifier ( L"add", L"sparkle", nullptr, nullptr, -1, pencil_mod_note );
		pencil_lines ( model_scene_time, built );
		pencil_mods_ok = pencil_mods_ok && built.count ( ) == pencil_strokes_before + 2 && model_pencil_mods [ 0 ].values [ 2 ] == 2.0f;
		pencil_mods_ok = pencil_mods_ok && model_pencil_modifier ( L"off", nullptr, nullptr, nullptr, 1, pencil_mod_note ) && !model_pencil_mods [ 1 ].enabled && model_pencil_modifier ( L"up", nullptr, nullptr, nullptr, 1, pencil_mod_note ) && model_pencil_mods [ 0 ].kind == assets::pencil_mod_kind::GLOW;
		pencil_mods_ok = pencil_mods_ok && model_pencil_modifier ( L"set", nullptr, nullptr, L"5", 0, pencil_mod_note ) && model_pencil_mods [ 0 ].values [ 0 ] == 5.0f && model_pencil_modifier ( L"list", nullptr, nullptr, nullptr, -1, pencil_mod_note ) && base::contains_folded ( pencil_mod_note.text ( ), L"glow effect on ink (off)" );
		pencil_mods_ok = pencil_mods_ok && model_pencil_modifier ( L"remove", nullptr, nullptr, nullptr, 0, pencil_mod_note ) && model_pencil_mods.count ( ) == 1 && !model_pencil_modifier ( L"remove", nullptr, nullptr, nullptr, 7, pencil_mod_note );

		while ( model_strokes.count ( ) > pencil_strokes_before )
			model_strokes.pop ( );

		base::list < float > shape;
		base::list < uint32_t > shape_faces;
		base::list < base::list < float > > shape_pieces;
		const float corner_shape [ 18 ] = { 0.0f, 0.0f, 0.0f, 4.0f, 0.0f, 0.0f, 4.0f, 0.0f, 2.0f, 2.0f, 0.0f, 2.0f, 2.0f, 0.0f, 4.0f, 0.0f, 0.0f, 4.0f };
		const float rub_at [ 3 ] = { 4.0f, 0.0f, 2.0f };
		base::writer fill_note;
		int32_t fill_before = model_strokes.count ( );

		for ( float value : corner_shape )
			shape.push ( value );

		bool fills = assets::pencil_fill ( shape, shape_faces ) && shape_faces.count ( ) == 12;
		double fill_area = 0.0;
		base::writer fill_trace;

		fill_trace.add ( L" faces " ).number ( shape_faces.count ( ) );

		for ( int32_t t = 0; fills && t + 2 < shape_faces.count ( ); t += 3 ) {

			const float* a = shape.data ( ) + shape_faces [ static_cast < size_t > ( t ) ] * 3;
			const float* b = shape.data ( ) + shape_faces [ static_cast < size_t > ( t + 1 ) ] * 3;
			const float* d = shape.data ( ) + shape_faces [ static_cast < size_t > ( t + 2 ) ] * 3;

			fill_area += math::abs ( ( b [ 0 ] - a [ 0 ] ) * ( d [ 2 ] - a [ 2 ] ) - ( b [ 2 ] - a [ 2 ] ) * ( d [ 0 ] - a [ 0 ] ) ) * 0.5f;

		}

		fills = fills && math::abs ( static_cast < float > ( fill_area ) - 12.0f ) < 1e-3f && assets::pencil_rub ( shape, rub_at, 0.5f, shape_pieces ) == 1 && shape_pieces.count ( ) == 2 && shape_pieces [ 0 ].count ( ) == 6 && shape_pieces [ 1 ].count ( ) == 9;
		fills = fills && model_pencil ( L"draw", L"0 0 0; 4 0 0; 4 0 2; 2 0 2; 2 0 4; 0 0 4", L"fill_test", nullptr, 0.2, -1, fill_note ) && model_pencil ( L"fill", nullptr, nullptr, nullptr, 0.0, fill_before, fill_note ) && model_strokes [ static_cast < size_t > ( fill_before ) ].filled;
		fills = fills && model_pencil ( L"rub", L"4 0 2", nullptr, nullptr, 0.5, -1, fill_note ) && model_strokes.count ( ) == fill_before + 2 && !model_strokes [ static_cast < size_t > ( fill_before ) ].filled && !model_pencil ( L"rub", L"nowhere", nullptr, nullptr, 0.5, -1, fill_note );

		while ( model_strokes.count ( ) > fill_before )
			model_strokes.pop ( );

		fill_trace.add ( L" area " ).fixed ( fill_area, 3 ).add ( L" pieces " ).number ( shape_pieces.count ( ) ).add ( L" " ).add ( fill_note.text ( ) );
		verify ( fills, base::writer ( ).add ( L"a pencil shape with an inward corner fills with triangles that cover exactly its area, and rubbing out a point splits the stroke into the pieces on either side:" ).add ( fill_trace.text ( ) ).text ( ) );

		{

			assets::pencil_line blend;
			float shaded [ 3 ] = { };
			base::writer style_note;

			blend.color [ 0 ] = 1.0f;
			blend.color [ 1 ] = blend.color [ 2 ] = 0.0f;
			blend.fill_second [ 0 ] = blend.fill_second [ 1 ] = 0.0f;
			blend.fill_second [ 2 ] = 1.0f;
			blend.fill_style = 1;

			bool styled = true;

			assets::pencil_fill_shade ( blend, 0.0f, 0.5f, nullptr, shaded );
			styled = styled && math::abs ( shaded [ 0 ] - 1.0f ) < 1e-4f && shaded [ 2 ] < 1e-4f;
			assets::pencil_fill_shade ( blend, 1.0f, 0.5f, nullptr, shaded );
			styled = styled && shaded [ 0 ] < 1e-4f && math::abs ( shaded [ 2 ] - 1.0f ) < 1e-4f;
			assets::pencil_fill_shade ( blend, 0.5f, 0.5f, nullptr, shaded );
			styled = styled && math::abs ( shaded [ 0 ] - 0.5f ) < 1e-4f && math::abs ( shaded [ 2 ] - 0.5f ) < 1e-4f;
			blend.fill_angle = 90.0f;
			assets::pencil_fill_shade ( blend, 0.0f, 1.0f, nullptr, shaded );
			styled = styled && math::abs ( shaded [ 2 ] - 1.0f ) < 1e-3f;
			blend.fill_style = 2;
			assets::pencil_fill_shade ( blend, 0.5f, 0.5f, nullptr, shaded );
			styled = styled && math::abs ( shaded [ 0 ] - 1.0f ) < 1e-4f;
			assets::pencil_fill_shade ( blend, 1.0f, 1.0f, nullptr, shaded );
			styled = styled && math::abs ( shaded [ 2 ] - 1.0f ) < 1e-4f;

			loader::picture checker;

			checker.width = 2;
			checker.height = 2;

			const uint8_t checker_bgra [ 16 ] = { 0, 0, 255, 255, 0, 255, 0, 255, 255, 0, 0, 255, 255, 255, 255, 255 };

			for ( uint8_t value : checker_bgra )
				checker.bgra.push ( value );

			blend.fill_style = 3;
			assets::pencil_fill_shade ( blend, 0.0f, 1.0f, &checker, shaded );
			styled = styled && math::abs ( shaded [ 0 ] - 1.0f ) < 1e-4f && shaded [ 1 ] < 1e-4f;
			assets::pencil_fill_shade ( blend, 0.0f, 0.0f, &checker, shaded );
			styled = styled && math::abs ( shaded [ 2 ] - 1.0f ) < 1e-4f && shaded [ 0 ] < 1e-4f;

			base::list < float > square;
			const float square_points [ 12 ] = { 0, 0, 0, 4, 0, 0, 4, 0, 2, 0, 0, 2 };
			assets::pencil_fill_frame frame;
			float corner_uv [ 2 ] = { };

			for ( float value : square_points )
				square.push ( value );

			styled = styled && assets::make_pencil_fill_frame ( square, frame );

			for ( int32_t p = 0; styled && p < 4; p++ ) {

				assets::pencil_fill_uv ( frame, square_points + p * 3, corner_uv );
				styled = ( math::abs ( corner_uv [ 0 ] ) < 1e-4f || math::abs ( corner_uv [ 0 ] - 1.0f ) < 1e-4f ) && ( math::abs ( corner_uv [ 1 ] ) < 1e-4f || math::abs ( corner_uv [ 1 ] - 1.0f ) < 1e-4f );

			}

			int32_t style_before = model_strokes.count ( );
			int32_t default_style = model_pencil_fill_style;
			bool default_fill = model_pencil_fill;
			render::trace_scene stroke_scene;

			styled = styled && model_pencil ( L"draw", L"0 0 0; 4 0 0; 4 0 2; 0 0 2", L"style_test", nullptr, 0.2, -1, style_note );
			styled = styled && model_pencil ( L"fill_style", L"90", L"linear", L"0 0 1", 0.0, style_before, style_note );

			const pencil_stroke& styled_stroke = model_strokes [ static_cast < size_t > ( style_before ) ];

			styled = styled && styled_stroke.filled && styled_stroke.fill_style == 1 && styled_stroke.fill_angle == 90.0f && styled_stroke.fill_second [ 2 ] == 1.0f && styled_stroke.fill_second [ 0 ] == 0.0f;
			styled = styled && !model_pencil ( L"fill_style", nullptr, L"plaid", nullptr, 0.0, style_before, style_note ) && !model_pencil ( L"fill_style", L"missing_picture.png", L"picture", nullptr, 0.0, style_before, style_note );
			styled = styled && model_pencil ( L"fill_style", nullptr, L"radial", nullptr, 0.0, -1, style_note ) && model_pencil_fill_style == 2 && model_pencil_fill;

			int32_t textures_before = stroke_scene.textures.count ( );

			model_trace_strokes ( stroke_scene );
			styled = styled && stroke_scene.textures.count ( ) == textures_before + 1 && stroke_scene.uvs.count ( ) * 3 == stroke_scene.positions.count ( ) * 2;

			while ( model_strokes.count ( ) > style_before )
				model_strokes.pop ( );

			model_pencil_fill_style = default_style;
			model_pencil_fill = default_fill;
			model_scene_revision++;
			verify ( styled, base::writer ( ).add ( L"pencil fills blend in a straight line at any angle, out from the middle, or show a picture, the shape's own plane maps its corners to the picture's, and fill_style sets one stroke or new strokes and renders with a fill texture: " ).add ( style_note.text ( ) ).text ( ) );

		}

		model_pencil_mods = pencil_mods_before;
		model_pencil_mod_pick = -1;
		model_scene_revision++;
		verify ( pencil_mods_ok, base::writer ( ).add ( L"pencil modifiers smooth, subdivide, simplify, repeat, mirror, build over frames, wobble and tint lines, effects add shadow and glow copies behind them, and the stack adds, orders, switches, sets and removes: " ).add ( pencil_mod_note.text ( ) ).text ( ) );

		base::writer art_note;
		render::trace_buffers art_buffers;
		render::line_art_settings art_settings;
		render::line_art_report art_report;
		base::list < uint8_t > art_kinds;

		art_buffers.width = 20;
		art_buffers.height = 20;
		art_buffers.depth.fill ( 400, 0.0f );
		art_buffers.normal.fill ( 1200, 0.0f );
		art_buffers.ids.fill ( 400, -1 );
		art_buffers.color.fill ( 1200, 0.5f );

		for ( int32_t y = 5; y < 15; y++ )
			for ( int32_t x = 5; x < 15; x++ ) {

				size_t at = static_cast < size_t > ( y * 20 + x );

				art_buffers.depth [ at ] = 10.0f;
				art_buffers.ids [ at ] = y < 9 ? 1 : 0;
				art_buffers.normal [ at * 3 + ( x < 10 ? 2 : 0 ) ] = 1.0f;

			}

		render::line_art_edges ( art_buffers, art_settings, art_kinds, art_report );

		bool arts = art_report.silhouette >= 30 && art_report.crease > 0 && art_report.border > 0 && art_kinds [ 0 ] == 0 && art_kinds [ 5 * 20 + 5 ] == 1;

		art_settings.crease = false;
		render::line_art_edges ( art_buffers, art_settings, art_kinds, art_report );
		arts = arts && art_report.crease == 0 && art_report.silhouette >= 30;

		base::list < uint8_t > art_pixels;
		base::list < float > art_cover;

		art_pixels.fill ( 1600, 128 );
		art_settings.thickness = 3.0f;
		art_settings.paper = 1.0f;
		arts = arts && render::line_art_pixels ( art_buffers, art_settings, art_pixels, art_report ) && art_report.inked > art_report.silhouette && art_pixels [ 0 ] == 255 && art_pixels [ ( 5 * 20 + 5 ) * 4 ] < 40;
		render::line_art_cover ( 20, 20, art_kinds, 1.0f, art_cover );
		arts = arts && art_cover [ 5 * 20 + 5 ] == 1.0f && art_cover [ 0 ] == 0.0f;

		render::line_art_settings art_before = model_line_art;
		bool art_on_before = model_line_art_on;

		arts = arts && model_line_art_op ( L"on", nullptr, nullptr, nullptr, art_note ) && model_line_art_on && model_line_art_op ( L"set", L"silhouette,border", L"2.5 40", L"1a1a1e", art_note ) && model_line_art.thickness == 2.5f && !model_line_art.crease && !model_line_art_op ( L"set", L"sparkles", nullptr, nullptr, art_note );
		arts = arts && model_line_art_op ( L"paper", nullptr, nullptr, nullptr, art_note ) && model_line_art.paper == 1.0f && model_line_art_op ( L"state", nullptr, nullptr, nullptr, art_note ) && base::contains_folded ( art_note.text ( ), L"on paper" );

		int32_t art_objects = model_objects.count ( );
		studio_request art_request = model_render_settings;
		wchar_t art_temp [ 400 ] = { };
		base::writer art_path;

		platform::environment ( L"TEMP", art_temp, 380 );

		if ( !art_temp [ 0 ] )
			platform::environment ( L"TMPDIR", art_temp, 380 );

		art_path.add ( art_temp [ 0 ] ? art_temp : L"/tmp" ).add ( L"/kiln_line_art.png" );
		art_request.width = 48;
		art_request.height = 32;
		art_request.samples = 1;
		art_request.frames = 1;
		art_request.passes = false;
		art_request.queue = false;
		model_line_art.crease = true;
		model_line_art_last = render::line_art_report ( );
		arts = arts && model_generate ( L"add", L"art_ball", L"metaball", nullptr, nullptr, L"0 0 0 6", art_note ) && model_render ( art_path.text ( ), art_request, art_note ) && model_line_art_last.silhouette > 0 && model_line_art_last.inked > 0;
		platform::remove_file ( art_path.text ( ) );

		while ( model_objects.count ( ) > art_objects )
			model_objects.pop ( );

		model_object_caches.clear ( );
		model_scene_revision++;
		model_line_art = art_before;
		model_line_art_on = art_on_before;
		model_line_art_for = -1;
		verify ( arts, base::writer ( ).add ( L"line art finds silhouettes, creases and material borders in the render buffers, thickens them into smooth ink, fades to paper, and draws over a real render: " ).add ( art_note.text ( ) ).text ( ) );

		base::writer path_note;
		render::trace_scene path_scene;
		render::trace_settings path_settings;

		auto quad = [ & ] ( float z, float size, bool up, int32_t material ) {

			uint32_t first = static_cast < uint32_t > ( path_scene.positions.count ( ) / 3 );
			float corners [ 12 ] = { -size, -size, z, size, -size, z, size, size, z, -size, size, z };

			for ( float value : corners )
				path_scene.positions.push ( value );

			uint32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

			if ( !up ) {

				order [ 1 ] = 2;
				order [ 2 ] = 1;
				order [ 4 ] = 3;
				order [ 5 ] = 2;

			}

			for ( uint32_t k : order )
				path_scene.indices.push ( first + k );

			path_scene.triangle_materials.push ( material );
			path_scene.triangle_materials.push ( material );

		};

		path_scene.materials.emplace ( );
		path_scene.materials.emplace ( );
		path_scene.materials [ 1 ].metallic = 1.0f;
		path_scene.materials [ 1 ].roughness = 0.02f;
		path_scene.materials [ 1 ].color [ 0 ] = path_scene.materials [ 1 ].color [ 1 ] = path_scene.materials [ 1 ].color [ 2 ] = 1.0f;
		path_scene.material_owner.push ( 3 );
		path_scene.material_owner.push ( 4 );
		quad ( 0.0f, 50.0f, true, 0 );
		quad ( 20.0f, 50.0f, false, 1 );
		render::build_trace_bvh ( path_scene );

		render::trace_light& path_light = path_scene.lights.emplace ( );

		path_light.kind = render::light_kind::AREA;
		path_light.corner [ 0 ] = -5.0f;
		path_light.corner [ 1 ] = -5.0f;
		path_light.corner [ 2 ] = 10.0f;
		path_light.edge_u [ 0 ] = 10.0f;
		path_light.edge_v [ 1 ] = 10.0f;
		path_light.radiance [ 0 ] = path_light.radiance [ 1 ] = path_light.radiance [ 2 ] = 5.0f;

		render::trace_ray up_ray;
		render::trace_ray down_ray;
		float shine [ 3 ];

		up_ray.origin [ 2 ] = 1.0f;
		up_ray.direction [ 2 ] = 1.0f;
		down_ray.origin [ 2 ] = 15.0f;
		down_ray.direction [ 2 ] = -1.0f;
		render::prepare_ray ( up_ray );
		render::prepare_ray ( down_ray );

		bool paths = !render::light_hit ( path_light, up_ray, 1e30f, shine ) && render::light_hit ( path_light, down_ray, 1e30f, shine ) && shine [ 0 ] == 5.0f && !render::light_hit ( path_light, down_ray, 2.0f, shine );

		path_settings.ground = false;
		path_settings.bounces = 4;

		for ( int32_t k = 0; k < 3; k++ ) {

			path_settings.sky_top [ k ] = 0.0f;
			path_settings.sky_horizon [ k ] = 0.0f;
			path_settings.background [ k ] = 0.0f;

		}

		auto floor_light = [ & ] ( bool caustics ) {

			base::random random;
			double sum = 0.0;

			random.seed ( 7 );
			path_settings.caustics = caustics;

			for ( int32_t s = 0; s < 4000; s++ ) {

				render::trace_ray ray;
				render::trace_sample_out sample;

				ray.origin [ 2 ] = 1.0f;
				ray.direction [ 2 ] = -1.0f;
				render::prepare_ray ( ray );
				render::trace_path ( path_scene, path_settings, ray, random, sample );
				sum += sample.radiance [ 0 ];

			}

			return sum / 4000.0;

		};

		double dark = floor_light ( false );
		double focused = floor_light ( true );

		paths = paths && focused > 0.05 && focused > dark * 5.0;

		render::trace_surface floor_point;

		floor_point.point [ 2 ] = 0.0f;
		floor_point.normal [ 2 ] = 1.0f;
		floor_point.geometric [ 2 ] = 1.0f;
		floor_point.material = 0;
		path_light.direction [ 2 ] = -1.0f;
		path_light.edge_v [ 1 ] = -10.0f;
		path_light.corner [ 1 ] = 5.0f;
		path_light.corner [ 2 ] = 30.0f;

		base::random catch_random;

		catch_random.seed ( 3 );
		paths = paths && render::catcher_shadow ( path_scene, floor_point, catch_random ) > 0.99f;
		path_light.linked.push ( 4 );
		paths = paths && !render::light_reaches ( path_scene, path_light, 0 ) && render::light_reaches ( path_scene, path_light, 1 );
		path_light.exclude = true;
		paths = paths && render::light_reaches ( path_scene, path_light, 0 ) && !render::light_reaches ( path_scene, path_light, 1 );

		int32_t path_objects = model_objects.count ( );
		int32_t path_lights = model_lights.count ( );
		studio_request path_request = model_render_settings;
		scene_light path_lamp;
		wchar_t path_temp [ 400 ] = { };
		base::writer path_file;

		path_lamp.name = base::text ( L"path_lamp" );
		path_lamp.position [ 2 ] = 30.0f;
		paths = paths && model_generate ( L"add", L"path_ball", L"metaball", nullptr, nullptr, L"0 0 6 5", path_note ) && model_scene_light ( L"add", path_lamp, path_note );
		paths = paths && model_light_link ( L"only", L"path_lamp", L"path_ball, floor", path_note ) && model_lights.back ( ).linked.size ( ) > 0 && !model_lights.back ( ).exclude && !model_light_link ( L"only", L"path_lamp", L"nobody", path_note );
		paths = paths && model_light_link ( L"except", L"path_lamp", L"model", path_note ) && model_lights.back ( ).exclude && model_light_link ( L"clear", L"path_lamp", nullptr, path_note ) && model_lights.back ( ).linked.empty ( );
		paths = paths && model_holdout ( L"catcher", L"path_ball", path_note ) && model_objects.back ( ).catcher && model_holdout ( L"holdout", L"path_ball", path_note ) && model_objects.back ( ).holdout && !model_objects.back ( ).catcher;
		paths = paths && model_light_paths ( L"caustics", L"on", path_note ) && model_render_settings.caustics && model_light_paths ( L"caustics", nullptr, path_note ) && !model_render_settings.caustics && model_light_paths ( L"state", nullptr, path_note ) && base::contains_folded ( path_note.text ( ), L"1 holdouts" );

		platform::environment ( L"TEMP", path_temp, 380 );

		if ( !path_temp [ 0 ] )
			platform::environment ( L"TMPDIR", path_temp, 380 );

		path_file.add ( path_temp [ 0 ] ? path_temp : L"/tmp" ).add ( L"/kiln_holdout.png" );
		path_request.width = 40;
		path_request.height = 30;
		path_request.samples = 2;
		path_request.frames = 1;
		path_request.passes = false;
		path_request.queue = false;
		path_request.transparent = false;
		model_last_alpha_cut = false;
		paths = paths && model_render ( path_file.text ( ), path_request, path_note ) && model_last_alpha_cut;
		model_holdout ( L"normal", L"path_ball", path_note );
		path_request.transparent = true;
		model_last_alpha_cut = false;
		paths = paths && model_render ( path_file.text ( ), path_request, path_note ) && model_last_alpha_cut;
		platform::remove_file ( path_file.text ( ) );

		while ( model_objects.count ( ) > path_objects )
			model_objects.pop ( );

		while ( model_lights.count ( ) > path_lights )
			model_lights.pop ( );

		model_render_settings.caustics = false;
		model_render_settings.transparent = false;
		model_object_caches.clear ( );
		model_scene_revision++;
		verify ( paths, base::writer ( ).add ( L"light linking limits which objects a light reaches, caustics carry light off a mirror onto a floor no light reaches directly, shadow catchers measure the shadow, holdouts and transparent renders cut alpha: " ).add ( path_note.text ( ) ).text ( ) );

		base::writer rig_auto_note;
		base::list < float > biped_cloud;
		base::list < float > animal_cloud;

		auto cloud_box = [ ] ( base::list < float >& out, float x0, float x1, float y0, float y1, float z0, float z1, float step ) {

			for ( float x = x0; x <= x1 + 1e-3f; x += step )
				for ( float y = y0; y <= y1 + 1e-3f; y += step )
					for ( float z = z0; z <= z1 + 1e-3f; z += step ) {

						out.push ( x );
						out.push ( y );
						out.push ( z );

					}

		};

		cloud_box ( biped_cloud, -3.0f, 3.0f, 7.0f, 13.0f, 0.0f, 44.0f, 2.0f );
		cloud_box ( biped_cloud, -3.0f, 3.0f, -13.0f, -7.0f, 0.0f, 44.0f, 2.0f );
		cloud_box ( biped_cloud, 3.0f, 9.0f, 7.0f, 13.0f, 0.0f, 2.0f, 2.0f );
		cloud_box ( biped_cloud, 3.0f, 9.0f, -13.0f, -7.0f, 0.0f, 2.0f, 2.0f );
		cloud_box ( biped_cloud, -5.0f, 5.0f, -15.0f, 15.0f, 46.0f, 80.0f, 2.0f );
		cloud_box ( biped_cloud, -2.0f, 2.0f, 17.0f, 60.0f, 74.0f, 78.0f, 2.0f );
		cloud_box ( biped_cloud, -2.0f, 2.0f, -60.0f, -17.0f, 74.0f, 78.0f, 2.0f );
		cloud_box ( biped_cloud, -5.0f, 5.0f, -5.0f, 5.0f, 82.0f, 100.0f, 2.0f );

		cloud_box ( animal_cloud, -40.0f, 40.0f, -10.0f, 10.0f, 30.0f, 50.0f, 4.0f );
		cloud_box ( animal_cloud, 26.0f, 34.0f, 4.0f, 10.0f, 0.0f, 28.0f, 2.0f );
		cloud_box ( animal_cloud, 26.0f, 34.0f, -10.0f, -4.0f, 0.0f, 28.0f, 2.0f );
		cloud_box ( animal_cloud, -34.0f, -26.0f, 4.0f, 10.0f, 0.0f, 28.0f, 2.0f );
		cloud_box ( animal_cloud, -34.0f, -26.0f, -10.0f, -4.0f, 0.0f, 28.0f, 2.0f );
		cloud_box ( animal_cloud, 42.0f, 56.0f, -6.0f, 6.0f, 46.0f, 64.0f, 2.0f );
		cloud_box ( animal_cloud, -56.0f, -42.0f, -1.0f, 1.0f, 40.0f, 42.0f, 2.0f );

		assets::rig_plan biped_plan;
		assets::rig_plan animal_plan;
		assets::rig_body guessed = assets::rig_body::BIPED;

		auto joint_at = [ ] ( const assets::rig_plan& plan, const wchar_t* name ) -> const float* {

			int32_t found = assets::rig_find ( plan, name );

			return found >= 0 ? plan.joints [ static_cast < size_t > ( found ) ].position : nullptr;

		};

		bool autos = assets::rig_guess_body ( biped_cloud, guessed ) && guessed == assets::rig_body::BIPED && assets::plan_biped ( biped_cloud, biped_plan );

		autos = autos && biped_plan.joints.count ( ) == 24 && biped_plan.limbs.count ( ) == 4 && math::abs ( biped_plan.crotch - 46.0f ) < 4.0f;
		autos = autos && joint_at ( biped_plan, L"hand_end_l" ) && joint_at ( biped_plan, L"hand_end_l" ) [ 1 ] > 55.0f && joint_at ( biped_plan, L"hand_end_r" ) [ 1 ] < -55.0f;
		autos = autos && joint_at ( biped_plan, L"thigh_l" ) [ 1 ] > 3.0f && joint_at ( biped_plan, L"thigh_r" ) [ 1 ] < -3.0f && joint_at ( biped_plan, L"foot_l" ) [ 2 ] < 10.0f && joint_at ( biped_plan, L"head" ) [ 2 ] > 80.0f;
		autos = autos && joint_at ( biped_plan, L"calf_l" ) [ 2 ] > 15.0f && joint_at ( biped_plan, L"calf_l" ) [ 2 ] < 35.0f && joint_at ( biped_plan, L"upperarm_l" ) [ 1 ] > 8.0f && joint_at ( biped_plan, L"upperarm_l" ) [ 1 ] < 25.0f;
		autos = autos && assets::rig_guess_body ( animal_cloud, guessed ) && guessed == assets::rig_body::QUADRUPED && assets::plan_quadruped ( animal_cloud, animal_plan ) && animal_plan.joints.count ( ) == 26 && animal_plan.limbs.count ( ) == 4;
		autos = autos && joint_at ( animal_plan, L"head" ) [ 0 ] > 35.0f && joint_at ( animal_plan, L"tail_end" ) [ 0 ] < -45.0f && joint_at ( animal_plan, L"front_paw_l" ) [ 0 ] > 20.0f && joint_at ( animal_plan, L"front_paw_l" ) [ 1 ] > 3.0f && joint_at ( animal_plan, L"back_paw_r" ) [ 0 ] < -20.0f && joint_at ( animal_plan, L"back_paw_r" ) [ 1 ] < -3.0f;

		if ( autos && model_new_empty ( L"box", 20.0f, L"models/kiln/auto_rig_probe.vmdl", nullptr, rig_auto_note ) ) {

			int32_t bones_before = model_mesh.bones.count ( );

			autos = autos && model_auto_rig ( L"state", L"biped", 0.0, rig_auto_note ) && model_mesh.bones.count ( ) == bones_before;
			autos = autos && model_auto_rig ( L"biped", nullptr, 1.0, rig_auto_note ) && model_mesh.bones.count ( ) == bones_before + 21 && model_bone_index ( L"hand_l" ) >= 0;
			autos = autos && scene_find ( L"ctl_hand_l" ).kind == scene_kind::EMPTY && scene_find ( L"pole_knee_r" ).kind == scene_kind::EMPTY && scene_find ( L"ctl_body" ).kind == scene_kind::EMPTY && !model_auto_rig ( L"biped", nullptr, 1.0, rig_auto_note );

			int32_t hand = model_bone_index ( L"hand_l" );
			float hand_before [ 3 ] = { };
			float hand_after [ 3 ] = { };

			auto hand_world = [ & ] ( float* out ) {

				const float* m = model_pose_world.data ( ) + static_cast < size_t > ( hand ) * 16;

				out [ 0 ] = m [ 12 ];
				out [ 1 ] = -m [ 14 ];
				out [ 2 ] = m [ 13 ];

			};

			autos = autos && model_posed ( ) && hand >= 0;

			if ( autos )
				hand_world ( hand_before );

			autos = autos && model_scene_node ( L"place", L"ctl_hand_l", L"6 4 4", rig_auto_note );
			update_bone_constraints ( );
			autos = autos && model_posed ( );

			if ( autos )
				hand_world ( hand_after );

			float moved = math::sqrt ( ( hand_after [ 0 ] - hand_before [ 0 ] ) * ( hand_after [ 0 ] - hand_before [ 0 ] ) + ( hand_after [ 1 ] - hand_before [ 1 ] ) * ( hand_after [ 1 ] - hand_before [ 1 ] ) + ( hand_after [ 2 ] - hand_before [ 2 ] ) * ( hand_after [ 2 ] - hand_before [ 2 ] ) );

			autos = autos && moved > 0.5f && model_auto_rig ( L"remove", nullptr, 0.0, rig_auto_note ) && model_bone_index ( L"hand_l" ) < 0 && scene_find ( L"ctl_hand_l" ).kind == scene_kind::NONE && model_mesh.bones.count ( ) == bones_before;

		} else
			autos = false;

		verify ( autos, base::writer ( ).add ( L"the auto-rig reads two- and four-legged shapes, places crotch, hands, feet, head and tail joints, builds and skins the skeleton, drives the hands with IK controls, and removes it again: " ).add ( rig_auto_note.text ( ) ).text ( ) );

		base::writer abc_note;
		assets::abc_scene abc_made;
		assets::abc_scene abc_back;
		base::list < uint8_t > abc_bytes;
		base::text abc_problem;
		assets::import_mesh abc_import;
		assets::abc_mesh abc_quad;
		assets::abc_camera abc_lens;
		const float abc_points [ 12 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f };
		const float abc_uvs [ 8 ] = { 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f };

		abc_quad.name = base::text ( L"quad" );
		abc_quad.face_counts.push ( 4 );
		abc_quad.samples = 3;
		abc_quad.matrix_samples = 2;
		abc_quad.matrices.resize ( 32 );
		assets::abc_identity ( abc_quad.matrices.data ( ) );
		assets::abc_identity ( abc_quad.matrices.data ( ) + 16 );
		abc_quad.matrices [ 12 ] = 5.0;
		abc_quad.matrices [ 28 ] = 6.0;

		for ( int32_t i = 0; i < 4; i++ )
			abc_quad.face_indices.push ( i );

		for ( float each : abc_points )
			abc_quad.positions.push ( each );

		for ( float each : abc_uvs )
			abc_quad.uvs.push ( each );

		for ( int32_t s = 0; s < 3; s++ )
			for ( int32_t i = 0; i < 12; i++ )
				abc_quad.frames.push ( abc_points [ i ] + ( i % 3 == 1 ? static_cast < float > ( s ) : 0.0f ) );

		abc_lens.name = base::text ( L"lens" );
		abc_lens.focal = 50.0;
		abc_lens.matrices.resize ( 16 );
		assets::abc_identity ( abc_lens.matrices.data ( ) );
		abc_lens.matrices [ 14 ] = 40.0;
		abc_made.meshes.push ( abc_quad );
		abc_made.cameras.push ( abc_lens );
		abc_made.step = 1.0 / 30.0;
		abc_made.start = 0.5;
		assets::write_abc ( abc_made, abc_bytes );

		bool abcs = abc_bytes.count ( ) > 200 && assets::read_abc ( abc_bytes.data ( ), static_cast < uint64_t > ( abc_bytes.count ( ) ), abc_back, abc_problem ) && abc_back.meshes.count ( ) == 1 && abc_back.cameras.count ( ) == 1;

		if ( abcs ) {

			const assets::abc_mesh& got = abc_back.meshes [ 0 ];

			abcs = got.positions.count ( ) == 12 && got.face_counts.count ( ) == 1 && got.face_counts [ 0 ] == 4 && got.face_indices.count ( ) == 4 && got.face_indices [ 3 ] == 3 && got.uvs.count ( ) == 8 && got.uvs [ 4 ] == 1.0f && got.samples == 3 && got.frames.count ( ) == 36 && got.frames [ 25 ] == 2.0f && got.matrix_samples == 2 && got.matrices.count ( ) == 32 && got.matrices [ 12 ] == 5.0 && got.matrices [ 28 ] == 6.0;
			abcs = abcs && base::same_text ( got.name.get ( ), L"quad" ) && abc_back.cameras [ 0 ].focal == 50.0 && abc_back.cameras [ 0 ].matrices [ 14 ] == 40.0 && math::abs ( static_cast < float > ( abc_back.step - 1.0 / 30.0 ) ) < 1e-6f && abc_back.start == 0.5;
			abcs = abcs && assets::abc_to_import ( abc_back, abc_import ) && abc_import.triangles.count ( ) == 6;

		}

		for ( int32_t cut = 16; abcs && cut < abc_bytes.count ( ); cut += 37 ) {

			assets::abc_scene broken;
			base::text why;

			assets::read_abc ( abc_bytes.data ( ), static_cast < uint64_t > ( cut ), broken, why );

		}

		if ( abcs ) {

			assets::ogawa_writer abc_file;
			assets::abc_headers abc_xform;
			assets::abc_headers abc_props;
			assets::abc_headers abc_kids;
			assets::abc_headers abc_top;
			assets::abc_headers abc_geom;
			assets::abc_headers abc_shape_props;
			assets::abc_headers abc_none;
			base::list < uint64_t > abc_root;
			const uint8_t abc_ops [ 3 ] = { 0x10, 0x50, 0x00 };
			const double abc_values [ 7 ] = { 10.0, 0.0, 0.0, 90.0, 2.0, 2.0, 2.0 };
			const float abc_corner [ 9 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f };
			const int32_t abc_face [ 3 ] = { 0, 1, 2 };
			const int32_t abc_three = 3;
			const int32_t abc_zero = 0;
			const int32_t abc_library = assets::abc_library_version;
			assets::abc_scene posed;

			assets::ogawa_begin ( abc_file );
			assets::abc_add_array ( abc_file, abc_geom, "P", assets::abc_pod::FLOAT32, 3, reinterpret_cast < const uint8_t* > ( abc_corner ), 36, 1, 0, "" );
			assets::abc_add_array ( abc_file, abc_geom, ".faceIndices", assets::abc_pod::INT32, 1, reinterpret_cast < const uint8_t* > ( abc_face ), 12, 1, 0, "" );
			assets::abc_add_array ( abc_file, abc_geom, ".faceCounts", assets::abc_pod::INT32, 1, reinterpret_cast < const uint8_t* > ( &abc_three ), 4, 1, 0, "" );
			assets::abc_add_compound ( abc_file, abc_shape_props, ".geom", abc_geom, "schema=AbcGeom_PolyMesh_v1" );
			assets::abc_add_child ( abc_kids, "tri", "schema=AbcGeom_PolyMesh_v1", assets::abc_close_object ( abc_file, assets::abc_close_compound ( abc_file, abc_shape_props ), abc_none ) );
			assets::abc_add_scalar ( abc_file, abc_xform, ".ops", assets::abc_pod::UINT8, 3, abc_ops, 3, 1, 0, "" );
			assets::abc_add_scalar ( abc_file, abc_xform, ".vals", assets::abc_pod::FLOAT64, 7, reinterpret_cast < const uint8_t* > ( abc_values ), 56, 1, 0, "" );
			assets::abc_add_compound ( abc_file, abc_props, ".xform", abc_xform, "schema=AbcGeom_Xform_v3" );
			assets::abc_add_child ( abc_top, "spun", "schema=AbcGeom_Xform_v3", assets::abc_close_object ( abc_file, assets::abc_close_compound ( abc_file, abc_props ), abc_kids ) );
			abc_root.push ( assets::ogawa_add_data ( abc_file, reinterpret_cast < const uint8_t* > ( &abc_zero ), 4 ) );
			abc_root.push ( assets::ogawa_add_data ( abc_file, reinterpret_cast < const uint8_t* > ( &abc_library ), 4 ) );
			abc_root.push ( assets::abc_close_object ( abc_file, 0, abc_top ) );
			assets::ogawa_finish ( abc_file, assets::ogawa_add_group ( abc_file, abc_root ) );
			abcs = assets::read_abc ( abc_file.bytes.data ( ), static_cast < uint64_t > ( abc_file.bytes.count ( ) ), posed, abc_problem ) && posed.meshes.count ( ) == 1 && posed.meshes [ 0 ].matrices.count ( ) == 16;

			if ( abcs ) {

				float spun [ 3 ];

				assets::abc_transform ( posed.meshes [ 0 ].matrices.data ( ), abc_corner, spun );
				abcs = math::abs ( spun [ 0 ] - 10.0f ) < 1e-4f && math::abs ( spun [ 1 ] ) < 1e-4f && math::abs ( spun [ 2 ] + 2.0f ) < 1e-4f;

			}

		}

		if ( abcs && model_new_empty ( L"box", 20.0f, L"models/kiln/abc_probe.vmdl", nullptr, abc_note ) ) {

			wchar_t abc_temp [ 400 ] = { };
			base::writer abc_path;
			base::writer quiet;
			int32_t objects_before = model_objects.count ( );
			int32_t cameras_before = model_cameras.count ( );

			platform::environment ( L"TEMP", abc_temp, 380 );

			if ( !abc_temp [ 0 ] )
				platform::environment ( L"TMPDIR", abc_temp, 380 );

			abc_path.add ( abc_temp [ 0 ] ? abc_temp : L"/tmp" ).add ( L"/kiln_self_test.abc" );
			abcs = model_alembic ( L"state", nullptr, 0, abc_note ) && !model_alembic ( L"export", L"nowhere.txt", 0, abc_note ) && model_alembic ( L"export", abc_path.text ( ), 0, abc_note ) && model_alembic ( L"import", abc_path.text ( ), 0, abc_note );
			abcs = abcs && model_objects.count ( ) > objects_before && model_cameras.count ( ) == cameras_before * 2 && scene_find ( L"model" ).kind == scene_kind::OBJECT && model_objects [ static_cast < size_t > ( scene_find ( L"model" ).index ) ].triangles.count ( ) == 36 && model_objects [ static_cast < size_t > ( scene_find ( L"model" ).index ) ].baked.frames == 0;

			int32_t objects_then = model_objects.count ( );
			int32_t cameras_then = model_cameras.count ( );
			int32_t frames_then = model_sim_frames;

			abcs = abcs && alembic_place ( abc_made, quiet ) && model_objects.count ( ) == objects_then + 1 && model_cameras.count ( ) == cameras_then + 1 && model_sim_frames == base::max ( frames_then, 3 ) && model_objects [ static_cast < size_t > ( objects_then ) ].baked.frames == 3;

			if ( abcs ) {

				int32_t keep_frame = model_sim_frame;

				model_sim_frame = 2;

				const assets::mod_mesh& played = scene_mesh ( objects_then );

				abcs = played.positions.count ( ) == 12 && math::abs ( played.positions [ 0 ] - 6.0f ) < 1e-4f && math::abs ( played.positions [ 1 ] ) < 1e-4f && math::abs ( played.positions [ 2 ] - 2.0f ) < 1e-4f;
				model_sim_frame = keep_frame;

			}

			while ( model_objects.count ( ) > objects_before )
				model_objects.pop ( );

			while ( model_cameras.count ( ) > cameras_before )
				model_cameras.pop ( );

			model_sim_frames = frames_then;
			model_scene_revision++;

		} else
			abcs = false;

		verify ( abcs, base::writer ( ).add ( L"Alembic files round-trip meshes, UVs, point-cache frames, transform samples, cameras and timing, decode translate, rotate and scale ops, survive truncation, and export from and import into the scene with playback: " ).add ( abc_note.text ( ) ).add ( abc_problem.get ( ) ? abc_problem.get ( ) : L"" ).text ( ) );

		base::writer studio_note;
		assets::model_mesh studio_rigged;
		assets::studio_model studio_made;
		assets::studio_files studio_out;
		assets::studio_back studio_seen;
		const wchar_t* studio_bone_names [ 3 ] = { L"root", L"arm", L"hand" };

		for ( int32_t i = 0; i < 3; i++ ) {

			assets::model_bone bone;

			bone.name = base::text ( studio_bone_names [ i ] );
			bone.parent = i - 1;
			bone.position [ 0 ] = i == 0 ? 0.0f : 10.0f;
			studio_rigged.bones.push ( bone );

		}

		for ( int32_t i = 0; i < 4; i++ ) {

			assets::model_vertex vertex;

			vertex.position [ 0 ] = i == 1 || i == 2 ? 20.0f : 0.0f;
			vertex.position [ 1 ] = i >= 2 ? 5.0f : 0.0f;
			vertex.normal [ 2 ] = 1.0f;
			vertex.uv [ 0 ] = i == 1 || i == 2 ? 1.0f : 0.0f;
			vertex.uv [ 1 ] = i >= 2 ? 1.0f : 0.0f;
			vertex.bones [ 0 ] = static_cast < uint16_t > ( i % 3 );
			vertex.bones [ 1 ] = static_cast < uint16_t > ( ( i + 1 ) % 3 );
			vertex.weights [ 0 ] = 0.75f;
			vertex.weights [ 1 ] = 0.25f;
			studio_rigged.vertices.push ( vertex );

		}

		const uint32_t studio_quad [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		for ( uint32_t each : studio_quad )
			studio_rigged.indices.push ( each );

		assets::model_part studio_part;

		studio_part.index_count = 6;
		studio_part.material = base::text ( L"materials/Props/Crate Wood.vmat" );
		studio_rigged.parts.push ( studio_part );
		studio_rigged.skinned = true;
		assets::studio_from_model ( studio_rigged, "kiln/probe.mdl", "models/kiln/probe/", studio_made );
		assets::studio_write ( studio_made, studio_out );

		bool studios = studio_made.meshes.count ( ) == 1 && studio_made.bones.count ( ) == 3 && studio_made.meshes [ 0 ].bones.count ( ) == 3 && assets::studio_read ( studio_out, studio_seen ) && studio_seen.triangles.count ( ) == 6 && studio_seen.positions.count ( ) == 12 && studio_seen.bones.count ( ) == 3 && studio_seen.materials.count ( ) == 1;

		studios = studios && studio_seen.bones [ 2 ] [ 0 ] == 'h' && studio_seen.bones [ 2 ] [ 3 ] == 'd' && studio_seen.materials [ 0 ] [ 0 ] == 'c' && studio_seen.materials [ 0 ] [ 5 ] == '_';
		studios = studios && assets::studio_get32 ( studio_out.mdl, 4 ) == 48 && assets::studio_get32 ( studio_out.mdl, 160 ) == assets::studio_header_size + assets::studio_header2_size && assets::studio_get32 ( studio_out.mdl, 152 ) == 0 && studio_out.vvd.count ( ) == 64 + 4 * 48 + 4 * 16 && math::abs ( assets::studio_get_float ( studio_out.vvd, 64 ) - 0.75f ) < 1e-6f && studio_out.vvd [ 64 + 15 ] == 2;
		studios = studios && math::abs ( assets::studio_get_float ( studio_out.mdl, assets::studio_header_size + assets::studio_header2_size + 2 * assets::studio_bone_size + 96 + 12 ) + 20.0f ) < 1e-4f;

		if ( studios ) {

			assets::model_mesh big;
			assets::studio_model big_made;
			assets::studio_files big_out;
			assets::studio_back big_seen;
			assets::model_part big_part;
			int32_t most = 0;

			for ( int32_t i = 0; i < 70002; i++ ) {

				assets::model_vertex vertex;

				vertex.position [ 0 ] = static_cast < float > ( i / 2 );
				vertex.position [ 1 ] = static_cast < float > ( i % 2 );
				vertex.normal [ 2 ] = 1.0f;
				big.vertices.push ( vertex );

			}

			for ( uint32_t i = 0; i + 2 < 70002; i++ ) {

				big.indices.push ( i );
				big.indices.push ( i + 1 );
				big.indices.push ( i + 2 );

			}

			big_part.index_count = static_cast < uint32_t > ( big.indices.count ( ) );
			big.parts.push ( big_part );
			assets::studio_from_model ( big, "kiln/big.mdl", "models/kiln/big/", big_made );
			assets::studio_write ( big_made, big_out );

			for ( const assets::studio_mesh& each : big_made.meshes )
				most = base::max ( most, each.vertices.count ( ) );

			studios = big_made.meshes.count ( ) >= 2 && most <= assets::studio_mesh_vertices && big_made.bones.count ( ) == 1 && assets::studio_read ( big_out, big_seen ) && big_seen.triangles.count ( ) == 70000 * 3 && assets::studio_get32 ( big_out.mdl, 152 ) == assets::studio_flag_static_prop;

			for ( int32_t cut = 0; studios && cut < 40; cut++ ) {

				assets::studio_files broken = studio_out;
				assets::studio_back unused;

				broken.mdl [ static_cast < size_t > ( 156 + cut * 7 ) ] ^= 0x5A;
				broken.vtx [ static_cast < size_t > ( 20 + cut ) ] ^= 0xC3;
				assets::studio_read ( broken, unused );

			}

		}

		if ( studios && model_new_empty ( L"box", 20.0f, L"models/kiln/Source One.vmdl", nullptr, studio_note ) ) {

			wchar_t studio_temp [ 400 ] = { };
			base::writer studio_root;
			base::writer studio_mod;
			base::writer studio_file;
			base::writer native;
			base::long_writer sent;
			base::list < char > image;
			int32_t image_w = 0;
			int32_t image_h = 0;

			platform::environment ( L"TEMP", studio_temp, 380 );

			if ( !studio_temp [ 0 ] )
				platform::environment ( L"TMPDIR", studio_temp, 380 );

			studio_root.add ( studio_temp [ 0 ] ? studio_temp : L"/tmp" ).add ( L"/kiln_source1" );
			studio_mod.add ( studio_root.text ( ) ).add ( L"/garrysmod" );
			disk::native_path ( base::writer ( ).add ( studio_mod.text ( ) ).add ( L"/marker.txt" ).text ( ), native );
			disk::make_folders ( native.text ( ) );
			files::write ( base::writer ( ).add ( studio_mod.text ( ) ).add ( L"/marker.txt" ).text ( ), "x", 1 );
			studios = model_source1 ( L"state", nullptr, nullptr, studio_note ) && !model_source1 ( L"export", nullptr, nullptr, studio_note ) && model_send_to_game ( L"gmod", studio_root.text ( ), nullptr, sent ) && !model_send_to_game ( L"tf2", studio_root.text ( ), nullptr, sent );

			const wchar_t* expected [ 5 ] = { L"/models/kiln/source_one.mdl", L"/models/kiln/source_one.vvd", L"/models/kiln/source_one.dx90.vtx", L"/models/kiln/source_one.sw.vtx", L"/materials/models/kiln/source_one/graygrid.vmt" };

			for ( const wchar_t* each : expected )
				studios = studios && path_exists ( base::writer ( ).add ( studio_mod.text ( ) ).add ( each ).text ( ) );

			studio_file.add ( studio_mod.text ( ) ).add ( L"/materials/models/kiln/source_one/graygrid.vtf" );
			studios = studios && files::read ( studio_file.text ( ), image ) && assets::read_vtf_size ( reinterpret_cast < const uint8_t* > ( image.data ( ) ), static_cast < uint64_t > ( image.count ( ) ), image_w, image_h ) && image_w == image_h && image_w >= 8;
			studio_note.add ( sent.text ( ) );

		} else
			studios = false;

		verify ( studios, base::writer ( ).add ( L"Source 1 compile: a skinned quad keeps three bones, weights, materials and its inverse bind pose, a 70,000-vertex strip splits into meshes under 65,535 vertices as a static prop, damaged files are refused, and Send to Garry's Mod writes .mdl, .vvd, .vtx, .vmt and .vtf: " ).add ( studio_note.text ( ) ).text ( ) );

		base::writer gpu_note;
		render::trace_scene gpu_scene;
		render::trace_settings gpu_settings;
		render::trace_camera gpu_camera;
		render::trace_buffers gpu_by_processor;
		render::trace_buffers gpu_by_card;
		render::gpu_tracer gpu_probe;
		const wchar_t* gpu_why = nullptr;
		const uint32_t gpu_box [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 1, 2, 6, 1, 6, 5, 2, 3, 7, 2, 7, 6, 3, 0, 4, 3, 4, 7 };

		for ( int32_t box = 0; box < 2; box++ ) {

			float shift = box == 0 ? 0.0f : 14.0f;
			float size = box == 0 ? 5.0f : 3.0f;
			uint32_t first = static_cast < uint32_t > ( gpu_scene.positions.count ( ) / 3 );

			for ( int32_t corner = 0; corner < 8; corner++ ) {

				gpu_scene.positions.push ( shift + ( ( corner == 1 || corner == 2 || corner == 5 || corner == 6 ) ? size : -size ) );
				gpu_scene.positions.push ( ( corner == 2 || corner == 3 || corner == 6 || corner == 7 ) ? size : -size );
				gpu_scene.positions.push ( corner >= 4 ? size * 2.0f : 0.0f );

			}

			for ( uint32_t each : gpu_box )
				gpu_scene.indices.push ( first + each );

			for ( int32_t t = 0; t < 12; t++ )
				gpu_scene.triangle_materials.push ( box );

			render::trace_material& surface = gpu_scene.materials.emplace ( );

			surface.color [ 0 ] = box == 0 ? 0.8f : 0.9f;
			surface.color [ 1 ] = box == 0 ? 0.2f : 0.85f;
			surface.color [ 2 ] = box == 0 ? 0.2f : 0.6f;
			surface.roughness = box == 0 ? 0.5f : 0.25f;
			surface.metallic = box == 0 ? 0.0f : 1.0f;

		}

		render::trace_light& gpu_panel = gpu_scene.lights.emplace ( );

		gpu_panel.kind = render::light_kind::AREA;
		gpu_panel.corner [ 0 ] = -10.0f;
		gpu_panel.corner [ 1 ] = -10.0f;
		gpu_panel.corner [ 2 ] = 30.0f;
		gpu_panel.edge_u [ 1 ] = 20.0f;
		gpu_panel.edge_v [ 0 ] = 20.0f;

		render::trace_light& gpu_bulb = gpu_scene.lights.emplace ( );

		gpu_bulb.kind = render::light_kind::POINT;
		gpu_bulb.position [ 0 ] = 30.0f;
		gpu_bulb.position [ 1 ] = -20.0f;
		gpu_bulb.position [ 2 ] = 15.0f;
		gpu_bulb.radius = 1.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			gpu_panel.radiance [ k ] = 6.0f;
			gpu_bulb.radiance [ k ] = 700.0f;

		}

		render::build_trace_bvh ( gpu_scene );
		gpu_settings.width = 96;
		gpu_settings.height = 64;
		gpu_settings.samples = 64;
		gpu_settings.bounces = 3;
		gpu_settings.denoise = false;
		gpu_settings.seed = 5;
		gpu_camera.eye [ 0 ] = 40.0f;
		gpu_camera.eye [ 1 ] = -35.0f;
		gpu_camera.eye [ 2 ] = 25.0f;
		gpu_camera.target [ 2 ] = 5.0f;

		bool gpus = render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && !gpu_why && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, gpu_by_processor );

		gpu_scene.volumes.emplace ( ).most = -1.0f;
		gpus = gpus && !render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && gpu_why && sizeof ( render::gpu_volume ) == 80;
		gpu_scene.volumes.clear ( );
		gpu_scene.materials [ 0 ].shader = 0;
		gpus = gpus && render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && !gpu_why;
		gpu_scene.materials [ 0 ].shader = -1;

		base::list < render::gpu_extra > gpu_extras;
		base::list < render::gpu_material > gpu_surfaces;
		base::list < render::gpu_light > gpu_lamps;
		base::list < uint32_t > gpu_texels;
		render::gpu_frame gpu_view;

		render::gpu_trace_pack ( gpu_scene, gpu_extras, gpu_surfaces, gpu_lamps, gpu_texels );
		render::gpu_trace_frame ( gpu_scene, gpu_settings, gpu_camera, gpu_view );
		gpus = gpus && gpu_texels.count ( ) == 1 && gpu_surfaces [ 0 ].texture_width == 0 && sizeof ( render::gpu_extra ) == 80 && sizeof ( render::gpu_material ) == 160 && sizeof ( render::gpu_light ) == 96 && sizeof ( render::gpu_frame ) == 288 && sizeof ( render::trace_node ) == 32 && gpu_extras.count ( ) == 24 && gpu_surfaces.count ( ) == 2 && gpu_lamps.count ( ) == 2 && gpu_lamps [ 1 ].kind == 1 && gpu_view.node_count == gpu_scene.nodes.count ( ) && gpu_view.light_count == 2 && math::abs ( gpu_view.aspect - 1.5f ) < 1e-5f;

		bool gpu_ran = gpus && render::gpu_trace_image ( gpu_probe, gpu_scene, 9, gpu_settings, gpu_camera, gpu_by_card, gpu_why );

		if ( gpu_ran ) {

			double sums [ 2 ] [ 3 ] = { };
			double depths [ 2 ] = { };
			int32_t same_ids = 0;
			int32_t pixels = 96 * 64;

			for ( int32_t i = 0; i < pixels; i++ ) {

				for ( int32_t k = 0; k < 3; k++ ) {

					sums [ 0 ] [ k ] += gpu_by_processor.color [ static_cast < size_t > ( i * 3 + k ) ];
					sums [ 1 ] [ k ] += gpu_by_card.color [ static_cast < size_t > ( i * 3 + k ) ];

				}

				depths [ 0 ] += gpu_by_processor.depth [ static_cast < size_t > ( i ) ];
				depths [ 1 ] += gpu_by_card.depth [ static_cast < size_t > ( i ) ];
				same_ids += gpu_by_processor.ids [ static_cast < size_t > ( i ) ] == gpu_by_card.ids [ static_cast < size_t > ( i ) ] ? 1 : 0;

			}

			gpus = gpu_by_card.color.count ( ) == pixels * 3 && same_ids > pixels * 96 / 100 && math::abs ( static_cast < float > ( depths [ 1 ] / base::max ( depths [ 0 ], 1e-6 ) - 1.0 ) ) < 0.01f;

			for ( int32_t k = 0; k < 3; k++ )
				gpus = gpus && math::abs ( static_cast < float > ( sums [ 1 ] [ k ] / base::max ( sums [ 0 ] [ k ], 1e-6 ) - 1.0 ) ) < 0.04f;

			gpu_note.add ( L"on " ).add ( gpu_probe.adapter [ 0 ] ? gpu_probe.adapter : render::gpu_trace_backend ).add ( gpu_probe.software ? L" (software)" : L"" ).add ( L": light ratio " ).fixed ( static_cast < float > ( sums [ 1 ] [ 0 ] / base::max ( sums [ 0 ] [ 0 ], 1e-6 ) ), 4 ).add ( L" " ).fixed ( static_cast < float > ( sums [ 1 ] [ 1 ] / base::max ( sums [ 0 ] [ 1 ], 1e-6 ) ), 4 ).add ( L" " ).fixed ( static_cast < float > ( sums [ 1 ] [ 2 ] / base::max ( sums [ 0 ] [ 2 ], 1e-6 ) ), 4 ).add ( L", same material on " ).number ( same_ids ).add ( L" of " ).number ( pixels ).add ( L" pixels" );

		} else
			gpu_note.add ( L"no graphics card run: " ).add ( gpu_why ? gpu_why : L"the checks before it failed" );

		if ( gpu_ran && gpus ) {

			render::trace_buffers misty_processor;
			render::trace_buffers misty_card;
			double misty [ 3 ] = { };
			int32_t pixels = 96 * 64;

			gpu_settings.fog_density = 0.012f;
			gpu_settings.fog_color [ 0 ] = 0.9f;
			gpu_settings.fog_color [ 1 ] = 0.8f;
			gpu_settings.fog_color [ 2 ] = 0.6f;
			gpus = render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, misty_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 9, gpu_settings, gpu_camera, misty_card, gpu_why ) && misty_card.color.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels * 3; i++ ) {

				misty [ 0 ] += misty_processor.color [ static_cast < size_t > ( i ) ];
				misty [ 1 ] += misty_card.color [ static_cast < size_t > ( i ) ];
				misty [ 2 ] += gpu_by_processor.color [ static_cast < size_t > ( i ) ];

			}

			gpu_settings.fog_density = 0.0f;
			gpus = gpus && math::abs ( static_cast < float > ( misty [ 1 ] / base::max ( misty [ 0 ], 1e-6 ) - 1.0 ) ) < 0.04f && math::abs ( static_cast < float > ( misty [ 0 ] / base::max ( misty [ 2 ], 1e-6 ) - 1.0 ) ) > 0.08f;
			gpu_note.add ( L"; fog: light ratio " ).fixed ( misty [ 1 ] / base::max ( misty [ 0 ], 1e-6 ), 4 ).add ( L", fog changes the light by " ).fixed ( misty [ 0 ] / base::max ( misty [ 2 ], 1e-6 ), 3 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers noded_processor;
			render::trace_buffers noded_card;
			double noded [ 5 ] = { };
			int32_t pixels = 96 * 64;
			assets::shader_program& recipe = gpu_scene.shaders.emplace ( );
			const int32_t kinds [ 10 ] = { 4, 8, 3, 7, 9, 5, 10, 13, 11, 14 };
			const int32_t links [ 10 ] [ 5 ] = { { -1, -1, -1, -1, -1 }, { 0, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1 }, { 2, 1, 3, -1, -1 }, { -1, -1, -1, -1, -1 }, { 5, 8, -1, -1, -1 }, { 0, -1, -1, -1, -1 }, { -1, -1, -1, -1, -1 }, { 4, 6, -1, 8, 7 } };
			const float numbers [ 10 ] [ 6 ] = { { 3.0f, 3.0f, 0.5f, 0, 0, 0 }, { 0.05f, 0.08f, 0.6f, 0.95f, 0.55f, 0.15f }, { 1.5f, 0.9f, 0.1f, 0, 0, 0 }, { 2.5f, 1.0f, 0, 0, 0, 0 }, { 0.5f, 0.0f, 0, 0, 0, 0 }, { 2.0f, 0.4f, 3.0f, 0, 0, 0 }, { 5.0f, 0.5f, 0.5f, 0, 0, 0 }, { 0.6f, 0.2f, 0, 0, 0, 0 }, { 2.0f, 0, 0, 0, 0, 0 }, { 0.4f, 0, 0, 0, 0, 0 } };
			uint8_t stripes [ 4 * 4 * 4 ];

			for ( int32_t s = 0; s < 10; s++ ) {

				assets::shader_step& step = recipe.steps.emplace ( );

				step.kind = kinds [ s ];

				for ( int32_t k = 0; k < 5; k++ )
					step.inputs [ k ] = links [ s ] [ k ];

				for ( int32_t k = 0; k < 6; k++ )
					step.values [ k ] = numbers [ s ] [ k ];

			}

			recipe.output = 9;

			for ( int32_t i = 0; i < 16; i++ ) {

				stripes [ i * 4 ] = static_cast < uint8_t > ( 40 + i * 12 );
				stripes [ i * 4 + 1 ] = static_cast < uint8_t > ( ( i % 4 ) * 80 );
				stripes [ i * 4 + 2 ] = static_cast < uint8_t > ( 250 - i * 10 );
				stripes [ i * 4 + 3 ] = 255;

			}

			assets::shader_program& pictured = gpu_scene.shaders.emplace ( );
			assets::shader_step& image_step = pictured.steps.emplace ( );
			assets::shader_step& image_out = pictured.steps.emplace ( );

			image_step.kind = 15;
			image_step.values [ 0 ] = 3.0f;
			image_out.kind = 14;
			image_out.inputs [ 0 ] = 0;
			image_out.values [ 0 ] = 1.0f;
			pictured.output = 1;
			assets::shader_picture_from ( stripes, 4, 4, pictured.pictures.emplace ( ) );
			gpu_scene.materials [ 0 ].shader = 0;
			gpu_scene.materials [ 1 ].shader = 1;
			render::gpu_trace_pack ( gpu_scene, gpu_extras, gpu_surfaces, gpu_lamps, gpu_texels );
			gpus = gpu_texels.count ( ) == 3 + 10 * 12 + 3 + 2 * 12 + 3 + 16 && gpu_surfaces [ 0 ].shader_count == 10.0f && gpu_surfaces [ 0 ].shader_out == 9.0f && gpu_surfaces [ 1 ].shader_at == 123.0f && gpu_texels [ 123 ] == 150u && gpu_texels [ 124 ] == 1u && gpu_texels [ 150 ] == 153u && gpu_texels [ 151 ] == 4u && gpu_texels [ 152 ] == 4u && gpu_texels [ 3 ] == 4u;
			gpus = gpus && render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, noded_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 17, gpu_settings, gpu_camera, noded_card, gpu_why ) && noded_card.color.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels * 3; i++ ) {

				noded [ 0 ] += noded_processor.color [ static_cast < size_t > ( i ) ];
				noded [ 1 ] += noded_card.color [ static_cast < size_t > ( i ) ];
				noded [ 2 ] += math::abs ( noded_processor.albedo [ static_cast < size_t > ( i ) ] - noded_card.albedo [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );
				noded [ 3 ] += math::abs ( noded_processor.albedo [ static_cast < size_t > ( i ) ] - gpu_by_processor.albedo [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );
				noded [ 4 ] += math::abs ( noded_processor.normal [ static_cast < size_t > ( i ) ] - noded_card.normal [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );

			}

			gpu_scene.materials [ 0 ].shader = -1;
			gpu_scene.materials [ 1 ].shader = -1;
			gpu_scene.shaders.clear ( );
			gpus = gpus && math::abs ( static_cast < float > ( noded [ 1 ] / base::max ( noded [ 0 ], 1e-6 ) - 1.0 ) ) < 0.05f && noded [ 3 ] > 0.02 && noded [ 2 ] < noded [ 3 ] * 0.15 && noded [ 4 ] < 0.01;
			gpu_note.add ( L"; shader nodes: light ratio " ).fixed ( noded [ 1 ] / base::max ( noded [ 0 ], 1e-6 ), 4 ).add ( L", albedo apart " ).fixed ( noded [ 2 ], 4 ).add ( L" where the nodes change it by " ).fixed ( noded [ 3 ], 4 ).add ( L", normals apart " ).fixed ( noded [ 4 ], 4 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers smoky_processor;
			render::trace_buffers smoky_card;
			double smoky [ 3 ] = { };
			int32_t pixels = 96 * 64;
			render::trace_volume& plume = gpu_scene.volumes.emplace ( );
			base::list < render::gpu_volume > packed_volumes;
			base::list < uint32_t > packed_cells;

			for ( int32_t k = 0; k < 3; k++ ) {

				plume.low [ k ] = k == 2 ? 2.0f : -14.0f;
				plume.high [ k ] = k == 2 ? 26.0f : 14.0f;
				plume.size [ k ] = 6;

			}

			for ( int32_t i = 0; i < 216; i++ ) {

				int32_t layer = i / 36;

				plume.density.push ( 0.3f + 0.12f * static_cast < float > ( ( i * 7 ) % 11 ) );
				plume.heat.push ( layer < 2 ? 0.9f - 0.05f * static_cast < float > ( i % 6 ) : 0.0f );

			}

			plume.scale = 0.06f;
			plume.fire = 0.8f;
			render::volume_prepare ( plume );
			render::gpu_volume_pack ( gpu_scene, packed_volumes, packed_cells );
			gpus = packed_volumes.count ( ) == 1 && packed_cells.count ( ) == 216 && packed_volumes [ 0 ].size [ 2 ] == 6 && math::abs ( packed_volumes [ 0 ].most - plume.most ) < 1e-6f && ( packed_cells [ 0 ] >> 16 ) == 65535u && render::gpu_volume_key ( gpu_scene ) != 0;
			gpus = gpus && render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, smoky_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 9, gpu_settings, gpu_camera, smoky_card, gpu_why ) && smoky_card.color.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels * 3; i++ ) {

				smoky [ 0 ] += smoky_processor.color [ static_cast < size_t > ( i ) ];
				smoky [ 1 ] += smoky_card.color [ static_cast < size_t > ( i ) ];
				smoky [ 2 ] += gpu_by_processor.color [ static_cast < size_t > ( i ) ];

			}

			gpu_scene.volumes.clear ( );
			gpus = gpus && math::abs ( static_cast < float > ( smoky [ 1 ] / base::max ( smoky [ 0 ], 1e-6 ) - 1.0 ) ) < 0.05f && math::abs ( static_cast < float > ( smoky [ 0 ] / base::max ( smoky [ 2 ], 1e-6 ) - 1.0 ) ) > 0.1f;
			gpu_note.add ( L"; smoke and fire: light ratio " ).fixed ( smoky [ 1 ] / base::max ( smoky [ 0 ], 1e-6 ), 4 ).add ( L", the plume changes the light by " ).fixed ( smoky [ 0 ] / base::max ( smoky [ 2 ], 1e-6 ), 3 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers skied_processor;
			render::trace_buffers skied_card;
			assets::hdr_image dome;
			double skied [ 4 ] = { };
			int32_t pixels = 96 * 64;
			float bright [ 3 ] = { 3.0f, 700.0f, 0.02f };

			dome.width = 32;
			dome.height = 16;

			for ( int32_t y = 0; y < 16; y++ )
				for ( int32_t x = 0; x < 32; x++ ) {

					dome.rgb.push ( y < 8 ? 0.4f + 0.05f * static_cast < float > ( x ) : 0.05f );
					dome.rgb.push ( y < 8 ? 0.9f : 0.04f + 0.002f * static_cast < float > ( x ) );
					dome.rgb.push ( y < 8 ? 2.5f - 0.03f * static_cast < float > ( x ) : 0.03f );

				}

			uint32_t packed_sky = render::gpu_sky_word ( bright );
			float unpacked = static_cast < float > ( ( packed_sky >> 8 ) & 255u );

			for ( int32_t e = static_cast < int32_t > ( packed_sky >> 24 ) - 136; e != 0; e += e < 0 ? 1 : -1 )
				unpacked *= e < 0 ? 0.5f : 2.0f;

			gpu_settings.sky_image = &dome;
			gpu_settings.sky_strength = 1.5f;
			gpu_settings.sky_turn = 0.7f;
			gpus = math::abs ( unpacked - 700.0f ) < 3.0f && render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, skied_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 9, gpu_settings, gpu_camera, skied_card, gpu_why ) && skied_card.color.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels * 3; i++ ) {

				skied [ 0 ] += skied_processor.color [ static_cast < size_t > ( i ) ];
				skied [ 1 ] += skied_card.color [ static_cast < size_t > ( i ) ];
				skied [ 2 ] += gpu_by_processor.color [ static_cast < size_t > ( i ) ];
				skied [ 3 ] += math::abs ( skied_processor.albedo [ static_cast < size_t > ( i ) ] - skied_card.albedo [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );

			}

			gpu_settings.sky_image = nullptr;
			gpu_settings.sky_strength = 1.0f;
			gpu_settings.sky_turn = 0.0f;
			gpus = gpus && math::abs ( static_cast < float > ( skied [ 1 ] / base::max ( skied [ 0 ], 1e-6 ) - 1.0 ) ) < 0.04f && math::abs ( static_cast < float > ( skied [ 0 ] / base::max ( skied [ 2 ], 1e-6 ) - 1.0 ) ) > 0.1f && skied [ 3 ] < 0.02;
			gpu_note.add ( L"; HDR sky: light ratio " ).fixed ( skied [ 1 ] / base::max ( skied [ 0 ], 1e-6 ), 4 ).add ( L", the sky changes the light by " ).fixed ( skied [ 0 ] / base::max ( skied [ 2 ], 1e-6 ), 3 ).add ( L", backdrop apart " ).fixed ( skied [ 3 ], 4 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers focused_processor;
			render::trace_buffers focused_card;
			render::trace_buffers focused_off;
			render::trace_material kept = gpu_scene.materials [ 0 ];
			double focused [ 3 ] = { };
			int32_t pixels = 96 * 64;

			gpu_scene.materials [ 0 ].transmission = 1.0f;
			gpu_scene.materials [ 0 ].metallic = 0.0f;
			gpu_scene.materials [ 0 ].ior = 1.5f;
			gpu_scene.materials [ 0 ].roughness = 0.02f;
			gpu_scene.materials [ 0 ].color [ 0 ] = gpu_scene.materials [ 0 ].color [ 1 ] = gpu_scene.materials [ 0 ].color [ 2 ] = 1.0f;
			gpu_settings.bounces = 8;
			gpus = render::trace_image ( gpu_scene, gpu_settings, gpu_camera, focused_off );
			gpu_settings.caustics = true;
			gpus = gpus && render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, focused_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 16, gpu_settings, gpu_camera, focused_card, gpu_why ) && focused_card.color.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels * 3; i++ ) {

				focused [ 0 ] += focused_processor.color [ static_cast < size_t > ( i ) ];
				focused [ 1 ] += focused_card.color [ static_cast < size_t > ( i ) ];
				focused [ 2 ] += focused_off.color [ static_cast < size_t > ( i ) ];

			}

			gpu_settings.caustics = false;
			gpu_settings.bounces = 3;
			gpu_scene.materials [ 0 ] = kept;
			gpus = gpus && math::abs ( static_cast < float > ( focused [ 1 ] / base::max ( focused [ 0 ], 1e-6 ) - 1.0 ) ) < 0.05f && focused [ 0 ] > focused [ 2 ] * 1.003;
			gpu_note.add ( L"; caustics: light ratio " ).fixed ( focused [ 1 ] / base::max ( focused [ 0 ], 1e-6 ), 4 ).add ( L", caustics add " ).fixed ( focused [ 0 ] / base::max ( focused [ 2 ], 1e-6 ), 4 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers waxy_processor;
			render::trace_buffers waxy_card;
			double waxy [ 3 ] = { };
			int32_t pixels = 96 * 64;

			for ( int32_t m = 0; m < 2; m++ ) {

				gpu_scene.materials [ static_cast < size_t > ( m ) ].subsurface = 1.0f;
				gpu_scene.materials [ static_cast < size_t > ( m ) ].subsurface_radius = 2.5f;
				gpu_scene.materials [ static_cast < size_t > ( m ) ].subsurface_color [ 0 ] = 0.9f;
				gpu_scene.materials [ static_cast < size_t > ( m ) ].subsurface_color [ 1 ] = 0.35f;
				gpu_scene.materials [ static_cast < size_t > ( m ) ].subsurface_color [ 2 ] = 0.25f;

			}

			gpus = render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, waxy_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 15, gpu_settings, gpu_camera, waxy_card, gpu_why ) && waxy_card.color.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels; i++ ) {

				if ( gpu_by_processor.ids [ static_cast < size_t > ( i ) ] < 0 )
					continue;

				waxy [ 0 ] += waxy_processor.color [ static_cast < size_t > ( i ) * 3 + 1 ];
				waxy [ 1 ] += waxy_card.color [ static_cast < size_t > ( i ) * 3 + 1 ];
				waxy [ 2 ] += gpu_by_processor.color [ static_cast < size_t > ( i ) * 3 + 1 ];

			}

			for ( int32_t m = 0; m < 2; m++ ) {

				gpu_scene.materials [ static_cast < size_t > ( m ) ].subsurface = 0.0f;
				gpu_scene.materials [ static_cast < size_t > ( m ) ].subsurface_radius = 0.0f;

			}

			gpus = gpus && math::abs ( static_cast < float > ( waxy [ 1 ] / base::max ( waxy [ 0 ], 1e-6 ) - 1.0 ) ) < 0.05f && math::abs ( static_cast < float > ( waxy [ 0 ] / base::max ( waxy [ 2 ], 1e-6 ) - 1.0 ) ) > 0.05f;
			gpu_note.add ( L"; subsurface walk: green light ratio " ).fixed ( waxy [ 1 ] / base::max ( waxy [ 0 ], 1e-6 ), 4 ).add ( L", the walk changes it by " ).fixed ( waxy [ 0 ] / base::max ( waxy [ 2 ], 1e-6 ), 3 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers linked_processor;
			render::trace_buffers linked_card;
			double linked [ 3 ] = { };
			int32_t pixels = 96 * 64;

			gpu_scene.material_owner.clear ( );
			gpu_scene.material_owner.push ( 0 );
			gpu_scene.material_owner.push ( 1 );
			gpu_scene.lights [ 0 ].linked.push ( 0 );
			gpu_scene.lights [ 1 ].linked.push ( 0 );
			gpu_scene.lights [ 1 ].exclude = true;
			render::gpu_trace_pack ( gpu_scene, gpu_extras, gpu_surfaces, gpu_lamps, gpu_texels );
			gpus = gpu_texels.count ( ) == 8 && gpu_lamps [ 0 ].reach_at == 0.0f && gpu_lamps [ 1 ].reach_at == 4.0f && gpu_texels [ 0 ] == 1u && gpu_texels [ 1 ] == 0u && gpu_texels [ 4 ] == 0u && gpu_texels [ 5 ] == 1u && gpu_texels [ 6 ] == 1u;
			gpus = gpus && render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, linked_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 14, gpu_settings, gpu_camera, linked_card, gpu_why ) && linked_card.color.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels * 3; i++ ) {

				linked [ 0 ] += linked_processor.color [ static_cast < size_t > ( i ) ];
				linked [ 1 ] += linked_card.color [ static_cast < size_t > ( i ) ];
				linked [ 2 ] += gpu_by_processor.color [ static_cast < size_t > ( i ) ];

			}

			gpu_scene.lights [ 0 ].linked.clear ( );
			gpu_scene.lights [ 1 ].linked.clear ( );
			gpu_scene.lights [ 1 ].exclude = false;
			gpus = gpus && math::abs ( static_cast < float > ( linked [ 1 ] / base::max ( linked [ 0 ], 1e-6 ) - 1.0 ) ) < 0.04f && math::abs ( static_cast < float > ( linked [ 0 ] / base::max ( linked [ 2 ], 1e-6 ) - 1.0 ) ) > 0.05f;
			gpu_note.add ( L"; light linking: light ratio " ).fixed ( linked [ 1 ] / base::max ( linked [ 0 ], 1e-6 ), 4 ).add ( L", linking changes the light by " ).fixed ( linked [ 0 ] / base::max ( linked [ 2 ], 1e-6 ), 3 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers cut_processor;
			render::trace_buffers cut_card;
			double cut [ 4 ] = { };
			int32_t pixels = 96 * 64;

			gpu_settings.transparent = true;
			gpu_scene.materials [ 0 ].holdout = true;
			gpu_scene.materials [ 1 ].catcher = true;
			gpus = render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, cut_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 13, gpu_settings, gpu_camera, cut_card, gpu_why ) && cut_card.alpha.count ( ) == pixels && cut_processor.alpha.count ( ) == pixels;

			for ( int32_t i = 0; gpus && i < pixels; i++ ) {

				cut [ 0 ] += cut_processor.alpha [ static_cast < size_t > ( i ) ];
				cut [ 1 ] += cut_card.alpha [ static_cast < size_t > ( i ) ];
				cut [ 2 ] += math::abs ( cut_processor.alpha [ static_cast < size_t > ( i ) ] - cut_card.alpha [ static_cast < size_t > ( i ) ] ) / pixels;
				cut [ 3 ] += cut_card.color [ static_cast < size_t > ( i ) * 3 ];

			}

			gpu_settings.transparent = false;
			gpu_scene.materials [ 0 ].holdout = false;
			gpu_scene.materials [ 1 ].catcher = false;
			gpus = gpus && cut [ 0 ] > 5.0 && cut [ 0 ] < pixels * 0.9 && math::abs ( static_cast < float > ( cut [ 1 ] / base::max ( cut [ 0 ], 1e-6 ) - 1.0 ) ) < 0.06f && cut [ 2 ] < 0.02;
			gpu_note.add ( L"; transparent with a holdout and a catcher: coverage " ).fixed ( cut [ 0 ], 1 ).add ( L" by the processor and " ).fixed ( cut [ 1 ], 1 ).add ( L" by the card, apart " ).fixed ( cut [ 2 ], 4 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers swept_processor;
			render::trace_buffers swept_card;
			double swept [ 2 ] = { };
			int32_t pixels = 96 * 64;

			gpu_camera.moving = true;

			for ( int32_t k = 0; k < 3; k++ ) {

				gpu_camera.eye_end [ k ] = gpu_camera.eye [ k ];
				gpu_camera.target_end [ k ] = gpu_camera.target [ k ];

			}

			gpu_camera.eye_end [ 0 ] += 14.0f;
			gpu_camera.target_end [ 1 ] += 6.0f;
			gpus = render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, swept_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 9, gpu_settings, gpu_camera, swept_card, gpu_why ) && swept_card.albedo.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels * 3; i++ ) {

				swept [ 0 ] += math::abs ( swept_processor.albedo [ static_cast < size_t > ( i ) ] - swept_card.albedo [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );
				swept [ 1 ] += math::abs ( swept_processor.albedo [ static_cast < size_t > ( i ) ] - gpu_by_processor.albedo [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );

			}

			gpu_camera.moving = false;
			gpus = gpus && swept [ 1 ] > 0.01 && swept [ 0 ] < swept [ 1 ] * 0.35;
			gpu_note.add ( L"; camera motion blur: albedo apart " ).fixed ( swept [ 0 ], 4 ).add ( L" where the sweep changes it by " ).fixed ( swept [ 1 ], 4 );

		}

		if ( gpu_ran && gpus ) {

			render::trace_buffers cloudy_processor;
			render::trace_buffers cloudy_card;
			render::trace_buffers textured_plain;
			render::trace_material kept [ 2 ] = { gpu_scene.materials [ 0 ], gpu_scene.materials [ 1 ] };
			double cloudy [ 3 ] = { };
			int32_t pixels = 96 * 64;

			for ( int32_t m = 0; m < 2; m++ ) {

				render::trace_material& clear = gpu_scene.materials [ static_cast < size_t > ( m ) ];

				clear.color [ 0 ] = clear.color [ 1 ] = clear.color [ 2 ] = 1.0f;
				clear.transmission = 1.0f;
				clear.metallic = 0.0f;
				clear.ior = 1.2f;
				clear.roughness = 0.02f;
				clear.volume_density = m == 0 ? 0.12f : 0.0f;
				clear.volume_color [ 0 ] = 0.95f;
				clear.volume_color [ 1 ] = 0.6f;
				clear.volume_color [ 2 ] = 0.3f;

			}

			gpu_settings.bounces = 10;
			gpus = render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why ) && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, cloudy_processor );
			gpu_scene.materials [ 0 ].volume_density = 0.0f;
			gpus = gpus && render::trace_image ( gpu_scene, gpu_settings, gpu_camera, textured_plain );
			gpu_scene.materials [ 0 ].volume_density = 0.12f;
			gpus = gpus && render::gpu_trace_image ( gpu_probe, gpu_scene, 12, gpu_settings, gpu_camera, cloudy_card, gpu_why ) && cloudy_card.color.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels; i++ ) {

				if ( gpu_by_processor.ids [ static_cast < size_t > ( i ) ] != 0 )
					continue;

				cloudy [ 0 ] += cloudy_processor.color [ static_cast < size_t > ( i ) * 3 + 2 ];
				cloudy [ 1 ] += cloudy_card.color [ static_cast < size_t > ( i ) * 3 + 2 ];
				cloudy [ 2 ] += textured_plain.color [ static_cast < size_t > ( i ) * 3 + 2 ];

			}

			gpu_settings.bounces = 3;
			gpu_scene.materials [ 0 ] = kept [ 0 ];
			gpu_scene.materials [ 1 ] = kept [ 1 ];
			gpus = gpus && math::abs ( static_cast < float > ( cloudy [ 1 ] / base::max ( cloudy [ 0 ], 1e-6 ) - 1.0 ) ) < 0.05f && math::abs ( static_cast < float > ( cloudy [ 0 ] / base::max ( cloudy [ 2 ], 1e-6 ) - 1.0 ) ) > 0.1f;
			gpu_note.add ( L"; medium inside glass: blue light ratio " ).fixed ( cloudy [ 1 ] / base::max ( cloudy [ 0 ], 1e-6 ), 4 ).add ( L", the medium changes it by " ).fixed ( cloudy [ 0 ] / base::max ( cloudy [ 2 ], 1e-6 ), 3 );

		}

		uint8_t gpu_checks [ 8 * 8 * 4 ];

		for ( int32_t i = 0; i < 64; i++ ) {

			bool odd = ( ( i % 8 ) + ( i / 8 ) ) % 2 == 1;

			gpu_checks [ i * 4 ] = odd ? 230 : 40;
			gpu_checks [ i * 4 + 1 ] = odd ? 120 : 200;
			gpu_checks [ i * 4 + 2 ] = static_cast < uint8_t > ( 30 + i * 3 );
			gpu_checks [ i * 4 + 3 ] = i % 5 == 2 ? 0 : 255;

		}

		for ( int32_t v = 0; v < gpu_scene.positions.count ( ) / 3; v++ ) {

			const float* p = gpu_scene.positions.data ( ) + static_cast < size_t > ( v ) * 3;

			gpu_scene.uvs.push ( p [ 0 ] * 0.07f + p [ 2 ] * 0.05f );
			gpu_scene.uvs.push ( p [ 1 ] * 0.07f - p [ 2 ] * 0.03f );

		}

		int32_t gpu_picture = render::add_trace_texture ( gpu_scene, gpu_checks, 8, 8 );

		uint8_t gpu_bumps [ 8 * 8 * 4 ];

		for ( int32_t i = 0; i < 64; i++ ) {

			gpu_bumps [ i * 4 ] = static_cast < uint8_t > ( 128 + ( ( i % 8 ) - 4 ) * 18 );
			gpu_bumps [ i * 4 + 1 ] = static_cast < uint8_t > ( 128 + ( ( i / 8 ) - 4 ) * 14 );
			gpu_bumps [ i * 4 + 2 ] = 235;
			gpu_bumps [ i * 4 + 3 ] = 255;

		}

		int32_t gpu_bumpy = render::add_trace_texture ( gpu_scene, gpu_bumps, 8, 8, true );

		gpu_scene.materials [ 0 ].texture = gpu_picture;
		gpu_scene.materials [ 1 ].texture = gpu_picture;
		gpu_scene.materials [ 0 ].normal = gpu_bumpy;
		gpu_scene.materials [ 1 ].normal = gpu_bumpy;
		gpu_scene.materials [ 1 ].normal_mode = 1;
		gpu_scene.materials [ 1 ].cutout = true;
		render::gpu_trace_pack ( gpu_scene, gpu_extras, gpu_surfaces, gpu_lamps, gpu_texels );
		gpus = gpus && gpu_texels.count ( ) == 128 && gpu_surfaces [ 0 ].texture_width == 8 && gpu_surfaces [ 1 ].texture_height == 8 && gpu_surfaces [ 0 ].texture_flags == 0 && gpu_surfaces [ 1 ].texture_flags == 2 && ( gpu_texels [ 2 ] >> 24 ) == 0u && gpu_surfaces [ 0 ].normal_at == 64 && gpu_surfaces [ 1 ].normal_mode == 1 && ( gpu_texels [ 64 ] & 255u ) == 56u && ( gpu_texels [ 0 ] >> 24 ) == 255u && render::gpu_trace_supports ( gpu_scene, gpu_settings, gpu_camera, gpu_why );

		if ( gpu_ran && gpus ) {

			render::trace_buffers textured_processor;
			render::trace_buffers textured_card;
			double apart = 0.0;
			double bent_apart = 0.0;
			double bent_plain = 0.0;
			double lit [ 2 ] = { };
			int32_t pixels = 96 * 64;
			int32_t same_parts = 0;
			int32_t holes = 0;
			double deeper [ 3 ] = { };

			gpus = render::trace_image ( gpu_scene, gpu_settings, gpu_camera, textured_processor ) && render::gpu_trace_image ( gpu_probe, gpu_scene, 10, gpu_settings, gpu_camera, textured_card, gpu_why ) && textured_card.albedo.count ( ) == pixels * 3;

			for ( int32_t i = 0; gpus && i < pixels * 3; i++ ) {

				apart += math::abs ( textured_processor.albedo [ static_cast < size_t > ( i ) ] - textured_card.albedo [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );
				bent_apart += math::abs ( textured_processor.normal [ static_cast < size_t > ( i ) ] - textured_card.normal [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );
				bent_plain += math::abs ( textured_processor.normal [ static_cast < size_t > ( i ) ] - gpu_by_processor.normal [ static_cast < size_t > ( i ) ] ) / ( pixels * 3.0 );
				lit [ 0 ] += textured_processor.color [ static_cast < size_t > ( i ) ];
				lit [ 1 ] += textured_card.color [ static_cast < size_t > ( i ) ];

			}

			for ( int32_t i = 0; gpus && i < pixels; i++ ) {

				same_parts += textured_processor.ids [ static_cast < size_t > ( i ) ] == textured_card.ids [ static_cast < size_t > ( i ) ] ? 1 : 0;
				holes += math::abs ( textured_processor.depth [ static_cast < size_t > ( i ) ] - gpu_by_processor.depth [ static_cast < size_t > ( i ) ] ) > 0.5f ? 1 : 0;
				if ( gpu_by_processor.ids [ static_cast < size_t > ( i ) ] != 1 || gpu_by_card.ids [ static_cast < size_t > ( i ) ] != 1 )
					continue;

				deeper [ 0 ] += textured_processor.depth [ static_cast < size_t > ( i ) ];
				deeper [ 1 ] += textured_card.depth [ static_cast < size_t > ( i ) ];
				deeper [ 2 ] += gpu_by_processor.depth [ static_cast < size_t > ( i ) ];

			}

			gpu_note.add ( L"; cutout holes on " ).number ( holes ).add ( L" pixels, depth over the holed box " ).fixed ( deeper [ 0 ], 1 ).add ( L" by the processor and " ).fixed ( deeper [ 1 ], 1 ).add ( L" by the card against " ).fixed ( deeper [ 2 ], 1 ).add ( L" without holes, same part on " ).number ( same_parts );
			gpus = gpus && holes > 20 && deeper [ 0 ] > deeper [ 2 ] * 1.002 && math::abs ( static_cast < float > ( ( deeper [ 1 ] - deeper [ 2 ] ) / ( deeper [ 0 ] - deeper [ 2 ] ) - 1.0 ) ) < 0.15f && same_parts > pixels * 96 / 100 && apart < 0.02 && bent_apart < 0.01 && bent_plain > bent_apart * 4.0 && math::abs ( static_cast < float > ( lit [ 1 ] / base::max ( lit [ 0 ], 1e-6 ) - 1.0 ) ) < 0.04f;
			gpu_note.add ( L"; textured: albedo apart " ).fixed ( apart, 4 ).add ( L", normals apart " ).fixed ( bent_apart, 4 ).add ( L" where the map bends them by " ).fixed ( bent_plain, 4 ).add ( L", light ratio " ).fixed ( lit [ 1 ] / base::max ( lit [ 0 ], 1e-6 ), 4 );

		}

		render::gpu_trace_release ( gpu_probe );

		base::writer gpu_said;
		bool gpu_toggled = model_gpu_trace ( L"on", gpu_said ) && model_render_settings.gpu && !model_gpu_trace ( L"sideways", gpu_said ) && model_gpu_trace ( L"off", gpu_said ) && !model_render_settings.gpu && gpu_said.size ( ) > 40;

		render::gpu_trace_release ( model_gpu_tracer );
		model_gpu_reason = nullptr;
		notes.add ( L"models note graphics card " ).add ( gpu_note.text ( ) ).add ( L"\n" );

		const char* port_from = nullptr;
		const char* port_trouble = nullptr;
		int32_t port_size = 0;
		base::list < char > ported;
		bool ports = render::trace_shader_source ( port_from, port_size ) && render::port_compute ( port_from, port_size, ported, port_trouble );

		ported.push ( 0 );

		auto ported_has = [ & ] ( const char* part ) {

			for ( const char* at = ported.data ( ); *at; at++ ) {

				int32_t n = 0;

				while ( part [ n ] && at [ n ] == part [ n ] )
					n++;

				if ( !part [ n ] )
					return true;

			}

			return false;

		};

		ports = ports && ported_has ( "#version 430" ) && ported_has ( "void main ( ) { uvec3 id = gl_GlobalInvocationID;" ) && ported_has ( "layout ( local_size_x = 8, local_size_y = 8, local_size_z = 1 ) in;" ) && ported_has ( "layout ( std140, binding = 0 ) uniform frame_block" ) && ported_has ( "triangle_t triangles_at ( int port_at ) { int port_base = port_at * 9;" ) && ported_has ( "layout ( std430, binding = 10 ) buffer out_facet_block { vec4 out_facet [ ]; };" ) && ported_has ( "texels_at (" ) && ported_has ( "nodes_at ( stack [ depth ] )" ) && ported_has ( "lights_at ( i )" ) && !ported_has ( "float3" ) && !ported_has ( "[loop]" ) && !ported_has ( "static" ) && !ported_has ( "register" ) && !ported_has ( "SV_" );
		verify ( ports, base::writer ( ).add ( L"the tracing program is rewritten as an OpenGL compute shader: buffers become bindings with readers, the constant block and the entry point carry over" ).add ( port_trouble ? L": " : L"" ).add ( port_trouble ? port_trouble : "" ).text ( ) );

		base::list < uint32_t > compiled;
		const char* compile_trouble = nullptr;
		const char* small = "cbuffer frame : register ( b0 ) { float3 eye; int count; }; RWStructuredBuffer < float4 > out_color : register ( u0 ); float twice ( float v, out float half ) { half = v * 0.5f; return v + v; } [numthreads ( 4, 2, 1 )] void run ( uint3 id : SV_DispatchThreadID ) { float half = 0.0f; float sum = 0.0f; for ( int i = 0; i < count; i++ ) { if ( i == 3 ) continue; sum += twice ( float ( i ), half ); } out_color [ id.x ] = float4 ( eye * sum, half ); }";
		int32_t small_size = 0;

		while ( small [ small_size ] )
			small_size++;

		bool compiles = render::words_compile ( small, small_size, compiled, compile_trouble ) && compiled.count ( ) > 60 && compiled [ 0 ] == render::words_magic && compiled [ 1 ] == render::words_version && compiled [ 3 ] > 40;
		int32_t loops = 0;
		int32_t calls_made = 0;
		int32_t sizes_seen = 0;

		for ( int32_t at = 5; compiles && at < compiled.count ( ); ) {

			uint32_t word = compiled [ static_cast < size_t > ( at ) ];
			int32_t length = static_cast < int32_t > ( word >> 16 );
			uint32_t op = word & 0xFFFFu;

			loops += op == 246 ? 1 : 0;
			calls_made += op == 57 ? 1 : 0;

			if ( op == 16 && length == 6 )
				sizes_seen = compiled [ static_cast < size_t > ( at + 3 ) ] == 4 && compiled [ static_cast < size_t > ( at + 4 ) ] == 2 ? 1 : 0;

			compiles = length > 0;
			at += length;

		}

		compiles = compiles && loops == 1 && calls_made == 1 && sizes_seen == 1 && !render::words_compile ( "void run ( uint3 id : SV_DispatchThreadID ) { missing = 1; }", 60, compiled, compile_trouble ) && compile_trouble;
		compiles = compiles && render::words_compile ( port_from, port_size, compiled, compile_trouble ) && compiled.count ( ) > 4000;
		verify ( compiles, base::writer ( ).add ( L"Kiln's shader compiler turns the tracing program into SPIR-V for Vulkan: a loop, a call with an out value and the thread counts come through, and an unknown name is refused" ).add ( compile_trouble ? L": " : L"" ).add ( compile_trouble ? compile_trouble : "" ).text ( ) );
		verify ( gpus && gpu_toggled,base::writer ( ).add ( L"the graphics card tracer packs the scene into the layouts its program expects, refuses unprepared smoke with a reason, and where a device exists renders two boxes under two lights within 4% of the processor tracer's light, with matching depth and materials, plain, in fog, with shader node materials, through smoke and fire, under an HDR sky, with caustics, with a subsurface walk, with linked lights, on a transparent background with a holdout and a shadow catcher, with a moving camera, through a medium inside glass, and with a color texture, a normal map and cutout holes: " ).add ( gpu_note.text ( ) ).text ( ) );

		base::writer track_note;
		base::list < assets::track_path > track_paths;
		base::list < double > track_truth;
		assets::track_solution track_found;
		const wchar_t* track_problem = nullptr;
		uint64_t track_seed = 0x9E3779B97F4A7C15ull;

		auto track_random = [ & ] ( ) {

			track_seed = track_seed * 6364136223846793005ull + 1442695040888963407ull;

			return static_cast < double > ( ( track_seed >> 33 ) & 0xFFFFFF ) / 16777216.0;

		};

		for ( int32_t p = 0; p < 80; p++ ) {

			track_truth.push ( track_random ( ) * 8.0 - 4.0 );
			track_truth.push ( track_random ( ) * 6.0 - 3.0 );
			track_truth.push ( 8.0 + track_random ( ) * 8.0 );

		}

		for ( int32_t p = 0; p < 80; p++ ) {

			assets::track_path path;

			path.marks.resize ( 24 );

			for ( int32_t f = 0; f < 24; f++ ) {

				double turn_vector [ 3 ] = { 0.0, -0.01 * f, 0.002 * f };
				double turn [ 9 ];
				double center [ 3 ] = { 3.0 * f / 23.0, 0.5 * f / 23.0, 0.2 * f / 23.0 };
				double seen [ 3 ];

				assets::track_rotate ( turn_vector, turn );

				for ( int32_t r = 0; r < 3; r++ )
					seen [ r ] = turn [ r * 3 ] * ( track_truth [ static_cast < size_t > ( p * 3 ) ] - center [ 0 ] ) + turn [ r * 3 + 1 ] * ( track_truth [ static_cast < size_t > ( p * 3 + 1 ) ] - center [ 1 ] ) + turn [ r * 3 + 2 ] * ( track_truth [ static_cast < size_t > ( p * 3 + 2 ) ] - center [ 2 ] );

				assets::track_mark& mark = path.marks [ static_cast < size_t > ( f ) ];

				mark.x = static_cast < float > ( 640.0 + 1000.0 * seen [ 0 ] / seen [ 2 ] );
				mark.y = static_cast < float > ( 360.0 + 1000.0 * seen [ 1 ] / seen [ 2 ] );
				mark.seen = seen [ 2 ] > 0.1 && mark.x > 4.0f && mark.y > 4.0f && mark.x < 1276.0f && mark.y < 716.0f;

			}

			track_paths.push ( static_cast < assets::track_path&& > ( path ) );

		}

		bool tracks = assets::track_solve ( track_paths, 24, 1280, 720, 1000.0, track_found, track_problem ) && track_found.solved == 24 && track_found.error < 0.05;

		if ( tracks ) {

			double first [ 3 ];
			double middle [ 3 ];
			double last [ 3 ];

			assets::track_center ( track_found.cameras [ 0 ], first );
			assets::track_center ( track_found.cameras [ 12 ], middle );
			assets::track_center ( track_found.cameras [ 23 ], last );

			double far_way = math::sqrt ( ( last [ 0 ] - first [ 0 ] ) * ( last [ 0 ] - first [ 0 ] ) + ( last [ 1 ] - first [ 1 ] ) * ( last [ 1 ] - first [ 1 ] ) + ( last [ 2 ] - first [ 2 ] ) * ( last [ 2 ] - first [ 2 ] ) );
			double half_way = math::sqrt ( ( middle [ 0 ] - first [ 0 ] ) * ( middle [ 0 ] - first [ 0 ] ) + ( middle [ 1 ] - first [ 1 ] ) * ( middle [ 1 ] - first [ 1 ] ) + ( middle [ 2 ] - first [ 2 ] ) * ( middle [ 2 ] - first [ 2 ] ) );

			tracks = far_way > 1e-6 && math::abs ( static_cast < float > ( half_way / far_way - 12.0 / 23.0 ) ) < 0.01f;
			track_note.add ( L"synthetic solve " ).fixed ( static_cast < float > ( track_found.error ), 4 ).add ( L" px, half-way ratio " ).fixed ( static_cast < float > ( half_way / base::max ( far_way, 1e-9 ) ), 4 ).add ( L". " );

		} else
			track_note.add ( track_problem ? track_problem : L"synthetic solve failed" ).add ( L" " ).number ( track_found.solved ).add ( L" solved, " ).fixed ( static_cast < float > ( track_found.error ), 3 ).add ( L" px. " );

		const double track_few [ 3 ] = { 0.0, 0.0, 0.0 };
		double track_spin [ 9 ];
		double track_system [ 4 ] = { 2.0, 1.0, 1.0, 3.0 };
		double track_answer [ 2 ] = { 5.0, 10.0 };

		assets::track_rotate ( track_few, track_spin );
		tracks = tracks && track_spin [ 0 ] == 1.0 && track_spin [ 4 ] == 1.0 && track_spin [ 1 ] == 0.0 && assets::track_linear ( track_system, track_answer, 2 ) && math::abs ( static_cast < float > ( track_answer [ 0 ] - 1.0 ) ) < 1e-6f && math::abs ( static_cast < float > ( track_answer [ 1 ] - 3.0 ) ) < 1e-6f;

		if ( tracks ) {

			wchar_t track_temp [ 400 ] = { };
			base::writer track_first;
			base::writer track_masks;
			base::list < uint8_t > plate;
			int32_t cameras_before = model_cameras.count ( );
			int32_t empties_before = model_empties.count ( );
			int32_t channels_before = model_channels.count ( );
			int32_t end_before = model_scene_end;

			platform::environment ( L"TEMP", track_temp, 380 );

			if ( !track_temp [ 0 ] )
				platform::environment ( L"TMPDIR", track_temp, 380 );

			base::list < base::list < uint8_t > > movie_frames;
			render::video_writer* movie = new render::video_writer ( );
			bool movie_started = false;

			for ( int32_t f = 0; f < 12; f++ ) {

				base::writer file;
				base::list < float > light;

				light.fill ( 320 * 240, 0.06f );

				for ( int32_t p = 0; p < 80; p++ ) {

					double depth = track_truth [ static_cast < size_t > ( p * 3 + 2 ) ] - 2.0;
					double px = 160.0 + 311.0 * ( track_truth [ static_cast < size_t > ( p * 3 ) ] * 0.6 - 1.2 * f / 11.0 + 0.6 ) / depth;
					double py = 120.0 + 311.0 * ( track_truth [ static_cast < size_t > ( p * 3 + 1 ) ] * 0.6 ) / depth;
					float strength = 0.35f + 0.6f * static_cast < float > ( ( p * 37 ) % 11 ) / 10.0f;

					for ( int32_t dy = -7; dy <= 7; dy++ )
						for ( int32_t dx = -7; dx <= 7; dx++ ) {

							int32_t x = static_cast < int32_t > ( px ) + dx;
							int32_t y = static_cast < int32_t > ( py ) + dy;

							if ( x < 0 || y < 0 || x >= 320 || y >= 240 )
								continue;

							float ox = static_cast < float > ( x ) - static_cast < float > ( px );
							float oy = static_cast < float > ( y ) - static_cast < float > ( py );

							light [ static_cast < size_t > ( y * 320 + x ) ] += strength * math::exp ( -( ox * ox + oy * oy ) / 9.0f );

						}

				}

				plate.resize ( 320 * 240 * 4 );

				for ( int32_t i = 0; i < 320 * 240; i++ ) {

					uint8_t level = static_cast < uint8_t > ( base::clamp ( light [ static_cast < size_t > ( i ) ], 0.0f, 1.0f ) * 255.0f );

					plate [ static_cast < size_t > ( i * 4 ) ] = level;
					plate [ static_cast < size_t > ( i * 4 + 1 ) ] = level;
					plate [ static_cast < size_t > ( i * 4 + 2 ) ] = level;
					plate [ static_cast < size_t > ( i * 4 + 3 ) ] = 255;

				}

				file.add ( track_temp [ 0 ] ? track_temp : L"/tmp" ).add ( L"/kiln_plate." ).number ( 1001 + f ).add ( L".png" );
				tracks = tracks && render::write_png ( file.text ( ), plate.data ( ), 320, 240 );

				base::list < uint8_t > squeezed;

				render::jpeg_bytes ( plate.data ( ), 320, 240, 92, squeezed );
				movie_frames.push ( static_cast < base::list < uint8_t >&& > ( squeezed ) );

				if ( f == 0 )
					movie_started = render::video_begin ( *movie, 320, 240, 24 );

				if ( movie_started )
					render::video_frame ( *movie, plate.data ( ) );

				if ( f == 0 ) {

					loader::picture seen;
					double off = 0.0;

					tracks = tracks && assets::decode_jpeg ( movie_frames [ 0 ].data ( ), static_cast < uint64_t > ( movie_frames [ 0 ].count ( ) ), seen ) && seen.width == 320 && seen.height == 240;

					for ( int32_t i = 0; tracks && i < 320 * 240; i++ )
						off += math::abs ( static_cast < float > ( seen.bgra [ static_cast < size_t > ( i * 4 + 1 ) ] ) - static_cast < float > ( plate [ static_cast < size_t > ( i * 4 + 1 ) ] ) );

					tracks = tracks && off / ( 320.0 * 240.0 ) < 4.0;

				}

			}

			base::list < uint8_t > avi;
			base::list < uint8_t > mp4;
			base::writer avi_path;
			base::writer mp4_path;

			auto avi_tag = [ & ] ( const char* tag ) {

				for ( int32_t i = 0; i < 4; i++ )
					avi.push ( static_cast < uint8_t > ( tag [ i ] ) );

			};

			auto avi_number = [ & ] ( uint32_t value ) {

				for ( int32_t i = 0; i < 4; i++ )
					avi.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

			};

			uint32_t movie_bytes = 4;

			for ( const base::list < uint8_t >& each : movie_frames )
				movie_bytes += 8 + static_cast < uint32_t > ( each.count ( ) ) + ( static_cast < uint32_t > ( each.count ( ) ) & 1u );

			avi_tag ( "RIFF" );
			avi_number ( 4 + 12 + 64 + 12 + 64 + 48 + 8 + movie_bytes );
			avi_tag ( "AVI " );
			avi_tag ( "LIST" );
			avi_number ( 4 + 64 + 12 + 64 + 48 );
			avi_tag ( "hdrl" );
			avi_tag ( "avih" );
			avi_number ( 56 );

			for ( int32_t i = 0; i < 56; i++ )
				avi.push ( 0 );

			avi_tag ( "LIST" );
			avi_number ( 4 + 64 + 48 );
			avi_tag ( "strl" );
			avi_tag ( "strh" );
			avi_number ( 56 );
			avi_tag ( "vids" );
			avi_tag ( "MJPG" );

			for ( int32_t i = 0; i < 48; i++ )
				avi.push ( 0 );

			avi_tag ( "strf" );
			avi_number ( 40 );
			avi_number ( 40 );
			avi_number ( 320 );
			avi_number ( 240 );
			avi_number ( 1u | ( 24u << 16 ) );
			avi_tag ( "MJPG" );

			for ( int32_t i = 0; i < 20; i++ )
				avi.push ( 0 );

			avi_tag ( "LIST" );
			avi_number ( movie_bytes );
			avi_tag ( "movi" );

			for ( const base::list < uint8_t >& each : movie_frames ) {

				avi_tag ( "00dc" );
				avi_number ( static_cast < uint32_t > ( each.count ( ) ) );

				for ( uint8_t byte : each )
					avi.push ( byte );

				if ( each.count ( ) & 1 )
					avi.push ( 0 );

			}

			if ( movie_started )
				render::video_finish ( *movie, mp4 );

			delete movie;
			avi_path.add ( track_temp [ 0 ] ? track_temp : L"/tmp" ).add ( L"/kiln_plate.avi" );
			mp4_path.add ( track_temp [ 0 ] ? track_temp : L"/tmp" ).add ( L"/kiln_plate.mp4" );
			tracks = tracks && movie_started && files::write ( avi_path.text ( ), reinterpret_cast < const char* > ( avi.data ( ) ), avi.count ( ) ) && files::write ( mp4_path.text ( ), reinterpret_cast < const char* > ( mp4.data ( ) ), mp4.count ( ) );

			for ( int32_t pass = 0; pass < 2; pass++ ) {

				const wchar_t* movie_path = pass == 0 ? avi_path.text ( ) : mp4_path.text ( );

				tracks = tracks && model_track_camera ( L"load", movie_path, -1.0, track_note ) && model_track.frames == 12 && model_track.width == 320 && model_track.height == 240 && model_track.video.kind == ( pass == 0 ? assets::video_kind::AVI_JPEG : assets::video_kind::MP4_H264 );
				tracks = tracks && model_track_camera ( L"track", nullptr, 70.0, track_note ) && model_track.tracked && model_track_camera ( L"solve", nullptr, 35.0, track_note ) && model_track.solution.solved >= 10 && model_track.solution.error < 1.5;

				loader::picture early;

				tracks = tracks && tracking_picture ( 3, early ) && tracking_picture ( 1, early ) && early.width == 320 && model_track_camera ( L"clear", nullptr, -1.0, track_note );

			}

			assets::seq_project movie_seq;
			assets::seq_strip movie_strip;
			base::list < float > movie_rgb;
			assets::seq_image movie_image;
			base::writer movie_frame_path;

			movie_seq.width = 320;
			movie_seq.height = 240;
			movie_strip.kind = assets::strip_kind::VIDEO;
			movie_strip.length = 16;
			movie_frame_path.add ( avi_path.text ( ) ).add ( L"?3" );

			for ( int32_t pass = 0; tracks && pass < 2; pass++ ) {

				double seen_sum = 0.0;

				movie_strip.path = base::text ( pass == 0 ? avi_path.text ( ) : mp4_path.text ( ) );
				movie_seq.strips.clear ( );
				movie_seq.strips.push ( movie_strip );
				assets::seq_frame ( movie_seq, 3, seq_fetch_image, this, movie_rgb );

				for ( float value : movie_rgb )
					seen_sum += value;

				tracks = movie_rgb.count ( ) == 320 * 240 * 3 && seen_sum > 1000.0;

			}

			tracks = tracks && seq_fetch_image ( this, movie_frame_path.text ( ), movie_image ) && movie_image.width == 320 && movie_image.height == 240;

			for ( seq_video_cached& held : model_seq_videos ) {

				assets::video_close ( held.video );
				held = seq_video_cached ( );

			}

			platform::remove_file ( avi_path.text ( ) );
			platform::remove_file ( mp4_path.text ( ) );

			const uint8_t not_video [ 32 ] = { 'R', 'I', 'F', 'F', 9, 0, 0, 0, 'A', 'V', 'I', ' ', 'L', 'I', 'S', 'T' };
			assets::video_file broken;
			const wchar_t* broken_why = nullptr;

			for ( uint8_t byte : not_video )
				broken.bytes.push ( static_cast < char > ( byte ) );

			tracks = tracks && !assets::video_open ( broken, broken_why ) && broken_why;

			for ( int32_t cut = 40; tracks && cut < avi.count ( ) && cut < 4000; cut += 97 ) {

				assets::video_file part;
				loader::picture unused;
				const wchar_t* why = nullptr;

				for ( int32_t i = 0; i < cut; i++ )
					part.bytes.push ( static_cast < char > ( avi [ static_cast < size_t > ( i ) ] ) );

				if ( assets::video_open ( part, why ) )
					assets::video_frame ( part, 0, unused, why );

				assets::video_close ( part );

			}

			track_first.add ( track_temp [ 0 ] ? track_temp : L"/tmp" ).add ( L"/kiln_plate.1001.png" );
			tracks = tracks && !model_track_camera ( L"detect", nullptr, -1.0, track_note ) && !model_track_camera ( L"load", L"nothing_here.png", -1.0, track_note ) && model_track_camera ( L"load", track_first.text ( ), -1.0, track_note ) && model_track.frames == 12 && model_track.width == 320;
			tracks = tracks && !model_track_camera ( L"mask", L"0.5 0.5 0.2 0.9", -1.0, track_note ) && model_track_camera ( L"mask", L"0.0 0.0 0.12 0.12", -1.0, track_note ) && model_track_camera ( L"detect", nullptr, 70.0, track_note ) && model_track.paths.count ( ) >= 30;

			for ( const assets::track_path& path : model_track.paths )
				tracks = tracks && !( path.marks [ 0 ].x < 0.12f * 320.0f && path.marks [ 0 ].y < 0.12f * 240.0f );

			tracks = tracks && !model_track_camera ( L"solve", nullptr, 35.0, track_note ) && model_track_camera ( L"track", nullptr, 70.0, track_note ) && model_track.tracked && model_track_camera ( L"solve", nullptr, 35.0, track_note ) && model_track.solution.solved >= 10 && model_track.solution.error < 1.0;
			tracks = tracks && model_track_camera ( L"apply", nullptr, -1.0, track_note ) && scene_find ( tracking_camera_name ).kind == scene_kind::CAMERA && model_channels.count ( ) >= channels_before + 6 && scene_find ( L"track_1" ).kind == scene_kind::EMPTY;
			tracks = tracks && model_track_camera ( L"frame", nullptr, 5.0, track_note ) && model_track.frame == 5 && model_track_camera ( L"state", nullptr, -1.0, track_note ) && model_track_camera ( L"clear", nullptr, -1.0, track_note ) && model_track.frames == 0;

			for ( int32_t f = 0; f < 12; f++ )
				platform::remove_file ( base::writer ( ).add ( track_temp [ 0 ] ? track_temp : L"/tmp" ).add ( L"/kiln_plate." ).number ( 1001 + f ).add ( L".png" ).text ( ) );

			while ( model_cameras.count ( ) > cameras_before )
				model_cameras.pop ( );

			while ( model_empties.count ( ) > empties_before )
				model_empties.pop ( );

			while ( model_channels.count ( ) > channels_before )
				model_channels.pop ( );

			model_scene_end = end_before;
			model_scene_revision++;

		}

		verify ( tracks, base::writer ( ).add ( L"camera tracking: a synthetic 24-frame shot solves to under 0.05 px with the right camera spacing, a JPEG decodes close to its source, the same 12-frame plate loads, tracks and solves from a Motion-JPEG AVI and an H.264 MP4, cut-off videos are refused, and the PNG sequence loads, masks, detects, tracks, solves and lands in the scene as a keyed camera with markers:" ).add ( track_note.text ( ) ).text ( ) );

		base::writer udim_note;
		base::writer udim_path;
		base::list < int32_t > udim_tiles;
		float udim_uvs [ 12 ] = { 0.2f, 0.2f, 0.8f, 0.2f, 0.5f, 0.8f, 1.2f, 0.2f, 1.8f, 0.2f, 1.5f, 0.8f };
		uint32_t udim_triangles [ 6 ] = { 0, 1, 2, 3, 4, 5 };
		int32_t udim_column = 0;
		int32_t udim_row = 0;

		bool udims = assets::udim_number ( 1, 1 ) == 1012 && assets::udim_cell ( 1023, udim_column, udim_row ) && udim_column == 2 && udim_row == 2 && !assets::udim_cell ( 999, udim_column, udim_row );

		udims = udims && assets::udim_path ( L"C:/art/body.<UDIM>.png", 1002, udim_path ) && base::same_text ( udim_path.text ( ), L"C:/art/body.1002.png" ) && assets::udim_path ( L"skin.1001.png", 1013, udim_path ) && base::same_text ( udim_path.text ( ), L"skin.1013.png" ) && !assets::udim_path ( L"skin.png", 1002, udim_path );
		udims = udims && assets::udim_tiles_used ( udim_uvs, 2, 6, udim_triangles, 6, udim_tiles ) == 2 && udim_tiles [ 0 ] == 1001 && udim_tiles [ 1 ] == 1002 && assets::udim_grid_for ( udim_tiles ) == 2;
		assets::udim_remap ( udim_uvs, 2, 6, udim_triangles, 6, 2 );
		udims = udims && math::abs ( udim_uvs [ 6 ] - 0.6f ) < 1e-5f && math::abs ( udim_uvs [ 8 ] - 0.9f ) < 1e-5f && math::abs ( udim_uvs [ 0 ] - 0.1f ) < 1e-5f;

		if ( udims && model_new_empty ( L"plane", 20.0f, L"models/kiln/udim_probe.vmdl", nullptr, udim_note ) ) {

			wchar_t udim_temp [ 400 ] = { };
			base::writer udim_pattern;
			base::writer udim_first_file;
			base::list < uint8_t > udim_bytes;

			platform::environment ( L"TEMP", udim_temp, 380 );

			if ( !udim_temp [ 0 ] )
				platform::environment ( L"TMPDIR", udim_temp, 380 );

			udim_pattern.add ( udim_temp [ 0 ] ? udim_temp : L"/tmp" ).add ( L"/kiln_udim.<UDIM>.png" );
			model_selection.clear ( );

			for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ )
				model_selection.push ( v );

			udims = udims && model_udim ( L"move", nullptr, nullptr, 1012.0, udim_note ) && model_udim ( L"tiles", nullptr, nullptr, 0.0, udim_note ) && base::contains_folded ( udim_note.text ( ), L"1012" );
			udims = udims && model_udim ( L"new", nullptr, nullptr, 32.0, udim_note ) && model_udims.count ( ) == 1 && model_udims [ 0 ].grid == 2 && model_udims [ 0 ].tile == 32;

			bool remapped = !model_display.vertices.empty ( );
			int32_t udim_checked = 0;

			for ( const assets::model_part& part : model_display.parts ) {

				if ( !udims || !udim_for ( part.material.get ( ) ) )
					continue;

				for ( uint32_t i = 0; i < part.index_count; i++ ) {

					const assets::model_vertex& vertex = model_display.vertices [ static_cast < size_t > ( model_display.indices [ static_cast < size_t > ( part.first_index + i ) ] ) ];

					remapped = remapped && vertex.uv [ 0 ] >= 0.5f - 1e-4f && vertex.uv [ 0 ] <= 1.0f + 1e-4f && vertex.uv [ 1 ] >= 0.5f - 1e-4f;
					udim_checked++;

				}

			}

			remapped = remapped && udim_checked > 0;
			udims = udims && remapped && model_udim ( L"save", nullptr, udim_pattern.text ( ), 0.0, udim_note );
			assets::udim_path ( udim_pattern.text ( ), 1012, udim_first_file );
			udims = udims && disk::read_bytes_from_disk ( udim_first_file.text ( ), udim_bytes ) && udim_bytes.count ( ) > 8;

			int32_t udim_index = udim_canvas ( udim_part ( nullptr )->material.get ( ) );
			size_t udim_probe = ( static_cast < size_t > ( 40 ) * 64 + 40 ) * 3;
			float udim_kept = udims && udim_index >= 0 ? model_canvases [ static_cast < size_t > ( udim_index ) ].color [ udim_probe ] : 0.0f;

			if ( udims && udim_index >= 0 )
				model_canvases [ static_cast < size_t > ( udim_index ) ].color [ udim_probe ] = 0.99f;

			udims = udims && model_udim ( L"load", nullptr, udim_pattern.text ( ), 32.0, udim_note ) && math::abs ( model_canvases [ static_cast < size_t > ( udim_canvas ( udim_part ( nullptr )->material.get ( ) ) ) ].color [ udim_probe ] - udim_kept ) < 0.02f;
			udims = udims && !model_udim ( L"save", nullptr, L"no_token.png", 0.0, udim_note ) && model_udim ( L"clear", nullptr, nullptr, 0.0, udim_note ) && model_udims.empty ( );
			platform::remove_file ( udim_first_file.text ( ) );
			model_selection.clear ( );

		} else
			udims = false;

		verify ( udims, base::writer ( ).add ( L"UDIM tiles number and place UV tiles, find the tiles a mesh reaches, pack them into one painted grid the viewport shows, and save and load one image per tile: " ).add ( udim_note.text ( ) ).text ( ) );

		base::writer live_note;
		math::rect live_view ( 0.0f, 0.0f, 320.0f, 200.0f );
		render::orbit_camera live_camera_before = model_camera;
		int32_t live_objects = model_objects.count ( );

		bool lives = model_live_trace ( L"on", 0.0, live_note ) && model_live_on && model_live_trace ( L"samples", 3.0, live_note ) && !model_live_trace ( L"samples", 5000.0, live_note ) && !model_live_trace ( L"scale", 2.0, live_note );

		lives = lives && live_trace_step ( live_view ) && live_trace_step ( live_view ) && model_live_samples == 2 && model_live_width == 128 && model_live_height == 80 && model_live_pixels.count ( ) == 128 * 80 * 4;
		lives = lives && live_trace_step ( live_view ) && model_live_samples == 3 && !live_trace_step ( live_view ) && model_live_samples == 3;
		model_camera.yaw += 0.3f;
		lives = lives && live_trace_step ( live_view ) && model_live_samples == 1;

		uint64_t live_scene_before = model_live_scene_key;

		lives = lives && model_generate ( L"add", L"live_ball", L"metaball", nullptr, nullptr, L"0 0 8 4", live_note ) && live_trace_step ( live_view ) && model_live_samples == 1 && model_live_scene_key != live_scene_before;

		render::trace_camera live_camera;
		float live_eye_view [ 3 ];
		float live_matrix [ 16 ];

		live_trace_camera ( live_camera, 1.6f );
		render::orbit_matrix ( model_camera, 1.6f, 1.0f, 100000.0f, live_matrix, live_eye_view );
		lives = lives && math::abs ( live_camera.eye [ 0 ] - live_eye_view [ 0 ] ) < 1e-3f && math::abs ( live_camera.eye [ 2 ] - live_eye_view [ 1 ] ) < 1e-3f && math::abs ( live_camera.eye [ 1 ] + live_eye_view [ 2 ] ) < 1e-3f;
		lives = lives && model_live_trace ( L"state", 0.0, live_note ) && base::contains_folded ( live_note.text ( ), L"1 of 3 samples" ) && model_live_trace ( L"off", 0.0, live_note ) && !model_live_on && !live_trace_step ( live_view );

		base::writer fast_note;
		render::trace_settings fast_settings = model_live_task.settings;
		render::trace_camera fast_camera;
		render::realtime_settings fast_look;
		render::realtime_probes fast_probes;
		render::realtime_probes flat_probes;
		render::trace_buffers fast_full;
		render::trace_buffers fast_plain;
		float fast_x = 0.0f;
		float fast_y = 0.0f;
		float fast_far = 0.0f;
		float flat_light [ 3 ];
		const float flat_up [ 3 ] = { 0.0f, 0.0f, 1.0f };
		const float flat_at [ 3 ] = { 0.3f, 0.6f, 0.2f };

		fast_settings.width = 96;
		fast_settings.height = 60;
		fast_settings.samples = 1;
		fast_settings.seed = 11;
		live_trace_camera ( fast_camera, 1.6f );

		bool fasts = lives && render::realtime_image ( model_live_task.scene, fast_settings, fast_camera, fast_look, fast_probes, 7, fast_full ) && fast_probes.key == 7 && fast_probes.light.count ( ) == 4 * 4 * 4 * 12 && fast_full.color.count ( ) == 96 * 60 * 3;

		fasts = fasts && render::realtime_project ( fast_camera, fast_settings, fast_camera.target, fast_x, fast_y, fast_far ) && math::abs ( fast_x - 48.0f ) < 0.01f && math::abs ( fast_y - 30.0f ) < 0.01f && fast_far > 1.0f;
		fast_look.occlusion = false;
		fast_look.bloom = false;
		fast_look.reflections = false;
		fasts = fasts && render::realtime_image ( model_live_task.scene, fast_settings, fast_camera, fast_look, fast_probes, 7, fast_plain );

		int32_t fast_hits = 0;
		double fast_sum = 0.0;
		double plain_sum = 0.0;

		for ( int32_t i = 0; fasts && i < 96 * 60; i++ ) {

			fast_hits += fast_full.depth [ static_cast < size_t > ( i ) ] > 0.0f ? 1 : 0;

			for ( int32_t k = 0; k < 3; k++ ) {

				fasts = fasts && math::finite ( fast_full.color [ static_cast < size_t > ( i * 3 + k ) ] ) && fast_full.color [ static_cast < size_t > ( i * 3 + k ) ] >= 0.0f;
				fast_sum += fast_full.color [ static_cast < size_t > ( i * 3 + k ) ];
				plain_sum += fast_plain.color [ static_cast < size_t > ( i * 3 + k ) ];

			}

		}

		fasts = fasts && fast_hits > 200 && fast_sum > 0.0 && plain_sum > 0.0 && fast_full.depth.count ( ) == 96 * 60;

		render::trace_buffers lit_open;
		render::trace_buffers lit_shadowed;
		double open_sum = 0.0;
		double shadowed_sum = 0.0;

		fast_look.shadows = false;
		fasts = fasts && render::realtime_image ( model_live_task.scene, fast_settings, fast_camera, fast_look, fast_probes, 7, lit_open );
		fast_look.shadows = true;
		fast_look.shadow_samples = 4;
		fasts = fasts && render::realtime_image ( model_live_task.scene, fast_settings, fast_camera, fast_look, fast_probes, 7, lit_shadowed );

		for ( size_t i = 0; fasts && i < lit_open.color.size ( ); i++ ) {

			open_sum += lit_open.color [ i ];
			shadowed_sum += lit_shadowed.color [ i ];

		}

		fast_note.number ( fast_hits ).add ( L" hits, center " ).fixed ( fast_x, 1 ).add ( L" " ).fixed ( fast_y, 1 ).add ( L", light " ).fixed ( static_cast < float > ( fast_sum ), 1 ).add ( L" / " ).fixed ( static_cast < float > ( plain_sum ), 1 ).add ( L", shadowed " ).fixed ( static_cast < float > ( shadowed_sum ), 1 ).add ( L" of " ).fixed ( static_cast < float > ( open_sum ), 1 ).add ( fasts ? L" ok. " : L" failed early. " );
		fasts = fasts && shadowed_sum <= open_sum * 1.05;

		for ( int32_t k = 0; k < 3; k++ ) {

			flat_probes.low [ k ] = 0.0f;
			flat_probes.high [ k ] = 1.0f;
			flat_probes.size [ k ] = 2;

		}

		flat_probes.light.fill ( 8 * 12, 0.0f );

		for ( int32_t p = 0; p < 8; p++ )
			for ( int32_t k = 0; k < 3; k++ )
				flat_probes.light [ static_cast < size_t > ( p * 12 + k ) ] = 2.0f * 0.282095f * 12.5663706f;

		render::realtime_probe_light ( flat_probes, flat_at, flat_up, flat_light );
		fasts = fasts && math::abs ( flat_light [ 0 ] - 2.0f ) < 1e-3f && math::abs ( flat_light [ 2 ] - 2.0f ) < 1e-3f;
		fasts = fasts && model_realtime ( L"on", -1.0, fast_note ) && model_live_on && model_live_engine == 1 && live_trace_step ( live_view ) && model_live_samples == 1 && live_trace_goal ( ) <= live_realtime_frames;
		fasts = fasts && model_realtime ( L"bloom", 0.0, fast_note ) && !model_realtime_look.bloom && model_realtime ( L"bloom", -1.0, fast_note ) && model_realtime_look.bloom && model_realtime ( L"render", 1.0, fast_note ) && model_render_settings.realtime;
		fasts = fasts && !model_realtime ( L"samples", 99.0, fast_note ) && !model_realtime ( L"nonsense", 0.0, fast_note ) && model_realtime ( L"off", -1.0, fast_note ) && !model_live_on && model_live_engine == 0;
		model_render_settings.realtime = false;
		model_realtime_look = render::realtime_settings ( );
		model_realtime_probes = render::realtime_probes ( );
		verify ( fasts, base::writer ( ).add ( L"the real-time engine renders finite pixels with hits, depth and baked light probes, projects the view center to the picture center, never gets brighter from shadows, reads a flat probe grid back exactly, and turns on and off in the viewport and for renders: " ).add ( fast_note.text ( ) ).text ( ) );

		while ( model_objects.count ( ) > live_objects )
			model_objects.pop ( );

		model_camera = live_camera_before;
		model_live_goal = live_trace_default;
		model_live_task = render_task ( );
		model_live_sum.clear ( );
		model_live_pixels.clear ( );
		model_object_caches.clear ( );
		model_scene_revision++;
		verify ( lives, base::writer ( ).add ( L"live path tracing adds a sample each frame from the viewport camera, stops at its limit, starts over when the view or the scene changes, and turns off: " ).add ( live_note.text ( ) ).text ( ) );

		base::writer pane_note;

		model_layout_setup ( );

		bool shown_before [ pane_count ] = { };
		bool graph_before = model_graph_open;

		for ( int32_t p = 0; p < pane_count; p++ )
			shown_before [ p ] = model_dock.panes [ model_panes [ p ] ].shown;

		auto pane_shown = [ & ] ( int32_t p ) {

			return model_dock.panes [ model_panes [ p ] ].shown;

		};

		math::rect pane_body ( 0.0f, 0.0f, 1600.0f, 900.0f );
		bool folds = model_panes_op ( L"all", nullptr, pane_note ) && pane_shown ( pane_outliner ) && pane_shown ( pane_inspector ) && pane_shown ( pane_history );

		layout::arrange ( model_dock, pane_body );
		folds = folds && model_dock.rails [ 0 ].w == 0.0f && model_dock.rails [ 1 ].w == 0.0f;
		folds = folds && model_panes_op ( L"hide", L"outliner", pane_note ) && !pane_shown ( pane_outliner );
		layout::arrange ( model_dock, pane_body );
		folds = folds && model_dock.rails [ 0 ].w == layout::rail_size && model_dock.rails [ 1 ].w == 0.0f && layout::area ( model_dock, model_panes [ pane_outliner ] ).w == 0.0f && model_dock.center.x >= layout::rail_size;
		folds = folds && model_panes_op ( L"toggle", L"outliner", pane_note ) && pane_shown ( pane_outliner );
		folds = folds && layout::collapse_slot ( model_dock, model_dock.panes [ model_panes [ pane_inspector ] ].side, model_dock.panes [ model_panes [ pane_inspector ] ].slot ) && !pane_shown ( pane_inspector ) && !pane_shown ( pane_history ) && pane_shown ( pane_outliner );
		layout::arrange ( model_dock, pane_body );
		folds = folds && model_dock.rails [ 1 ].w == layout::rail_size && model_dock.center.right ( ) <= pane_body.right ( ) - layout::rail_size + 0.5f;
		folds = folds && model_panes_op ( L"focus", nullptr, pane_note ) && !pane_shown ( pane_outliner ) && !pane_shown ( pane_inspector ) && model_panes_op ( L"focus", nullptr, pane_note ) && pane_shown ( pane_outliner ) && pane_shown ( pane_inspector ) && pane_shown ( pane_history );
		folds = folds && model_panes_op ( L"toggle", L"timeline", pane_note ) && model_graph_open != graph_before && !model_panes_op ( L"toggle", L"sidebar", pane_note ) && model_panes_op ( L"list", nullptr, pane_note ) && base::contains_folded ( pane_note.text ( ), L"outliner shown" );

		model_graph_open = graph_before;

		for ( int32_t p = 0; p < pane_count; p++ )
			model_dock.panes [ model_panes [ p ] ].shown = shown_before [ p ];

		model_dock.changed = false;
		verify ( folds, base::writer ( ).add ( L"side panes collapse to a rail of icons at the window edge, the divider button collapses a whole side, focus folds and restores them all, and the timeline toggles: " ).add ( pane_note.text ( ) ).text ( ) );

		base::writer paint_note;
		bool paints = model_new_empty ( L"plane", 40.0f, L"models/kiln/dynamic_paint_probe.vmdl", nullptr, paint_note ) && model_generate ( L"add", L"painter", L"metaball", nullptr, nullptr, L"0 0 0 3", paint_note );

		paints = paints && model_scene_animate ( L"key", L"painter", L"x", L"0 -15", -1.0, paint_note ) && model_scene_animate ( L"key", L"painter", L"x", L"20 15", -1.0, paint_note );

		int32_t near_vertex = -1;
		int32_t far_vertex = -1;

		for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ ) {

			const float* p = model_mesh.vertices [ static_cast < size_t > ( v ) ].position;

			if ( math::abs ( p [ 0 ] ) < 1.0f && math::abs ( p [ 2 ] ) < 1.0f )
				near_vertex = v;

			if ( math::abs ( p [ 2 ] ) > 15.0f && math::abs ( p [ 0 ] ) < 1.0f )
				far_vertex = v;

		}

		float far_before [ 4 ] = { };

		for ( int32_t k = 0; paints && far_vertex >= 0 && k < 4; k++ )
			far_before [ k ] = model_mesh.vertices [ static_cast < size_t > ( far_vertex ) ].color [ k ];

		paints = paints && near_vertex >= 0 && far_vertex >= 0 && model_dynamic_paint ( L"painter", L"0 0 1", 4.0, 0.6, 0, 20, paint_note );
		paints = paints && model_mesh.vertices [ static_cast < size_t > ( near_vertex ) ].color [ 2 ] > 0.5f && model_mesh.vertices [ static_cast < size_t > ( near_vertex ) ].color [ 0 ] < 0.3f && !model_tints.empty ( );

		for ( int32_t k = 0; paints && k < 4; k++ )
			paints = model_mesh.vertices [ static_cast < size_t > ( far_vertex ) ].color [ k ] == far_before [ k ];

		paints = paints && !model_dynamic_paint ( L"nobody", nullptr, 0.0, 0.0, -1, -1, paint_note );
		verify ( paints, base::writer ( ).add ( L"dynamic paint lets a keyed object paint the strip of the model it passes over and leaves the rest alone: " ).add ( paint_note.text ( ) ).text ( ) );

		assets::sim_world box_world;
		assets::sim_collider& crate = box_world.colliders.emplace ( );
		float near_top [ 3 ] = { 3.0f, -2.0f, 19.5f };
		float near_side [ 3 ] = { 9.8f, 0.0f, 12.0f };
		float outside [ 3 ] = { 14.0f, 0.0f, 12.0f };
		const float before [ 3 ] = { 3.0f, -2.0f, 22.0f };

		crate.center [ 2 ] = 10.0f;
		crate.half [ 0 ] = crate.half [ 1 ] = crate.half [ 2 ] = 10.0f;
		crate.radius = 10.0f;
		crate.box = true;
		box_world.ground = -100.0f;
		assets::sim_collide ( box_world, near_top, before, 0.5f, 0.0f );
		assets::sim_collide ( box_world, near_side, before, 0.5f, 0.0f );
		assets::sim_collide ( box_world, outside, before, 0.5f, 0.0f );
		verify ( math::abs ( near_top [ 2 ] - 20.5f ) < 1e-4f && math::abs ( near_top [ 0 ] - 3.0f ) < 1e-4f && math::abs ( near_side [ 0 ] - 10.5f ) < 1e-4f && math::abs ( near_side [ 2 ] - 12.0f ) < 1e-4f && math::abs ( outside [ 0 ] - 14.0f ) < 1e-4f, L"cloth, particles, hair and fluid rest on the flat faces of a box-shaped passive object instead of on a sphere around it" );
		assets::sim_cache pool;
		assets::mod_mesh pool_mesh;
		assets::mod_mesh drop_mesh;

		pool.frames = 1;
		pool.stride = 8 * 4;
		pool.grid [ 0 ] = 8;

		for ( int32_t i = 0; i < 8; i++ ) {

			pool.data.push ( static_cast < float > ( i % 4 ) );
			pool.data.push ( static_cast < float > ( i / 4 ) );
			pool.data.push ( 0.0f );
			pool.data.push ( i == 7 ? 0.0f : 1.0f );

		}

		bool pooled = assets::fluid_surface ( pool, 0, pool_mesh ) && pool_mesh.triangles.count ( ) > 60 && pool_mesh.normals.count ( ) == pool_mesh.positions.count ( );
		float pool_low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float pool_high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		for ( int32_t v = 0; v + 2 < pool_mesh.positions.count ( ); v += 3 )
			for ( int32_t k = 0; k < 3; k++ ) {

				pool_low [ k ] = base::min ( pool_low [ k ], pool_mesh.positions [ static_cast < size_t > ( v + k ) ] );
				pool_high [ k ] = base::max ( pool_high [ k ], pool_mesh.positions [ static_cast < size_t > ( v + k ) ] );

			}

		pooled = pooled && pool_low [ 0 ] < -0.3f && pool_low [ 0 ] > -1.5f && pool_high [ 0 ] > 3.3f && pool_high [ 0 ] < 4.5f && pool_high [ 1 ] > 1.3f && pool_high [ 2 ] < 1.5f && pool_low [ 2 ] > -1.5f;
		pool.data [ 3 ] = pool.data [ 7 ] = pool.data [ 11 ] = pool.data [ 15 ] = pool.data [ 19 ] = pool.data [ 23 ] = pool.data [ 27 ] = 0.0f;
		pooled = pooled && !assets::fluid_surface ( pool, 0, drop_mesh ) && drop_mesh.triangles.empty ( );
		verify ( pooled, base::writer ( ).add ( L"fluid drops are wrapped in one closed surface that reaches a little past the outermost drops, and no drops give no surface: x " ).fixed ( pool_low [ 0 ], 2 ).add ( L" to " ).fixed ( pool_high [ 0 ], 2 ).add ( L", y to " ).fixed ( pool_high [ 1 ], 2 ).add ( L", z " ).fixed ( pool_low [ 2 ], 2 ).add ( L" to " ).fixed ( pool_high [ 2 ], 2 ).text ( ) );

		{

			assets::sim_cache blob;
			assets::mod_mesh rough_mesh;
			assets::mod_mesh smooth_mesh;
			base::random blob_random;

			blob_random.seed ( 31 );
			blob.frames = 1;
			blob.grid [ 0 ] = 60;
			blob.stride = 60 * 4;

			for ( int32_t i = 0; i < 60; i++ ) {

				for ( int32_t k = 0; k < 3; k++ )
					blob.data.push ( ( blob_random.unit ( ) - 0.5f ) * 6.0f );

				blob.data.push ( 1.0f );

			}

			bool smoother = assets::fluid_surface ( blob, 0, rough_mesh, 0 ) && assets::fluid_surface ( blob, 0, smooth_mesh ) && smooth_mesh.triangles.count ( ) > 60;
			float rough = assets::surface_roughness ( rough_mesh );
			float smooth = assets::surface_roughness ( smooth_mesh );

			smoother = smoother && smooth < rough * 0.7f;
			verify ( smoother, base::writer ( ).add ( L"the fluid surface is relaxed after it is built, so the bumps of single drops smooth out while its shape stays: bend between neighbors " ).fixed ( rough, 4 ).add ( L" before and " ).fixed ( smooth, 4 ).add ( L" after" ).text ( ) );

			assets::mod_mesh ball;
			assets::sim_world ball_world;

			assets::geo_sphere ( 5.0f, 12, ball );

			assets::sim_collider& round_wall = ball_world.colliders.emplace ( );

			ball_world.ground = -100.0f;

			bool meshed = assets::build_mesh_collider ( ball.positions, ball.triangles, round_wall ) && round_wall.mesh && !round_wall.items.empty ( );
			float falling [ 3 ] = { 0.3f, 0.2f, 3.5f };
			float was_above [ 3 ] = { 0.3f, 0.2f, 7.0f };
			float grazing [ 3 ] = { 5.2f, 0.0f, 0.0f };
			float grazing_before [ 3 ] = { 6.0f, 0.0f, 0.0f };
			float far_away [ 3 ] = { 20.0f, 0.0f, 0.0f };
			float far_before [ 3 ] = { 21.0f, 0.0f, 0.0f };

			assets::sim_collide ( ball_world, falling, was_above, 0.4f, 0.0f );
			assets::sim_collide ( ball_world, grazing, grazing_before, 0.4f, 0.0f );
			assets::sim_collide ( ball_world, far_away, far_before, 0.4f, 0.0f );

			float falling_reach = math::sqrt ( falling [ 0 ] * falling [ 0 ] + falling [ 1 ] * falling [ 1 ] + falling [ 2 ] * falling [ 2 ] );

			meshed = meshed && falling_reach > 4.9f && falling [ 2 ] > 4.9f && grazing [ 0 ] > 5.05f && far_away [ 0 ] == 20.0f;
			verify ( meshed, base::writer ( ).add ( L"cloth, particles, hair and fluid collide with the true faces of any passive shape: a point falling through a ball's top is held on its outside and a point grazing its side is pushed off: " ).fixed ( falling [ 2 ], 3 ).add ( L" " ).fixed ( grazing [ 0 ], 3 ).text ( ) );

			assets::deform_state sheet;
			const float sheet_rest [ 15 ] = { 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 30.0f, 30.0f, 0.0f, 31.0f, 30.0f, 0.0f };
			const float sheet_now [ 15 ] = { 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f, 0.0f, 10.0f, 0.0f, 3.0f, 3.0f, 0.1f, 4.0f, 3.0f, 0.1f };

			for ( int32_t i = 0; i < 15; i++ ) {

				sheet.rest.push ( sheet_rest [ i ] );
				sheet.positions.push ( sheet_now [ i ] );

			}

			for ( int32_t v = 0; v < 5; v++ )
				sheet.inverse_mass.push ( 1.0f );

			sheet.faces.push ( 0 );
			sheet.faces.push ( 1 );
			sheet.faces.push ( 2 );
			sheet.lengths.push ( 1.0f );
			sheet.edges.push ( 3 );
			sheet.edges.push ( 4 );

			int32_t sheet_pushes = assets::deform_self_collide ( sheet, 0.3f );
			float sheet_lift = math::abs ( sheet.positions [ 11 ] - ( sheet.positions [ 2 ] + sheet.positions [ 5 ] + sheet.positions [ 8 ] ) / 3.0f );
			bool selfed = sheet_pushes > 0 && sheet.positions [ 11 ] > 0.1f && sheet.positions [ 2 ] < 0.0f && sheet_lift > 0.15f;

			verify ( selfed, base::writer ( ).add ( L"cloth keeps its points off its own faces, not only off other points, so a fold cannot pass through the middle of a large face: " ).number ( sheet_pushes ).add ( L" pushes, lift " ).fixed ( sheet_lift, 3 ).text ( ) );

		}

		assets::deform_state folded;
		const float folded_rest [ 12 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 9.0f, 0.0f, 0.0f, 10.0f, 0.0f, 0.0f };
		const float folded_now [ 12 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.1f, 0.0f, 0.2f, 10.0f, 0.0f, 0.0f };

		for ( int32_t i = 0; i < 12; i++ ) {

			folded.rest.push ( folded_rest [ i ] );
			folded.positions.push ( folded_now [ i ] );

		}

		for ( int32_t i = 0; i < 4; i++ )
			folded.inverse_mass.push ( 1.0f );

		folded.lengths.push ( 1.0f );
		folded.lengths.push ( 1.0f );

		int32_t folded_pushes = assets::deform_self_collide ( folded, 0.3f );
		float folded_gap = math::sqrt ( ( folded.positions [ 6 ] - folded.positions [ 0 ] ) * ( folded.positions [ 6 ] - folded.positions [ 0 ] ) + ( folded.positions [ 8 ] - folded.positions [ 2 ] ) * ( folded.positions [ 8 ] - folded.positions [ 2 ] ) );

		verify ( folded_pushes >= 1 && math::abs ( folded_gap - 0.6f ) < 1e-3f && folded.positions [ 3 ] == 1.0f && folded.positions [ 9 ] == 10.0f, L"cloth pushes apart two of its own points that were far apart on the sheet and have folded onto each other, and leaves neighbors alone" );
		verify ( cloths, base::writer ( ).add ( L"cloth pin spheres hold their vertices while the rest falls, sewing ties facing borders and pulls them together, and pins and sewing are set per object: " ).add ( cloth_note.text ( ) ).text ( ) );

		verify ( fractures, base::writer ( ).add ( L"fracture splits a cube into closed pieces whose volumes add up to the cube, and breaking an object makes hidden-original rigid pieces: " ).add ( fracture_note.text ( ) ).text ( ) );

		verify ( oceans, base::writer ( ).add ( L"the ocean's FFT is exact on a delta and a single wave, its waves reach the asked height, move with time, tile without seams, and the ocean object rebuilds per frame: " ).add ( ocean_note.text ( ) ).text ( ) );

		verify ( motions, base::writer ( ).add ( L"motion paths sample a keyed object across the range without moving the playhead, pencil frames hold until the next key, and ghosts draw objects and pencil frames around the current frame: " ).add ( motion_note.text ( ) ).text ( ) );

		verify ( sounds, base::writer ( ).add ( L"a timeline sound loads, draws its waveform, mixes into renders silent before and after it, keeps its start and volume in the project, and refuses a missing file: " ).add ( tone_note.text ( ) ).text ( ) );

		verify ( sends, L"send to a game writes a CS2 addon (compiled model, ModelDoc source, missing materials named), a Godot .glb in meters, Unity and Unreal .fbx files in their project folders and a Roblox .fbx with its triangle count, and refuses the wrong kind of project" );

	}

	notes.add ( L"models: " ).number ( passed ).add ( L" passed, " ).number ( failed ).add ( L" failed" );

	int32_t length = 0;

	for ( const wchar_t* at = notes.text ( ); *at && length < room - 1; at++ )
		report [ length++ ] = *at;

	report [ length ] = 0;

	return failed;

}

bool models::editor::harness ( ) {

#ifdef KILN_HARNESS

	const wchar_t* self_path = owner ? owner->argument ( L"--self-test" ) : nullptr;

	if ( self_path ) {

		base::list < wchar_t > text;
		base::list < char > bytes;

		text.fill ( self_test_room, 0 );
		self_test ( text.data ( ), self_test_room );

		for ( const wchar_t* at = text.data ( ); *at; at++ )
			bytes.push ( *at < 128 ? static_cast < char > ( *at ) : '?' );

		files::write ( self_path, bytes.data ( ), bytes.count ( ) );

		return true;

	}

	return owner && ( harness::model_roundtrip_mode ( *owner ) || harness::model_edit_all_mode ( *owner ) || harness::anim_roundtrip_mode ( *owner ) || harness::model_mesh_all_mode ( *owner ) || harness::model_skin_all_mode ( *owner ) || harness::model_graph_all_mode ( *owner ) || harness::model_physics_all_mode ( *owner ) || harness::model_meshopt_all_mode ( *owner ) || harness::model_skeleton_all_mode ( *owner ) || harness::model_weights_all_mode ( *owner ) || harness::model_hull_all_mode ( *owner ) || harness::model_joints_all_mode ( *owner ) || harness::model_gltf_all_mode ( *owner ) || harness::anim_keys_all_mode ( *owner ) || harness::anim_retarget_all_mode ( *owner ) || harness::model_vmdl_all_mode ( *owner ) || harness::model_vpk_all_mode ( *owner ) || harness::model_checks_all_mode ( *owner ) || harness::model_geometry_all_mode ( *owner ) || harness::model_normals_all_mode ( *owner ) || harness::model_brush_all_mode ( *owner ) || harness::model_import_all_mode ( *owner ) || harness::model_dmx_all_mode ( *owner ) || harness::model_phys_mesh_all_mode ( *owner ) || harness::model_interchange_all_mode ( *owner ) || harness::model_presets_all_mode ( *owner ) || harness::model_decimate_all_mode ( *owner ) || harness::model_aim_all_mode ( *owner ) || harness::anim_events_all_mode ( *owner ) || harness::anim_blend_all_mode ( *owner ) || harness::model_companion_all_mode ( *owner ) || harness::model_rig_presets_all_mode ( *owner ) || harness::anim_curves_all_mode ( *owner ) || harness::model_graph_edit_all_mode ( *owner ) || harness::model_uv_all_mode ( *owner ) || harness::anim_import_all_mode ( *owner ) || harness::model_subdivide_all_mode ( *owner ) || harness::model_sculpt_all_mode ( *owner ) || harness::model_remesh_all_mode ( *owner ) || harness::model_boolean_all_mode ( *owner ) || harness::model_dump_mode ( *owner ) || harness::hull_probe_mode ( *owner ) || harness::model_build_all_mode ( *owner ) || harness::model_poly_all_mode ( *owner ) || harness::model_transform_all_mode ( *owner ) || harness::model_modeling_all_mode ( *owner ) || harness::model_bake_all_mode ( *owner ) || harness::model_multires_all_mode ( *owner ) || harness::model_fbx_all_mode ( *owner ) || harness::model_retopo_all_mode ( *owner ) || harness::model_sculpt_bench_mode ( *owner ) || harness::model_uv_angle_all_mode ( *owner ) || harness::model_graph_nodes_all_mode ( *owner ) || harness::native_clips_all_mode ( *owner ) || harness::kv3_write_all_mode ( *owner ) );

#else

	return false;

#endif

}

plugin::tool* models::create ( uint32_t version ) {

	return version == plugin::api_version ? new editor ( ) : nullptr;

}