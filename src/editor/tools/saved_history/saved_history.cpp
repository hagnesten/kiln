#include "editor/tools/saved_history/saved_history.h"
#include "editor/tools/project/project.h"
#include "editor/tools/paint/paint.h"
#include "assets/kv3/kv3.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/nm_build/nm_build.h"
#include "base/strings/strings.h"

bool models::tree_to_bytes ( const assets::kv3_tree& tree, base::list < uint8_t >& out ) {

	out.clear ( );

	return tree.root >= 0 && !tree.items.empty ( ) && assets::kv3_write_binary ( tree, true, out );

}

bool models::bytes_to_tree ( const base::list < uint8_t >& bytes, assets::kv3_tree& out ) {

	assets::kv3_document document;

	out = assets::kv3_tree ( );

	return !bytes.empty ( ) && assets::parse_kv3 ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), document ) && assets::tree_from_document ( document, out );

}

void models::write_doc_step ( assets::kv3_tree& tree, int32_t parent, const doc_history::doc_step& step ) {

	int32_t item = project_add ( tree, parent, assets::kv3_kind::OBJECT, nullptr );
	base::list < uint8_t > bytes;

	project_text ( tree, item, L"label", step.label.get ( ) );
	project_number ( tree, item, L"block", step.block );

	if ( step.block >= 0 && tree_to_bytes ( step.before, bytes ) )
		project_bytes ( tree, item, L"before", bytes );

	if ( step.block >= 0 && tree_to_bytes ( step.after, bytes ) )
		project_bytes ( tree, item, L"after", bytes );

	int32_t raws = project_add ( tree, item, assets::kv3_kind::ARRAY, L"raws" );

	for ( const doc_history::doc_raw& raw : step.raws ) {

		int32_t entry = project_add ( tree, raws, assets::kv3_kind::OBJECT, nullptr );

		project_number ( tree, entry, L"block", raw.block );
		project_bytes ( tree, entry, L"before", raw.before );
		project_bytes ( tree, entry, L"after", raw.after );

	}

	int32_t trees = project_add ( tree, item, assets::kv3_kind::ARRAY, L"trees" );

	for ( const doc_history::doc_tree& changed : step.trees ) {

		int32_t entry = project_add ( tree, trees, assets::kv3_kind::OBJECT, nullptr );

		project_number ( tree, entry, L"block", changed.block );

		if ( tree_to_bytes ( changed.before, bytes ) )
			project_bytes ( tree, entry, L"before", bytes );

		if ( tree_to_bytes ( changed.after, bytes ) )
			project_bytes ( tree, entry, L"after", bytes );

	}

}

void models::read_doc_step ( const assets::kv3_tree& tree, int32_t item, doc_history::doc_step& out ) {

	const wchar_t* label = assets::tree_string ( tree, item, L"label" );
	const base::list < uint8_t >* before = read_project_bytes ( tree, item, L"before" );
	const base::list < uint8_t >* after = read_project_bytes ( tree, item, L"after" );

	out = doc_history::doc_step ( );
	out.label = base::text ( label ? label : L"" );
	out.block = static_cast < int32_t > ( assets::tree_number ( tree, item, L"block", -1.0 ) );

	if ( before )
		bytes_to_tree ( *before, out.before );

	if ( after )
		bytes_to_tree ( *after, out.after );

	int32_t raws = assets::tree_child ( tree, item, L"raws" );

	for ( int32_t k = 0; raws >= 0 && k < tree.items [ static_cast < size_t > ( raws ) ].children.count ( ); k++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( raws ) ].children [ static_cast < size_t > ( k ) ];
		doc_history::doc_raw& raw = out.raws.emplace ( );
		const base::list < uint8_t >* old_bytes = read_project_bytes ( tree, entry, L"before" );
		const base::list < uint8_t >* new_bytes = read_project_bytes ( tree, entry, L"after" );

		raw.block = static_cast < int32_t > ( assets::tree_number ( tree, entry, L"block", -1.0 ) );

		if ( old_bytes )
			raw.before = *old_bytes;

		if ( new_bytes )
			raw.after = *new_bytes;

	}

	int32_t trees = assets::tree_child ( tree, item, L"trees" );

	for ( int32_t k = 0; trees >= 0 && k < tree.items [ static_cast < size_t > ( trees ) ].children.count ( ); k++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( trees ) ].children [ static_cast < size_t > ( k ) ];
		doc_history::doc_tree& changed = out.trees.emplace ( );
		const base::list < uint8_t >* old_tree = read_project_bytes ( tree, entry, L"before" );
		const base::list < uint8_t >* new_tree = read_project_bytes ( tree, entry, L"after" );

		changed.block = static_cast < int32_t > ( assets::tree_number ( tree, entry, L"block", -1.0 ) );

		if ( old_tree )
			bytes_to_tree ( *old_tree, changed.before );

		if ( new_tree )
			bytes_to_tree ( *new_tree, changed.after );

	}

}

