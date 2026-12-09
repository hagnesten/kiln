#ifdef KILN_HARNESS

#include "editor/harness/dump_model/dump_model.h"
#include "editor/shared/harness/harness.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/model/model.h"
#include "assets/hull_write/hull_write.h"
#include "assets/mesh_topology/mesh_topology.h"
#include "base/clock/clock.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::hull_probe_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--hull-probe" );
	const wchar_t* entry_path = argument ( L"--model-entry" );
	const wchar_t* out_path = argument ( L"--dump-out" );

	if ( !archive_path || !entry_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	auto note = [ & ] ( const wchar_t* stage, double started ) {

		append ( report, base::writer ( ).add ( stage ).add ( L" " ).fixed ( base::seconds ( ) - started, 3 ).add ( L" s" ) );
		write_text ( out_path, report );

	};

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"probe", archive ) )
		return true;

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		if ( !base::same_text ( archive.entries [ static_cast < size_t > ( i ) ].path.get ( ), entry_path ) )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;
		base::list < assets::topology_call > calls;
		assets::topology_mesh mesh;

		if ( !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) || !assets::read_topology_calls ( doc, 0, calls ) || calls.empty ( ) || !assets::read_topology_mesh ( doc, calls [ 0 ], mesh ) )
			break;

		const float* points = mesh.positions.data ( );
		int32_t count = mesh.vertex_count;
		assets::hull_result hull;
		double started = base::seconds ( );

		append ( report, base::writer ( ).add ( L"points " ).number ( count ) );
		note ( L"start", started );
		bool quick = assets::build_quickhull ( points, count, hull );

		note ( quick ? L"build_quickhull ok" : L"build_quickhull failed", started );

		bool convex = quick && assets::hull_is_convex ( points, count, hull, assets::hull_epsilon ( points, count ) );

		note ( convex ? L"hull_is_convex yes" : L"hull_is_convex no", started );

		if ( !convex ) {

			bool plane = assets::build_plane_hull ( points, count, hull );

			note ( plane ? L"build_plane_hull ok" : L"build_plane_hull failed", started );

		}

		assets::merge_flush_faces ( points, hull );
		note ( L"merge_flush_faces", started );

		bool closed = assets::hull_is_closed ( hull );

		note ( closed ? L"hull_is_closed yes" : L"hull_is_closed no", started );

		if ( !closed ) {

			assets::hull_result exact;
			bool done = assets::build_exact_hull ( points, count, exact );

			note ( done ? L"build_exact_hull ok" : L"build_exact_hull failed", started );

		}
		assets::drop_collinear ( points, hull );
		note ( L"drop_collinear", started );
		assets::insert_t_junctions ( points, hull );
		note ( L"insert_t_junctions", started );
		assets::orient_faces ( points, hull );
		note ( L"orient_faces", started );
		assets::orient_by_neighbours ( points, hull );
		note ( L"orient_by_neighbours", started );
		assets::close_open_edges ( hull );
		note ( L"close_open_edges", started );

		assets::hull_mesh solid;

		assets::build_hull_mesh ( points, hull, solid );
		note ( L"build_hull_mesh", started );

		base::list < float > support;

		assets::support_points ( points, count, 40, support );
		note ( L"support_points", started );
		append ( report, base::writer ( ).add ( L"support count " ).number ( support.count ( ) / 3 ) );

		break;

	}

	write_text ( out_path, report );

	return true;

}

bool harness::model_dump_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--model-dump" );
	const wchar_t* entry_path = argument ( L"--model-entry" );
	const wchar_t* folder = argument ( L"--dump-out" );

	if ( !archive_path || !entry_path || !folder )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"dump", archive ) )
		return true;

	map_archive_parts ( archive_path, archive );

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !base::same_text ( entry.path.get ( ), entry_path ) )
			continue;

		base::list < uint8_t > bytes;
		assets::editable_doc doc;

		if ( !assets::extract_asset ( archive, i, bytes ) || !assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), doc ) )
			break;

		append ( report, base::writer ( ).add ( L"version " ).number ( doc.version ).add ( L" bytes " ).number ( bytes.count ( ) ) );

		base::writer whole;

		whole.add ( folder ).add ( L"\\file.bin" );
		files::write ( whole.text ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

		for ( int32_t b = 0; b < doc.blocks.count ( ); b++ ) {

			const assets::editable_block& block = doc.blocks [ static_cast < size_t > ( b ) ];
			wchar_t name [ 8 ] = { };

			assets::fourcc_text ( block.fourcc, name );
			append ( report, base::writer ( ).number ( b ).add ( L" " ).add ( name ).add ( block.structured ? L" kv3 " : L" raw " ).number ( block.structured ? assets::tree_live_count ( block.tree ) : block.raw.count ( ) ) );

			base::writer path;

			path.add ( folder ).add ( L"\\" ).number ( b ).add ( L"_" ).add ( name ).add ( block.structured ? L".kv3" : L".bin" );

			if ( block.structured ) {

				base::list < char > text;

				assets::kv3_write_text ( block.tree, text );
				files::write ( path.text ( ), text.data ( ), text.count ( ) );

			} else
				files::write ( path.text ( ), reinterpret_cast < const char* > ( block.raw.data ( ) ), block.raw.count ( ) );

		}

		break;

	}

	base::writer index;

	index.add ( folder ).add ( L"\\blocks.txt" );
	write_text ( index.text ( ), report );

	return true;

}

#endif