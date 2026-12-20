#include "shell/chooser/chooser.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/style/icons/icons.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool shell::chooser_before ( const platform::folder_entry& a, const platform::folder_entry& b ) {

	if ( a.folder != b.folder )
		return a.folder;

	const wchar_t* x = a.name.get ( );
	const wchar_t* y = b.name.get ( );

	for ( ; *x && *y; x++, y++ ) {

		wchar_t p = *x >= L'A' && *x <= L'Z' ? static_cast < wchar_t > ( *x - L'A' + L'a' ) : *x;
		wchar_t q = *y >= L'A' && *y <= L'Z' ? static_cast < wchar_t > ( *y - L'A' + L'a' ) : *y;

		if ( p != q )
			return p < q;

	}

	return !*x && *y;

}

bool shell::chooser_matches ( const wchar_t* name, const wchar_t* types ) {

	if ( !types || !*types )
		return true;

	const wchar_t* at = types;

	while ( *at ) {

		wchar_t pattern [ 64 ] = { };
		int32_t n = 0;

		while ( *at && *at != L';' && n < 63 )
			pattern [ n++ ] = *at++;

		if ( *at == L';' )
			at++;

		if ( n && base::wildcard_folded ( name, pattern ) )
			return true;

	}

	return false;

}

bool shell::chooser_rooted ( const wchar_t* path ) {

	if ( !path || !*path )
		return false;

	return path [ 0 ] == L'/' || path [ 0 ] == L'\\' || ( path [ 1 ] == L':' && ( ( path [ 0 ] >= L'a' && path [ 0 ] <= L'z' ) || ( path [ 0 ] >= L'A' && path [ 0 ] <= L'Z' ) ) );

}

void shell::chooser_parent ( const wchar_t* path, wchar_t out [ chooser_path_room ] ) {

	int32_t length = 0;
	int32_t cut = -1;
	int32_t first = -1;

	for ( ; path && path [ length ] && length < chooser_path_room - 1; length++ )
		out [ length ] = path [ length ];

	out [ length ] = 0;

	while ( length > 1 && ( out [ length - 1 ] == L'/' || out [ length - 1 ] == L'\\' ) && out [ length - 2 ] != L':' )
		out [ --length ] = 0;

	for ( int32_t i = 0; i < length; i++ ) {

		if ( out [ i ] != L'/' && out [ i ] != L'\\' )
			continue;

		if ( first < 0 )
			first = i;

		if ( i < length - 1 )
			cut = i;

	}

	if ( cut < 0 )
		return;

	out [ cut == first ? cut + 1 : cut ] = 0;

}

void shell::chooser_join ( const wchar_t* folder, const wchar_t* name, wchar_t out [ chooser_path_room ] ) {

	int32_t n = 0;

	if ( chooser_rooted ( name ) )
		folder = L"";

	for ( ; folder && folder [ n ] && n < chooser_path_room - 2; n++ )
		out [ n ] = folder [ n ];

	if ( n && out [ n - 1 ] != L'/' && out [ n - 1 ] != L'\\' )
		out [ n++ ] = chooser_slash;

	for ( int32_t i = 0; name && name [ i ] && n < chooser_path_room - 1; i++ )
		out [ n++ ] = name [ i ];

	out [ n ] = 0;

}