int32_t models::pool_scene_state ( assets::kv3_tree& tree, scene_pool& pool, const scene_state& state ) {

	scene_view view;

	view_of_state ( state, view );

	uint64_t hash = hash_scene_view ( view );

	for ( int32_t k = 0; k < pool.hashes.count ( ); k++ )
		if ( pool.hashes [ static_cast < size_t > ( k ) ] == hash )
			return k;

	assets::kv3_tree single;
	base::writer empty;
	base::text problem;
	base::list < uint8_t > bytes;

	empty.add ( assets::kv3_text_header ).add ( L"\n{\n}\n" );

	if ( !assets::parse_kv3_writer ( empty, single, problem ) )
		return -1;

	write_scene_tree ( view, single, single.root );

	if ( !tree_to_bytes ( single, bytes ) )
		return -1;

	tree.items [ static_cast < size_t > ( project_add ( tree, pool.array, assets::kv3_kind::BLOB, nullptr ) ) ].blob = static_cast < base::list < uint8_t >&& > ( bytes );
	pool.hashes.push ( hash );

	return pool.hashes.count ( ) - 1;

}

bool models::read_pool_state ( const assets::kv3_tree& tree, int32_t pool, int32_t index, scene_state& out ) {

	if ( pool < 0 || index < 0 || index >= tree.items [ static_cast < size_t > ( pool ) ].children.count ( ) )
		return false;

	const assets::kv3_item& blob = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( pool ) ].children [ static_cast < size_t > ( index ) ] ) ];
	assets::kv3_tree single;

	if ( blob.kind != assets::kv3_kind::BLOB || !bytes_to_tree ( blob.blob, single ) )
		return false;

	read_scene_tree ( single, out );

	return true;

}

void models::write_layer_state ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const layer_state& state ) {

	int32_t item = project_add ( tree, parent, assets::kv3_kind::OBJECT, key );
	int32_t live = project_add ( tree, item, assets::kv3_kind::ARRAY, L"live" );
	int32_t parked = project_add ( tree, item, assets::kv3_kind::ARRAY, L"parked" );
	assets::paint_stack stack;

	stack.canvas = state.canvas;
	stack.layers = state.layers;
	stack.bottom = state.bottom;
	stack.active = state.active;
	project_paint_stack ( tree, live, stack );

	for ( const assets::paint_stack& other : state.parked )
		project_paint_stack ( tree, parked, other );

}

void models::read_layer_state ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key, layer_state& out ) {

	out = layer_state ( );

	int32_t item = assets::tree_child ( tree, parent, key );
	int32_t live = item >= 0 ? assets::tree_child ( tree, item, L"live" ) : -1;
	int32_t parked = item >= 0 ? assets::tree_child ( tree, item, L"parked" ) : -1;

	if ( live >= 0 && !tree.items [ static_cast < size_t > ( live ) ].children.empty ( ) ) {

		assets::paint_stack stack;

		read_paint_stack ( tree, tree.items [ static_cast < size_t > ( live ) ].children [ 0 ], stack );
		out.layers = static_cast < base::list < assets::paint_layer >&& > ( stack.layers );
		out.bottom = static_cast < base::list < float >&& > ( stack.bottom );
		out.active = stack.active;
		out.canvas = stack.canvas;

	}

	for ( int32_t k = 0; parked >= 0 && k < tree.items [ static_cast < size_t > ( parked ) ].children.count ( ); k++ ) {

		assets::paint_stack stack;

		if ( read_paint_stack ( tree, tree.items [ static_cast < size_t > ( parked ) ].children [ static_cast < size_t > ( k ) ], stack ) )
			out.parked.push ( static_cast < assets::paint_stack&& > ( stack ) );

	}

}

