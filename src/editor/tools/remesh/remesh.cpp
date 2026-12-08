#include "editor/tools/remesh/remesh.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

bool models::remesh_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, int32_t other_call, const assets::boolean_shape& shape, assets::boolean_op op, const assets::remesh_settings& settings, doc_history::doc_step* step, remesh_totals& out, base::text& problem ) {

	out = remesh_totals ( );

	int32_t control = assets::control_block ( doc );
	base::list < assets::topology_call > calls;

	if ( control < 0 ) {

		problem = base::text ( L"the model has no control block" );

		return false;

	}

	if ( !assets::read_topology_calls ( doc, mesh, calls ) || call < 0 || call >= calls.count ( ) ) {

		problem = base::text ( L"no such draw call" );

		return false;

	}

	const assets::topology_call& target = calls [ static_cast < size_t > ( call ) ];

	if ( target.meshlets || target.morphs ) {

		problem = base::text ( target.meshlets ? L"meshlet draw calls cannot take new vertices" : L"morph meshes cannot take new vertices" );

		return false;

	}

	assets::topology_mesh current;
	assets::topology_edit edit;
	assets::remesh_report report;
	base::list < int32_t > blocks;
	base::list < int32_t > written;

	assets::topology_mesh second;

	if ( other_call >= 0 ) {

		if ( other_call >= calls.count ( ) || other_call == call ) {

			problem = base::text ( L"no such other draw call" );

			return false;

		}

		const assets::topology_call& partner = calls [ static_cast < size_t > ( other_call ) ];

		if ( partner.vertex_buffer != target.vertex_buffer || !assets::read_topology_mesh ( doc, partner, second ) ) {

			problem = base::text ( L"the other draw call must share this call's vertex buffer" );

			return false;

		}

	}

	if ( !assets::read_topology_mesh ( doc, target, current ) || !assets::voxel_combine ( current, second.triangles, shape, op, settings, edit, report, problem ) || !assets::topology_blocks ( doc, target, blocks ) )
		return false;

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		doc_history::doc_tree& tree = step->trees.emplace ( );

		tree.block = target.data_block;
		tree.before = doc.blocks [ static_cast < size_t > ( target.data_block ) ].tree;

		for ( int32_t block : blocks ) {

			doc_history::doc_raw& raw = step->raws.emplace ( );

			raw.block = block;
			raw.before = doc.blocks [ static_cast < size_t > ( block ) ].raw;

		}

	}

	if ( !assets::apply_topology ( doc, target, edit, written, problem ) )
		return false;

	out.triangles_before = report.triangles_before;
	out.triangles_after = report.triangles_after;
	out.vertices = report.vertices;
	out.cell = report.cell;
	out.worst_gap = report.worst_gap;
	out.ambiguous = report.ambiguous;
	out.on_shape = report.on_shape;

	for ( int32_t k = 0; k < 3; k++ )
		out.grid [ k ] = report.grid [ k ];

	assets::read_topology_calls ( doc, mesh, calls );

	if ( call < calls.count ( ) ) {

		assets::topology_mesh after;
		base::list < uint8_t > fresh;

		if ( assets::read_buffer_topology ( doc, mesh, calls [ static_cast < size_t > ( call ) ].vertex_buffer, after ) ) {

			fresh.fill ( static_cast < size_t > ( after.vertex_count ), 0 );

			for ( int32_t v = current.vertex_count; v < after.vertex_count; v++ )
				fresh [ static_cast < size_t > ( v ) ] = 1;

			out.normals = assets::recompute_normals ( doc, calls [ static_cast < size_t > ( call ) ], fresh );

		}

	}

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

		for ( doc_history::doc_tree& tree : step->trees )
			tree.after = doc.blocks [ static_cast < size_t > ( tree.block ) ].tree;

	}

	return true;

}

bool models::editor::model_remesh ( int32_t mesh, int32_t call, int32_t resolution, int32_t smooth, bool project, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	assets::remesh_settings settings;
	doc_history::doc_step step;
	remesh_totals totals;
	base::text problem;

	settings.resolution = resolution;
	settings.smooth = smooth;
	settings.project = project;

	if ( !remesh_doc ( model, mesh, call, -1, assets::boolean_shape ( ), assets::boolean_op::NONE, settings, &step, totals, problem ) ) {

		note.add ( L"Cannot remesh: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( L"Remeshed mesh " ).number ( mesh ).add ( L" call " ).number ( call ).add ( L" on a " ).number ( totals.grid [ 0 ] ).add ( L"x" ).number ( totals.grid [ 1 ] ).add ( L"x" ).number ( totals.grid [ 2 ] ).add ( L" grid: " ).number ( totals.triangles_before ).add ( L" to " ).number ( totals.triangles_after ).add ( L" triangles, " ).number ( totals.vertices ).add ( L" vertices, " ).number ( totals.normals ).add ( L" normals recomputed, worst gap to the old surface " ).fixed ( totals.worst_gap, 4 ).add ( L" units" );
	step.label = base::text ( base::writer ( ).add ( L"Remesh mesh " ).number ( mesh ).add ( L" call " ).number ( call ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}