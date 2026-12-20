#include "shell/asset_browser/asset_browser.h"
#include "shell/style/icons/icons.h"
#include "editor/core/core.h"
#include "editor/tools/asset_tags/asset_tags.h"
#include "assets/thumbnail/thumbnail.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const wchar_t* const shell::asset_filter_labels [ 7 ] = { L"All", L"Objects", L"Lights", L"Cameras", L"Empties", L"Materials", L"Collections" };

void shell::app::open_asset_browser ( const wchar_t* folder ) {

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;

	if ( folder && *folder )
		set_field_text ( assets_folder, folder );
	else if ( !assets_folder.length ) {

		base::writer chosen;
		const wchar_t* project = editor ? editor->model_project_path.get ( ) : nullptr;

		if ( project && *project ) {

			int32_t cut = -1;

			for ( int32_t i = 0; project [ i ]; i++ )
				if ( project [ i ] == L'\\' || project [ i ] == L'/' )
					cut = i;

			wchar_t folder_text [ 600 ] = { };

			for ( int32_t i = 0; i < cut && i < 599; i++ )
				folder_text [ i ] = project [ i ];

			chosen.add ( folder_text );

		}

		if ( !chosen.size ( ) ) {

			wchar_t home [ 512 ] = { };

			if ( platform::environment ( L"USERPROFILE", home, 480 ) )
				chosen.add ( home ).add ( L"\\Documents" );
			else if ( platform::environment ( L"HOME", home, 480 ) )
				chosen.add ( home );

		}

		set_field_text ( assets_folder, chosen.text ( ) );

	}

	assets_open = true;
	shortcuts_open = false;
	scan_asset_folder ( );

}

void shell::app::scan_asset_folder ( ) {

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;
	base::writer note;

	asset_items.clear ( );
	assets_pick = -1;
	assets_scroll.offset = 0.0f;

	if ( !editor )
		note.add ( L"The model editor is not loaded." );
	else
		editor->scan_assets ( assets_folder.text, asset_items, note );

	assets_note = base::text ( note.text ( ) );
	pending = base::max ( pending, 3 );

}

