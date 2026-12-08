#ifdef KILN_HARNESS

#include "editor/harness/poly_all/poly_all.h"
#include "editor/harness/subdivide_all/subdivide_all.h"
#include "editor/shared/harness/harness.h"
#include "assets/poly_loops/poly_loops.h"
#include "assets/model_build/model_build.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void harness::apply_edit_to_mesh ( const assets::topology_mesh& mesh, const assets::topology_edit& edit, assets::topology_mesh& out ) {

	out.positions = mesh.positions;

	for ( float value : edit.positions )
		out.positions.push ( value );

	out.triangles = edit.triangles;
	out.vertex_count = mesh.vertex_count + edit.sources.count ( );

}

bool harness::model_poly_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-poly-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	int32_t checks = 0;
	int32_t passed = 0;

	auto to_mesh = [ ] ( const assets::build_part& part, assets::topology_mesh& out ) {

		out.positions = part.positions;
		out.triangles = part.triangles;
		out.vertex_count = part.positions.count ( ) / 3;

	};

	auto open_edges = [ ] ( const assets::topology_mesh& mesh ) {

		return welded_open_edges ( mesh.positions.data ( ), mesh.vertex_count, mesh.triangles );

	};

	auto check = [ & ] ( bool good, const wchar_t* what ) {

		checks++;

		if ( good )
			passed++;
		else
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( what ) );

	};

	{

		assets::build_part part;
		assets::topology_mesh plane;
		assets::poly_quads quads;
		int32_t paired = 0;

		assets::build_plane ( 32.0f, 8, nullptr, part );
		to_mesh ( part, plane );
		assets::find_quads ( plane, quads );

		for ( int32_t p : quads.partner )
			paired += p >= 0 ? 1 : 0;

		check ( paired == plane.triangles.count ( ) / 3, L"the 8 by 8 plane does not pair into 64 quads" );

		int32_t a = 4 * 9 + 4;
		int32_t b = 5 * 9 + 4;
		base::list < int32_t > loop;
		base::list < int32_t > ring;
		base::list < int32_t > sides;

		check ( assets::edge_loop ( plane, quads, a, b, loop ) && loop.count ( ) == 9, L"an interior plane edge does not loop across the whole plane" );
		check ( assets::edge_ring ( plane, quads, a, b, ring, sides ) && ring.count ( ) == 8, L"an interior plane edge does not ring across 8 quads" );

		assets::topology_edit edit;
		assets::topology_mesh after;
		base::text problem;
		int32_t before_open = open_edges ( plane );

		check ( assets::loop_cut ( plane, a, b, 2, edit, problem ) == 8, L"a double loop cut on the plane does not cut 8 quads" );
		apply_edit_to_mesh ( plane, edit, after );
		check ( after.triangles.count ( ) / 3 == plane.triangles.count ( ) / 3 + 32 && edit.sources.count ( ) == 18, L"a double loop cut on the plane adds the wrong triangles or vertices" );
		check ( open_edges ( after ) == before_open + 4, L"a double loop cut on the plane changes its border beyond the four split edges" );

	}

	{

		assets::build_part part;
		assets::topology_mesh box;
		const float half [ 3 ] = { 16.0f, 16.0f, 16.0f };
		assets::topology_edit edit;
		assets::topology_mesh after;
		base::text problem;

		assets::build_box ( half, nullptr, part );
		to_mesh ( part, box );

		int32_t cut = assets::loop_cut ( box, part.triangles [ 0 ], part.triangles [ 1 ], 1, edit, problem );

		apply_edit_to_mesh ( box, edit, after );
		check ( cut == 4 && after.triangles.count ( ) == 60 && open_edges ( after ) == 0, L"a loop cut around the box does not cut its four sides into a closed box" );

	}

	{

		assets::build_part part;
		assets::topology_mesh sphere;
		assets::topology_mesh holed;
		assets::topology_edit edit;
		assets::topology_mesh after;
		base::text problem;
		base::list < uint8_t > picked;

		assets::build_sphere ( 16.0f, 16, 32, nullptr, part );
		to_mesh ( part, sphere );
		holed.positions = sphere.positions;
		holed.vertex_count = sphere.vertex_count;

		for ( int32_t t = 0; t + 2 < sphere.triangles.count ( ); t += 3 ) {

			bool top = true;

			for ( int32_t k = 0; k < 3; k++ )
				top = top && sphere.positions [ static_cast < size_t > ( sphere.triangles [ static_cast < size_t > ( t + k ) ] ) * 3 + 2 ] > 12.0f;

			if ( !top )
				for ( int32_t k = 0; k < 3; k++ )
					holed.triangles.push ( sphere.triangles [ static_cast < size_t > ( t + k ) ] );

		}

		picked.fill ( static_cast < size_t > ( holed.vertex_count ), 0 );

		for ( int32_t v = 0; v < holed.vertex_count; v++ )
			picked [ static_cast < size_t > ( v ) ] = holed.positions [ static_cast < size_t > ( v ) * 3 + 2 ] > 10.0f ? 1 : 0;

		int32_t holes = assets::fill_holes ( holed, picked, edit, problem );

		apply_edit_to_mesh ( holed, edit, after );
		check ( open_edges ( holed ) > 0 && holes == 1 && open_edges ( after ) == 0, L"the hole cut in the top of the sphere is not filled closed" );

		base::list < uint8_t > every;
		assets::topology_edit knife;
		assets::topology_mesh sliced;

		every.fill ( static_cast < size_t > ( sphere.triangles.count ( ) / 3 ), 1 );

		int32_t cut = assets::knife_plane ( sphere, every, 2, 3.3f, knife, problem );
		bool on_plane = true;

		for ( int32_t i = 0; i + 2 < knife.positions.count ( ); i += 3 )
			on_plane = on_plane && knife.positions [ static_cast < size_t > ( i + 2 ) ] == 3.3f;

		apply_edit_to_mesh ( sphere, knife, sliced );
		check ( cut == 64 && on_plane && open_edges ( sliced ) == 0 && sliced.triangles.count ( ) / 3 == sphere.triangles.count ( ) / 3 + 2 * cut, L"the knife across the sphere does not split one band of 64 triangles on its plane into a closed sphere" );

	}

	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t cut_ok = 0;
	int32_t knife_ok = 0;
	int32_t listed = 0;
	int64_t quads_cut = 0;
	int64_t triangles_sliced = 0;

	if ( !base::same_text ( archive_path, L"none" ) && platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"poly", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || models++ % poly_model_stride )
				continue;

			base::list < uint8_t > bytes;
			assets::editable_doc doc;

			if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
				continue;

			assets::topology_mesh mesh;
			assets::topology_call picked_call;
			bool found = false;

			for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ) && !found; m++ ) {

				base::list < assets::topology_call > calls;

				if ( !assets::read_topology_calls ( doc, m, calls ) )
					continue;

				for ( const assets::topology_call& call : calls )
					if ( !found && !call.meshlets && !call.morphs && call.count >= 6 && call.count / 3 <= poly_triangle_cap && assets::read_topology_mesh ( doc, call, mesh ) ) {

						found = true;
						picked_call = call;

					}

			}

			if ( !found )
				continue;

			assets::poly_quads quads;
			int32_t seed = -1;

			assets::find_quads ( mesh, quads );

			for ( int32_t t = 0; t < quads.partner.count ( ) && seed < 0; t++ )
				if ( quads.partner [ static_cast < size_t > ( t ) ] > t )
					seed = t;

			if ( seed < 0 )
				continue;

			tested++;

			int32_t corners [ 4 ];
			const wchar_t* failure = nullptr;
			int32_t before_open = open_edges ( mesh );

			assets::quad_corners ( mesh, quads, seed, corners );

			assets::topology_edit edit;
			assets::topology_mesh after;
			base::text problem;
			int32_t cut = assets::loop_cut ( mesh, corners [ 0 ], corners [ 1 ], 1, edit, problem );

			apply_edit_to_mesh ( mesh, edit, after );

			if ( cut <= 0 )
				failure = L"the loop cut found no ring";
			else if ( after.triangles.count ( ) < mesh.triangles.count ( ) + cut * 6 )
				failure = L"the loop cut added the wrong number of triangles";
			else if ( open_edges ( after ) > before_open + 2 )
				failure = L"the loop cut opened the mesh";

			if ( !failure ) {

				assets::editable_doc changed = doc;
				base::list < int32_t > blocks;
				base::list < uint8_t > saved;
				assets::editable_doc reloaded;
				assets::editable_compare compared;

				if ( !assets::apply_topology ( changed, picked_call, edit, blocks, problem ) || !assets::save_editable_doc ( changed, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( changed, reloaded, compared ) )
					failure = L"the cut model does not apply, save and reload identically";

			}

			if ( failure ) {

				if ( listed++ < 30 )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( L" open " ).number ( before_open ).add ( L" to " ).number ( open_edges ( after ) ).add ( L" ring " ).number ( cut ).add ( L" triangles " ).number ( mesh.triangles.count ( ) / 3 ).add ( L" to " ).number ( after.triangles.count ( ) / 3 ) );

			} else {

				cut_ok++;
				quads_cut += cut;

			}

			float low = 1e30f;
			float high = -1e30f;

			for ( uint32_t corner : mesh.triangles ) {

				low = base::min ( low, mesh.positions [ static_cast < size_t > ( corner ) * 3 + 2 ] );
				high = base::max ( high, mesh.positions [ static_cast < size_t > ( corner ) * 3 + 2 ] );

			}

			float offset = low + ( high - low ) * 0.4637f;
			base::list < uint8_t > every;
			assets::topology_edit knife;
			assets::topology_mesh sliced;

			every.fill ( static_cast < size_t > ( mesh.triangles.count ( ) / 3 ), 1 );

			int32_t sliced_count = assets::knife_plane ( mesh, every, 2, offset, knife, problem );
			bool on_plane = true;

			for ( int32_t k = 0; k + 2 < knife.positions.count ( ); k += 3 )
				on_plane = on_plane && knife.positions [ static_cast < size_t > ( k + 2 ) ] == offset;

			apply_edit_to_mesh ( mesh, knife, sliced );

			if ( on_plane && sliced.triangles.count ( ) >= mesh.triangles.count ( ) + sliced_count * 3 && sliced.triangles.count ( ) <= mesh.triangles.count ( ) + sliced_count * 6 && open_edges ( sliced ) <= before_open + sliced_count * 2 ) {

				knife_ok++;
				triangles_sliced += sliced_count;

			} else if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL the knife left vertices off its plane or opened the mesh " ).add ( entry.path.get ( ) ) );

		}

	}

	append ( report, base::writer ( ).add ( L"primitive checks " ).number ( checks ).add ( L" passed " ).number ( passed ).add ( L" | models " ).number ( models ).add ( L" every " ).number ( poly_model_stride ).add ( L"th with quads " ).number ( tested ).add ( L" loop cut, applied, saved and reloaded identically " ).number ( cut_ok ).add ( L" (" ).number ( quads_cut ).add ( L" quads cut) knife across the middle with every new vertex on the plane " ).number ( knife_ok ).add ( L" (" ).number ( triangles_sliced ).add ( L" triangles split)" ) );
	write_text ( out_path, report );

	return true;

}

#endif