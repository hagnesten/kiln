#include "shell/chrome/chrome.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/workspaces/workspaces.h"
#include "shell/style/icons/icons.h"
#include "editor/core/core.h"
#include "editor/views/editor/editor.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

const uint32_t shell::logo_tints [ 3 ] = { logo_top, logo_left, logo_right };

void shell::logo_faces ( float gap, float out [ 3 ] [ 4 ] [ 2 ] ) {

	const float corners [ 7 ] [ 2 ] = { { 12.0f, 1.5f }, { 21.1f, 6.75f }, { 21.1f, 17.25f }, { 12.0f, 22.5f }, { 2.9f, 17.25f }, { 2.9f, 6.75f }, { 12.0f, 12.0f } };
	const int32_t faces [ 3 ] [ 4 ] = { { 0, 1, 6, 5 }, { 5, 6, 3, 4 }, { 6, 1, 2, 3 } };
	const bool shared [ 3 ] [ 4 ] = { { false, true, true, false }, { true, true, false, false }, { true, false, false, true } };

	for ( int32_t f = 0; f < 3; f++ ) {

		float lines [ 4 ] [ 4 ] = { };
		float mx = 0.0f;
		float my = 0.0f;

		for ( int32_t k = 0; k < 4; k++ ) {

			mx += corners [ faces [ f ] [ k ] ] [ 0 ] * 0.25f;
			my += corners [ faces [ f ] [ k ] ] [ 1 ] * 0.25f;

		}

		for ( int32_t k = 0; k < 4; k++ ) {

			const float* a = corners [ faces [ f ] [ k ] ];
			const float* b = corners [ faces [ f ] [ ( k + 1 ) % 4 ] ];
			float dx = b [ 0 ] - a [ 0 ];
			float dy = b [ 1 ] - a [ 1 ];
			float length = math::sqrt ( dx * dx + dy * dy );
			float nx = -dy / length;
			float ny = dx / length;

			if ( nx * ( mx - a [ 0 ] ) + ny * ( my - a [ 1 ] ) < 0.0f ) {

				nx = -nx;
				ny = -ny;

			}
			float push = shared [ f ] [ k ] ? gap * 0.5f : 0.0f;

			lines [ k ] [ 0 ] = a [ 0 ] + nx * push;
			lines [ k ] [ 1 ] = a [ 1 ] + ny * push;
			lines [ k ] [ 2 ] = dx;
			lines [ k ] [ 3 ] = dy;

		}

		for ( int32_t k = 0; k < 4; k++ ) {

			const float* p = lines [ ( k + 3 ) % 4 ];
			const float* q = lines [ k ];
			float cross = p [ 2 ] * q [ 3 ] - p [ 3 ] * q [ 2 ];
			float t = cross != 0.0f ? ( ( q [ 0 ] - p [ 0 ] ) * q [ 3 ] - ( q [ 1 ] - p [ 1 ] ) * q [ 2 ] ) / cross : 1.0f;

			out [ f ] [ k ] [ 0 ] = p [ 0 ] + p [ 2 ] * t;
			out [ f ] [ k ] [ 1 ] = p [ 1 ] + p [ 3 ] * t;

		}

	}

}

void shell::app::draw_logo ( math::rect tile ) {

	float s = tile.w / 24.0f;
	float quads [ 3 ] [ 4 ] [ 2 ];

	logo_faces ( logo_gap, quads );

	for ( int32_t f = 0; f < 3; f++ ) {

		math::vec2 points [ 4 ];

		for ( int32_t k = 0; k < 4; k++ )
			points [ k ] = math::vec2 ( tile.x + quads [ f ] [ k ] [ 0 ] * s, tile.y + quads [ f ] [ k ] [ 1 ] * s );

		canvas.polygon ( points [ 0 ], points [ 1 ], points [ 2 ], points [ 3 ], 0.35f * s, render::rgb ( logo_tints [ f ] ) );

	}

}