void shell::app::draw_asset_browser ( math::rect area ) {

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;

	canvas.fill ( area, 0.0f, ink ( plugin::tone::BASE ) );

	float column = base::min ( area.w - 48.0f, 1240.0f );
	float left = math::round ( area.center ( ).x - column * 0.5f );
	float y = area.y + 24.0f;

	canvas.text ( L"Assets", render::font::DISPLAY, math::vec2 ( left, y + 12.0f ), ink ( plugin::tone::TITLE ) );

	if ( button ( make_id ( "assets_close" ), math::rect ( left + column - 90.0f, y, 90.0f, 30.0f ), L"Close", icons::CLOSE, false ) )
		assets_open = false;

	if ( button ( make_id ( "assets_rescan" ), math::rect ( left + column - 200.0f, y, 100.0f, 30.0f ), L"Rescan", icons::REFRESH, false ) )
		scan_asset_folder ( );

	y += 40.0f;
	canvas.text ( L"Objects, lights, cameras, empties, materials and collections saved in the .kiln projects of a folder. Pick one: Append copies it into the scene, Link keeps it following its file. Tags come from the inspector's tags field.", render::font::SMALL, math::vec2 ( left, y + 8.0f ), ink ( plugin::tone::INK_SOFT ), render::align::LEFT, column );
	y += 24.0f;

	float folder_width = math::floor ( column * 0.55f );

	assets_folder.browse = plugin::browse_folder;

	if ( text_field ( make_id ( "assets_folder" ), assets_folder, math::rect ( left, y, folder_width, 32.0f ), L"Folder with .kiln projects, then Enter", icons::FOLDER, render::font::UI ) )
		scan_asset_folder ( );

	tip ( make_id ( "assets_folder" ), L"Type a folder and press Enter to look in it", math::rect ( left, y, folder_width, 32.0f ) );
	text_field ( make_id ( "assets_query" ), assets_query, math::rect ( left + folder_width + 8.0f, y, column - folder_width - 8.0f, 32.0f ), L"Search by name, project, detail or #tag", icons::SEARCH, render::font::UI );
	y += 42.0f;

	float x = left;

	for ( int32_t k = 0; k < 7; k++ ) {

		float chip_w = math::ceil ( chip_width ( asset_filter_labels [ k ] ) );

		if ( chip ( make_id ( "assets_kind", k ), math::rect ( x, y, chip_w, 24.0f ), asset_filter_labels [ k ], assets_kind == k - 1, true ) ) {

			assets_kind = k - 1;
			assets_pick = -1;

		}

		x += chip_w + 6.0f;

	}

	if ( !assets_note.empty ( ) )
		canvas.text ( assets_note.get ( ), render::font::SMALL, math::vec2 ( x + 10.0f, y + 12.0f ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, left + column - x - 10.0f );

	y += 32.0f;

	base::text every_tag;

	for ( const models::asset_entry& entry : asset_items )
		models::tags_join ( every_tag, entry.tags.get ( ) );

	if ( !every_tag.empty ( ) ) {

		wchar_t piece [ models::asset_tag_length ];
		int32_t listed = 0;

		x = left;
		canvas.text ( L"Tags", render::font::SMALL, math::vec2 ( x, y + 12.0f ), ink ( plugin::tone::INK_SOFT ) );
		x += 40.0f;

		for ( const wchar_t* at = every_tag.get ( ); *at && listed < asset_tag_chips; ) {

			if ( !models::next_tag ( at, piece ) )
				continue;

			float chip_w = math::ceil ( chip_width ( piece ) );

			if ( x + chip_w > left + column )
				break;

			bool on = !assets_tag.empty ( ) && !base::compare_folded ( assets_tag.get ( ), piece );

			if ( chip ( make_id ( "assets_tag", listed ), math::rect ( x, y, chip_w, 24.0f ), piece, on, true ) ) {

				assets_tag = on ? base::text ( ) : base::text ( piece );
				assets_pick = -1;

			}

			x += chip_w + 6.0f;
			listed++;

		}

		y += 32.0f;

	}

	y += 4.0f;

	base::list < int32_t > shown;

	for ( int32_t i = 0; i < asset_items.count ( ); i++ ) {

		const models::asset_entry& entry = asset_items [ static_cast < size_t > ( i ) ];

		if ( assets_kind >= 0 && static_cast < int32_t > ( entry.kind ) != assets_kind )
			continue;

		if ( !assets_tag.empty ( ) && !models::tag_listed ( entry.tags.get ( ), assets_tag.get ( ) ) )
			continue;

		if ( assets_query.length && !models::asset_matches ( entry, assets_query.text ) )
			continue;

		shown.push ( i );

	}

	bool picked = assets_pick >= 0 && assets_pick < asset_items.count ( );
	float bottom = area.bottom ( ) - 16.0f - ( picked ? asset_bar_height + 8.0f : 0.0f );
	math::rect grid ( left, y, column, base::max ( bottom - y, 40.0f ) );

	if ( shown.empty ( ) ) {

		canvas.icon ( icons::LIBRARY, math::vec2 ( grid.center ( ).x, grid.y + 60.0f ), 40.0f, ink ( plugin::tone::INK_FAINT ) );
		canvas.text ( asset_items.empty ( ) ? L"No .kiln projects in this folder yet" : L"Nothing matches the search", render::font::HEADING, math::vec2 ( grid.center ( ).x, grid.y + 110.0f ), ink ( plugin::tone::INK ), render::align::CENTER );
		canvas.text ( asset_items.empty ( ) ? L"Save a project here with File > Save project (Ctrl+S), or type another folder above and press Enter." : L"Clear the search or pick All to see every asset.", render::font::SMALL, math::vec2 ( grid.center ( ).x, grid.y + 136.0f ), ink ( plugin::tone::INK_SOFT ), render::align::CENTER );

	} else {

		int32_t across = base::max ( static_cast < int32_t > ( ( column + asset_tile_gap ) / ( asset_tile_width + asset_tile_gap ) ), 1 );
		int32_t rows = ( shown.count ( ) + across - 1 ) / across;
		float content = static_cast < float > ( rows ) * ( asset_tile_height + asset_tile_gap );
		uint64_t grid_id = make_id ( "assets_grid" );

		scroll_region ( grid_id, grid );
		assets_scroll.offset = base::clamp ( assets_scroll.offset - take_wheel ( grid_id ) * 60.0f, 0.0f, base::max ( content - grid.h, 0.0f ) );
		canvas.push_clip ( grid );

		for ( int32_t s = 0; s < shown.count ( ); s++ ) {

			int32_t index = shown [ static_cast < size_t > ( s ) ];
			const models::asset_entry& entry = asset_items [ static_cast < size_t > ( index ) ];
			math::rect tile ( grid.x + static_cast < float > ( s % across ) * ( asset_tile_width + asset_tile_gap ), grid.y + static_cast < float > ( s / across ) * ( asset_tile_height + asset_tile_gap ) - math::round ( assets_scroll.offset ), asset_tile_width, asset_tile_height );

			if ( tile.bottom ( ) < grid.y || tile.y > grid.bottom ( ) )
				continue;

			uint64_t id = make_id ( "asset_tile", index );
			plugin::widget& item = state ( id );
			bool chosen = assets_pick == index;

			if ( interact ( id, tile, item ) )
				assets_pick = index;

			canvas.outline ( tile, 4.0f, chosen ? ink ( plugin::tone::ACCENT ).fade ( 0.12f ) : item.hover > 0.5f ? ink ( plugin::tone::SUNKEN ) : render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, chosen ? ink ( plugin::tone::ACCENT ) : ink ( plugin::tone::LINE ) );

			math::rect preview ( tile.x + ( tile.w - asset_preview ) * 0.5f, tile.y + 10.0f, asset_preview, asset_preview );

			canvas.fill ( preview, 3.0f, ink ( plugin::tone::SUNKEN ) );

			if ( entry.kind == models::asset_kind::OBJECT && entry.shades.count ( ) == assets::thumbnail_cells * assets::thumbnail_cells ) {

				float cell = asset_preview / static_cast < float > ( assets::thumbnail_cells );

				for ( int32_t row = 0; row < assets::thumbnail_cells; row++ ) {

					int32_t start = 0;

					while ( start < assets::thumbnail_cells ) {

						uint8_t shade = entry.shades [ static_cast < size_t > ( row * assets::thumbnail_cells + start ) ] / 16;
						int32_t end = start + 1;

						while ( end < assets::thumbnail_cells && entry.shades [ static_cast < size_t > ( row * assets::thumbnail_cells + end ) ] / 16 == shade && ( shade != 0 ) == ( entry.shades [ static_cast < size_t > ( row * assets::thumbnail_cells + end ) ] != 0 ) )
							end++;

						if ( entry.shades [ static_cast < size_t > ( row * assets::thumbnail_cells + start ) ] ) {

							float lit = 0.2f + 0.8f * ( static_cast < float > ( shade ) * 16.0f + 8.0f ) / 255.0f;

							canvas.fill ( math::rect ( preview.x + static_cast < float > ( start ) * cell, preview.y + static_cast < float > ( row ) * cell, static_cast < float > ( end - start ) * cell, cell ), 0.0f, render::color ( entry.color [ 0 ] * lit, entry.color [ 1 ] * lit, entry.color [ 2 ] * lit, 1.0f ) );

						}

						start = end;

					}

				}

			} else if ( entry.kind == models::asset_kind::MATERIAL ) {

				math::vec2 middle = preview.center ( );

				canvas.circle ( middle, 44.0f, render::color ( entry.color [ 0 ] * 0.55f, entry.color [ 1 ] * 0.55f, entry.color [ 2 ] * 0.55f, 1.0f ) );
				canvas.circle ( math::vec2 ( middle.x - 6.0f, middle.y - 6.0f ), 36.0f, render::color ( entry.color [ 0 ] * 0.85f, entry.color [ 1 ] * 0.85f, entry.color [ 2 ] * 0.85f, 1.0f ) );
				canvas.circle ( math::vec2 ( middle.x - 16.0f, middle.y - 16.0f ), 10.0f, render::color ( 1.0f, 1.0f, 1.0f, 0.35f ) );

			} else {

				uint32_t glyph = entry.kind == models::asset_kind::LIGHT ? icons::SUN : entry.kind == models::asset_kind::CAMERA ? icons::VIDEO : entry.kind == models::asset_kind::EMPTY ? icons::LOCATION : entry.kind == models::asset_kind::COLLECTION ? icons::FOLDER : icons::PACKAGE;
				canvas.icon ( glyph, preview.center ( ), 44.0f, ink ( plugin::tone::INK_SOFT ) );

				if ( entry.kind == models::asset_kind::LIGHT ) {

					math::rect swatch ( preview.right ( ) - 26.0f, preview.bottom ( ) - 26.0f, 16.0f, 16.0f );

					canvas.outline ( swatch, 3.0f, render::color ( entry.color [ 0 ], entry.color [ 1 ], entry.color [ 2 ], 1.0f ), 1.0f, ink ( plugin::tone::LINE_STRONG ) );

				}

			}

			canvas.text ( entry.name.get ( ), render::font::UI_STRONG, math::vec2 ( tile.x + 10.0f, preview.bottom ( ) + 16.0f ), ink ( plugin::tone::INK ), render::align::LEFT, tile.w - 20.0f );
			canvas.text ( entry.detail.get ( ), render::font::SMALL, math::vec2 ( tile.x + 10.0f, preview.bottom ( ) + 34.0f ), ink ( plugin::tone::INK_SOFT ), render::align::LEFT, tile.w - 20.0f );
			canvas.text ( entry.tags.empty ( ) ? entry.file_name.get ( ) : entry.tags.get ( ), render::font::SMALL, math::vec2 ( tile.x + 10.0f, preview.bottom ( ) + 49.0f ), entry.tags.empty ( ) ? ink ( plugin::tone::INK_FAINT ) : ink ( plugin::tone::ACCENT ), render::align::LEFT, tile.w - 20.0f );
			tip ( id, entry.tags.empty ( ) ? entry.file.get ( ) : base::writer ( ).add ( entry.file.get ( ) ).add ( L"\nTags: " ).add ( entry.tags.get ( ) ).text ( ), tile );

		}

		canvas.pop_clip ( );

	}

	if ( !picked )
		return;

	const models::asset_entry& entry = asset_items [ static_cast < size_t > ( assets_pick ) ];
	math::rect bar ( left, area.bottom ( ) - 16.0f - asset_bar_height, column, asset_bar_height );
	base::writer about;
	bool linkable_kind = entry.kind != models::asset_kind::MATERIAL;
	bool collection = entry.kind == models::asset_kind::COLLECTION;

	about.add ( entry.name.get ( ) ).add ( L"  " ).add ( entry.detail.get ( ) ).add ( L", from " ).add ( entry.file_name.get ( ) );

	if ( !entry.tags.empty ( ) )
		about.add ( L", tagged " ).add ( entry.tags.get ( ) );

	canvas.outline ( bar, 4.0f, ink ( plugin::tone::RAISED ), 1.0f, ink ( plugin::tone::LINE ) );
	canvas.text ( about.text ( ), render::font::UI, math::vec2 ( bar.x + 14.0f, bar.center ( ).y ), ink ( plugin::tone::INK ), render::align::LEFT, bar.w - 300.0f );

	math::rect append_box ( bar.right ( ) - ( linkable_kind ? 260.0f : 130.0f ), bar.y + 11.0f, 120.0f, 30.0f );
	math::rect link_box ( bar.right ( ) - 130.0f, bar.y + 11.0f, 120.0f, 30.0f );
	base::writer note;

	if ( button ( make_id ( "assets_append" ), append_box, L"Append", icons::IMPORT, true ) && editor )
		editor->model_library ( collection ? L"append_collection" : L"append", entry.file.get ( ), entry.name.get ( ), note );

	tip ( make_id ( "assets_append" ), collection ? L"Copy every item of this collection into this scene; they no longer follow their file" : L"Copy it into this scene; it no longer follows its file", append_box );

	if ( linkable_kind ) {

		if ( button ( make_id ( "assets_link" ), link_box, L"Link", icons::LINK, false ) && editor ) {

			if ( entry.linkable )
				editor->model_library ( collection ? L"link_collection" : L"link", entry.file.get ( ), entry.name.get ( ), note );
			else
				note.add ( entry.name.get ( ) ).add ( L" is linked in its own project; link it from the file it comes from." );

		}

		tip ( make_id ( "assets_link" ), collection ? L"Add every item of this collection, each following its file whenever the project opens" : entry.kind == models::asset_kind::OBJECT ? L"Add it to the scene, reading its mesh and settings from its file each time the project opens" : L"Add it to the scene, reading its settings from its file each time the project opens", link_box );

	}

	if ( note.size ( ) ) {

		assets_note = base::text ( note.text ( ) );
		pending = base::max ( pending, 3 );

	}

}