void models::write_history_canvas ( assets::kv3_tree& tree, int32_t parent, const assets::paint_canvas& canvas ) {

	int32_t item = project_add ( tree, parent, assets::kv3_kind::OBJECT, nullptr );

	project_text ( tree, item, L"material", canvas.material.get ( ) );
	project_number ( tree, item, L"size", canvas.size );
	project_floats ( tree, item, L"color", canvas.color );
	project_floats ( tree, item, L"base", canvas.base );
	project_floats ( tree, item, L"mask", canvas.mask );
	project_floats ( tree, item, L"height", canvas.height );
	project_bytes ( tree, item, L"detail", canvas.detail );

}

void models::read_history_canvas ( const assets::kv3_tree& tree, int32_t item, const assets::model_mesh& mesh, assets::paint_canvas& out ) {

	const wchar_t* material = assets::tree_string ( tree, item, L"material" );
	int32_t size = static_cast < int32_t > ( assets::tree_number ( tree, item, L"size", 0.0 ) );
	const assets::model_part* part = nullptr;
	assets::paint_surface surface;

	for ( const assets::model_part& candidate : mesh.parts )
		if ( !part && material && !base::compare_folded ( candidate.material.get ( ), material ) )
			part = &candidate;

	out = assets::paint_canvas ( );

	if ( part )
		paint_surface_from ( mesh, *part, surface );

	if ( !part || !assets::build_paint_canvas ( surface, size, out ) ) {

		out = assets::paint_canvas ( );
		out.size = size;

	}

	out.material = base::text ( material ? material : L"" );
	read_project_floats ( tree, item, L"color", out.color );
	read_project_floats ( tree, item, L"base", out.base );
	read_project_floats ( tree, item, L"mask", out.mask );
	read_project_floats ( tree, item, L"height", out.height );

	const base::list < uint8_t >* detail = read_project_bytes ( tree, item, L"detail" );

	if ( detail )
		out.detail = *detail;

}

void models::write_scene_step ( assets::kv3_tree& tree, int32_t parent, scene_pool& pool, const scene_step& step ) {

	int32_t item = project_add ( tree, parent, assets::kv3_kind::OBJECT, nullptr );

	project_text ( tree, item, L"label", step.label.get ( ) );
	project_number ( tree, item, L"model_at", step.model_at );

	if ( step.has_state ) {

		project_number ( tree, item, L"before", pool_scene_state ( tree, pool, step.before ) );
		project_number ( tree, item, L"after", pool_scene_state ( tree, pool, step.after ) );

	}

	int32_t patches = project_add ( tree, item, assets::kv3_kind::ARRAY, L"patches" );

	for ( const canvas_patch& patch : step.patches ) {

		int32_t entry = project_add ( tree, patches, assets::kv3_kind::OBJECT, nullptr );
		base::list < uint32_t > texels;

		for ( int32_t texel : patch.texels )
			texels.push ( static_cast < uint32_t > ( texel ) );

		project_number ( tree, entry, L"canvas", patch.canvas );
		project_number ( tree, entry, L"stride", patch.stride );
		project_indices ( tree, entry, L"texels", texels );
		project_floats ( tree, entry, L"before", patch.before );
		project_floats ( tree, entry, L"after", patch.after );

	}

	if ( step.has_layers ) {

		write_layer_state ( tree, item, L"layers_before", step.layers_before );
		write_layer_state ( tree, item, L"layers_after", step.layers_after );

	}

	int32_t added = project_add ( tree, item, assets::kv3_kind::ARRAY, L"added" );

	for ( const assets::paint_canvas& canvas : step.added )
		write_history_canvas ( tree, added, canvas );

}

