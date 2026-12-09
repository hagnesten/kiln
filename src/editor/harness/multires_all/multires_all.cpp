#ifdef KILN_HARNESS

#include "editor/harness/multires_all/multires_all.h"
#include "editor/shared/harness/harness.h"
#include "editor/tools/multires/multires.h"
#include "editor/tools/subdivide/subdivide.h"
#include "editor/tools/sculpt/sculpt.h"
#include "render/trace/bake/bake.h"
#include "render/trace/bvh/bvh.h"
#include "assets/model_build/model_build.h"
#include "assets/mesh_topology/mesh_topology.h"
#include "base/math/math.h"
#include "base/writer/writer.h"

bool harness::model_multires_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* out_path = argument ( L"--model-multires-all" );

	if ( !out_path )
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

	auto triangles_of = [ ] ( const assets::editable_doc& doc, assets::topology_mesh& mesh ) {

		base::list < assets::topology_call > calls;

		if ( !assets::read_topology_calls ( doc, 0, calls ) || calls.empty ( ) || !assets::read_topology_mesh ( doc, calls [ 0 ], mesh ) )
			return -1;

		return mesh.triangles.count ( ) / 3;

	};

	assets::build_model built;
	assets::editable_doc base_doc;
	base::text problem;

	built.path = base::text ( L"models/kiln/multires.vmdl" );
	assets::build_sphere ( 16.0f, 16, 32, nullptr, built.parts.emplace ( ) );

	if ( !assets::build_model_doc ( built, base_doc, problem ) ) {

		append ( report, base::writer ( ).add ( L"FAIL the sphere cannot be built: " ).add ( problem.get ( ) ) );
		write_text ( out_path, report );

		return true;

	}

	base::list < assets::editable_doc > levels;
	assets::topology_mesh mesh;
	int32_t counts [ 3 ] = { };

	levels.push ( base_doc );
	counts [ 0 ] = triangles_of ( base_doc, mesh );

	for ( int32_t level = 1; level <= 2; level++ ) {

		assets::editable_doc work = levels [ static_cast < size_t > ( level - 1 ) ];
		models::subdivide_totals totals;

		if ( !models::subdivide_doc ( work, 0, 0, 1, nullptr, totals, problem ) )
			break;

		counts [ level ] = triangles_of ( work, mesh );
		levels.push ( static_cast < assets::editable_doc&& > ( work ) );

	}

	check ( levels.count ( ) == 3 && counts [ 1 ] == counts [ 0 ] * 4 && counts [ 2 ] == counts [ 0 ] * 16, L"two levels above the sphere do not hold four and sixteen times its triangles" );

	if ( levels.count ( ) == 3 ) {

		doc_history::doc_step step;
		doc_history::history history;
		assets::editable_doc work = levels [ 2 ];
		assets::editable_compare down;
		assets::editable_compare up;

		models::whole_doc_step ( levels [ 0 ], levels [ 2 ], step );
		history.commit ( work, static_cast < doc_history::doc_step&& > ( step ) );

		bool undone = history.undo ( work ) && assets::compare_editable_docs ( work, levels [ 0 ], down );
		bool redone = history.redo ( work ) && assets::compare_editable_docs ( work, levels [ 2 ], up );

		check ( undone && redone, L"switching between level 0 and level 2 does not undo and redo to the exact documents" );

		assets::editable_doc top = levels [ 2 ];
		base::list < float > points;
		assets::sculpt_settings settings;
		models::sculpt_totals sculpted;

		points.push ( 0.0f );
		points.push ( 0.0f );
		points.push ( 16.0f );
		settings.brush = assets::sculpt_brush::draw;
		settings.radius = 7.0f;
		settings.strength = 1.0f;

		bool stroke = models::sculpt_doc ( top, 0, 0, points, settings, nullptr, sculpted, problem );
		bool base_untouched = assets::compare_editable_docs ( levels [ 0 ], base_doc, down );

		check ( stroke && sculpted.vertices > 0 && base_untouched, L"a stroke on level 2 does not move vertices there while level 0 stays as built" );

		assets::topology_mesh high_mesh;

		triangles_of ( top, high_mesh );

		assets::build_part high_part;

		high_part.positions = high_mesh.positions;
		high_part.triangles = high_mesh.triangles;
		assets::build_normals ( high_part );

		render::trace_scene high;

		high.positions = high_part.positions;
		high.normals = high_part.normals;
		high.indices = high_part.triangles;
		high.triangle_materials.fill ( static_cast < size_t > ( high.indices.count ( ) / 3 ), 0 );
		render::build_trace_bvh ( high );

		const assets::build_part& low_part = built.parts [ 0 ];
		render::bake_low low;
		render::bake_settings bake;
		render::bake_result result;

		low.positions = low_part.positions.data ( );
		low.normals = low_part.normals.data ( );
		low.uvs = low_part.uvs.data ( );
		low.indices = low_part.triangles.data ( );
		low.vertex_count = low_part.positions.count ( ) / 3;
		low.index_count = low_part.triangles.count ( );
		bake.size = 256;
		bake.ao_samples = 0;
		bake.nearest = true;
		bake.cage = 4.0f;

		bool baked = render::bake_maps ( high, low, bake, result );
		base::list < render::bake_texel > owners;
		int32_t bump_total = 0;
		int32_t bump_tilted = 0;
		int32_t calm_total = 0;
		int32_t calm_flat = 0;

		render::bake_rasterize ( low, bake.size, owners );

		for ( int32_t i = 0; baked && i < owners.count ( ); i++ ) {

			const render::bake_texel& owner = owners [ static_cast < size_t > ( i ) ];

			if ( owner.triangle < 0 )
				continue;

			float point [ 3 ];
			float normal [ 3 ];
			float tangent [ 3 ];
			float bitangent [ 3 ];

			render::bake_frame ( low, owner.triangle, owner.b1, owner.b2, point, normal, tangent, bitangent );

			const uint8_t* n = result.normal_rgba.data ( ) + static_cast < size_t > ( i ) * 4;
			bool flat = math::abs ( n [ 0 ] - 128 ) <= 12 && math::abs ( n [ 1 ] - 128 ) <= 12;

			if ( point [ 2 ] > 13.5f && point [ 2 ] < 15.5f ) {

				bump_total++;
				bump_tilted += flat ? 0 : 1;

			} else if ( point [ 2 ] < -4.0f ) {

				calm_total++;
				calm_flat += flat ? 1 : 0;

			}

		}

		check ( baked && bump_total > 0 && bump_tilted * 100 >= bump_total * 30 && calm_total > 0 && calm_flat * 100 >= calm_total * 95, L"baking level 2 down to level 0 does not carry the sculpted bump into the normal map while the untouched half stays flat" );
		append ( report, base::writer ( ).add ( L"bump texels " ).number ( bump_total ).add ( L" tilted " ).number ( bump_tilted ).add ( L" | untouched texels " ).number ( calm_total ).add ( L" flat " ).number ( calm_flat ) );

	}

	append ( report, base::writer ( ).add ( L"checks " ).number ( checks ).add ( L" passed " ).number ( passed ).add ( L" | level triangles " ).number ( counts [ 0 ] ).add ( L" " ).number ( counts [ 1 ] ).add ( L" " ).number ( counts [ 2 ] ) );
	write_text ( out_path, report );

	return true;

}

#endif