void shell::app::open_chooser ( int32_t purpose ) {

	wchar_t start [ chooser_path_room ] = { };

	chooser.purpose = purpose;
	chooser.kind = plugin::browse_file;
	chooser.types = base::text ( purpose == chooser_for_archive ? L"*.vpk" : purpose == chooser_for_model ? L"*.kiln;*.vmdl_c;*.vmdl;*.glb;*.gltf;*.fbx;*.obj;*.smd;*.dmx;*.stl;*.ply;*.dae;*.usda;*.usd;*.usdc;*.usdz;*.abc;*.vpcf;*.vpcf_c;*.vpk" : L"" );
	chooser.every = false;
	chooser.note = base::text ( );
	set_field_text ( chooser.name, L"" );

	if ( purpose == chooser_for_field && browse_target ) {

		chooser.kind = browse_target->browse ? browse_target->browse : plugin::browse_file;
		chooser.types = base::text ( browse_target->browse_types ? browse_target->browse_types : L"" );

		if ( chooser_rooted ( browse_target->text ) ) {

			if ( platform::is_folder ( browse_target->text ) )
				base::copy_text ( browse_target->text, start, chooser_path_room );
			else {

				chooser_parent ( browse_target->text, start );

				int32_t cut = base::text_length ( start );
				const wchar_t* leaf = browse_target->text + cut;

				while ( *leaf == L'/' || *leaf == L'\\' )
					leaf++;

				if ( chooser.kind != plugin::browse_folder )
					set_field_text ( chooser.name, leaf );

			}

		}

	}

	if ( !*start || !platform::is_folder ( start ) ) {

		if ( chooser.folder.length && platform::is_folder ( chooser.folder.text ) )
			base::copy_text ( chooser.folder.text, start, chooser_path_room );
		else {

			wchar_t home [ 512 ] = { };

			if ( platform::environment ( L"USERPROFILE", home, 480 ) )
				base::copy_text ( base::writer ( ).add ( home ).add ( L"\\Documents" ).text ( ), start, chooser_path_room );
			else if ( platform::environment ( L"HOME", home, 480 ) )
				base::copy_text ( home, start, chooser_path_room );
			else
				base::copy_text ( L"/", start, chooser_path_room );

		}

	}

	chooser.open = true;
	chooser.focus_name = true;
	menu_open = -1;
	chooser_enter ( start );

}

void shell::app::chooser_enter ( const wchar_t* folder ) {

	wchar_t kept [ chooser_path_room ] = { };

	base::copy_text ( folder ? folder : L"", kept, chooser_path_room );
	set_field_text ( chooser.folder, kept );
	chooser.items.clear ( );
	chooser.pick = -1;
	chooser.scroll.offset = 0.0f;

	if ( !platform::list_folder ( chooser.folder.text, chooser.items ) )
		chooser.note = base::text ( L"That folder cannot be read." );
	else
		chooser.note = base::text ( );

	for ( int32_t i = 1; i < chooser.items.count ( ); i++ ) {

		platform::folder_entry moved = chooser.items [ static_cast < size_t > ( i ) ];
		int32_t at = i;

		while ( at > 0 && chooser_before ( moved, chooser.items [ static_cast < size_t > ( at - 1 ) ] ) ) {

			chooser.items [ static_cast < size_t > ( at ) ] = chooser.items [ static_cast < size_t > ( at - 1 ) ];
			at--;

		}

		chooser.items [ static_cast < size_t > ( at ) ] = moved;

	}

	chooser_filter ( );
	pending = base::max ( pending, 3 );

}

void shell::app::chooser_filter ( ) {

	chooser.shown.clear ( );

	for ( int32_t i = 0; i < chooser.items.count ( ); i++ ) {

		const platform::folder_entry& entry = chooser.items [ static_cast < size_t > ( i ) ];

		if ( entry.name.get ( ) [ 0 ] == L'.' )
			continue;

		if ( !entry.folder && ( chooser.kind == plugin::browse_folder || ( !chooser.every && !chooser_matches ( entry.name.get ( ), chooser.types.get ( ) ) ) ) )
			continue;

		chooser.shown.push ( i );

	}

	chooser.pick = -1;
	chooser.scroll.offset = 0.0f;

}

void shell::app::close_chooser ( bool given ) {

	chooser.open = false;

	if ( focused_field == &chooser.folder || focused_field == &chooser.name ) {

		focused_field = nullptr;
		focus_id = 0;

	}

	if ( !given && chooser.purpose == chooser_for_field )
		path_picked ( nullptr );

	pending = base::max ( pending, 3 );

}

