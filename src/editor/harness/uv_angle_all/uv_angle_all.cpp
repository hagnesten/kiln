#ifdef KILN_HARNESS

#include "editor/harness/uv_angle_all/uv_angle_all.h"
#include "editor/shared/harness/harness.h"
#include "editor/tools/uv/uv.h"
#include "assets/uv_angle/uv_angle.h"
#include "assets/model_build/model_build.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/clock/clock.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::model_uv_angle_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-uv-angle-all" );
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

	auto inside = [ ] ( const base::list < float >& uvs ) {

		for ( int32_t i = 0; i + 1 < uvs.count ( ); i += 2 ) {

			if ( uvs [ static_cast < size_t > ( i ) ] == -1.0f )
				continue;

			for ( int32_t k = 0; k < 2; k++ )
				if ( !( uvs [ static_cast < size_t > ( i + k ) ] >= -1e-4f && uvs [ static_cast < size_t > ( i + k ) ] <= 1.0001f ) )
					return false;

		}

		return true;

	};

	auto primitive = [ & ] ( const assets::build_part& part, const wchar_t* name ) {

		assets::uv_unwrap_result result;
		assets::uv_angle_report angles;
		bool done = assets::unwrap_angle ( part.positions.data ( ), part.positions.count ( ) / 3, part.triangles, 0.02f, result, angles );

		append ( report, base::writer ( ).add ( name ).add ( L": charts " ).number ( angles.charts ).add ( L" angle error " ).fixed ( angles.angle_error * 57.2957795, 3 ).add ( L" degrees against " ).fixed ( angles.angle_error_box * 57.2957795, 3 ).add ( L" for box projection, flipped " ).number ( angles.flipped ) );

		return done && angles.flipped == 0 && angles.angle_error < angles.angle_error_box && inside ( result.uvs );

	};

	{

		assets::build_part sphere;
		assets::build_part cylinder;
		assets::build_part torus;

		assets::build_sphere ( 16.0f, 24, 48, nullptr, sphere );
		assets::build_cylinder ( 8.0f, 32.0f, 48, nullptr, cylinder );
		assets::build_torus ( 12.0f, 5.0f, 48, 24, nullptr, torus );
		check ( primitive ( sphere, L"sphere" ), L"the sphere does not unwrap angle-based inside the square, unflipped and with less angle error than box projection" );
		check ( primitive ( cylinder, L"cylinder" ), L"the cylinder does not unwrap angle-based inside the square, unflipped and with less angle error than box projection" );
		check ( primitive ( torus, L"torus" ), L"the torus does not unwrap angle-based inside the square, unflipped and with less angle error than box projection" );

	}

	{

		assets::build_model built;
		assets::editable_doc doc;
		base::text problem;
		const float half [ 3 ] = { 16.0f, 16.0f, 16.0f };

		built.path = base::text ( L"models/kiln/uvmove.vmdl" );
		assets::build_box ( half, nullptr, built.parts.emplace ( ) );

		bool made = assets::build_model_doc ( built, doc, problem );
		base::list < models::vertex_span > spans;
		models::vertex_span& span = spans.emplace ( );
		base::list < int32_t > selection;
		base::list < assets::topology_call > calls;
		base::list < float > before;
		base::list < float > after;

		span.mesh = 0;
		span.buffer = 0;
		span.first = 0;
		span.count = 24;

		for ( int32_t v = 0; v < 4; v++ )
			selection.push ( v );

		bool read = made && assets::read_topology_calls ( doc, 0, calls ) && !calls.empty ( ) && models::call_uvs ( doc, calls [ 0 ], before );
		doc_history::doc_step step;
		int32_t moved = 0;
		bool shifted = read && models::move_uvs_doc ( doc, spans, selection, 0.1f, -0.05f, 2.0f, 90.0f, &step, moved );
		bool exact = shifted && models::call_uvs ( doc, calls [ 0 ], after ) && moved == 4;
		double centre [ 2 ] = { };

		for ( int32_t v = 0; exact && v < 4; v++ ) {

			centre [ 0 ] += before [ static_cast < size_t > ( v ) * 2 ] * 0.25;
			centre [ 1 ] += before [ static_cast < size_t > ( v ) * 2 + 1 ] * 0.25;

		}

		for ( int32_t v = 0; exact && v < 24; v++ ) {

			double x = before [ static_cast < size_t > ( v ) * 2 ];
			double y = before [ static_cast < size_t > ( v ) * 2 + 1 ];
			double want [ 2 ] = { x, y };

			if ( v < 4 ) {

				double dx = ( x - centre [ 0 ] ) * 2.0;
				double dy = ( y - centre [ 1 ] ) * 2.0;

				want [ 0 ] = centre [ 0 ] - dy + 0.1;
				want [ 1 ] = centre [ 1 ] + dx - 0.05;

			}

			exact = math::abs ( static_cast < float > ( after [ static_cast < size_t > ( v ) * 2 ] - want [ 0 ] ) ) < 1e-5f && math::abs ( static_cast < float > ( after [ static_cast < size_t > ( v ) * 2 + 1 ] - want [ 1 ] ) ) < 1e-5f;

		}

		doc_history::history history;
		base::list < float > undone;

		history.commit ( doc, static_cast < doc_history::doc_step&& > ( step ) );

		bool back = history.undo ( doc ) && models::call_uvs ( doc, calls [ 0 ], undone ) && undone.count ( ) == before.count ( );

		for ( int32_t i = 0; back && i < before.count ( ); i++ )
			back = undone [ static_cast < size_t > ( i ) ] == before [ static_cast < size_t > ( i ) ];

		check ( exact && back, L"moving, scaling and turning four selected UVs does not land them exactly, leave the rest, and undo exactly" );

	}

	platform::mapping map;
	assets::asset_archive archive;
	int32_t models_seen = 0;
	int32_t tested = 0;
	int32_t good = 0;
	int32_t listed = 0;
	int32_t fallbacks = 0;
	int64_t flipped_total = 0;
	int64_t triangles_total = 0;
	double error_angle = 0.0;
	double error_box = 0.0;
	double seconds = 0.0;

	if ( !base::same_text ( archive_path, L"none" ) && platform::map_file ( archive_path, false, map ) && assets::open_archive_view ( map.data, map.size, L"uvangle", archive ) ) {

		map_archive_parts ( archive_path, archive );

		for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

			const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

			if ( !assets::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || models_seen++ % uv_angle_stride )
				continue;

			base::list < uint8_t > bytes;
			assets::editable_doc doc;

			if ( assets::entry_missing ( archive, entry ) || !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
				continue;

			base::list < assets::topology_call > calls;
			assets::topology_mesh mesh;

			if ( !assets::read_topology_calls ( doc, 0, calls ) || calls.empty ( ) || calls [ 0 ].count / 3 > uv_angle_triangle_cap || !assets::read_topology_mesh ( doc, calls [ 0 ], mesh ) || mesh.triangles.count ( ) < 3 )
				continue;

			base::list < uint32_t > live;

			for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
				if ( mesh.triangles [ static_cast < size_t > ( t ) ] != mesh.triangles [ static_cast < size_t > ( t + 1 ) ] && mesh.triangles [ static_cast < size_t > ( t + 1 ) ] != mesh.triangles [ static_cast < size_t > ( t + 2 ) ] && mesh.triangles [ static_cast < size_t > ( t ) ] != mesh.triangles [ static_cast < size_t > ( t + 2 ) ] )
					for ( int32_t k = 0; k < 3; k++ )
						live.push ( mesh.triangles [ static_cast < size_t > ( t + k ) ] );

			if ( live.empty ( ) )
				continue;

			tested++;

			assets::uv_unwrap_result result;
			assets::uv_angle_report angles;
			double started = base::seconds ( );
			bool done = assets::unwrap_angle ( mesh.positions.data ( ), mesh.vertex_count, live, 0.02f, result, angles );

			seconds += base::seconds ( ) - started;

			int32_t triangles = live.count ( ) / 3;
			bool fine = done && inside ( result.uvs ) && angles.flipped * 100 <= triangles && angles.angle_error <= angles.angle_error_box + 1e-6;

			if ( fine ) {

				good++;
				fallbacks += angles.fell_back ? 1 : 0;
				flipped_total += angles.flipped;
				triangles_total += triangles;
				error_angle += angles.angle_error;
				error_box += angles.angle_error_box;

			} else if ( listed++ < 30 )
				append ( report, base::writer ( ).add ( L"FAIL " ).add ( entry.path.get ( ) ).add ( L" done " ).number ( done ? 1 : 0 ).add ( L" flipped " ).number ( angles.flipped ).add ( L" of " ).number ( triangles ).add ( L" angle error " ).fixed ( angles.angle_error * 57.2957795, 3 ).add ( L" box " ).fixed ( angles.angle_error_box * 57.2957795, 3 ) );

		}

	}

	append ( report, base::writer ( ).add ( L"primitive checks " ).number ( checks ).add ( L" passed " ).number ( passed ).add ( L" | models " ).number ( models_seen ).add ( L" every " ).number ( uv_angle_stride ).add ( L"th tested " ).number ( tested ).add ( L" unwrapped angle-based inside the square, at most 1% flipped and no more angle error than box projection " ).number ( good ).add ( L" (" ).number ( triangles_total ).add ( L" triangles, " ).number ( flipped_total ).add ( L" flipped, mean angle error " ).fixed ( good ? error_angle / good * 57.2957795 : 0.0, 3 ).add ( L" degrees against " ).fixed ( good ? error_box / good * 57.2957795 : 0.0, 3 ).add ( L" for box projection, " ).number ( fallbacks ).add ( L" kept box projection where it was better, " ).fixed ( seconds, 1 ).add ( L" s)" ) );
	write_text ( out_path, report );

	return true;

}

#endif