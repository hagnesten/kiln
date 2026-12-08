#ifdef KILN_HARNESS

#include "editor/harness/dump_model/dump_model.h"
#include "editor/shared/harness/harness.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/model/model.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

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