void shell::app::chooser_accept ( ) {

	wchar_t path [ chooser_path_room ] = { };

	if ( chooser.name.length )
		chooser_join ( chooser.folder.text, chooser.name.text, path );
	else
		base::copy_text ( chooser.folder.text, path, chooser_path_room );

	bool folder = platform::is_folder ( path );

	if ( chooser.kind == plugin::browse_folder ) {

		if ( !folder ) {

			chooser.note = base::text ( L"That is not a folder." );

			return;

		}

	} else if ( folder ) {

		set_field_text ( chooser.name, L"" );
		chooser_enter ( path );

		return;

	} else if ( !chooser.name.length ) {

		chooser.note = base::text ( chooser.kind == plugin::browse_save ? L"Type a file name first." : L"Pick a file first." );

		return;

	} else if ( chooser.kind != plugin::browse_save && !platform::exists ( path ) ) {

		chooser.note = base::text ( L"There is no file with that name here." );

		return;

	}

	if ( base::text_length ( path ) > 255 ) {

		chooser.note = base::text ( L"That path is longer than 255 characters." );

		return;

	}

	int32_t purpose = chooser.purpose;

	close_chooser ( true );

	if ( purpose == chooser_for_field )
		path_picked ( path );
	else if ( purpose == chooser_for_archive )
		open_archive ( path );
	else
		file_picked ( path );

}

bool shell::app::chooser_key ( uint32_t code ) {

	if ( !chooser.open )
		return false;

	if ( code == keys::ESCAPE ) {

		close_chooser ( false );

		return true;

	}

	if ( code == keys::UP || code == keys::DOWN ) {

		int32_t count = chooser.shown.count ( );

		if ( !count )
			return true;

		chooser.pick = base::clamp ( chooser.pick + ( code == keys::DOWN ? 1 : -1 ), 0, count - 1 );

		const platform::folder_entry& entry = chooser.items [ static_cast < size_t > ( chooser.shown [ static_cast < size_t > ( chooser.pick ) ] ) ];

		set_field_text ( chooser.name, entry.name.get ( ) );
		chooser.scroll.offset = base::clamp ( chooser.scroll.offset, static_cast < float > ( chooser.pick + 1 ) * chooser_row - chooser.page, static_cast < float > ( chooser.pick ) * chooser_row );
		pending = base::max ( pending, 2 );

		return true;

	}

	if ( code == keys::RETURN && !focused_field ) {

		chooser_accept ( );

		return true;

	}

	return false;

}

