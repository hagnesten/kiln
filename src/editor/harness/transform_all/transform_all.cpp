#ifdef KILN_HARNESS

#include "editor/harness/transform_all/transform_all.h"
#include "editor/tools/transform/transform.h"
#include "editor/tools/mesh/mesh.h"
#include "editor/shared/harness/harness.h"
#include "assets/model_build/model_build.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_transform_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-transform-all" );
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

	auto positions_of = [ ] ( const assets::editable_doc& doc, base::list < float >& out ) {

		base::list < assets::mesh_vertex_data > buffers;

		out.clear ( );

		if ( !assets::read_mesh_vertices ( doc, 0, buffers ) )
			return;

		for ( int32_t v = 0; v < buffers [ 0 ].count; v++ ) {

			float p [ 3 ] = { };

			assets::mesh_position ( buffers [ 0 ], v, p );

			for ( int32_t k = 0; k < 3; k++ )
				out.push ( p [ k ] );

		}

	};

	auto build = [ & ] ( const wchar_t* shape, assets::editable_doc& doc, base::list < models::vertex_span >& spans ) {

		assets::build_model built;
		base::text problem;
		int32_t total = 0;

		built.path = base::text ( L"models/kiln/transform_test.vmdl" );
		assets::build_shape ( shape, 32.0f, nullptr, built.parts.emplace ( ) );
		assets::bind_to_root ( built );

		return assets::build_model_doc ( built, doc, problem ) && models::build_vertex_spans ( doc, spans, total );

	};

	{

		assets::editable_doc doc;
		base::list < models::vertex_span > spans;
		base::list < float > before;
		base::list < float > after;

		check ( build ( L"plane", doc, spans ), L"the test plane cannot be built" );
		positions_of ( doc, before );

		base::list < int32_t > selection;
		const float center [ 3 ] = { 0.0f, 0.0f, 0.0f };

		for ( int32_t v = 0; v < before.count ( ) / 3; v++ )
			if ( before [ static_cast < size_t > ( v ) * 3 ] == center [ 0 ] && before [ static_cast < size_t > ( v ) * 3 + 1 ] == center [ 1 ] )
				selection.push ( spans [ 0 ].first + v );

		models::transform_settings settings;
		models::transform_totals totals;
		doc_history::doc_step step;
		base::list < uint8_t > original;

		settings.offset [ 2 ] = 10.0f;
		settings.radius = 12.0f;
		assets::save_editable_doc ( doc, original );

		bool ran = models::transform_vertices_doc ( doc, spans, selection, settings, &step, totals );
		bool good = ran && totals.moved == selection.count ( ) && totals.partial > 0;

		positions_of ( doc, after );

		for ( int32_t v = 0; v < before.count ( ) / 3 && good; v++ ) {

			const float* p = before.data ( ) + static_cast < size_t > ( v ) * 3;
			float distance = math::sqrt ( p [ 0 ] * p [ 0 ] + p [ 1 ] * p [ 1 ] );
			float expected = p [ 2 ] + 10.0f * ( distance == 0.0f ? 1.0f : models::proportional_weight ( distance, 12.0f ) );

			good = math::abs ( after [ static_cast < size_t > ( v ) * 3 + 2 ] - expected ) < transform_tolerance && after [ static_cast < size_t > ( v ) * 3 ] == p [ 0 ] && after [ static_cast < size_t > ( v ) * 3 + 1 ] == p [ 1 ];

		}

		check ( good, L"a proportional lift of the plane's centre does not follow the falloff exactly" );

		doc_history::history history;
		base::list < uint8_t > restored;

		history.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );
		history.undo ( doc );
		assets::save_editable_doc ( doc, restored );

		bool same = restored.count ( ) == original.count ( );

		for ( size_t b = 0; same && b < restored.count ( ); b++ )
			same = restored [ b ] == original [ b ];

		check ( same, L"the proportional lift does not undo exactly" );

	}

	{

		assets::editable_doc doc;
		base::list < models::vertex_span > spans;
		base::list < float > before;
		base::list < float > after;

		check ( build ( L"box", doc, spans ), L"the test box cannot be built" );
		positions_of ( doc, before );

		base::list < int32_t > selection;

		for ( int32_t v = 0; v < spans [ 0 ].count; v++ )
			selection.push ( spans [ 0 ].first + v );

		models::transform_settings settings;
		models::transform_totals totals;

		settings.rotate [ 2 ] = 90.0f;
		settings.scale = 2.0f;
		models::transform_vertices_doc ( doc, spans, selection, settings, nullptr, totals );
		positions_of ( doc, after );

		bool good = after.count ( ) == before.count ( );

		for ( int32_t v = 0; v < before.count ( ) / 3 && good; v++ ) {

			const float* p = before.data ( ) + static_cast < size_t > ( v ) * 3;
			const float* q = after.data ( ) + static_cast < size_t > ( v ) * 3;

			good = math::abs ( q [ 0 ] + p [ 1 ] * 2.0f ) < transform_tolerance && math::abs ( q [ 1 ] - p [ 0 ] * 2.0f ) < transform_tolerance && math::abs ( q [ 2 ] - p [ 2 ] * 2.0f ) < transform_tolerance;

		}

		check ( good, L"turning the box 90 degrees about z at twice the size does not land every corner exactly" );

		models::transform_settings snapping;

		snapping.offset [ 0 ] = 5.3f;
		snapping.snap = 4.0f;
		positions_of ( doc, before );
		models::transform_vertices_doc ( doc, spans, selection, snapping, nullptr, totals );
		positions_of ( doc, after );

		check ( math::abs ( after [ 0 ] - before [ 0 ] - 4.0f ) < transform_tolerance, L"a move of 5.3 snapped to 4 does not move by 4" );

	}

	platform::mapping map;
	assets::asset_archive archive;
	int32_t models_seen = 0;
	int32_t tested = 0;
	int32_t good_models = 0;
	int32_t listed = 0;
	int64_t moved = 0;
	int64_t partial = 0;

	if ( !base::same_text ( archive_path, L"none" ) && platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"transform", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || models_seen++ % transform_model_stride )
				continue;

			base::list < uint8_t > bytes;
			assets::editable_doc doc;
			base::list < models::vertex_span > spans;
			int32_t total = 0;

			if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !models::build_vertex_spans ( doc, spans, total ) || spans.empty ( ) )
				continue;

			base::list < assets::mesh_vertex_data > buffers;

			if ( !assets::read_mesh_vertices ( doc, spans [ 0 ].mesh, buffers ) )
				continue;

			const assets::mesh_vertex_data* data = nullptr;

			for ( const assets::mesh_vertex_data& candidate : buffers )
				if ( candidate.buffer == spans [ 0 ].buffer )
					data = &candidate;

			if ( !data || data->count < 8 )
				continue;

			float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
			float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
			base::list < float > before;

			for ( int32_t v = 0; v < data->count; v++ ) {

				float p [ 3 ] = { };

				assets::mesh_position ( *data, v, p );

				for ( int32_t k = 0; k < 3; k++ ) {

					before.push ( p [ k ] );
					low [ k ] = base::min ( low [ k ], p [ k ] );
					high [ k ] = base::max ( high [ k ], p [ k ] );

				}

			}

			float extent = base::max ( high [ 0 ] - low [ 0 ], base::max ( high [ 1 ] - low [ 1 ], high [ 2 ] - low [ 2 ] ) );
			float cut = low [ 2 ] + ( high [ 2 ] - low [ 2 ] ) * 0.6f;
			base::list < int32_t > selection;

			for ( int32_t v = 0; v < data->count; v++ )
				if ( before [ static_cast < size_t > ( v ) * 3 + 2 ] > cut )
					selection.push ( spans [ 0 ].first + v );

			if ( selection.empty ( ) || !( extent > 0.0f ) )
				continue;

			tested++;

			models::transform_settings settings;
			models::transform_totals totals;
			doc_history::doc_step step;
			base::list < uint8_t > original;
			const wchar_t* failure = nullptr;

			settings.offset [ 0 ] = extent * 0.05f;
			settings.offset [ 2 ] = extent * 0.02f;
			settings.rotate [ 2 ] = 30.0f;
			settings.radius = extent * 0.1f;
			assets::save_editable_doc ( doc, original );

			if ( !models::transform_vertices_doc ( doc, spans, selection, settings, &step, totals ) )
				failure = L"nothing moved";

			base::list < assets::mesh_vertex_data > changed;

			if ( !failure && !assets::read_mesh_vertices ( doc, spans [ 0 ].mesh, changed ) )
				failure = L"the moved vertices cannot be read back";

			const assets::mesh_vertex_data* moved_data = nullptr;

			for ( const assets::mesh_vertex_data& candidate : changed )
				if ( candidate.buffer == spans [ 0 ].buffer )
					moved_data = &candidate;

			float rotation [ 4 ];

			assets::euler_to_quaternion ( settings.rotate, rotation );

			for ( int32_t v = 0; !failure && moved_data && v < moved_data->count; v++ ) {

				const float* p = before.data ( ) + static_cast < size_t > ( v ) * 3;
				float q [ 3 ] = { };
				float target [ 3 ];

				assets::mesh_position ( *moved_data, v, q );

				if ( p [ 2 ] > cut ) {

					models::apply_transform ( settings, totals.center, rotation, p, target );

					for ( int32_t k = 0; k < 3; k++ )
						if ( math::abs ( q [ k ] - target [ k ] ) > transform_tolerance * base::max ( extent, 1.0f ) )
							failure = L"a selected vertex did not land on its transform";

				} else if ( p [ 2 ] < cut - settings.radius * 1.01f ) {

					for ( int32_t k = 0; k < 3; k++ )
						if ( q [ k ] != p [ k ] )
							failure = L"a vertex beyond the falloff radius moved";

				}

			}

			base::list < uint8_t > saved;
			assets::editable_doc reloaded;
			assets::editable_compare compared;

			if ( !failure && ( !assets::save_editable_doc ( doc, saved ) || !assets::load_editable_doc ( saved.data ( ), static_cast < uint64_t > ( saved.count ( ) ), reloaded ) || !assets::compare_editable_docs ( doc, reloaded, compared ) ) )
				failure = L"the transformed model does not reload identically";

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
					failure = L"the transform does not undo exactly";

			}

			if ( failure ) {

				if ( listed++ < 30 )
					append ( report, base::writer ( ).add ( L"FAIL " ).add ( failure ).add ( L" " ).add ( entry.path.get ( ) ) );

				continue;

			}

			good_models++;
			moved += totals.moved;
			partial += totals.partial;

		}

	}

	append ( report, base::writer ( ).add ( L"primitive checks " ).number ( checks ).add ( L" passed " ).number ( passed ).add ( L" | models " ).number ( models_seen ).add ( L" every " ).number ( transform_model_stride ).add ( L"th: top 40% moved, turned 30 degrees and lifted with a 10% proportional falloff " ).number ( tested ).add ( L" exact, untouched beyond the radius, reloaded identically and undone exactly " ).number ( good_models ).add ( L" vertices moved " ).number ( moved ).add ( L" by falloff " ).number ( partial ) );
	write_text ( out_path, report );

	return true;

}

#endif