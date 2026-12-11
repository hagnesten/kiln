#include "editor/tools/geometry/geometry.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "assets/poly_loops/poly_loops.h"
#include "assets/poly_bevel/poly_bevel.h"
#include "assets/grid_fill/grid_fill.h"
#include "assets/mesh_tools/mesh_tools.h"
#include "editor/tools/gltf_io/gltf_io.h"
#include "editor/tools/hitbox/hitbox.h"
#include "assets/mesh_coarsen/mesh_coarsen.h"
#include "base/sort/sort.h"
#include "base/math/math.h"
#include "base/utility/utility.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const models::geometry_op_names [ geometry_op_count ] = { L"extrude", L"inset", L"bevel", L"split", L"weld", L"mirror", L"bridge", L"flip", L"normals", L"loopcut", L"fill", L"knife", L"gridfill", L"poke", L"collapse", L"dissolve", L"connect", L"spin", L"rip", L"slide", L"sharp", L"refine", L"degenerate", L"symmetrize", L"snapsymmetry", L"coarsen" };

int32_t models::geometry_op_index ( const wchar_t* name ) {

	if ( name && base::same_text ( name, L"merge" ) )
		return geometry_weld_op;

	for ( int32_t k = 0; name && k < geometry_op_count; k++ )
		if ( base::same_text ( name, geometry_op_names [ k ] ) )
			return k;

	return -1;

}

double models::geometry_default_amount ( const wchar_t* name ) {

	const wchar_t* op = name ? name : L"";

	if ( base::same_text ( op, L"weld" ) || base::same_text ( op, L"merge" ) || base::same_text ( op, L"degenerate" ) )
		return 0.01;

	if ( base::same_text ( op, L"coarsen" ) )
		return 1.0;

	if ( base::same_text ( op, L"inset" ) || base::same_text ( op, L"bevel" ) )
		return 0.25;

	if ( base::same_text ( op, L"mirror" ) )
		return 1.0;

	if ( base::same_text ( op, L"spin" ) )
		return 360.0;

	if ( base::same_text ( op, L"slide" ) )
		return 0.5;

	if ( base::same_text ( op, L"refine" ) )
		return 1.0;

	int32_t index = geometry_op_index ( op );

	return index >= geometry_gridfill_op ? 0.0 : 2.0;

}

