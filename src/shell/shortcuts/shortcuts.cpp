#include "shell/shortcuts/shortcuts.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/menus/menus.h"
#include "shell/style/icons/icons.h"
#include "platform/keys/keys.h"
#include "platform/files/files.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const wchar_t* shell::action_menu ( int32_t action ) {

	if ( action < 0 || action >= key_action_count )
		return L"";

	for ( int32_t m = 0; m < menu_count; m++ ) {

		wchar_t items [ menu_item_room ] [ 64 ];
		int32_t count = menu_items ( app_menus [ m ].items, items );

		for ( int32_t i = 0; i < count; i++ )
			if ( base::same_text ( items [ i ], key_actions [ action ].id ) )
				return app_menus [ m ].title;

	}

	return key_actions [ action ].tool ? L"Commands" : L"App";

}

bool shell::modifier_key ( uint32_t code ) {

	return code == keys::SHIFT || code == keys::CONTROL || code == keys::MENU || code == 0x5B || code == 0x5C || ( code >= 0xA0 && code <= 0xA5 );

}

void shell::write_bindings ( const key_chord bindings [ key_action_count ] [ 2 ], base::list < char >& out ) {

	out.clear ( );

	for ( int32_t i = 0; i < key_action_count; i++ ) {

		base::writer line;

		line.add ( key_actions [ i ].id );

		for ( int32_t k = 0; k < 2; k++ )
			line.add ( L" " ).number ( bindings [ i ] [ k ].code ).add ( L" " ).number ( bindings [ i ] [ k ].control ? 1 : 0 ).add ( L" " ).number ( bindings [ i ] [ k ].shift ? 1 : 0 ).add ( L" " ).number ( bindings [ i ] [ k ].alt ? 1 : 0 );

		line.add ( L"\n" );

		for ( int32_t c = 0; c < line.size ( ); c++ )
			out.push ( static_cast < char > ( line.text ( ) [ c ] ) );

	}

	out.push ( 0 );

}

bool shell::read_bindings ( const char* text, key_chord bindings [ key_action_count ] [ 2 ] ) {

	const char* at = text ? text : "";
	bool any = false;

	while ( *at ) {

		wchar_t id [ 64 ] = { };
		int32_t n = 0;
		uint32_t numbers [ 8 ] = { };
		int32_t given = 0;

		while ( *at == ' ' || *at == '\r' || *at == '\n' )
			at++;

		while ( *at && *at != ' ' && *at != '\n' && n < 63 )
			id [ n++ ] = static_cast < wchar_t > ( *at++ );

		while ( *at && *at != '\n' && given < 8 ) {

			while ( *at == ' ' )
				at++;

			if ( *at < '0' || *at > '9' )
				break;

			uint32_t value = 0;

			while ( *at >= '0' && *at <= '9' )
				value = value * 10 + static_cast < uint32_t > ( *at++ - '0' );

			numbers [ given++ ] = value;

		}

		while ( *at && *at != '\n' )
			at++;

		int32_t action = find_key_action ( id );

		if ( action < 0 || given != 8 )
			continue;

		for ( int32_t k = 0; k < 2; k++ ) {

			bindings [ action ] [ k ].code = numbers [ k * 4 ];
			bindings [ action ] [ k ].control = numbers [ k * 4 + 1 ] != 0;
			bindings [ action ] [ k ].shift = numbers [ k * 4 + 2 ] != 0;
			bindings [ action ] [ k ].alt = numbers [ k * 4 + 3 ] != 0;

		}

		any = true;

	}

	return any;

}

bool shell::app::settings_file ( const wchar_t* name, base::writer& out ) {

	wchar_t folder [ 600 ] = { };

	if ( argument ( L"--capture" ) || argument ( L"--self-test" ) || argument ( L"--script-file" ) || argument ( L"--mcp" ) || !platform::settings_folder ( folder, 590 ) )
		return false;

	platform::make_folder ( folder );
	out.add ( folder ).add ( platform::path_separator ( ) == L'\\' ? L"\\" : L"/" ).add ( name );

	return true;

}