void models::read_scene_step ( const assets::kv3_tree& tree, int32_t item, int32_t pool, const assets::model_mesh& mesh, scene_step& out ) {

	const wchar_t* label = assets::tree_string ( tree, item, L"label" );
	int32_t before = static_cast < int32_t > ( assets::tree_number ( tree, item, L"before", -1.0 ) );
	int32_t after = static_cast < int32_t > ( assets::tree_number ( tree, item, L"after", -1.0 ) );

	out = scene_step ( );
	out.label = base::text ( label ? label : L"" );
	out.model_at = static_cast < int32_t > ( assets::tree_number ( tree, item, L"model_at", 0.0 ) );
	out.has_state = read_pool_state ( tree, pool, before, out.before ) && read_pool_state ( tree, pool, after, out.after );

	int32_t patches = assets::tree_child ( tree, item, L"patches" );

	for ( int32_t k = 0; patches >= 0 && k < tree.items [ static_cast < size_t > ( patches ) ].children.count ( ); k++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( patches ) ].children [ static_cast < size_t > ( k ) ];
		canvas_patch& patch = out.patches.emplace ( );
		base::list < uint32_t > texels;

		patch.canvas = static_cast < int32_t > ( assets::tree_number ( tree, entry, L"canvas", -1.0 ) );
		patch.stride = static_cast < int32_t > ( assets::tree_number ( tree, entry, L"stride", 3.0 ) );
		read_project_indices ( tree, entry, L"texels", texels );
		read_project_floats ( tree, entry, L"before", patch.before );
		read_project_floats ( tree, entry, L"after", patch.after );

		for ( uint32_t texel : texels )
			patch.texels.push ( static_cast < int32_t > ( texel ) );

	}

	out.has_layers = assets::tree_child ( tree, item, L"layers_before" ) >= 0;

	if ( out.has_layers ) {

		read_layer_state ( tree, item, L"layers_before", out.layers_before );
		read_layer_state ( tree, item, L"layers_after", out.layers_after );

	}

	int32_t added = assets::tree_child ( tree, item, L"added" );

	for ( int32_t k = 0; added >= 0 && k < tree.items [ static_cast < size_t > ( added ) ].children.count ( ); k++ )
		read_history_canvas ( tree, tree.items [ static_cast < size_t > ( added ) ].children [ static_cast < size_t > ( k ) ], mesh, out.added.emplace ( ) );

}

void models::editor::model_write_history ( assets::kv3_tree& tree, int32_t root ) {

	int32_t history = project_add ( tree, root, assets::kv3_kind::OBJECT, L"history" );
	int32_t model_list = project_add ( tree, history, assets::kv3_kind::ARRAY, L"model_steps" );
	scene_pool pool;

	project_number ( tree, history, L"model_at", model_steps.at );

	for ( const doc_history::doc_step& step : model_steps.steps )
		write_doc_step ( tree, model_list, step );

	pool.array = project_add ( tree, history, assets::kv3_kind::ARRAY, L"scene_pool" );

	int32_t undo_list = project_add ( tree, history, assets::kv3_kind::ARRAY, L"scene_undo" );
	int32_t redo_list = project_add ( tree, history, assets::kv3_kind::ARRAY, L"scene_redo" );

	for ( const scene_step& step : model_scene_undo )
		write_scene_step ( tree, undo_list, pool, step );

	for ( const scene_step& step : model_scene_redo )
		write_scene_step ( tree, redo_list, pool, step );

}