int32_t models::run_geometry_op ( int32_t op, const assets::topology_mesh& mesh, const geometry_target& target, float amount, float depth, assets::topology_edit& out, base::text& problem, int32_t segments ) {

	if ( op == geometry_bevel_op && segments > 1 )
		return assets::bevel_faces ( mesh, target.faces, amount, depth, segments, out, problem );

	switch ( op ) {

		case 0:
			return assets::extrude_faces ( mesh, target.faces, amount, 0.0f, true, out );

		case 1:
			return assets::extrude_faces ( mesh, target.faces, 0.0f, amount, true, out );

		case 2:
			return assets::extrude_faces ( mesh, target.faces, depth, amount, true, out );

		case 3:
			return assets::extrude_faces ( mesh, target.faces, 0.0f, 0.0f, false, out );

		case 4:
			return assets::weld_vertices ( mesh, target.vertices, amount, out );

		case 5:
			return assets::mirror_faces ( mesh, static_cast < int32_t > ( amount ), out );

		case 6:
			return assets::bridge_faces ( mesh, target.faces, out, problem );

		case 7:
			return assets::flip_faces ( mesh, target.faces, out );

		case geometry_loopcut_op: {

			base::list < int32_t > canon;
			int32_t picked [ 2 ] = { -1, -1 };
			int32_t found = 0;

			assets::canonical_vertices ( mesh, canon );

			for ( int32_t v = 0; v < target.vertices.count ( ) && v < canon.count ( ); v++ ) {

				if ( !target.vertices [ static_cast < size_t > ( v ) ] )
					continue;

				if ( found == 0 || ( found == 1 && canon [ static_cast < size_t > ( v ) ] != canon [ static_cast < size_t > ( picked [ 0 ] ) ] ) )
					picked [ found++ ] = v;
				else if ( found == 2 && canon [ static_cast < size_t > ( v ) ] != canon [ static_cast < size_t > ( picked [ 0 ] ) ] && canon [ static_cast < size_t > ( v ) ] != canon [ static_cast < size_t > ( picked [ 1 ] ) ] )
					found = 3;

			}

			if ( found != 2 ) {

				problem = base::text ( L"select the two vertices of one edge for a loop cut" );

				return 0;

			}

			return assets::loop_cut ( mesh, picked [ 0 ], picked [ 1 ], base::max ( static_cast < int32_t > ( amount + 0.5f ), 1 ), out, problem );

		}

		case geometry_fill_op:
			return assets::fill_holes ( mesh, target.vertices, out, problem );

		case geometry_knife_op:
			return assets::knife_plane ( mesh, target.faces, static_cast < int32_t > ( depth + 0.5f ), amount, out, problem );

		case geometry_gridfill_op:
			return assets::grid_fill ( mesh, target.vertices, static_cast < int32_t > ( amount + 0.5f ), out, problem );

		case geometry_poke_op:
			return assets::poke_faces ( mesh, target.faces, out );

		case geometry_collapse_op:
			return assets::collapse_vertices ( mesh, target.vertices, out );

		case geometry_dissolve_op:
			return assets::dissolve_vertices ( mesh, target.vertices, out, problem );

		case geometry_connect_op:
			return assets::connect_vertices ( mesh, target.vertices, out, problem );

		case geometry_spin_op:
			return assets::spin_faces ( mesh, target.faces, amount, static_cast < int32_t > ( depth + 0.5f ), segments, out, problem );

		case geometry_rip_op:
		case geometry_sharp_op:
			return assets::rip_vertices ( mesh, target.vertices, out, problem );

		case geometry_slide_op:
			return assets::slide_vertices ( mesh, target.vertices, amount, out, problem );

		case geometry_refine_op:
			return assets::refine_faces ( mesh, target.faces, amount, out, problem );

		case geometry_degenerate_op:
			return assets::dissolve_degenerate ( mesh, target.vertices, amount, out, problem );

		case geometry_coarsen_op:
			return assets::coarsen_edges ( mesh, target.vertices, amount, out, problem );

		case geometry_symmetrize_op: {

			int32_t code = base::clamp ( static_cast < int32_t > ( amount + 0.5f ), 0, 5 );

			return assets::symmetrize_faces ( mesh, target.faces, code % 3, code >= 3, out, problem );

		}

		default:
			return 0;

	}

}

uint64_t models::symmetrize_cell ( const float* source, float cell, int32_t dx, int32_t dy, int32_t dz ) {

	int64_t x = static_cast < int64_t > ( math::floor ( source [ 0 ] / cell ) ) + dx;
	int64_t y = static_cast < int64_t > ( math::floor ( source [ 1 ] / cell ) ) + dy;
	int64_t z = static_cast < int64_t > ( math::floor ( source [ 2 ] / cell ) ) + dz;

	return ( static_cast < uint64_t > ( x & 0x1FFFFF ) << 42 ) | ( static_cast < uint64_t > ( y & 0x1FFFFF ) << 21 ) | static_cast < uint64_t > ( z & 0x1FFFFF );

}

