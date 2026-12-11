#ifdef KILN_HARNESS

#include "editor/harness/modeling_all/modeling_all.h"
#include "editor/harness/poly_all/poly_all.h"
#include "editor/harness/subdivide_all/subdivide_all.h"
#include "editor/shared/harness/harness.h"
#include "editor/views/transform_gizmo/transform_gizmo.h"
#include "assets/poly_bevel/poly_bevel.h"
#include "assets/grid_fill/grid_fill.h"
#include "assets/mesh_ops/mesh_ops.h"
#include "assets/select_modes/select_modes.h"
#include "assets/model_build/model_build.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/sort/sort.h"

bool harness::model_modeling_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-modeling-all" );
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

	auto keyed_open_edges = [ ] ( const base::list < int32_t >& keys, const base::list < uint32_t >& triangles ) {

		base::list < uint64_t > edges;

		for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 )
			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t a = keys [ triangles [ static_cast < size_t > ( t + k ) ] ];
				int32_t b = keys [ triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ];

				if ( a != b )
					edges.push ( assets::edge_key ( a, b ) );

			}

		base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t x, uint64_t y ) { return x < y; } );

		int32_t open = 0;

		for ( int32_t i = 0; i < edges.count ( ); ) {

			int32_t j = i;

			while ( j < edges.count ( ) && edges [ static_cast < size_t > ( j ) ] == edges [ static_cast < size_t > ( i ) ] )
				j++;

			open += j - i == 1 ? 1 : 0;
			i = j;

		}

		return open;

	};

	auto source_keys = [ ] ( const assets::topology_mesh& mesh, const assets::topology_edit& edit, base::list < int32_t >& keys ) {

		base::list < int32_t > canon;
		base::list < int32_t > order;
		int32_t added = edit.sources.count ( );

		assets::canonical_vertices ( mesh, canon );
		keys = canon;

		for ( int32_t j = 0; j < added; j++ ) {

			order.push ( j );
			keys.push ( mesh.vertex_count + j );

		}

		auto less = [ & ] ( int32_t a, int32_t b ) {

			int32_t ca = canon [ static_cast < size_t > ( edit.sources [ static_cast < size_t > ( a ) ] ) ];
			int32_t cb = canon [ static_cast < size_t > ( edit.sources [ static_cast < size_t > ( b ) ] ) ];

			if ( ca != cb )
				return ca < cb;

			for ( int32_t k = 0; k < 3; k++ ) {

				float pa = edit.positions [ static_cast < size_t > ( a ) * 3 + static_cast < size_t > ( k ) ];
				float pb = edit.positions [ static_cast < size_t > ( b ) * 3 + static_cast < size_t > ( k ) ];

				if ( pa != pb )
					return pa < pb;

			}

			return a < b;

		};

		auto same = [ & ] ( int32_t a, int32_t b ) {

			if ( canon [ static_cast < size_t > ( edit.sources [ static_cast < size_t > ( a ) ] ) ] != canon [ static_cast < size_t > ( edit.sources [ static_cast < size_t > ( b ) ] ) ] )
				return false;

			for ( int32_t k = 0; k < 3; k++ )
				if ( edit.positions [ static_cast < size_t > ( a ) * 3 + static_cast < size_t > ( k ) ] != edit.positions [ static_cast < size_t > ( b ) * 3 + static_cast < size_t > ( k ) ] )
					return false;

			return true;

		};

		base::sort ( order.data ( ), order.count ( ), less );

		for ( int32_t i = 1; i < order.count ( ); i++ ) {

			int32_t previous = order [ static_cast < size_t > ( i - 1 ) ];
			int32_t current = order [ static_cast < size_t > ( i ) ];

			if ( same ( previous, current ) )
				keys [ static_cast < size_t > ( mesh.vertex_count + current ) ] = keys [ static_cast < size_t > ( mesh.vertex_count + previous ) ];

		}

	};

	auto top_faces = [ ] ( const assets::topology_mesh& mesh, float above, base::list < uint8_t >& faces ) {

		faces.clear ( );

		for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

			bool top = true;

			for ( int32_t k = 0; k < 3; k++ )
				top = top && mesh.positions [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + k ) ] ) * 3 + 2 ] > above;

			faces.push ( top ? 1 : 0 );

		}

	};

	{

		float insets [ 6 ];
		float heights [ 6 ];
		float remaining = 1.0f;
		float rise = 0.0f;

		assets::bevel_steps ( 0.4f, 3.0f, 6, insets, heights );

		for ( int32_t i = 0; i < 6; i++ ) {

			remaining *= 1.0f - insets [ i ];
			rise += heights [ i ];

		}

		check ( math::abs ( 1.0f - remaining - 0.4f ) < 1e-5f && math::abs ( rise - 3.0f ) < 1e-5f, L"six bevel steps do not add up to the asked width and height" );

	}

	{

		assets::build_part part;
		assets::topology_mesh box;
		const float half [ 3 ] = { 16.0f, 16.0f, 16.0f };
		base::list < uint8_t > faces;
		assets::topology_edit edit;
		assets::topology_mesh after;
		base::text problem;

		assets::build_box ( half, nullptr, part );
		to_mesh ( part, box );
		top_faces ( box, 15.0f, faces );

		int32_t made = assets::bevel_faces ( box, faces, 0.3f, 4.0f, 4, edit, problem );

		apply_edit_to_mesh ( box, edit, after );

		bool top_exact = true;
		int32_t top_count = 0;

		for ( int32_t f = 0; f < faces.count ( ); f++ ) {

			if ( !faces [ static_cast < size_t > ( f ) ] )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				float z = after.positions [ static_cast < size_t > ( after.triangles [ static_cast < size_t > ( f * 3 + k ) ] ) * 3 + 2 ];

				top_exact = top_exact && math::abs ( z - 20.0f ) < 1e-4f;
				top_count++;

			}

		}

		check ( made > 0 && open_edges ( after ) == 0 && edit.sources.count ( ) == 16 && after.triangles.count ( ) / 3 == 12 + 32 && top_exact && top_count == 6, L"a four-segment bevel of the box top does not give a closed box with four rings and the top 4 units up" );

		bool profile = true;

		for ( int32_t s = 0; s < 4; s++ ) {

			float expected = 16.0f + 4.0f * math::sin ( static_cast < float > ( s + 1 ) * 1.5707963f / 4.0f );

			for ( int32_t k = 0; k < 4; k++ )
				profile = profile && math::abs ( edit.positions [ static_cast < size_t > ( s * 4 + k ) * 3 + 2 ] - expected ) < 1e-3f;

		}

		check ( profile, L"the bevel rings do not follow the quarter-circle profile" );

	}

	{

		assets::build_part part;
		assets::topology_mesh plane;
		assets::topology_mesh holed;
		base::list < uint8_t > picked;
		assets::topology_edit edit;
		assets::topology_mesh after;
		base::text problem;

		assets::build_plane ( 16.0f, 4, nullptr, part );
		to_mesh ( part, plane );
		holed.positions = plane.positions;
		holed.vertex_count = plane.vertex_count;

		for ( int32_t t = 0; t + 2 < plane.triangles.count ( ); t += 3 ) {

			float cx = 0.0f;
			float cy = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				cx += plane.positions [ static_cast < size_t > ( plane.triangles [ static_cast < size_t > ( t + k ) ] ) * 3 ] / 3.0f;
				cy += plane.positions [ static_cast < size_t > ( plane.triangles [ static_cast < size_t > ( t + k ) ] ) * 3 + 1 ] / 3.0f;

			}

			if ( math::abs ( cx ) > 8.0f || math::abs ( cy ) > 8.0f )
				for ( int32_t k = 0; k < 3; k++ )
					holed.triangles.push ( plane.triangles [ static_cast < size_t > ( t + k ) ] );

		}

		picked.fill ( static_cast < size_t > ( holed.vertex_count ), 0 );

		for ( int32_t v = 0; v < holed.vertex_count; v++ )
			picked [ static_cast < size_t > ( v ) ] = math::abs ( holed.positions [ static_cast < size_t > ( v ) * 3 ] ) < 8.1f && math::abs ( holed.positions [ static_cast < size_t > ( v ) * 3 + 1 ] ) < 8.1f ? 1 : 0;

		int32_t filled = assets::grid_fill ( holed, picked, 0, edit, problem );

		apply_edit_to_mesh ( holed, edit, after );

		bool centered = edit.positions.count ( ) == 3 && math::abs ( edit.positions [ 0 ] ) < 1e-4f && math::abs ( edit.positions [ 1 ] ) < 1e-4f && math::abs ( edit.positions [ 2 ] - plane.positions [ 2 ] ) < 1e-4f;

		check ( holed.triangles.count ( ) == plane.triangles.count ( ) - 24 && filled == 1 && centered && after.triangles.count ( ) == plane.triangles.count ( ) && open_edges ( after ) == open_edges ( plane ), L"grid filling the square hole in the plane does not give back a 4 by 4 grid with one new vertex at the center" );

		assets::build_part ball_part;
		assets::topology_mesh sphere;
		assets::topology_mesh sphere_holed;
		assets::topology_edit sphere_edit;
		assets::topology_mesh sphere_after;
		base::list < uint8_t > sphere_picked;

		assets::build_sphere ( 16.0f, 16, 32, nullptr, ball_part );
		to_mesh ( ball_part, sphere );
		sphere_holed.positions = sphere.positions;
		sphere_holed.vertex_count = sphere.vertex_count;

		for ( int32_t t = 0; t + 2 < sphere.triangles.count ( ); t += 3 ) {

			bool top = true;

			for ( int32_t k = 0; k < 3; k++ )
				top = top && sphere.positions [ static_cast < size_t > ( sphere.triangles [ static_cast < size_t > ( t + k ) ] ) * 3 + 2 ] > 12.0f;

			if ( !top )
				for ( int32_t k = 0; k < 3; k++ )
					sphere_holed.triangles.push ( sphere.triangles [ static_cast < size_t > ( t + k ) ] );

		}

		sphere_picked.fill ( static_cast < size_t > ( sphere_holed.vertex_count ), 0 );

		for ( int32_t v = 0; v < sphere_holed.vertex_count; v++ )
			sphere_picked [ static_cast < size_t > ( v ) ] = sphere_holed.positions [ static_cast < size_t > ( v ) * 3 + 2 ] > 10.0f ? 1 : 0;

		int32_t sphere_filled = assets::grid_fill ( sphere_holed, sphere_picked, 0, sphere_edit, problem );

		apply_edit_to_mesh ( sphere_holed, sphere_edit, sphere_after );
		check ( sphere_filled == 1 && open_edges ( sphere_after ) == 0 && !sphere_edit.sources.empty ( ), L"grid filling the hole in the sphere's top does not close it with a grid" );

	}

	{

		assets::build_part part;
		assets::topology_mesh box;
		const float half [ 3 ] = { 8.0f, 8.0f, 8.0f };
		base::list < uint8_t > every;
		assets::topology_edit edit;
		assets::topology_mesh after;

		assets::build_box ( half, nullptr, part );
		to_mesh ( part, box );
		every.fill ( static_cast < size_t > ( box.vertex_count ), 1 );
		assets::weld_vertices ( box, every, 0.01f, edit );
		apply_edit_to_mesh ( box, edit, after );

		base::list < uint8_t > used;
		int32_t distinct = 0;

		used.fill ( static_cast < size_t > ( after.vertex_count ), 0 );

		for ( uint32_t corner : after.triangles )
			if ( corner < static_cast < uint32_t > ( used.count ( ) ) && !used [ corner ] ) {

				used [ corner ] = 1;
				distinct++;

			}

		check ( box.vertex_count > 8 && distinct == 8 && after.triangles.count ( ) == box.triangles.count ( ) && open_edges ( after ) == 0, L"merging the box by distance does not leave 8 shared corners" );

	}

	{

		assets::build_part part;
		assets::topology_mesh plane;

		assets::build_plane ( 16.0f, 4, nullptr, part );
		to_mesh ( part, plane );

		uint32_t first [ 3 ] = { plane.triangles [ 0 ], plane.triangles [ 1 ], plane.triangles [ 2 ] };
		int32_t lone = -1;

		for ( int32_t v = 0; v < plane.vertex_count && lone < 0; v++ ) {

			bool shares = false;

			for ( int32_t t = 0; t + 2 < plane.triangles.count ( ); t += 3 )
				for ( int32_t k = 0; k < 3; k++ )
					if ( plane.triangles [ static_cast < size_t > ( t + k ) ] == static_cast < uint32_t > ( v ) )
						for ( uint32_t f : first )
							for ( int32_t j = 0; j < 3; j++ )
								shares = shares || plane.triangles [ static_cast < size_t > ( t + j ) ] == f;

			if ( !shares )
				lone = v;

		}

		base::list < int32_t > picks;
		base::list < int32_t > edge_pick;
		base::list < int32_t > face_pick;

		for ( uint32_t f : first )
			picks.push ( static_cast < int32_t > ( f ) );

		picks.push ( lone );
		edge_pick = picks;
		face_pick = picks;

		int32_t edges = assets::filter_selection ( plane.triangles.data ( ), plane.triangles.count ( ), plane.vertex_count, assets::select_edge, edge_pick );
		int32_t faces = assets::filter_selection ( plane.triangles.data ( ), plane.triangles.count ( ), plane.vertex_count, assets::select_face, face_pick );

		check ( lone >= 0 && edges == 3 && faces == 3, L"edge and face selection do not drop a vertex that touches no picked edge or face" );

		base::list < int32_t > pair;

		pair.push ( static_cast < int32_t > ( first [ 0 ] ) );
		pair.push ( static_cast < int32_t > ( first [ 1 ] ) );

		base::list < int32_t > pair_face = pair;

		check ( assets::filter_selection ( plane.triangles.data ( ), plane.triangles.count ( ), plane.vertex_count, assets::select_edge, pair ) == 2 && assets::filter_selection ( plane.triangles.data ( ), plane.triangles.count ( ), plane.vertex_count, assets::select_face, pair_face ) == 0, L"two vertices of one edge do not count as an edge but no face" );

	}

	{

		float offset [ 3 ];
		float rotate [ 3 ];
		float scale = 1.0f;

		models::gizmo_amounts ( 1, 2, math::vec2 ( 27.0f, 3.0f ), math::vec2 ( 1.0f, 0.0f ), 10.0f, false, offset, rotate, scale );

		bool moved = math::abs ( offset [ 2 ] - 2.7f ) < 1e-5f && offset [ 0 ] == 0.0f && offset [ 1 ] == 0.0f;

		models::gizmo_amounts ( 1, 2, math::vec2 ( 27.0f, 3.0f ), math::vec2 ( 1.0f, 0.0f ), 10.0f, true, offset, rotate, scale );
		moved = moved && offset [ 2 ] == 3.0f;
		models::gizmo_amounts ( 2, 0, math::vec2 ( 0.0f, 40.0f ), math::vec2 ( 1.0f, 0.0f ), 10.0f, true, offset, rotate, scale );

		bool turned = rotate [ 0 ] == 15.0f;

		models::gizmo_amounts ( 3, 1, math::vec2 ( 0.0f, -50.0f ), math::vec2 ( 0.0f, -1.0f ), 10.0f, false, offset, rotate, scale );

		bool grown = math::abs ( scale - 1.5f ) < 1e-5f;

		check ( moved && turned && grown, L"gizmo drags do not turn into the right move, turn and scale" );

	}

	platform::mapping map;
	assets::asset_archive archive;
	int32_t models_seen = 0;
	int32_t tested = 0;
	int32_t bevel_ok = 0;
	int32_t modes_ok = 0;
	int32_t listed = 0;
	int32_t refused = 0;
	int64_t walls_made = 0;

	if ( !base::same_text ( archive_path, L"none" ) && platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"modeling", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || models_seen++ % modeling_model_stride )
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
					if ( !found && !call.meshlets && !call.morphs && call.count >= 6 && call.count / 3 <= modeling_triangle_cap && assets::read_topology_mesh ( doc, call, mesh ) ) {

						found = true;
						picked_call = call;

					}

			}

			if ( !found )
				continue;

			float low = 1e30f;
			float high = -1e30f;

			for ( uint32_t corner : mesh.triangles ) {

				low = base::min ( low, mesh.positions [ static_cast < size_t > ( corner ) * 3 + 2 ] );
				high = base::max ( high, mesh.positions [ static_cast < size_t > ( corner ) * 3 + 2 ] );

			}

			base::list < uint8_t > faces;
			int32_t selected = 0;

			top_faces ( mesh, low + ( high - low ) * 0.7f, faces );

			for ( uint8_t f : faces )
				selected += f;

			if ( !selected )
				continue;

			tested++;

			const wchar_t* failure = nullptr;
			assets::topology_edit edit;
			assets::topology_mesh after;
			base::text problem;
			int32_t made = assets::bevel_faces ( mesh, faces, 0.2f, ( high - low ) * 0.05f + 0.1f, 3, edit, problem );
			int32_t walls = made - selected * 3;
			base::list < int32_t > keys;
			base::list < int32_t > canon;

			apply_edit_to_mesh ( mesh, edit, after );
			assets::canonical_vertices ( mesh, canon );
			source_keys ( mesh, edit, keys );

			int32_t before_open = keyed_open_edges ( canon, mesh.triangles );
			int32_t after_open = keyed_open_edges ( keys, after.triangles );

			bool finite = true;

			for ( float value : edit.positions )
				finite = finite && value == value && value > -1e9f && value < 1e9f;

			bool refused_now = made <= 0 && problem.get ( ) && base::same_text ( problem.get ( ), L"the selection touches an edge shared by more than two faces" );

			if ( refused_now )
				refused++;
			else if ( made <= 0 )
				failure = L"the bevel changed nothing";
			else if ( !finite )
				failure = L"the bevel made a position that is not finite";
			else if ( after.triangles.count ( ) / 3 != mesh.triangles.count ( ) / 3 + walls )
				failure = L"the bevel added the wrong number of triangles";
			else if ( after_open != before_open )
				failure = L"the bevel opened or closed edges";

			if ( !failure && !refused_now ) {

				assets::editable_doc changed = doc;
				base::list < int32_t > blocks;
				base::list < uint8_t > saved;
				assets::editable_doc reloaded;
				assets::editable_compare compared;

				if ( !assets::apply_topology ( changed, picked_call, edit, blocks, problem ) || !assets::save_editable_doc ( changed, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( changed, reloaded, compared ) )
					failure = L"the bevelled model does not apply, save and reload identically";

			}

			if ( failure ) {

				if ( listed++ < 30 )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( L" open " ).number ( before_open ).add ( L" to " ).number ( after_open ) );

			} else if ( !refused_now ) {

				bevel_ok++;
				walls_made += walls;

			}

			base::list < int32_t > picks;

			for ( int32_t v = 0; v < mesh.vertex_count; v++ )
				if ( mesh.positions [ static_cast < size_t > ( v ) * 3 + 2 ] > low + ( high - low ) * 0.5f )
					picks.push ( v );

			base::list < int32_t > edge_pick = picks;
			base::list < int32_t > face_pick = picks;

			assets::filter_selection ( mesh.triangles.data ( ), mesh.triangles.count ( ), mesh.vertex_count, assets::select_edge, edge_pick );
			assets::filter_selection ( mesh.triangles.data ( ), mesh.triangles.count ( ), mesh.vertex_count, assets::select_face, face_pick );

			base::list < uint8_t > in_edge;
			base::list < uint8_t > in_face;
			bool nested = face_pick.count ( ) <= edge_pick.count ( ) && edge_pick.count ( ) <= picks.count ( );

			in_edge.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );
			in_face.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

			for ( int32_t v : edge_pick )
				in_edge [ static_cast < size_t > ( v ) ] = 1;

			for ( int32_t v : face_pick ) {

				in_face [ static_cast < size_t > ( v ) ] = 1;
				nested = nested && in_edge [ static_cast < size_t > ( v ) ];

			}

			base::list < uint8_t > covered;

			covered.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

			for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

				bool all = true;

				for ( int32_t k = 0; k < 3; k++ )
					all = all && mesh.positions [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + k ) ] ) * 3 + 2 ] > low + ( high - low ) * 0.5f;

				for ( int32_t k = 0; all && k < 3; k++ )
					covered [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ] = 1;

			}

			for ( int32_t v = 0; v < mesh.vertex_count; v++ )
				nested = nested && in_face [ static_cast < size_t > ( v ) ] == covered [ static_cast < size_t > ( v ) ];

			if ( nested )
				modes_ok++;
			else if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL face selection is not exactly the corners of whole picked faces " ).add ( entry.path.get ( ) ) );

		}

	}

	append ( report, base::writer ( ).add ( L"primitive checks " ).number ( checks ).add ( L" passed " ).number ( passed ).add ( L" | models " ).number ( models_seen ).add ( L" every " ).number ( modeling_model_stride ).add ( L"th tested " ).number ( tested ).add ( L" three-segment bevel of the top faces, closed as before, applied, saved and reloaded identically " ).number ( bevel_ok ).add ( L" (" ).number ( walls_made ).add ( L" wall triangles) refused at an edge of three or more faces " ).number ( refused ).add ( L" face selection exactly the whole picked faces and inside edge selection " ).number ( modes_ok ) );
	write_text ( out_path, report );

	return true;

}

#endif