void shell::app::load_bindings ( ) {

	base::writer path;
	base::list < char > text;

	if ( settings_file ( L"keys.txt", path ) && files::read_limited ( path.text ( ), text, keys_file_room ) && text.count ( ) > 1 )
		read_bindings ( text.data ( ), bindings );

}

void shell::app::save_bindings ( ) {

	base::writer path;
	base::list < char > body;

	if ( !settings_file ( L"keys.txt", path ) )
		return;

	write_bindings ( bindings, body );
	files::write_later ( path.text ( ), body.data ( ), body.count ( ) - 1 );

}

bool shell::app::shortcut_capture_key ( uint32_t code ) {

	if ( shortcut_action < 0 )
		return false;

	if ( modifier_key ( code ) )
		return true;

	base::writer note;
	key_chord& target = bindings [ shortcut_action ] [ shortcut_slot ];

	if ( code == keys::ESCAPE ) {

		shortcut_action = -1;
		shortcuts_note = base::text ( L"Left unchanged." );

		return true;

	}

	if ( code == keys::BACK ) {

		target = key_chord ( );
		note.add ( key_actions [ shortcut_action ].label ).add ( L" no longer has this shortcut." );

	} else {

		key_chord made;

		made.code = code;
		made.control = key_control;
		made.shift = key_shift;
		made.alt = key_alt;

		for ( int32_t i = 0; i < key_action_count; i++ )
			for ( int32_t k = 0; k < 2; k++ )
				if ( ( i != shortcut_action || k != shortcut_slot ) && chord_matches ( bindings [ i ] [ k ], made.code, made.control, made.shift, made.alt ) ) {

					bindings [ i ] [ k ] = key_chord ( );
					note.add ( L"Taken from " ).add ( key_actions [ i ].label ).add ( L". " );

				}

		target = made;
		note.add ( key_actions [ shortcut_action ].label ).add ( L" is now " );
		chord_text ( made, note );
		note.add ( L"." );

	}

	shortcuts_note = base::text ( note.text ( ) );
	shortcut_action = -1;
	save_bindings ( );
	pending = base::max ( pending, 3 );

	return true;

}

