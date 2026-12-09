#ifdef KILN_HARNESS

#include "editor/harness/sculpt_bench/sculpt_bench.h"
#include "editor/shared/harness/harness.h"
#include "assets/sculpt_session/sculpt_session.h"
#include "assets/model_build/model_build.h"
#include "base/clock/clock.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/writer/writer.h"

bool harness::model_sculpt_bench_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* out_path = argument ( L"--model-sculpt-bench" );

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

	auto to_mesh = [ ] ( const assets::build_part& part, assets::topology_mesh& out ) {

		out.positions = part.positions;
		out.triangles = part.triangles;
		out.vertex_count = part.positions.count ( ) / 3;

	};

	{

		assets::build_part part;
		assets::topology_mesh mesh;

		assets::build_sphere ( 16.0f, 64, 128, nullptr, part );
		to_mesh ( part, mesh );

		base::list < float > points;
		int32_t ring = 32 * 129;

		for ( int32_t s = 0; s < 14; s++ )
			for ( int32_t k = 0; k < 3; k++ )
				points.push ( mesh.positions [ static_cast < size_t > ( ring + s ) * 3 + static_cast < size_t > ( k ) ] );

		const assets::sculpt_brush brushes [ 4 ] = { assets::sculpt_brush::draw, assets::sculpt_brush::smooth, assets::sculpt_brush::clay, assets::sculpt_brush::inflate };
		const int32_t mirrors [ 4 ] = { -1, -1, 1, 0 };
		bool all_same = true;

		for ( int32_t b = 0; b < 4; b++ ) {

			assets::sculpt_settings settings;
			base::list < float > stroke_moved;
			base::list < uint8_t > stroke_touched;
			assets::sculpt_report stroke_report;
			assets::sculpt_session session;
			base::list < int32_t > changed;
			base::list < float > session_moved;
			base::list < uint8_t > session_touched;

			settings.brush = brushes [ b ];
			settings.radius = 4.0f;
			settings.strength = 0.6f;
			settings.mirror = mirrors [ b ];

			assets::sculpt_stroke ( mesh, points, settings, stroke_moved, stroke_touched, stroke_report );
			assets::begin_sculpt_session ( mesh, session );

			for ( int32_t i = 0; i + 2 < points.count ( ); i += 3 )
				assets::sculpt_session_dab ( session, settings, points.data ( ) + static_cast < size_t > ( i ), changed );

			assets::sculpt_session_result ( session, session_moved, session_touched );

			bool same = session_moved.count ( ) == stroke_moved.count ( ) && stroke_report.touched > 0;

			for ( int32_t i = 0; same && i < stroke_moved.count ( ); i++ )
				same = session_moved [ static_cast < size_t > ( i ) ] == stroke_moved [ static_cast < size_t > ( i ) ];

			for ( int32_t i = 0; same && i < stroke_touched.count ( ); i++ )
				same = session_touched [ static_cast < size_t > ( i ) ] == stroke_touched [ static_cast < size_t > ( i ) ];

			all_same = all_same && same;

		}

		check ( all_same, L"sculpting through a session does not give exactly the positions of the full stroke for draw, smooth, mirrored clay and mirrored inflate" );

	}

	assets::build_part big;
	assets::topology_mesh mesh;
	double started = base::seconds ( );

	assets::build_sphere ( 50.0f, 500, 1000, nullptr, big );
	to_mesh ( big, mesh );

	double built = base::seconds ( ) - started;
	assets::sculpt_session session;

	started = base::seconds ( );

	bool begun = assets::begin_sculpt_session ( mesh, session );
	double begin_time = base::seconds ( ) - started;
	base::list < double > times;
	base::list < int32_t > changed;
	assets::sculpt_settings settings;
	int64_t moved = 0;

	settings.brush = assets::sculpt_brush::draw;
	settings.radius = 2.5f;
	settings.strength = 0.5f;
	settings.mirror = 0;

	for ( int32_t d = 0; begun && d < bench_dabs; d++ ) {

		float angle = static_cast < float > ( d ) * 0.01f;
		float sine = 0.0f;
		float cosine = 1.0f;

		math::sin_cos ( angle, sine, cosine );

		float center [ 3 ] = { cosine * 50.0f * 0.8f, sine * 50.0f * 0.8f, 30.0f };

		started = base::seconds ( );
		moved += assets::sculpt_session_dab ( session, settings, center, changed );
		times.push ( ( base::seconds ( ) - started ) * 1000.0 );

	}

	double total = 0.0;

	for ( double t : times )
		total += t;

	base::sort ( times.data ( ), times.count ( ), [ ] ( double a, double b ) { return a < b; } );

	double mean = times.empty ( ) ? 0.0 : total / static_cast < double > ( times.count ( ) );
	double slow = times.empty ( ) ? 0.0 : times [ static_cast < size_t > ( times.count ( ) * 95 / 100 ) ];

	check ( begun && moved > 0 && mean < bench_mean_limit_ms && slow < bench_slow_limit_ms, L"a million-triangle sphere does not sculpt within 8 ms a dab on average and 16 ms at the 95th percentile" );

	base::list < float > single;
	base::list < float > full_moved;
	base::list < uint8_t > full_touched;
	assets::sculpt_report full_report;

	single.push ( 40.0f );
	single.push ( 0.0f );
	single.push ( 30.0f );
	settings.mirror = -1;
	started = base::seconds ( );
	assets::sculpt_stroke ( mesh, single, settings, full_moved, full_touched, full_report );

	double full_time = ( base::seconds ( ) - started ) * 1000.0;

	append ( report, base::writer ( ).add ( L"checks " ).number ( checks ).add ( L" passed " ).number ( passed ).add ( L" | sphere of " ).number ( mesh.triangles.count ( ) / 3 ).add ( L" triangles and " ).number ( mesh.vertex_count ).add ( L" vertices built in " ).fixed ( built, 2 ).add ( L" s, session ready in " ).fixed ( begin_time, 2 ).add ( L" s; " ).number ( times.count ( ) ).add ( L" mirrored draw dabs: mean " ).fixed ( mean, 3 ).add ( L" ms, 95th percentile " ).fixed ( slow, 3 ).add ( L" ms, " ).number ( moved ).add ( L" vertex moves; one dab through the whole-mesh path takes " ).fixed ( full_time, 1 ).add ( L" ms" ) );
	write_text ( out_path, report );

	return true;

}

#endif