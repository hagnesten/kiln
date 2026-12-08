#include "shell/chrome/chrome.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/style/icons/icons.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

void shell::app::draw_chrome ( ) {

	math::rect head = title_area;

	canvas.fill ( head, 0.0f, ink ( plugin::tone::PANEL ) );
	canvas.fill ( math::rect ( head.x, head.bottom ( ) - 1.0f, head.w, 1.0f ), 0.0f, ink ( plugin::tone::LINE ) );

	float mark = head.x + 14.0f;
	float middle = head.center ( ).y;

	canvas.fill ( math::rect ( mark, middle - 6.0f, 12.0f, 12.0f ), 2.0f, ink ( plugin::tone::ACCENT ) );
	canvas.fill ( math::rect ( mark + 3.0f, middle - 3.0f, 6.0f, 6.0f ), 1.0f, ink ( plugin::tone::PANEL ) );
	canvas.text ( product_name, render::font::UI_STRONG, math::vec2 ( mark + 20.0f, middle ), ink ( plugin::tone::TITLE ) );

	float x = mark + 20.0f + canvas.measure ( product_name, render::font::UI_STRONG ) + 18.0f;

	canvas.fill ( math::rect ( x - 9.0f, middle - 8.0f, 1.0f, 16.0f ), 0.0f, ink ( plugin::tone::LINE ) );

	if ( icon_button ( make_id ( "chrome_archive" ), math::vec2 ( x + header_button * 0.5f, middle ), header_button, icons::PACKAGE, 14.0f, L"Open a game archive (Ctrl+Shift+O)" ) )
		pending_request = request::OPEN_ARCHIVE;

	x += header_button + 2.0f;

	if ( icon_button ( make_id ( "chrome_open" ), math::vec2 ( x + header_button * 0.5f, middle ), header_button, icons::FOLDER_OPEN, 14.0f, L"Open a model file (Ctrl+O)" ) )
		pending_request = request::OPEN_FILE;

	x += header_button + 2.0f;

	if ( archive.ready ) {

		const wchar_t* name = archive_path.get ( );
		const wchar_t* leaf = name;

		for ( const wchar_t* at = name; at && *at; at++ )
			if ( *at == L'\\' || *at == L'/' )
				leaf = at + 1;

		canvas.text ( leaf, render::font::SMALL, math::vec2 ( x + 8.0f, middle ), ink ( plugin::tone::INK_SOFT ) );

	}

	float right = head.right ( ) - header_button * 0.5f - 6.0f;

	if ( icon_button ( make_id ( "chrome_full" ), math::vec2 ( right, middle ), header_button, fullscreen ? icons::BACK_TO_WINDOW : icons::FULL_SCREEN, 14.0f, fullscreen ? L"Leave full screen (F11)" : L"Full screen (F11)" ) ) {

		fullscreen = !fullscreen;
		pending_request = fullscreen ? request::FULLSCREEN : request::WINDOWED;

	}

	right -= header_button + 2.0f;

	if ( icon_button ( make_id ( "chrome_theme" ), math::vec2 ( right, middle ), header_button, light ? icons::MOON : icons::SUN, 14.0f, light ? L"Dark theme (Ctrl+Shift+L)" : L"Light theme (Ctrl+Shift+L)" ) )
		set_light ( !light );

	math::rect bar = status_area;

	canvas.fill ( bar, 0.0f, ink ( plugin::tone::PANEL ) );
	canvas.fill ( math::rect ( bar.x, bar.y, bar.w, 1.0f ), 0.0f, ink ( plugin::tone::LINE ) );

	if ( log_count > 0 ) {

		const log_line& line = logs [ log_count - 1 ];
		plugin::tone tint = line.kind == plugin::note::FAIL ? plugin::tone::DANGER : ( line.kind == plugin::note::WARN ? plugin::tone::WARNING : ( line.kind == plugin::note::GOOD ? plugin::tone::SUCCESS : plugin::tone::INK_SOFT ) );

		canvas.circle ( math::vec2 ( bar.x + 14.0f, bar.center ( ).y ), 3.0f, ink ( tint ) );
		canvas.text ( line.text.get ( ), render::font::SMALL, math::vec2 ( bar.x + 24.0f, bar.center ( ).y ), ink ( plugin::tone::INK_SOFT ), render::align::LEFT, bar.w - 220.0f );

	} else
		canvas.text ( L"Ready", render::font::SMALL, math::vec2 ( bar.x + 12.0f, bar.center ( ).y ), ink ( plugin::tone::INK_FAINT ) );

	base::writer summary;

	if ( archive.ready )
		summary.grouped ( static_cast < uint64_t > ( archive.files.entries.count ( ) ) ).add ( L" archive files" );
	else
		summary.add ( L"No archive open" );

	canvas.text ( summary.text ( ), render::font::SMALL, math::vec2 ( bar.right ( ) - 12.0f, bar.center ( ).y ), ink ( plugin::tone::INK_FAINT ), render::align::RIGHT );

}