int32_t models::editor::model_read_history ( const assets::kv3_tree& tree ) {

	int32_t history = assets::tree_child ( tree, tree.root, L"history" );

	if ( history < 0 )
		return 0;

	int32_t model_list = assets::tree_child ( tree, history, L"model_steps" );
	int32_t pool = assets::tree_child ( tree, history, L"scene_pool" );
	int32_t undo_list = assets::tree_child ( tree, history, L"scene_undo" );
	int32_t redo_list = assets::tree_child ( tree, history, L"scene_redo" );

	model_steps.clear ( );
	model_scene_undo.clear ( );
	model_scene_redo.clear ( );

	for ( int32_t k = 0; model_list >= 0 && k < tree.items [ static_cast < size_t > ( model_list ) ].children.count ( ); k++ )
		read_doc_step ( tree, tree.items [ static_cast < size_t > ( model_list ) ].children [ static_cast < size_t > ( k ) ], model_steps.steps.emplace ( ) );

	model_steps.at = base::clamp ( static_cast < int32_t > ( assets::tree_number ( tree, history, L"model_at", 0.0 ) ), 0, model_steps.steps.count ( ) );

	for ( int32_t k = 0; undo_list >= 0 && k < tree.items [ static_cast < size_t > ( undo_list ) ].children.count ( ); k++ )
		read_scene_step ( tree, tree.items [ static_cast < size_t > ( undo_list ) ].children [ static_cast < size_t > ( k ) ], pool, model_mesh, model_scene_undo.emplace ( ) );

	for ( int32_t k = 0; redo_list >= 0 && k < tree.items [ static_cast < size_t > ( redo_list ) ].children.count ( ); k++ )
		read_scene_step ( tree, tree.items [ static_cast < size_t > ( redo_list ) ].children [ static_cast < size_t > ( k ) ], pool, model_mesh, model_scene_redo.emplace ( ) );

	return model_steps.steps.count ( ) + model_scene_undo.count ( ) + model_scene_redo.count ( );

}

bool models::editor::model_undo_history ( const wchar_t* op, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";

	if ( base::same_text ( verb, L"keep" ) || base::same_text ( verb, L"on" ) ) {

		model_history_saved = true;
		note.add ( L"Undo history is saved with the project." );

		return true;

	}

	if ( base::same_text ( verb, L"off" ) ) {

		model_history_saved = false;
		note.add ( L"Undo history stays in memory only; saved projects open with an empty history." );

		return true;

	}

	if ( base::same_text ( verb, L"forget" ) ) {

		int32_t dropped = model_steps.steps.count ( ) + model_scene_undo.count ( ) + model_scene_redo.count ( );

		model_steps.steps.clear ( );
		model_steps.at = 0;
		model_scene_undo.clear ( );
		model_scene_redo.clear ( );
		model_scene_resync ( );
		note.add ( L"Forgot " ).number ( dropped ).add ( L" undo steps; the model and scene stay as they are." );
		redraw ( 2 );

		return true;

	}

	if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, keep, off or forget." );

		return false;

	}

	uint64_t bytes = 0;

	for ( const doc_history::doc_step& step : model_steps.steps )
		bytes += doc_step_bytes ( step );

	for ( const scene_step& step : model_scene_undo )
		bytes += scene_step_bytes ( step );

	for ( const scene_step& step : model_scene_redo )
		bytes += scene_step_bytes ( step );

	note.number ( model_steps.at ).add ( L" of " ).number ( model_steps.steps.count ( ) ).add ( L" model steps done, " ).number ( model_scene_undo.count ( ) ).add ( L" scene steps to undo and " ).number ( model_scene_redo.count ( ) ).add ( L" to redo, about " ).bytes ( bytes ).add ( L"; no limit on the count; " ).add ( model_history_saved ? L"saved with the project." : L"not saved with the project." );

	return true;

}

uint64_t models::doc_step_bytes ( const doc_history::doc_step& step ) {

	uint64_t total = static_cast < uint64_t > ( step.before.items.count ( ) + step.after.items.count ( ) ) * 64;

	for ( const doc_history::doc_raw& raw : step.raws )
		total += raw.before.size ( ) + raw.after.size ( );

	for ( const doc_history::doc_tree& changed : step.trees )
		total += static_cast < uint64_t > ( changed.before.items.count ( ) + changed.after.items.count ( ) ) * 64;

	return total;

}

uint64_t models::scene_step_bytes ( const scene_step& step ) {

	uint64_t total = 256;

	for ( const canvas_patch& patch : step.patches )
		total += patch.texels.size ( ) * 4 + ( patch.before.size ( ) + patch.after.size ( ) ) * 4;

	for ( const assets::paint_canvas& canvas : step.added )
		total += ( canvas.color.size ( ) + canvas.base.size ( ) + canvas.mask.size ( ) + canvas.height.size ( ) ) * 4 + canvas.detail.size ( );

	if ( step.has_state )
		total += static_cast < uint64_t > ( step.before.objects.count ( ) + step.after.objects.count ( ) ) * 4096;

	return total;

}