int32_t models::symmetrize_positions ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, int32_t axis, bool backward, base::list < float >& view_out ) {

	int32_t count = mesh.vertices.count ( );
	base::list < float > source;
	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	view_out.clear ( );

	if ( axis < 0 || axis > 2 || !count )
		return 0;

	source.fill ( static_cast < size_t > ( count ) * 3, 0.0f );

	for ( int32_t v = 0; v < count; v++ ) {

		float* at = source.data ( ) + v * 3;

		view_to_source ( mesh.vertices [ static_cast < size_t > ( v ) ].position, at );

		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], at [ k ] );
			high [ k ] = base::max ( high [ k ], at [ k ] );

		}

	}

	float span [ 3 ] = { high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] };
	float diagonal = math::sqrt ( span [ 0 ] * span [ 0 ] + span [ 1 ] * span [ 1 ] + span [ 2 ] * span [ 2 ] );
	float plane = base::max ( diagonal * symmetrize_plane_share, 1e-5f );
	float reach = base::max ( diagonal * symmetrize_match_share, 1e-4f );
	float side = backward ? -1.0f : 1.0f;
	base::list < assets::cell_vertex > cells;

	for ( int32_t v = 0; v < count; v++ ) {

		if ( source [ static_cast < size_t > ( v * 3 + axis ) ] * side <= plane )
			continue;

		assets::cell_vertex& made = cells.emplace ( );

		made.cell = symmetrize_cell ( source.data ( ) + v * 3, reach, 0, 0, 0 );
		made.vertex = v;

	}

	base::sort ( cells.data ( ), cells.count ( ), [ ] ( const assets::cell_vertex& a, const assets::cell_vertex& b ) { return a.cell != b.cell ? a.cell < b.cell : a.vertex < b.vertex; } );

	base::list < float > wanted = source;
	int32_t moved = 0;

	for ( int32_t index : selection ) {

		if ( index < 0 || index >= count )
			continue;

		float* at = wanted.data ( ) + index * 3;
		float offset = source [ static_cast < size_t > ( index * 3 + axis ) ] * side;

		if ( offset > plane )
			continue;

		if ( offset >= -plane ) {

			if ( at [ axis ] != 0.0f ) {

				at [ axis ] = 0.0f;
				moved++;

			}

			continue;

		}

		float mirror [ 3 ] = { at [ 0 ], at [ 1 ], at [ 2 ] };
		int32_t best = -1;
		float best_distance = reach * reach;

		mirror [ axis ] = -mirror [ axis ];

		for ( int32_t d = 0; d < 27; d++ ) {

			uint64_t key = symmetrize_cell ( mirror, reach, d % 3 - 1, d / 3 % 3 - 1, d / 9 - 1 );
			int32_t first = 0;
			int32_t last = cells.count ( );

			while ( first < last ) {

				int32_t middle = ( first + last ) / 2;

				if ( cells [ static_cast < size_t > ( middle ) ].cell < key )
					first = middle + 1;
				else
					last = middle;

			}

			for ( int32_t i = first; i < cells.count ( ) && cells [ static_cast < size_t > ( i ) ].cell == key; i++ ) {

				const float* other = source.data ( ) + cells [ static_cast < size_t > ( i ) ].vertex * 3;
				float dx = other [ 0 ] - mirror [ 0 ];
				float dy = other [ 1 ] - mirror [ 1 ];
				float dz = other [ 2 ] - mirror [ 2 ];
				float distance = dx * dx + dy * dy + dz * dz;

				if ( distance < best_distance ) {

					best_distance = distance;
					best = cells [ static_cast < size_t > ( i ) ].vertex;

				}

			}

		}

		if ( best < 0 )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			at [ k ] = source [ static_cast < size_t > ( best * 3 + k ) ];

		at [ axis ] = -at [ axis ];
		moved++;

	}

	view_out.fill ( static_cast < size_t > ( count ) * 3, 0.0f );

	for ( int32_t v = 0; v < count; v++ )
		source_to_view ( wanted.data ( ) + v * 3, view_out.data ( ) + v * 3 );

	return moved;

}