float shell::app::draw_window_buttons ( math::rect head ) {

	if ( fullscreen )
		return head.right ( );

	const uint32_t glyphs [ 3 ] = { icons::MINIMIZE, zoomed ? icons::RESTORE : icons::MAXIMIZE, icons::CLOSE };
	const wchar_t* tips [ 3 ] = { L"Minimize", zoomed ? L"Restore down" : L"Maximize", L"Close" };
	float x = head.right ( ) - window_button_width * 3.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		math::rect cell ( x + window_button_width * static_cast < float > ( k ), head.y, window_button_width, head.h );
		uint64_t id = make_id ( "chrome_window", k );
		plugin::widget& item = state ( id );
		bool pressed = active_id == id && mouse_down;

		if ( interact ( id, cell, item ) )
			pending_request = k == 0 ? request::MINIMIZE : ( k == 1 ? request::MAXIMIZE : request::CLOSE );

		render::color glyph = ink ( plugin::tone::INK_SOFT );

		if ( k == 2 && ( item.hover > 0.5f || pressed ) ) {

			canvas.fill ( cell, 0.0f, render::rgb ( close_hover ).fade ( pressed ? 0.8f : 1.0f ) );
			glyph = render::rgb ( 0xFFFFFF );

		} else if ( item.hover > 0.5f || pressed ) {

			canvas.fill ( cell, 0.0f, ink ( pressed ? plugin::tone::RAISED : plugin::tone::HOVER ) );
			glyph = ink ( plugin::tone::INK );

		}

		canvas.icon ( glyphs [ k ], cell.center ( ), 10.0f, glyph );

	}

	return x - 4.0f;

}

bool shell::app::caption_at ( float pixel_x, float pixel_y ) const {

	math::vec2 point ( pixel_x / dpi, pixel_y / dpi );

	if ( fullscreen || !title_area.contains ( point ) )
		return false;

	for ( const hit_rect& entry : hits )
		if ( entry.area.contains ( point ) )
			return false;

	return true;

}