void shell::app::draw_shortcuts ( math::rect area ) {

	ensure_bindings ( );
	canvas.fill ( area, 0.0f, ink ( plugin::tone::BASE ) );

	float column = base::min ( area.w - 48.0f, 900.0f );
	float left = math::round ( area.center ( ).x - column * 0.5f );
	float y = area.y + 24.0f;

	canvas.text ( L"Keyboard shortcuts", render::font::DISPLAY, math::vec2 ( left, y + 12.0f ), ink ( plugin::tone::TITLE ) );

	if ( button ( make_id ( "shortcuts_close" ), math::rect ( left + column - 90.0f, y, 90.0f, 30.0f ), L"Close", icons::CLOSE, false ) )
		shortcuts_open = false;

	if ( button ( make_id ( "shortcuts_reset" ), math::rect ( left + column - 200.0f, y, 100.0f, 30.0f ), L"Reset all", icons::REFRESH, false ) ) {

		reset_bindings ( );
		save_bindings ( );
		shortcuts_note = base::text ( L"Every shortcut is back to its default." );

	}

	y += 40.0f;
	canvas.text ( L"Click a shortcut, then press the new keys. Backspace removes it, Esc leaves it as it was. A shortcut taken from another command is cleared there.", render::font::SMALL, math::vec2 ( left, y + 8.0f ), ink ( plugin::tone::INK_SOFT ), render::align::LEFT, column );
	y += 24.0f;

	text_field ( make_id ( "shortcuts_query" ), shortcuts_query, math::rect ( left, y, column, 32.0f ), L"Search by command, menu or key: bevel, View, Ctrl+B", icons::SEARCH, render::font::UI );
	y += 42.0f;

	if ( !shortcuts_note.empty ( ) ) {

		canvas.text ( shortcuts_note.get ( ), render::font::SMALL, math::vec2 ( left, y + 6.0f ), ink ( plugin::tone::ACCENT ), render::align::LEFT, column );
		y += 22.0f;

	}

	math::rect list_area ( left, y, column, area.bottom ( ) - y - 16.0f );
	uint64_t list_id = make_id ( "shortcuts_list" );
	base::list < int32_t > rows;

	for ( int32_t i = 0; i < key_action_count; i++ ) {

		base::writer keys_text;

		action_shortcut ( i, keys_text );

		if ( shortcuts_query.length && !base::contains_folded ( key_actions [ i ].label, shortcuts_query.text ) && !base::contains_folded ( action_menu ( i ), shortcuts_query.text ) && !base::contains_folded ( keys_text.text ( ), shortcuts_query.text ) )
			continue;

		rows.push ( i );

	}

	float content = static_cast < float > ( rows.count ( ) ) * shortcut_row;

	scroll_region ( list_id, list_area );
	shortcuts_scroll.offset = base::clamp ( shortcuts_scroll.offset - take_wheel ( list_id ) * shortcut_row * 3.0f, 0.0f, base::max ( content - list_area.h, 0.0f ) );
	canvas.push_clip ( list_area );

	for ( int32_t r = 0; r < rows.count ( ); r++ ) {

		int32_t action = rows [ static_cast < size_t > ( r ) ];
		math::rect row ( list_area.x, list_area.y + static_cast < float > ( r ) * shortcut_row - shortcuts_scroll.offset, list_area.w, shortcut_row );

		if ( row.bottom ( ) < list_area.y || row.y > list_area.bottom ( ) )
			continue;

		if ( r % 2 )
			canvas.fill ( row, 0.0f, ink ( plugin::tone::SUNKEN ).fade ( 0.5f ) );

		canvas.text ( key_actions [ action ].label, render::font::UI, math::vec2 ( row.x + 10.0f, row.center ( ).y ), ink ( plugin::tone::INK ), render::align::LEFT, row.w - shortcut_cell * 2.0f - 150.0f );
		canvas.text ( action_menu ( action ), render::font::SMALL, math::vec2 ( row.right ( ) - shortcut_cell * 2.0f - 120.0f, row.center ( ).y ), ink ( plugin::tone::INK_FAINT ) );

		for ( int32_t k = 0; k < 2; k++ ) {

			math::rect cell ( row.right ( ) - shortcut_cell * static_cast < float > ( 2 - k ) - 4.0f + static_cast < float > ( k ) * 4.0f, row.y + 3.0f, shortcut_cell - 4.0f, row.h - 6.0f );
			uint64_t id = make_id ( "shortcut_cell", action * 2 + k );
			plugin::widget& item = state ( id );
			bool capturing = shortcut_action == action && shortcut_slot == k;
			base::writer label;

			if ( interact ( id, cell, item ) ) {

				shortcut_action = action;
				shortcut_slot = k;
				shortcuts_note = base::text ( L"Press the new keys for this command." );

			}

			chord_text ( bindings [ action ] [ k ], label );
			canvas.outline ( cell, theme::radius, capturing ? ink ( plugin::tone::ACCENT_SOFT ) : ink ( plugin::tone::SUNKEN ), 1.0f, capturing ? ink ( plugin::tone::ACCENT ) : ( item.hover > 0.5f ? ink ( plugin::tone::LINE_STRONG ) : ink ( plugin::tone::LINE ) ) );
			canvas.text ( capturing ? L"Press keys" : ( label.size ( ) ? label.text ( ) : L"Add" ), render::font::SMALL, cell.center ( ), capturing || label.size ( ) ? ink ( plugin::tone::INK ) : ink ( plugin::tone::INK_FAINT ), render::align::CENTER );

			if ( item.hover > 0.5f )
				wanted_cursor = plugin::pointer::HAND;

		}

	}

	canvas.pop_clip ( );

}