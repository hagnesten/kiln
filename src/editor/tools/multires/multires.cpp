#include "editor/tools/multires/multires.h"
#include "editor/tools/bake/bake.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "base/writer/writer.h"

void models::whole_doc_step ( const assets::editable_doc& before, const assets::editable_doc& after, doc_history::doc_step& step ) {

	step = doc_history::doc_step ( );

	for ( int32_t b = 0; b < before.blocks.count ( ) && b < after.blocks.count ( ); b++ ) {

		const assets::editable_block& old_block = before.blocks [ static_cast < size_t > ( b ) ];
		const assets::editable_block& new_block = after.blocks [ static_cast < size_t > ( b ) ];

		if ( old_block.structured ) {

			doc_history::doc_tree& tree = step.trees.emplace ( );

			tree.block = b;
			tree.before = old_block.tree;
			tree.after = new_block.tree;

			continue;

		}

		bool same = old_block.raw.count ( ) == new_block.raw.count ( );

		for ( int32_t i = 0; same && i < old_block.raw.count ( ); i++ )
			same = old_block.raw [ static_cast < size_t > ( i ) ] == new_block.raw [ static_cast < size_t > ( i ) ];

		if ( same )
			continue;

		doc_history::doc_raw& raw = step.raws.emplace ( );

		raw.block = b;
		raw.before = old_block.raw;
		raw.after = new_block.raw;

	}

}

void models::editor::model_multires_clear ( ) {

	model_levels.clear ( );
	model_level = -1;
	model_level_mesh = -1;
	model_level_call = -1;

}

bool models::editor::model_multires_add ( int32_t mesh, int32_t call, int32_t levels, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	if ( levels < 1 || levels > multires_level_limit ) {

		note.add ( L"Give 1 to 4 levels." );

		return false;

	}

	if ( model_level > 0 && !model_levels.empty ( ) ) {

		base::writer ignored;

		model_multires_level ( 0, ignored );

	}

	model_multires_clear ( );
	model_levels.push ( model );
	model_level_mesh = mesh;
	model_level_call = call;

	for ( int32_t level = 1; level <= levels; level++ ) {

		base::writer step_note;

		if ( !model_subdivide ( mesh, call, 1, step_note ) ) {

			note.add ( L"Level " ).number ( level ).add ( L" failed: " ).add ( step_note.text ( ) );

			if ( level == 1 ) {

				model_multires_clear ( );

				return false;

			}

			break;

		}

		model_levels.push ( model );

	}

	model_level = model_levels.count ( ) - 1;

	int32_t triangles = 0;
	int32_t seen = 0;

	for ( const assets::model_part& part : model_mesh.parts )
		if ( part.mesh == mesh && ( part.lod_mask & 1u ) && seen++ == call )
			triangles = static_cast < int32_t > ( part.index_count / 3 );

	note.add ( L"Multiresolution: " ).number ( model_levels.count ( ) ).add ( L" levels kept, now on level " ).number ( model_level ).add ( L" with " ).number ( triangles ).add ( L" triangles; sculpt here, then bake down to level 0" );

	return true;

}

bool models::editor::model_multires_level ( int32_t level, base::writer& note ) {

	if ( model_levels.empty ( ) || level < 0 || level >= model_levels.count ( ) ) {

		note.add ( L"No such level; add levels first." );

		return false;

	}

	if ( level == model_level ) {

		note.add ( L"Already on level " ).number ( level ).add ( L"." );

		return true;

	}

	model_levels [ static_cast < size_t > ( model_level ) ] = model;

	const assets::editable_doc& target = model_levels [ static_cast < size_t > ( level ) ];

	if ( target.blocks.count ( ) == model.blocks.count ( ) ) {

		doc_history::doc_step step;

		whole_doc_step ( model, target, step );
		model = target;
		step.label = base::text ( base::writer ( ).add ( L"Level " ).number ( level ).text ( ) );
		model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );

	} else {

		model = target;
		model_steps.clear ( );

	}

	model_level = level;
	model_selection.clear ( );
	model_rebuild ( );
	note.add ( L"Level " ).number ( level ).add ( L" of " ).number ( model_levels.count ( ) - 1 );

	return true;

}

bool models::editor::model_multires_bake ( int32_t size, int32_t samples, const wchar_t* folder, const wchar_t* material, base::writer& note ) {

	if ( model_levels.count ( ) < 2 ) {

		note.add ( L"Add levels first." );

		return false;

	}

	int32_t top = model_levels.count ( ) - 1;
	base::writer ignored;

	if ( model_level != top )
		model_multires_level ( top, ignored );

	render::trace_scene high;

	if ( !bake_high_from_mesh ( model_mesh, model_level_mesh, model_level_call, high ) ) {

		note.add ( L"The top level has no triangles to bake from." );

		return false;

	}

	model_multires_level ( 0, ignored );

	return model_bake_scene ( high, model_level_mesh, model_level_call, size, samples, folder, material, note, true );

}