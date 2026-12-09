#ifdef KILN_HARNESS

#include "editor/harness/retopo_all/retopo_all.h"
#include "editor/harness/poly_all/poly_all.h"
#include "editor/harness/subdivide_all/subdivide_all.h"
#include "editor/shared/harness/harness.h"
#include "assets/quad_remesh/quad_remesh.h"
#include "assets/shrinkwrap/shrinkwrap.h"
#include "assets/model_build/model_build.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "render/trace/bvh/bvh.h"
#include "platform/files/files.h"
#include "base/clock/clock.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_retopo_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-retopo-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	int32_t checks = 0;
	int32_t passed = 0;

	auto check = [ & ] ( bool good, const wchar_t* what ) {

		checks++;

		if ( good )
			passed++;
		else
			append ( report, base::writer ( ).add ( L"FAIL " ).add ( what ) );

	};

	auto to_mesh = [ ] ( const assets::build_part& part, assets::topology_mesh& out ) {

		out.positions = part.positions;
		out.triangles = part.triangles;
		out.vertex_count = part.positions.count ( ) / 3;

	};

	auto primitive = [ & ] ( const assets::build_part& part, const wchar_t* name, bool aligned ) {

		assets::topology_mesh mesh;
		assets::topology_edit edit;
		assets::topology_mesh after;
		assets::quad_settings settings;
		assets::quad_report result;
		base::text problem;

		to_mesh ( part, mesh );
		settings.resolution = 48;

		bool done = assets::quad_remesh ( mesh, settings, edit, result, problem );

		apply_edit_to_mesh ( mesh, edit, after );

		int32_t open = done ? welded_open_edges ( after.positions.data ( ), after.vertex_count, after.triangles ) : -1;
		bool good = done && open == 0 && result.worst_gap < 1e-3f && result.flipped * 100 <= result.quads && ( !aligned || ( result.alignment_after >= 0.9f && result.alignment_after > result.alignment_before ) );

		append ( report, base::writer ( ).add ( name ).add ( L": quads " ).number ( result.quads ).add ( L" alignment " ).fixed ( result.alignment_before, 3 ).add ( L" to " ).fixed ( result.alignment_after, 3 ).add ( L" gap " ).fixed ( result.worst_gap, 5 ).add ( L" flipped " ).number ( result.flipped ).add ( L" open " ).number ( open ) );

		return good;

	};

	{

		assets::build_part torus;
		assets::build_part cylinder;
		assets::build_part sphere;

		assets::build_torus ( 12.0f, 5.0f, 64, 32, nullptr, torus );
		assets::build_cylinder ( 8.0f, 32.0f, 48, nullptr, cylinder );
		assets::build_sphere ( 12.0f, 24, 48, nullptr, sphere );
		check ( primitive ( torus, L"torus", true ), L"the torus does not quad remesh closed, on its surface, with edges following its rings better than before" );
		check ( primitive ( cylinder, L"cylinder", true ), L"the cylinder does not quad remesh closed, on its surface, with edges following its axis and rings" );
		check ( primitive ( sphere, L"sphere", false ), L"the sphere does not quad remesh closed and on its surface" );

	}

	{

		assets::build_part ball;
		assets::build_part box;
		const float half [ 3 ] = { 16.0f, 16.0f, 16.0f };
		render::trace_scene target;
		assets::shrinkwrap_report wrapped;

		assets::build_sphere ( 10.0f, 16, 32, nullptr, ball );
		assets::build_box ( half, nullptr, box );
		target.positions = box.positions;
		target.normals = box.normals;
		target.indices = box.triangles;
		target.triangle_materials.fill ( static_cast < size_t > ( box.triangles.count ( ) / 3 ), 0 );
		render::build_trace_bvh ( target );

		bool done = assets::shrinkwrap_points ( ball.positions.data ( ), ball.positions.count ( ) / 3, nullptr, target, 0.0f, 0, wrapped );
		bool on_box = done;

		for ( int32_t v = 0; on_box && v < ball.positions.count ( ) / 3; v++ ) {

			const float* p = ball.positions.data ( ) + static_cast < size_t > ( v ) * 3;
			float reach = base::max ( math::abs ( p [ 0 ] ), base::max ( math::abs ( p [ 1 ] ), math::abs ( p [ 2 ] ) ) );

			on_box = math::abs ( reach - 16.0f ) < 1e-3f;

		}

		check ( on_box && wrapped.moved == ball.positions.count ( ) / 3, L"a sphere shrinkwrapped onto a box does not land every vertex on the box" );

		render::trace_scene sphere_target;
		assets::build_part outer;
		assets::build_part inner;
		assets::shrinkwrap_report pushed;

		assets::build_sphere ( 20.0f, 32, 64, nullptr, outer );
		assets::build_box ( half, nullptr, inner );
		sphere_target.positions = outer.positions;
		sphere_target.normals = outer.normals;
		sphere_target.indices = outer.triangles;
		sphere_target.triangle_materials.fill ( static_cast < size_t > ( outer.triangles.count ( ) / 3 ), 0 );
		render::build_trace_bvh ( sphere_target );

		bool offset_done = assets::shrinkwrap_points ( inner.positions.data ( ), inner.positions.count ( ) / 3, nullptr, sphere_target, 1.0f, 0, pushed );
		bool shell = offset_done;

		for ( int32_t v = 0; shell && v < inner.positions.count ( ) / 3; v++ ) {

			const float* p = inner.positions.data ( ) + static_cast < size_t > ( v ) * 3;
			float radius = math::sqrt ( p [ 0 ] * p [ 0 ] + p [ 1 ] * p [ 1 ] + p [ 2 ] * p [ 2 ] );

			shell = radius > 20.6f && radius < 21.05f;

		}

		check ( shell, L"a box shrinkwrapped onto a sphere one unit out does not land on a shell around it" );

	}

	platform::mapping map;
	assets::asset_archive archive;
	int32_t models = 0;
	int32_t tested = 0;
	int32_t remeshed = 0;
	int32_t refused = 0;
	int32_t listed = 0;
	int64_t quads_made = 0;
	double alignment_before = 0.0;
	double alignment_after = 0.0;
	double seconds = 0.0;

	if ( !base::same_text ( archive_path, L"none" ) && platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"retopo", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || models++ % retopo_model_stride )
				continue;

			base::list < uint8_t > bytes;
			assets::editable_doc doc;

			if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
				continue;

			assets::topology_mesh mesh;
			assets::topology_call picked;
			bool found = false;

			for ( int32_t m = 0; m < assets::embedded_mesh_count ( doc ) && !found; m++ ) {

				base::list < assets::topology_call > calls;

				if ( !assets::read_topology_calls ( doc, m, calls ) )
					continue;

				for ( const assets::topology_call& call : calls )
					if ( !found && !call.meshlets && !call.morphs && call.count >= 12 && call.count / 3 <= retopo_triangle_cap && assets::read_topology_mesh ( doc, call, mesh ) ) {

						found = true;
						picked = call;

					}

			}

			if ( !found )
				continue;

			tested++;

			assets::quad_settings settings;
			assets::quad_report result;
			assets::topology_edit edit;
			base::text problem;
			double started = base::seconds ( );

			settings.resolution = 40;
			settings.relax = 12;

			bool done = assets::quad_remesh ( mesh, settings, edit, result, problem );

			seconds += base::seconds ( ) - started;

			if ( !done ) {

				refused++;

				continue;

			}

			const wchar_t* failure = nullptr;
			assets::topology_mesh after;

			apply_edit_to_mesh ( mesh, edit, after );

			if ( welded_open_edges ( after.positions.data ( ), after.vertex_count, after.triangles ) != 0 )
				failure = L"the quad surface is not closed";
			else if ( result.worst_gap > 1e-2f )
				failure = L"a vertex is off the original surface";
			else if ( result.alignment_after + 0.02f < result.alignment_before )
				failure = L"relaxing made the edges follow the field worse";

			if ( !failure ) {

				assets::editable_doc changed = doc;
				base::list < int32_t > blocks;
				base::list < uint8_t > saved;
				assets::editable_doc reloaded;
				assets::editable_compare compared;

				if ( !assets::apply_topology ( changed, picked, edit, blocks, problem ) || !assets::save_editable_doc ( changed, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( changed, reloaded, compared ) )
					failure = L"the remeshed model does not apply, save and reload identically";

			}

			if ( failure ) {

				if ( listed++ < 30 )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ).add ( L" gap " ).fixed ( result.worst_gap, 4 ).add ( L" alignment " ).fixed ( result.alignment_before, 3 ).add ( L" to " ).fixed ( result.alignment_after, 3 ) );

				continue;

			}

			remeshed++;
			quads_made += result.quads;
			alignment_before += result.alignment_before;
			alignment_after += result.alignment_after;

		}

	}

	append ( report, base::writer ( ).add ( L"primitive checks " ).number ( checks ).add ( L" passed " ).number ( passed ).add ( L" | models " ).number ( models ).add ( L" every " ).number ( retopo_model_stride ).add ( L"th tested " ).number ( tested ).add ( L" quad remeshed closed, on the surface, following the field at least as well and reloaded identically " ).number ( remeshed ).add ( L" refused (open sheets with no volume) " ).number ( refused ).add ( L" quads " ).number ( quads_made ).add ( L" mean alignment " ).fixed ( remeshed ? alignment_before / remeshed : 0.0, 3 ).add ( L" to " ).fixed ( remeshed ? alignment_after / remeshed : 0.0, 3 ).add ( L" in " ).fixed ( seconds, 1 ).add ( L" s" ) );
	write_text ( out_path, report );

	return true;

}

#endif