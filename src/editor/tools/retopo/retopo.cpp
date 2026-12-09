#include "editor/tools/retopo/retopo.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "base/writer/writer.h"

bool models::quad_remesh_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const assets::quad_settings& settings, doc_history::doc_step* step, assets::quad_report& out, base::text& problem ) {

	int32_t control = assets::control_block ( doc );
	base::list < assets::topology_call > calls;

	if ( control < 0 || !assets::read_topology_calls ( doc, mesh, calls ) || call < 0 || call >= calls.count ( ) ) {

		problem = base::text ( L"no such draw call" );

		return false;

	}

	const assets::topology_call target = calls [ static_cast < size_t > ( call ) ];

	if ( target.meshlets || target.morphs ) {

		problem = base::text ( target.meshlets ? L"meshlet draw calls cannot take new vertices" : L"morph meshes cannot take new vertices" );

		return false;

	}

	assets::topology_mesh current;
	assets::topology_edit edit;
	base::list < int32_t > blocks;
	base::list < int32_t > written;

	if ( !assets::read_topology_mesh ( doc, target, current ) || !assets::quad_remesh ( current, settings, edit, out, problem ) || !assets::topology_blocks ( doc, target, blocks ) )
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

	assets::read_topology_calls ( doc, mesh, calls );

	if ( call < calls.count ( ) ) {

		assets::topology_mesh after;
		base::list < uint8_t > fresh;

		if ( assets::read_buffer_topology ( doc, mesh, calls [ static_cast < size_t > ( call ) ].vertex_buffer, after ) ) {

			fresh.fill ( static_cast < size_t > ( after.vertex_count ), 0 );

			for ( int32_t v = current.vertex_count; v < after.vertex_count; v++ )
				fresh [ static_cast < size_t > ( v ) ] = 1;

			assets::recompute_normals ( doc, calls [ static_cast < size_t > ( call ) ], fresh );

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

bool models::shrinkwrap_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const render::trace_scene& target, float offset, doc_history::doc_step* step, assets::shrinkwrap_report& out, base::text& problem ) {

	base::list < assets::topology_call > calls;
	assets::topology_mesh current;

	if ( !assets::read_topology_calls ( doc, mesh, calls ) || call < 0 || call >= calls.count ( ) || !assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( call ) ], current ) ) {

		problem = base::text ( L"no such draw call" );

		return false;

	}

	const assets::topology_call picked = calls [ static_cast < size_t > ( call ) ];
	base::list < assets::mesh_vertex_data > buffers;

	if ( !assets::read_mesh_vertices ( doc, mesh, buffers ) ) {

		problem = base::text ( L"the mesh has no vertices this editor can write" );

		return false;

	}

	for ( assets::mesh_vertex_data& data : buffers ) {

		if ( data.buffer != picked.vertex_buffer )
			continue;

		base::list < uint8_t > chosen;
		base::list < float > positions;

		chosen.fill ( static_cast < size_t > ( data.count ), 0 );
		positions.fill ( static_cast < size_t > ( data.count ) * 3, 0.0f );

		for ( uint32_t corner : current.triangles )
			if ( corner < static_cast < uint32_t > ( data.count ) )
				chosen [ corner ] = 1;

		for ( int32_t v = 0; v < data.count; v++ )
			assets::mesh_position ( data, v, positions.data ( ) + static_cast < size_t > ( v ) * 3 );

		if ( !assets::shrinkwrap_points ( positions.data ( ), data.count, chosen.data ( ), target, offset, 0, out ) ) {

			problem = base::text ( L"no vertex found the target surface" );

			return false;

		}

		int32_t control = assets::control_block ( doc );
		doc_history::doc_raw* raw = nullptr;

		if ( step ) {

			step->block = control;
			step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;
			raw = &step->raws.emplace ( );
			raw->block = data.block;
			raw->before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		}

		for ( int32_t v = 0; v < data.count; v++ )
			if ( chosen [ static_cast < size_t > ( v ) ] )
				assets::set_mesh_position ( data, v, positions.data ( ) + static_cast < size_t > ( v ) * 3 );

		assets::store_mesh_vertices ( doc, data );
		assets::recompute_normals ( doc, picked, chosen );

		if ( step ) {

			raw->after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;
			step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		}

		return true;

	}

	problem = base::text ( L"the draw call's vertex buffer was not found" );

	return false;

}

bool models::editor::model_quad_remesh ( int32_t mesh, int32_t call, int32_t resolution, int32_t relax, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	assets::quad_settings settings;
	assets::quad_report report;
	doc_history::doc_step step;
	base::text problem;

	settings.resolution = resolution > 0 ? resolution : settings.resolution;
	settings.relax = relax >= 0 ? relax : settings.relax;

	if ( !quad_remesh_doc ( model, mesh, call, settings, &step, report, problem ) ) {

		note.add ( L"Cannot quad remesh: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( L"Quad remesh: " ).number ( report.quads ).add ( L" quads, " ).number ( report.vertices ).add ( L" vertices, edges following the curvature field " ).fixed ( report.alignment_before * 100.0f, 1 ).add ( L"% before relaxing, " ).fixed ( report.alignment_after * 100.0f, 1 ).add ( L"% after; worst gap to the old surface " ).fixed ( report.worst_gap, 4 ).add ( L" units" );
	step.label = base::text ( base::writer ( ).add ( L"Quad remesh mesh " ).number ( mesh ).add ( L" call " ).number ( call ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}

bool models::editor::model_shrinkwrap ( int32_t mesh, int32_t call, const wchar_t* target, float offset, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	render::trace_scene scene;

	if ( !model_spec_scene ( target, scene, note ) )
		return false;

	assets::shrinkwrap_report report;
	doc_history::doc_step step;
	base::text problem;

	if ( !shrinkwrap_doc ( model, mesh, call, scene, offset, &step, report, problem ) ) {

		note.add ( L"Cannot shrinkwrap: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( L"Shrinkwrapped " ).number ( report.moved ).add ( L" vertices onto the target, largest move " ).fixed ( report.largest_move, 3 ).add ( L" units" );
	step.label = base::text ( base::writer ( ).add ( L"Shrinkwrap mesh " ).number ( mesh ).add ( L" call " ).number ( call ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}