int32_t models::geometry_doc (assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, int32_t op, float amount, float depth, doc_history::doc_step* step, base::list < geometry_added >& added, base::text& problem, int32_t segments ) {

	added.clear ( );
	problem = base::text ( );

	if ( op < 0 || op >= geometry_op_count || selection.empty ( ) )
		return 0;

	bool by_vertex = op == 4 || op == 5 || op == geometry_normals_op || op == geometry_loopcut_op || op == geometry_fill_op || op == geometry_gridfill_op || op == geometry_collapse_op || op == geometry_dissolve_op || op == geometry_connect_op || op == geometry_rip_op || op == geometry_slide_op || op == geometry_sharp_op || op == geometry_degenerate_op || op == geometry_coarsen_op;
	int32_t meshes = assets::embedded_mesh_count ( doc );
	base::list < geometry_target > targets;

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < assets::topology_call > calls;

		if ( !assets::read_topology_calls ( doc, m, calls ) )
			continue;

		for ( int32_t c = 0; c < calls.count ( ); c++ ) {

			const assets::topology_call& call = calls [ static_cast < size_t > ( c ) ];
			const vertex_span* span = nullptr;

			for ( const vertex_span& candidate : spans )
				if ( candidate.mesh == m && candidate.buffer == call.vertex_buffer )
					span = &candidate;

			if ( !span )
				continue;

			geometry_target target;
			assets::topology_mesh mesh;
			bool any = false;

			target.mesh = m;
			target.call = c;
			target.vertices.fill ( static_cast < size_t > ( span->count ), 0 );

			for ( int32_t index : selection ) {

				if ( index < span->first || index >= span->first + span->count )
					continue;

				target.vertices [ static_cast < size_t > ( index - span->first ) ] = 1;

			}

			if ( !assets::read_topology_mesh ( doc, call, mesh ) )
				continue;

			int32_t face_count = mesh.triangles.count ( ) / 3;

			for ( int32_t f = 0; f < face_count; f++ ) {

				bool all = true;
				bool some = false;

				for ( int32_t k = 0; k < 3; k++ ) {

					uint32_t corner = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];
					bool marked = corner < static_cast < uint32_t > ( target.vertices.count ( ) ) && target.vertices [ corner ];

					all = all && marked;
					some = some || marked;

				}

				target.faces.push ( all ? 1 : 0 );
				any = any || ( by_vertex ? some : all );

			}

			if ( any )
				targets.push ( static_cast < geometry_target&& > ( target ) );

		}

	}

	if ( targets.empty ( ) ) {

		problem = base::text ( by_vertex ? L"no selected vertex is drawn by any draw call" : L"no face has all three corners selected" );

		return 0;

	}

	int32_t control = assets::control_block ( doc );
	int32_t total = 0;

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( const geometry_target& target : targets ) {

		base::list < assets::topology_call > calls;
		assets::topology_mesh mesh;
		assets::topology_edit edit;
		base::list < int32_t > blocks;
		base::list < int32_t > touched;

		if ( !assets::read_topology_calls ( doc, target.mesh, calls ) || target.call >= calls.count ( ) )
			continue;

		const assets::topology_call call = calls [ static_cast < size_t > ( target.call ) ];

		if ( !assets::read_topology_mesh ( doc, call, mesh ) )
			continue;

		int32_t result = op == geometry_normals_op ? 1 : run_geometry_op ( op, mesh, target, amount, depth, edit, problem, segments );

		if ( result <= 0 || !assets::topology_blocks ( doc, call, blocks ) )
			continue;

		if ( step ) {

			for ( int32_t block : blocks ) {

				bool seen = false;

				for ( const doc_history::doc_raw& raw : step->raws )
					seen = seen || raw.block == block;

				if ( seen )
					continue;

				doc_history::doc_raw& raw = step->raws.emplace ( );

				raw.block = block;
				raw.before = doc.blocks [ static_cast < size_t > ( block ) ].raw;

			}

			bool tree_seen = false;

			for ( const doc_history::doc_tree& tree : step->trees )
				tree_seen = tree_seen || tree.block == call.data_block;

			if ( !tree_seen ) {

				doc_history::doc_tree& tree = step->trees.emplace ( );

				tree.block = call.data_block;
				tree.before = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;

			}

			int32_t morph = call.morphs ? assets::morph_block_of ( doc, call.mesh ) : -1;
			bool morph_seen = morph < 0;

			for ( const doc_history::doc_tree& tree : step->trees )
				morph_seen = morph_seen || tree.block == morph;

			if ( !morph_seen ) {

				doc_history::doc_tree& tree = step->trees.emplace ( );

				tree.block = morph;
				tree.before = doc.blocks [ static_cast < size_t > ( morph ) ].tree;

			}

		}

		if ( op == geometry_normals_op ) {

			int32_t written = assets::recompute_normals ( doc, call, target.vertices );

			if ( written <= 0 )
				problem = base::text ( L"the selected vertices have no normals this editor can write" );

			total += written;

			continue;

		}

		if ( !assets::apply_topology ( doc, call, edit, touched, problem ) )
			continue;

		if ( op == geometry_coarsen_op ) {

			base::list < assets::topology_call > fresh_calls;

			if ( assets::read_topology_calls ( doc, target.mesh, fresh_calls ) && target.call < fresh_calls.count ( ) )
				assets::recompute_normals ( doc, fresh_calls [ static_cast < size_t > ( target.call ) ], target.vertices );

		} else if ( op != 3 && op != 4 && op != 7 && op != geometry_degenerate_op ) {

			base::list < assets::topology_call > fresh_calls;
			base::list < uint8_t > which;

			which.fill ( static_cast < size_t > ( mesh.vertex_count + edit.sources.count ( ) ), 0 );

			for ( int32_t v = mesh.vertex_count; v < which.count ( ); v++ )
				which [ static_cast < size_t > ( v ) ] = 1;

			for ( int32_t v = 0; ( op == 6 || op == geometry_sharp_op ) && v < target.vertices.count ( ); v++ )
				which [ static_cast < size_t > ( v ) ] = target.vertices [ static_cast < size_t > ( v ) ];

			if ( assets::read_topology_calls ( doc, target.mesh, fresh_calls ) && target.call < fresh_calls.count ( ) )
				assets::recompute_normals ( doc, fresh_calls [ static_cast < size_t > ( target.call ) ], which );

		}

		if ( !edit.sources.empty ( ) ) {

			geometry_added& made = added.emplace ( );

			made.mesh = target.mesh;
			made.buffer = call.vertex_buffer;
			made.first = mesh.vertex_count;
			made.count = edit.sources.count ( );

		}

		total += result;

	}

	if ( step ) {

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

		for ( doc_history::doc_tree& tree : step->trees )
			tree.after = doc.blocks [ static_cast < size_t > ( tree.block ) ].tree;

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	return total;

}

