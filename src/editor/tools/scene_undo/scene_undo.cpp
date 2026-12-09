#include "editor/tools/scene_undo/scene_undo.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::editor::model_scene_live ( scene_view& out ) {

	out.objects = &model_objects;
	out.lights = &model_lights;
	out.cameras = &model_cameras;
	out.empties = &model_empties;
	out.materials = &model_pbr;
	out.strokes = &model_strokes;
	out.channels = &model_channels;
	out.constraints = &model_constraints;
	out.strips = &model_strips;
	out.markers = &model_markers;
	out.poses = &model_poses;
	out.bone_constraints = &model_bone_constraints;
	out.compositor = &model_compositor;
	out.compositor_ready = model_compositor_ready;
	out.cursor = model_cursor_point;
	out.model_modifiers = &model_modifiers;

}

void models::editor::model_scene_capture ( scene_state& out ) {

	out.objects = model_objects;
	out.lights = model_lights;
	out.cameras = model_cameras;
	out.empties = model_empties;
	out.materials = model_pbr;
	out.strokes = model_strokes;
	out.channels = model_channels;
	out.constraints = model_constraints;
	out.strips = model_strips;
	out.markers = model_markers;
	out.poses = model_poses;
	out.bone_constraints = model_bone_constraints;
	out.compositor = model_compositor;
	out.compositor_ready = model_compositor_ready;
	out.model_modifiers = model_modifiers;

	for ( int32_t k = 0; k < 3; k++ )
		out.cursor [ k ] = model_cursor_point [ k ];

}

void models::editor::model_scene_restore ( const scene_state& state ) {

	model_objects = state.objects;
	model_lights = state.lights;
	model_cameras = state.cameras;
	model_empties = state.empties;
	model_pbr = state.materials;
	model_strokes = state.strokes;
	model_channels = state.channels;
	model_constraints = state.constraints;
	model_strips = state.strips;
	model_markers = state.markers;
	model_poses = state.poses;
	model_bone_constraints = state.bone_constraints;
	model_compositor = state.compositor;
	model_compositor_ready = state.compositor_ready;
	model_modifiers = state.model_modifiers;
	model_modifiers_revision++;

	for ( int32_t k = 0; k < 3; k++ )
		model_cursor_point [ k ] = state.cursor [ k ];

	model_object_caches.clear ( );
	model_scene_pick = scene_ref ( );
	model_node_pick = -1;
	model_node_fields_for = -1;

	if ( model_shader_material >= model_pbr.count ( ) ) {

		model_shader_material = -1;
		model_node_target = 0;

	}

	model_scene_revision++;
	model_key_revision++;
	model_constraint_revision++;
	update_bone_constraints ( );
	redraw ( 2 );

}

void models::editor::model_scene_resync ( ) {

	scene_view live;

	model_scene_capture ( model_scene_ref );
	model_scene_live ( live );
	model_scene_ref_hash = hash_scene_view ( live );
	model_canvas_ref.clear ( );

	for ( const assets::paint_canvas& canvas : model_canvases )
		model_canvas_ref.push ( canvas.color );

	model_canvas_ref_revision = model_canvas_revision;
	model_scene_seen_at = model_steps.at;
	model_scene_seen_count = model_steps.steps.count ( );
	model_scene_ref_ready = true;

}

bool models::editor::model_scene_watch ( const wchar_t* label ) {

	model_scene_watched = clock;

	if ( !model_scene_ref_ready ) {

		model_scene_resync ( );

		return false;

	}

	if ( model_steps.at != model_scene_seen_at || model_steps.steps.count ( ) != model_scene_seen_count ) {

		model_scene_redo.clear ( );
		model_scene_seen_at = model_steps.at;
		model_scene_seen_count = model_steps.steps.count ( );

	}

	scene_view live;
	scene_step step;

	model_scene_live ( live );

	uint64_t now = hash_scene_view ( live );

	if ( now != model_scene_ref_hash ) {

		step.has_state = true;
		step.before = static_cast < scene_state&& > ( model_scene_ref );
		model_scene_capture ( step.after );
		model_scene_ref = step.after;
		model_scene_ref_hash = now;

	}

	if ( model_canvas_revision != model_canvas_ref_revision ) {

		bool same = model_canvas_ref.count ( ) == model_canvases.count ( );

		for ( int32_t c = 0; same && c < model_canvases.count ( ); c++ )
			same = model_canvas_ref [ static_cast < size_t > ( c ) ].count ( ) == model_canvases [ static_cast < size_t > ( c ) ].color.count ( );

		for ( int32_t c = 0; same && c < model_canvases.count ( ); c++ ) {

			canvas_patch patch;

			diff_canvas ( c, model_canvas_ref [ static_cast < size_t > ( c ) ], model_canvases [ static_cast < size_t > ( c ) ].color, patch );

			if ( !patch.texels.empty ( ) )
				step.patches.push ( static_cast < canvas_patch&& > ( patch ) );

		}

		model_canvas_ref.clear ( );

		for ( const assets::paint_canvas& canvas : model_canvases )
			model_canvas_ref.push ( canvas.color );

		model_canvas_ref_revision = model_canvas_revision;

	}

	if ( !step.has_state && step.patches.empty ( ) )
		return false;

	const wchar_t* text = label && *label ? label : model_save_note.get ( ) && *model_save_note.get ( ) ? model_save_note.get ( ) : L"Scene change";
	wchar_t cut [ scene_label_room ] = { };
	int32_t n = 0;

	while ( text [ n ] && n < scene_label_room - 1 ) {

		cut [ n ] = text [ n ];
		n++;

	}

	step.label = base::text ( cut );
	step.model_at = model_steps.at;
	model_scene_undo.push ( static_cast < scene_step&& > ( step ) );
	model_scene_redo.clear ( );

	if ( model_scene_undo.count ( ) > scene_step_limit )
		model_scene_undo.remove_at ( 0 );

	return true;

}

