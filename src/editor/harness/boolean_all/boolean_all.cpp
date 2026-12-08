#ifdef KILN_HARNESS

#include "editor/harness/boolean_all/boolean_all.h"
#include "editor/harness/remesh_all/remesh_all.h"
#include "editor/harness/subdivide_all/subdivide_all.h"
#include "editor/tools/remesh/remesh.h"
#include "editor/shared/harness/harness.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_boolean_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-boolean-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t runs = 0;
	int32_t passed = 0;
	int32_t emptied = 0;
	int32_t listed = 0;
	int64_t shape_vertices = 0;
	float worst_gap = 0.0f;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"boolean", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		if ( models++ % boolean_model_stride )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc first;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), first ) )
			continue;

		int32_t pick_mesh = -1;
		int32_t pick_call = -1;
		assets::topology_mesh before;

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( first ) && pick_call < 0; m++ ) {

			base::list < assets::topology_call > calls;

			if ( !assets::read_topology_calls ( first, m, calls ) )
				continue;

			for ( int32_t c = 0; c < calls.count ( ) && pick_call < 0; c++ ) {

				const assets::topology_call& candidate = calls [ static_cast < size_t > ( c ) ];

				if ( candidate.meshlets || candidate.morphs || candidate.count < 3 || candidate.count / 3 > remesh_triangle_cap || !assets::read_topology_mesh ( first, candidate, before ) )
					continue;

				pick_mesh = m;
				pick_call = c;

			}

		}

		if ( pick_call < 0 )
			continue;

		tested++;

		float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		for ( uint32_t corner : before.triangles )
			for ( int32_t k = 0; k < 3; k++ ) {

				float value = before.positions [ static_cast < size_t > ( corner ) * 3 + k ];

				low [ k ] = base::min ( low [ k ], value );
				high [ k ] = base::max ( high [ k ], value );

			}

		float extent = base::max ( high [ 0 ] - low [ 0 ], base::max ( high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] ) );

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			assets::editable_doc doc;
			assets::boolean_shape shape;
			assets::boolean_op op = pass == 0 ? assets::boolean_op::SUBTRACT : assets::boolean_op::UNION;

			assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc );

			for ( assets::editable_block& block : doc.blocks )
				block.changed = false;

			if ( pass == 0 ) {

				shape.kind = assets::shape_kind::SPHERE;
				shape.size [ 0 ] = extent * 0.3f;

				for ( int32_t k = 0; k < 3; k++ )
					shape.center [ k ] = high [ k ];

			} else {

				shape.kind = assets::shape_kind::BOX;

				for ( int32_t k = 0; k < 3; k++ ) {

					shape.center [ k ] = low [ k ];
					shape.size [ k ] = extent * 0.2f;

				}

			}

			base::list < uint8_t > original;

			assets::save_editable_doc ( doc, original );
			runs++;

			assets::remesh_settings settings;
			doc_history::doc_step step;
			models::remesh_totals totals;
			base::text problem;
			const wchar_t* failure = nullptr;

			settings.resolution = boolean_gate_resolution;

			if ( !models::remesh_doc ( doc, pick_mesh, pick_call, -1, shape, op, settings, &step, totals, problem ) ) {

				if ( base::same_text ( problem.get ( ), L"the boolean leaves no volume at this resolution" ) ) {

					emptied++;
					passed++;

					continue;

				}

				failure = L"the boolean failed";

			}

			base::list < assets::topology_call > calls;
			assets::topology_mesh after;

			if ( !failure && ( !assets::read_topology_calls ( doc, pick_mesh, calls ) || pick_call >= calls.count ( ) || !assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( pick_call ) ], after ) ) )
				failure = L"the combined call cannot be read back";

			float slack = totals.cell * 1e-3f + extent * 1e-5f;

			if ( !failure && !( totals.worst_gap <= slack ) ) {

				failure = L"a vertex is not on the original surface or the shape";
				problem = base::text ( base::writer ( ).add ( L"gap " ).fixed ( totals.worst_gap, 5 ).text ( ) );

			}

			for ( size_t t = 0; !failure && t < after.triangles.count ( ); t++ ) {

				const float* p = after.positions.data ( ) + static_cast < size_t > ( after.triangles [ t ] ) * 3;

				if ( pass == 0 && assets::shape_distance ( shape, p ) < -slack )
					failure = L"a vertex lies inside the subtracted sphere";

				for ( int32_t k = 0; k < 3 && !failure; k++ ) {

					float lo = pass == 0 ? low [ k ] : base::min ( low [ k ], shape.center [ k ] - shape.size [ k ] );
					float hi = pass == 0 ? high [ k ] : base::max ( high [ k ], shape.center [ k ] + shape.size [ k ] );

					if ( !( p [ k ] >= lo - totals.cell * 1.01f && p [ k ] <= hi + totals.cell * 1.01f ) )
						failure = L"a vertex lies outside the combined bounds";

				}

			}

			int32_t open_after = failure ? 0 : welded_open_edges ( after.positions.data ( ), after.vertex_count, after.triangles );

			if ( !failure && open_after > 0 ) {

				failure = L"the combined surface is not closed";
				problem = base::text ( base::writer ( ).add ( L"open edges " ).number ( open_after ).text ( ) );

			}

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			if ( !failure && ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
				failure = L"the combined model does not reload identically";

			if ( !failure ) {

				doc_history::history history;
				base::list < uint8_t > restored;

				history.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );
				history.undo ( doc );
				assets::save_editable_doc ( doc, restored );

				bool same = restored.count ( ) == original.count ( );

				for ( size_t b = 0; same && b < restored.count ( ); b++ )
					same = restored [ b ] == original [ b ];

				if ( !same )
					failure = L"the boolean does not undo exactly";

			}

			if ( failure ) {

				if ( listed++ < 30 )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( pass == 0 ? L"subtract " : L"union " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( problem.get ( ) ? L" " : L"" ).add ( problem.get ( ) ? problem.get ( ) : L"" ) );

				continue;

			}

			passed++;
			shape_vertices += totals.on_shape;
			worst_gap = base::max ( worst_gap, totals.worst_gap );

		}

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" every " ).number ( boolean_model_stride ).add ( L"th with a plain draw call " ).number ( tested ).add ( L" runs (a sphere subtracted at one corner, a box added at the other) " ).number ( runs ).add ( L" closed, on the original surface or the shape, outside the subtracted sphere, inside the combined bounds, identical on reload and exact on undo " ).number ( passed ).add ( L" (left with no volume " ).number ( emptied ).add ( L") vertices on the shapes " ).number ( shape_vertices ).add ( L" worst gap " ).fixed ( worst_gap, 6 ) );
	write_text ( out_path, report );

	return true;

}

#endif