void shell::app::draw_chooser ( ) {

	math::rect scrim ( 0.0f, title_area.bottom ( ), w, h - title_area.bottom ( ) );
	uint64_t scrim_id = make_id ( "chooser_scrim" );

	if ( interact ( scrim_id, scrim, state ( scrim_id ) ) ) {

		close_chooser ( false );

		return;

	}

	canvas.fill ( scrim, 0.0f, ink ( plugin::tone::BASE ).fade ( 0.6f ) );

	float panel_w = math::floor ( base::min ( chooser_width, w - 32.0f ) );
	float panel_h = math::floor ( base::min ( chooser_height, scrim.h - 32.0f ) );
	math::rect panel ( math::round ( w * 0.5f - panel_w * 0.5f ), title_area.bottom ( ) + 12.0f, panel_w, panel_h );
	uint64_t panel_id = make_id ( "chooser_panel" );
	bool folders = chooser.kind == plugin::browse_folder;
	bool saving = chooser.kind == plugin::browse_save;
	const wchar_t* title = chooser.purpose == chooser_for_archive ? L"Open a game archive" : chooser.purpose == chooser_for_model ? L"Open a model" : folders ? L"Pick a folder" : saving ? L"Pick where to save" : L"Pick a file";

	interact ( panel_id, panel, state ( panel_id ) );
	canvas.outline ( panel, 8.0f, ink ( plugin::tone::PANEL ), 1.0f, ink ( plugin::tone::LINE_STRONG ) );

	float left = panel.x + 16.0f;
	float right = panel.right ( ) - 16.0f;
	float y = panel.y + 14.0f;

	canvas.text ( title, render::font::HEADING, math::vec2 ( left, y + 11.0f ), ink ( plugin::tone::TITLE ) );

	if ( icon_button ( make_id ( "chooser_close" ), math::vec2 ( right - 11.0f, y + 11.0f ), 22.0f, icons::CLOSE, 10.0f, L"Close without picking (Esc)" ) ) {

		close_chooser ( false );

		return;

	}

	y += 34.0f;

	math::rect up_box ( left, y, 32.0f, 32.0f );
	math::rect folder_box ( left + 38.0f, y, right - left - 38.0f, 32.0f );
	uint64_t folder_id = make_id ( "chooser_folder" );

	if ( icon_button ( make_id ( "chooser_up" ), up_box.center ( ), 30.0f, icons::ARROW_UP, 12.0f, L"Go to the folder above this one" ) ) {

		wchar_t above [ chooser_path_room ] = { };

		chooser_parent ( chooser.folder.text, above );
		chooser_enter ( above );

	}

	if ( text_field ( folder_id, chooser.folder, folder_box, L"Folder, then Enter", icons::FOLDER, render::font::UI ) ) {

		wchar_t typed_folder [ chooser_path_room ] = { };

		base::copy_text ( chooser.folder.text, typed_folder, chooser_path_room );
		chooser_enter ( typed_folder );

	}

	y += 42.0f;

	base::writer caption;

	caption.number ( chooser.shown.count ( ) ).add ( chooser.shown.count ( ) == 1 ? L" ITEM" : L" ITEMS" );

	if ( !folders && !chooser.every && !chooser.types.empty ( ) )
		caption.add ( L"  " ).add ( chooser.purpose == chooser_for_model ? L"PROJECTS, MODELS AND MESHES" : chooser.types.get ( ) );

	canvas.text ( caption.text ( ), render::font::TINY, math::vec2 ( left, y + 12.0f ), ink ( plugin::tone::INK_FAINT ), render::align::LEFT, right - left - 220.0f );

	if ( !folders && !chooser.types.empty ( ) ) {

		float every_w = chip_width ( L"every file" );
		float match_w = chip_width ( L"matching" );

		if ( chip ( make_id ( "chooser_matching" ), math::rect ( right - every_w - match_w - 6.0f, y, match_w, 24.0f ), L"matching", !chooser.every, true ) && chooser.every ) {

			chooser.every = false;
			chooser_filter ( );

		}

		if ( chip ( make_id ( "chooser_every" ), math::rect ( right - every_w, y, every_w, 24.0f ), L"every file", chooser.every, true ) && !chooser.every ) {

			chooser.every = true;
			chooser_filter ( );

		}

	}

	y += 32.0f;

	float foot = 86.0f;
	math::rect list_area ( left, y, right - left, panel.bottom ( ) - y - foot );
	uint64_t list_id = make_id ( "chooser_list" );
	float content = static_cast < float > ( chooser.shown.count ( ) ) * chooser_row;
	int32_t entered = -1;
	bool accepted = false;

	canvas.outline ( list_area, theme::radius, ink ( plugin::tone::SUNKEN ), 1.0f, ink ( plugin::tone::LINE ) );
	chooser.page = list_area.h - 8.0f;
	scroll_region ( list_id, list_area );
	chooser.scroll.offset = base::clamp ( chooser.scroll.offset - take_wheel ( list_id ) * chooser_row * 3.0f, 0.0f, base::max ( content - chooser.page, 0.0f ) );

	math::rect rows ( list_area.x + 4.0f, list_area.y + 4.0f, list_area.w - 8.0f, list_area.h - 8.0f );

	canvas.push_clip ( rows );

	if ( chooser.shown.empty ( ) )
		canvas.text ( chooser.note.empty ( ) ? ( folders ? L"No folders inside this one" : L"Nothing here matches. Pick every file to see the rest." ) : chooser.note.get ( ), render::font::SMALL, math::vec2 ( rows.center ( ).x, rows.y + 40.0f ), ink ( plugin::tone::INK_SOFT ), render::align::CENTER );

	for ( int32_t s = base::max ( static_cast < int32_t > ( chooser.scroll.offset / chooser_row ), 0 ); s < chooser.shown.count ( ); s++ ) {

		math::rect row ( rows.x, rows.y + static_cast < float > ( s ) * chooser_row - math::round ( chooser.scroll.offset ), rows.w, chooser_row );

		if ( row.y > rows.bottom ( ) )
			break;

		int32_t index = chooser.shown [ static_cast < size_t > ( s ) ];
		const platform::folder_entry& entry = chooser.items [ static_cast < size_t > ( index ) ];
		uint64_t id = make_id ( "chooser_row", index );
		plugin::widget& item = state ( id );

		if ( interact ( id, row, item ) ) {

			chooser.pick = s;
			set_field_text ( chooser.name, entry.name.get ( ) );

			if ( double_event ) {

				if ( entry.folder )
					entered = index;
				else
					accepted = true;

			}

		}

		if ( chooser.pick == s )
			canvas.fill ( row, theme::radius, ink ( plugin::tone::ACCENT_SOFT ) );
		else if ( item.hover > 0.5f )
			canvas.fill ( row, theme::radius, ink ( plugin::tone::HOVER ) );

		canvas.icon ( entry.folder ? icons::FOLDER : icons::DOCUMENT, math::vec2 ( row.x + 15.0f, row.center ( ).y ), 12.0f, entry.folder ? ink ( plugin::tone::ACCENT ) : ink ( plugin::tone::INK_FAINT ) );
		canvas.text ( entry.name.get ( ), render::font::UI, math::vec2 ( row.x + 32.0f, row.center ( ).y ), ink ( plugin::tone::INK ), render::align::LEFT, row.w - 44.0f );

	}

	canvas.pop_clip ( );

	y = list_area.bottom ( ) + 10.0f;

	float button_w = 104.0f;
	const wchar_t* go = folders ? L"Pick folder" : saving ? L"Save here" : L"Open";
	math::rect name_box ( left, y, right - left - button_w * 2.0f - 16.0f, 32.0f );
	math::rect go_box ( name_box.right ( ) + 8.0f, y, button_w, 32.0f );
	math::rect cancel_box ( go_box.right ( ) + 8.0f, y, button_w, 32.0f );
	uint64_t name_id = make_id ( "chooser_name" );

	if ( chooser.focus_name ) {

		focus ( name_id, chooser.name, true );
		chooser.focus_name = false;

	}

	if ( text_field ( name_id, chooser.name, name_box, folders ? L"A folder inside this one, or empty for this folder" : saving ? L"File name to save as" : L"File name", folders ? icons::FOLDER : icons::DOCUMENT, render::font::UI ) )
		accepted = true;

	if ( button ( make_id ( "chooser_go" ), go_box, go, 0, true ) )
		accepted = true;

	if ( button ( make_id ( "chooser_cancel" ), cancel_box, L"Cancel", 0, false ) ) {

		close_chooser ( false );

		return;

	}

	canvas.text ( chooser.shown.empty ( ) || chooser.note.empty ( ) ? ( chooser.note.empty ( ) ? L"Double-click a folder to go in. Up and Down pick, Enter opens, Esc closes." : L"" ) : chooser.note.get ( ), render::font::SMALL, math::vec2 ( left, y + 46.0f ), chooser.note.empty ( ) ? ink ( plugin::tone::INK_FAINT ) : ink ( plugin::tone::WARNING ), render::align::LEFT, right - left );

	if ( entered >= 0 ) {

		wchar_t inside [ chooser_path_room ] = { };

		chooser_join ( chooser.folder.text, chooser.items [ static_cast < size_t > ( entered ) ].name.get ( ), inside );
		set_field_text ( chooser.name, L"" );
		chooser_enter ( inside );

	} else if ( accepted )
		chooser_accept ( );

}