bool models::editor::model_undo_any ( ) {

	model_scene_watch ( nullptr );

	if ( !model_scene_undo.empty ( ) && model_scene_undo [ static_cast < size_t > ( model_scene_undo.count ( ) - 1 ) ].model_at == model_steps.at ) {

		scene_step step = static_cast < scene_step&& > ( model_scene_undo [ static_cast < size_t > ( model_scene_undo.count ( ) - 1 ) ] );

		model_scene_undo.pop ( );

		if ( step.has_state )
			model_scene_restore ( step.before );

		for ( const canvas_patch& patch : step.patches ) {

			if ( patch.canvas < 0 || patch.canvas >= model_canvases.count ( ) )
				continue;

			assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( patch.canvas ) ];

			for ( int32_t i = 0; i < patch.texels.count ( ); i++ )
				for ( int32_t k = 0; k < 3; k++ )
					if ( static_cast < size_t > ( patch.texels [ static_cast < size_t > ( i ) ] ) * 3 + 2 < canvas.color.size ( ) )
						canvas.color [ static_cast < size_t > ( patch.texels [ static_cast < size_t > ( i ) ] ) * 3 + static_cast < size_t > ( k ) ] = patch.before [ static_cast < size_t > ( i * 3 + k ) ];

			model_show_canvas ( canvas );

		}

		model_save_note = base::text ( base::writer ( ).add ( L"Undid: " ).add ( step.label.get ( ) ).text ( ) );
		model_scene_redo.push ( static_cast < scene_step&& > ( step ) );
		model_scene_resync ( );

		return true;

	}

	bool undone = model_undo ( );

	model_scene_resync ( );

	return undone;

}

bool models::editor::model_redo_any ( ) {

	model_scene_watch ( nullptr );

	if ( !model_scene_redo.empty ( ) && model_scene_redo [ static_cast < size_t > ( model_scene_redo.count ( ) - 1 ) ].model_at == model_steps.at ) {

		scene_step step = static_cast < scene_step&& > ( model_scene_redo [ static_cast < size_t > ( model_scene_redo.count ( ) - 1 ) ] );

		model_scene_redo.pop ( );

		if ( step.has_state )
			model_scene_restore ( step.after );

		for ( const canvas_patch& patch : step.patches ) {

			if ( patch.canvas < 0 || patch.canvas >= model_canvases.count ( ) )
				continue;

			assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( patch.canvas ) ];

			for ( int32_t i = 0; i < patch.texels.count ( ); i++ )
				for ( int32_t k = 0; k < 3; k++ )
					if ( static_cast < size_t > ( patch.texels [ static_cast < size_t > ( i ) ] ) * 3 + 2 < canvas.color.size ( ) )
						canvas.color [ static_cast < size_t > ( patch.texels [ static_cast < size_t > ( i ) ] ) * 3 + static_cast < size_t > ( k ) ] = patch.after [ static_cast < size_t > ( i * 3 + k ) ];

			model_show_canvas ( canvas );

		}

		model_save_note = base::text ( base::writer ( ).add ( L"Redid: " ).add ( step.label.get ( ) ).text ( ) );
		model_scene_undo.push ( static_cast < scene_step&& > ( step ) );
		model_scene_resync ( );

		return true;

	}

	bool redone = model_redo ( );

	model_scene_resync ( );

	return redone;

}

bool models::editor::model_scene_history ( const wchar_t* op, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"undo" ) ) {

		bool done = model_undo_any ( );

		note.add ( done ? model_save_note.get ( ) : L"Nothing to undo." );

		return done;

	}

	if ( base::same_text ( verb, L"redo" ) ) {

		bool done = model_redo_any ( );

		note.add ( done ? model_save_note.get ( ) : L"Nothing to redo." );

		return done;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		model_scene_undo.clear ( );
		model_scene_redo.clear ( );
		model_scene_resync ( );
		note.add ( L"The scene history is empty; model edits keep their own history" );

		return true;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		model_scene_watch ( nullptr );
		note.add ( L"Scene history: " ).number ( model_scene_undo.count ( ) ).add ( L" to undo, " ).number ( model_scene_redo.count ( ) ).add ( L" to redo; model history: " ).number ( model_steps.at ).add ( L" of " ).number ( model_steps.steps.count ( ) );

		for ( int32_t s = 0; s < model_scene_undo.count ( ); s++ ) {

			const scene_step& step = model_scene_undo [ static_cast < size_t > ( s ) ];

			note.add ( L"\n" ).number ( s ).add ( L" " ).add ( step.label.get ( ) );

			if ( !step.patches.empty ( ) )
				note.add ( L" (paint)" );

		}

		return true;

	}

	note.add ( L"Scene history ops: list, undo, redo, clear." );

	return false;

}