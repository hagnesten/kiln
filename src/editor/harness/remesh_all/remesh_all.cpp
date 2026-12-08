#ifdef KILN_HARNESS

#include "editor/harness/remesh_all/remesh_all.h"
#include "editor/harness/subdivide_all/subdivide_all.h"
#include "editor/tools/remesh/remesh.h"
#include "editor/shared/harness/harness.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_remesh_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-remesh-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t passed = 0;
	int32_t no_volume = 0;
	int32_t skipped = 0;
	int32_t listed = 0;
	int64_t triangles_before = 0;
	int64_t triangles_after = 0;
	float worst_gap = 0.0f;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"remesh", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) )
			continue;

		if ( models++ % remesh_model_stride )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;

		if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			continue;

		int32_t pick_mesh = -1;
		int32_t pick_call = -1;
		assets::topology_mesh before;

		for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ) && pick_call < 0; m++ ) {

			base::list < assets::topology_call > calls;

			if ( !assets::read_topology_calls ( doc, m, calls ) )
				continue;

			for ( int32_t c = 0; c < calls.count ( ) && pick_call < 0; c++ ) {

				const assets::topology_call& candidate = calls [ static_cast < size_t > ( c ) ];

				if ( candidate.meshlets || candidate.morphs || candidate.count < 3 || candidate.count / 3 > remesh_triangle_cap || !assets::read_topology_mesh ( doc, candidate, before ) )
					continue;

				pick_mesh = m;
				pick_call = c;

			}

		}

		if ( pick_call < 0 ) {

			skipped++;

			continue;

		}

		tested++;

		for ( assets::editable_block& block : doc.blocks )
			block.changed = false;

		base::list < uint8_t > original;
		float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

		assets::save_editable_doc ( doc, original );

		for ( uint32_t corner : before.triangles )
			for ( int32_t k = 0; k < 3; k++ ) {

				float value = before.positions [ static_cast < size_t > ( corner ) * 3 + k ];

				low [ k ] = base::min ( low [ k ], value );
				high [ k ] = base::max ( high [ k ], value );

			}

		assets::remesh_settings settings;
		doc_history::doc_step step;
		models::remesh_totals totals;
		base::text problem;
		const wchar_t* failure = nullptr;

		settings.resolution = remesh_gate_resolution;

		if ( !models::remesh_doc ( doc, pick_mesh, pick_call, -1, assets::boolean_shape ( ), assets::boolean_op::NONE, settings, &step, totals, problem ) ) {

			if ( base::same_text ( problem.get ( ), L"the draw call encloses no volume at this resolution" ) ) {

				no_volume++;
				passed++;

				continue;

			}

			failure = L"remeshing failed";

		}

		base::list < assets::topology_call > calls;
		assets::topology_mesh after;

		if ( !failure && ( !assets::read_topology_calls ( doc, pick_mesh, calls ) || pick_call >= calls.count ( ) || !assets::read_topology_mesh ( doc, calls [ static_cast < size_t > ( pick_call ) ], after ) ) )
			failure = L"the remeshed call cannot be read back";

		if ( !failure && after.triangles.count ( ) != totals.triangles_after * 3 )
			failure = L"the draw call does not hold the remeshed triangles";

		float slack = totals.cell * 1.01f;

		for ( size_t t = 0; !failure && t < after.triangles.count ( ); t++ ) {

			const float* p = after.positions.data ( ) + static_cast < size_t > ( after.triangles [ t ] ) * 3;

			for ( int32_t k = 0; k < 3 && !failure; k++ )
				if ( !( p [ k ] >= low [ k ] - slack && p [ k ] <= high [ k ] + slack ) )
					failure = L"a remeshed vertex lies outside the original bounds";

		}

		if ( !failure && !( totals.worst_gap <= totals.cell * 1e-3f ) ) {

			failure = L"a vertex was not projected onto the original surface";
			problem = base::text ( base::writer ( ).add ( L"gap " ).fixed ( totals.worst_gap, 5 ).add ( L" cell " ).fixed ( totals.cell, 5 ).text ( ) );

		}

		int32_t open_after = failure ? 0 : welded_open_edges ( after.positions.data ( ), after.vertex_count, after.triangles );

		if ( !failure && open_after > 0 ) {

			failure = L"the remeshed surface is not closed";
			problem = base::text ( base::writer ( ).add ( L"open edges " ).number ( open_after ).text ( ) );

		}

		base::list < uint8_t > saved;
		assets::editable_doc reloaded;
		assets::editable_compare compared;

		if ( !failure && ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
			failure = L"the remeshed model does not reload identically";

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
				failure = L"the remesh does not undo exactly";

		}

		if ( failure ) {

			if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( problem.get ( ) ? L" " : L"" ).add ( problem.get ( ) ? problem.get ( ) : L"" ) );

			continue;

		}

		passed++;
		triangles_before += before.triangles.count ( ) / 3;
		triangles_after += after.triangles.count ( ) / 3;
		worst_gap = base::max ( worst_gap, totals.worst_gap );

	}

	append ( report, base::writer ( ).add ( L"models " ).number ( models ).add ( L" every " ).number ( remesh_model_stride ).add ( L"th with a plain draw call of up to " ).number ( remesh_triangle_cap ).add ( L" triangles " ).number ( tested ).add ( L" voxel-remeshed at " ).number ( remesh_gate_resolution ).add ( L" cells into a closed surface with every vertex on the original surface and inside its bounds, an identical reload and an exact undo " ).number ( passed ).add ( L" (open sheets with no volume refused cleanly " ).number ( no_volume ).add ( L") triangles " ).number ( triangles_before ).add ( L" to " ).number ( triangles_after ).add ( L" worst gap " ).fixed ( worst_gap, 6 ).add ( L" skipped " ).number ( skipped ) );
	write_text ( out_path, report );

	return true;

}

#endif