void shell::app::draw_chrome ( ) {

	math::rect head = title_area;
	float middle = head.center ( ).y;
	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;

	canvas.fill ( head, 0.0f, ink ( plugin::tone::SUNKEN ) );
	draw_logo ( math::rect ( head.x + 12.0f, middle - 11.0f, 22.0f, 22.0f ) );

	float x = head.x + 46.0f;

	for ( int32_t i = 0; i < workspace_count; i++ ) {

		float label_w = math::ceil ( canvas.measure ( workspace_names [ i ], render::font::UI ) );
		math::rect tab ( x, head.y + 5.0f, label_w + tab_pad * 2.0f, head.h - 10.0f );
		uint64_t id = make_id ( "kiln_workspace", i );
		plugin::widget& item = state ( id );
		bool picked = current_workspace == i;

		agent.tab_cells [ i ] = tab;

		if ( interact ( id, tab, item ) )
			apply_workspace ( i );

		if ( picked )
			canvas.fill ( tab, theme::radius, ink ( plugin::tone::RAISED ) );
		else if ( item.hover > 0.5f )
			canvas.fill ( tab, theme::radius, ink ( plugin::tone::HOVER ) );

		if ( picked )
			canvas.fill ( math::rect ( tab.x + tab_pad, tab.bottom ( ) - 2.0f, tab.w - tab_pad * 2.0f, 2.0f ), 1.0f, ink ( plugin::tone::ACCENT ) );

		canvas.text ( workspace_names [ i ], render::font::UI, tab.center ( ), picked ? ink ( plugin::tone::INK ) : ink ( plugin::tone::INK_SOFT ), render::align::CENTER );
		tip ( id, workspace_tips [ i ], tab );
		x += tab.w + 2.0f;

	}

	float right = draw_window_buttons ( head ) - header_button * 0.5f - 8.0f;
	float find_w = right - x > 620.0f ? 176.0f : 30.0f;

	draw_finder_button ( math::rect ( x + 10.0f, middle - 13.0f, find_w, 26.0f ) );
	x += find_w + 18.0f;

	if ( icon_button ( make_id ( "chrome_full" ), math::vec2 ( right, middle ), header_button, fullscreen ? icons::BACK_TO_WINDOW : icons::FULL_SCREEN, 14.0f, fullscreen ? L"Leave full screen (F11)" : L"Full screen (F11)" ) ) {

		fullscreen = !fullscreen;
		pending_request = fullscreen ? request::FULLSCREEN : request::WINDOWED;

	}

	right -= header_button + 2.0f;

	if ( icon_button ( make_id ( "chrome_theme" ), math::vec2 ( right, middle ), header_button, light ? icons::MOON : icons::SUN, 14.0f, light ? L"Dark theme (Ctrl+Shift+L)" : L"Light theme (Ctrl+Shift+L)" ) )
		set_light ( !light );

	right -= header_button + 2.0f;

	if ( icon_button ( make_id ( "chrome_open" ), math::vec2 ( right, middle ), header_button, icons::FOLDER_OPEN, 14.0f, L"Open a model or mesh file (Ctrl+O)" ) )
		pending_request = request::OPEN_FILE;

	right -= header_button + 2.0f;

	if ( icon_button ( make_id ( "chrome_archive" ), math::vec2 ( right, middle ), header_button, icons::LIBRARY, 14.0f, L"Open a Source 2 game archive, pak01_dir.vpk (Ctrl+Shift+O)" ) )
		pending_request = request::OPEN_ARCHIVE;

	right -= header_button * 0.5f + 10.0f;
	canvas.fill ( math::rect ( right, middle - 9.0f, 1.0f, 18.0f ), 0.0f, ink ( plugin::tone::LINE ) );

	if ( editor && editor->model_open ) {

		float strip_w = base::min ( models::actions_width, right - x - 16.0f );

		if ( strip_w > 120.0f )
			editor->draw_model_actions ( math::rect ( right - 8.0f - strip_w, head.y, strip_w, head.h ) );

	}

	math::rect bar = status_area;

	canvas.fill ( bar, 0.0f, ink ( plugin::tone::SUNKEN ) );

	float hint_x = bar.x + 12.0f;
	base::writer hint_line;

	context_hint ( hint_line );

	const wchar_t* hint = hint_line.text ( );

	float log_x = hint_x + math::ceil ( canvas.measure ( hint, render::font::SMALL ) ) + 28.0f;
	base::writer status;
	const wchar_t* line_text = editor ? editor->model_status_line ( status ) : L"";
	plugin::tone line_tone = plugin::tone::INK_SOFT;

	if ( ( !line_text || !line_text [ 0 ] ) && log_count > 0 ) {

		const log_line& line = logs [ log_count - 1 ];

		line_text = line.text.get ( );
		line_tone = line.kind == plugin::note::FAIL ? plugin::tone::DANGER : ( line.kind == plugin::note::WARN ? plugin::tone::WARNING : plugin::tone::INK_SOFT );

	}

	base::writer summary;

	if ( editor && editor->model_open )
		summary.grouped ( static_cast < uint64_t > ( editor->model_mesh.vertices.count ( ) ) ).add ( L" verts   " ).grouped ( static_cast < uint64_t > ( editor->model_mesh.bones.count ( ) ) ).add ( L" bones   " );

	if ( archive.ready )
		summary.grouped ( static_cast < uint64_t > ( archive.files.entries.count ( ) ) ).add ( L" archive files" );
	else
		summary.add ( L"No archive" );

	float summary_w = math::ceil ( canvas.measure ( summary.text ( ), render::font::SMALL ) );

	wchar_t first_line [ 512 ] = { };

	base::copy_first_line ( line_text, first_line, 512 );

	float line_w = first_line [ 0 ] ? math::ceil ( canvas.measure ( first_line, render::font::SMALL ) ) + 1.0f : 0.0f;
	bool show_hint = true;
	bool show_summary = true;

	if ( line_w > bar.right ( ) - summary_w - 36.0f - log_x ) {

		show_hint = false;
		log_x = hint_x + 12.0f;

		if ( line_w > bar.right ( ) - summary_w - 36.0f - log_x )
			show_summary = false;

	}

	if ( show_hint )
		canvas.text ( hint, render::font::SMALL, math::vec2 ( hint_x, bar.center ( ).y ), ink ( plugin::tone::INK_FAINT ) );

	float line_room = bar.right ( ) - ( show_summary ? summary_w + 36.0f : 12.0f ) - log_x;
	bool wrapped = first_line [ 0 ] && line_w > line_room;
	float extra = 0.0f;

	if ( wrapped )
		extra = base::max ( canvas.paragraph ( first_line, render::font::SMALL, math::vec2 ( log_x, bar.y ), line_room, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) ) - 14.0f, 0.0f );

	if ( extra != status_extra ) {

		status_extra = extra;
		pending = base::max ( pending, 2 );

	}

	if ( wrapped && bar.h > theme::status_height ) {

		canvas.circle ( math::vec2 ( log_x - 10.0f, bar.y + 12.0f ), 2.5f, ink ( plugin::tone::ACCENT ) );
		canvas.paragraph ( first_line, render::font::SMALL, math::vec2 ( log_x, bar.y + 5.0f ), line_room, ink ( line_tone ) );

	} else if ( first_line [ 0 ] ) {

		canvas.circle ( math::vec2 ( log_x - 10.0f, bar.center ( ).y ), 2.5f, ink ( plugin::tone::ACCENT ) );
		canvas.text ( first_line, render::font::SMALL, math::vec2 ( log_x, bar.center ( ).y ), ink ( line_tone ), render::align::LEFT, line_room );

	}

	if ( show_summary )
		canvas.text ( summary.text ( ), render::font::SMALL, math::vec2 ( bar.right ( ) - 12.0f, bar.center ( ).y ), ink ( plugin::tone::INK_FAINT ), render::align::RIGHT );

}