int32_t models::editor::model_geometry_op ( const wchar_t* name, float amount, float depth, base::writer& note, int32_t segments ) {

	int32_t op = geometry_op_index ( name );

	if ( op < 0 ) {

		note.add ( L"Unknown geometry operation " ).add ( name ? name : L"" ).add ( L"; use extrude, inset, bevel, split, weld, merge, mirror, bridge, flip, normals, loopcut, fill, knife, gridfill, poke, collapse, dissolve, connect, spin, rip, slide, sharp, refine, degenerate, coarsen, symmetrize or snapsymmetry." );

		return 0;

	}

	if ( !model_open || model_selection.empty ( ) || !model_refresh_spans ( ) ) {

		note.add ( L"Select vertices first." );

		return 0;

	}

	if ( op == geometry_snap_symmetry_op ) {

		int32_t code = base::clamp ( static_cast < int32_t > ( amount + 0.5f ), 0, 5 );
		base::list < float > wanted;
		doc_history::doc_step step;
		int32_t moved = 0;
		const wchar_t* axis_names [ 3 ] = { L"x", L"y", L"z" };

		if ( symmetrize_positions ( model_mesh, model_selection, code % 3, code >= 3, wanted ) <= 0 || !set_vertex_positions_doc ( model, model_spans, wanted.data ( ), wanted.count ( ) / 3, &step, moved ) || moved == 0 ) {

			note.add ( L"Nothing changed: the selected vertices on the " ).add ( code >= 3 ? L"+" : L"-" ).add ( axis_names [ code % 3 ] ).add ( L" side already match their mirror, or have none." );

			return 0;

		}

		base::writer label;

		label.add ( L"Snap to symmetry " ).add ( code >= 3 ? L"-" : L"+" ).add ( axis_names [ code % 3 ] ).add ( L" to " ).add ( code >= 3 ? L"+" : L"-" ).add ( axis_names [ code % 3 ] ).add ( L" (" ).number ( moved ).add ( L")" );
		step.label = base::text ( label.text ( ) );
		model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
		model_rebuild ( );
		note.add ( label.text ( ) ).add ( L": " ).number ( moved ).add ( L" vertices moved onto their mirror" );
		redraw ( 2 );

		return moved;

	}

	doc_history::doc_step step;
	base::list < geometry_added > added;
	base::text problem;
	int32_t done = geometry_doc ( model, model_spans, model_selection, op, amount, depth, &step, added, problem, segments );

	if ( done <= 0 ) {

		note.add ( L"Nothing changed" ).add ( problem.get ( ) && *problem.get ( ) ? L": " : L"." ).add ( problem.get ( ) && *problem.get ( ) ? problem.get ( ) : L"" );

		return 0;

	}

	base::writer label;
	wchar_t verb [ 16 ] = { };

	base::copy_text ( geometry_op_names [ op ], verb, 16 );
	verb [ 0 ] = static_cast < wchar_t > ( verb [ 0 ] - L'a' + L'A' );
	label.add ( verb ).add ( L" (" ).number ( done ).add ( L")" );
	step.label = base::text ( label.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	int32_t vertices = 0;

	for ( const geometry_added& item : added )
		vertices += item.count;

	if ( !added.empty ( ) && model_refresh_spans ( ) ) {

		model_selection.clear ( );

		for ( const geometry_added& item : added )
			for ( const vertex_span& span : model_spans )
				if ( span.mesh == item.mesh && span.buffer == item.buffer )
					for ( int32_t k = 0; k < item.count; k++ )
						model_selection.push ( span.first + item.first + k );

	}

	note.add ( label.text ( ) ).add ( L": " ).number ( vertices ).add ( L" new vertices" );

	if ( problem.get ( ) && *problem.get ( ) )
		note.add ( L"; " ).add ( problem.get ( ) );

	redraw ( 2 );

	return done;

}