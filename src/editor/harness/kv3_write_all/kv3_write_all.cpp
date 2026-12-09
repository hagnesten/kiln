#ifdef KILN_HARNESS

#include "editor/harness/kv3_write_all/kv3_write_all.h"
#include "editor/shared/harness/harness.h"
#include "assets/kv3/kv3.h"
#include "assets/kv3_edit/kv3_edit.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/resource/resource.h"
#include "assets/model/model.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool harness::kv3_write_all_mode ( plugin::host& owner ) {

	bind ( owner );

	const wchar_t* archive_path = argument ( L"--kv3-write-all" );
	const wchar_t* out_path = argument ( L"--model-out" );

	if ( !archive_path || !out_path )
		return false;

	base::list < char > report;
	platform::mapping map;
	assets::asset_archive archive;

	if ( !platform::map_file ( archive_path, false, map ) || !assets::open_archive_view ( map.data, map.size, L"kv3 write", archive ) ) {

		append ( report, base::writer ( ).add ( L"FAIL open " ).add ( archive_path ) );
		write_text ( out_path, report );

		return true;

	}

	map_archive_parts ( archive_path, archive );

	int64_t blocks = 0;
	int64_t written = 0;
	int64_t same_tree = 0;
	int64_t marked = 0;
	int64_t same_members = 0;
	int64_t same_objects = 0;
	int64_t same_arrays = 0;
	int64_t same_elements = 0;
	int64_t with_blobs = 0;
	int64_t game_marked = 0;
	int64_t consistent = 0;
	int32_t listed = 0;

	auto field = [ ] ( const uint8_t* at ) {

		return static_cast < uint32_t > ( at [ 0 ] | ( at [ 1 ] << 8 ) | ( at [ 2 ] << 16 ) | ( static_cast < uint32_t > ( at [ 3 ] ) << 24 ) );

	};

	auto marker_after_types = [ & ] ( const assets::kv3_header& header, const assets::kv3_document& doc ) {

		assets::kv3_stream main;
		uint32_t main_end = 0;

		if ( !assets::layout_stream ( doc.second.data ( ), static_cast < uint32_t > ( doc.second.count ( ) ), header.objects * 4, header.bytes_two, header.shorts_two, header.ints_two, header.doubles_two, main, main_end ) )
			return false;

		uint64_t at = static_cast < uint64_t > ( main_end ) + header.types + header.block_count * 4;

		return at + 4 <= static_cast < uint64_t > ( doc.second.count ( ) ) && field ( doc.second.data ( ) + at ) == assets::kv3_end_marker;

	};

	for ( int32_t i = 0; i < archive.entries.count ( ); i++ ) {

		const assets::asset_entry& entry = archive.entries [ static_cast < size_t > ( i ) ];

		if ( !base::ends_with_folded ( entry.path.get ( ), L"_c" ) || assets::entry_missing ( archive, entry ) )
			continue;

		base::list < uint8_t > bytes;
		assets::resource_info info;

		if ( !assets::extract_asset ( archive, i, bytes ) || !assets::read_resource ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), info ) )
			continue;

		for ( const assets::resource_block& block : info.blocks ) {

			if ( block.offset + block.size > static_cast < uint64_t > ( bytes.count ( ) ) || block.size < static_cast < uint64_t > ( assets::kv3_header_v5 ) )
				continue;

			const uint8_t* data = bytes.data ( ) + block.offset;
			assets::kv3_header header;
			assets::kv3_document doc;
			assets::kv3_tree tree;

			if ( !assets::read_kv3_header ( data, block.size, header ) || header.version != 5 || !assets::parse_kv3 ( data, block.size, doc ) || !assets::tree_from_document ( doc, tree ) )
				continue;

			blocks++;
			with_blobs += header.block_count ? 1 : 0;
			game_marked += marker_after_types ( header, doc ) ? 1 : 0;

			base::list < uint8_t > out;
			assets::kv3_header again_header;
			assets::kv3_document again;
			assets::kv3_tree again_tree;
			base::writer where;

			if ( !assets::kv3_write_binary ( tree, true, out ) || !assets::read_kv3_header ( out.data ( ), static_cast < uint64_t > ( out.count ( ) ), again_header ) || again_header.version != 5 || !assets::parse_kv3 ( out.data ( ), static_cast < uint64_t > ( out.count ( ) ), again ) || !assets::tree_from_document ( again, again_tree ) ) {

				if ( listed++ < 12 )
					append ( report, base::writer ( ).add ( L"FAIL unreadable " ).add ( entry.path.get ( ) ).add ( L" " ).add ( block.name ) );

				continue;

			}

			written++;

			if ( assets::kv3_trees_equal ( tree, tree.root, again_tree, again_tree.root, false, where ) )
				same_tree++;
			else if ( listed++ < 12 )
				append ( report, base::writer ( ).add ( L"FAIL tree " ).add ( entry.path.get ( ) ).add ( L" " ).add ( block.name ).add ( L" at " ).add ( where.text ( ) ) );

			marked += marker_after_types ( again_header, again ) ? 1 : 0;

			uint32_t members = 0;
			uint32_t objects = 0;
			uint32_t main_arrays = 0;
			uint32_t main_elements = 0;

			for ( const assets::kv3_node& node : again.nodes ) {

				uint8_t type = node.type & 31;

				members += node.key >= 0 ? 1u : 0u;
				objects += type == 9 ? 1u : 0u;

				if ( type == 8 || type == 10 || type == 24 ) {

					main_arrays++;
					main_elements += node.count ? static_cast < uint32_t > ( node.count ) : 1u;

				}

			}

			consistent += field ( out.data ( ) + 104 ) == members + 1 && field ( out.data ( ) + 108 ) == objects && field ( out.data ( ) + 112 ) == main_arrays && field ( out.data ( ) + 116 ) == main_elements ? 1 : 0;
			same_members += field ( out.data ( ) + 104 ) == field ( data + 104 ) ? 1 : 0;
			same_objects += field ( out.data ( ) + 108 ) == field ( data + 108 ) ? 1 : 0;
			same_arrays += field ( out.data ( ) + 112 ) == field ( data + 112 ) ? 1 : 0;
			same_elements += field ( out.data ( ) + 116 ) == field ( data + 116 ) ? 1 : 0;

		}

	}

	bool pass = blocks > 0 && written == blocks && same_tree == blocks && marked == blocks && same_objects == blocks && consistent == blocks;

	append ( report, base::writer ( ).add ( L"KV3 v5 blocks in the game " ).number ( blocks ).add ( L" with blobs " ).number ( with_blobs ).add ( L" game blocks with the end marker after types and blob sizes " ).number ( game_marked ) );
	append ( report, base::writer ( ).add ( L"written by Kiln as KV3 v5 and parsed back " ).number ( written ).add ( L" same tree " ).number ( same_tree ).add ( L" end marker after types and blob sizes " ).number ( marked ) );
	append ( report, base::writer ( ).add ( L"header counters equal to the game's: members " ).number ( same_members ).add ( L" objects " ).number ( same_objects ).add ( L" main arrays " ).number ( same_arrays ).add ( L" main elements " ).number ( same_elements ).add ( L"; counters matching the written data (members + 1, objects, arrays outside the side buffer, their elements with empty arrays as one) " ).number ( consistent ) );
	append ( report, base::writer ( ).add ( pass ? L"PASS" : L"FAIL" ) );
	write_text ( out_path, report );

	return true;

}

#endif