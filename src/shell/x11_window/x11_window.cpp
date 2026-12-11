#include "shell/x11_window/x11_window.h"

#if defined ( __linux__ )

#include "shell/chrome/chrome.h"
#include "shell/bridge/bridge.h"
#include "platform/x11/keymap/keymap.h"
#include "render/raster/raster.h"
#include "base/clock/clock.h"
#include "base/utility/utility.h"

shell::app* shell::program = nullptr;

render::gpu* shell::device = nullptr;

render::output shell::main_output;

HWND__* shell::main_window = nullptr;

bool shell::tracking = false;

int32_t shell::windowed_rect [ 4 ] = { };

bool shell::windowed_zoomed = false;

bool shell::is_fullscreen = false;

shell::x11_shell shell::x11;

bool shell::system_light ( ) {

	return false;

}

void shell::x11_set_property ( uint32_t property, uint32_t type, uint32_t format, const void* data, uint32_t count ) {

	platform::x11_request request;
	uint32_t bytes = count * ( format / 8 );

	platform::x11_begin ( request, 18, 0 );
	platform::x11_put32 ( request, x11.window );
	platform::x11_put32 ( request, property );
	platform::x11_put32 ( request, type );
	platform::x11_put8 ( request, format );
	platform::x11_put8 ( request, 0 );
	platform::x11_put16 ( request, 0 );
	platform::x11_put32 ( request, count );
	platform::x11_put_bytes ( request, static_cast < const uint8_t* > ( data ), static_cast < int32_t > ( bytes ) );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );

}

void shell::x11_send_state ( uint32_t action, uint32_t first, uint32_t second ) {

	platform::x11_request request;

	platform::x11_begin ( request, 25, 0 );
	platform::x11_put32 ( request, x11.display.root );
	platform::x11_put32 ( request, 0x80000 | 0x100000 );
	platform::x11_put8 ( request, 33 );
	platform::x11_put8 ( request, 32 );
	platform::x11_put16 ( request, 0 );
	platform::x11_put32 ( request, x11.window );
	platform::x11_put32 ( request, first == 0 && second == 0 ? x11.atoms.change_state : x11.atoms.net_state );
	platform::x11_put32 ( request, action );
	platform::x11_put32 ( request, first );
	platform::x11_put32 ( request, second );
	platform::x11_put32 ( request, 1 );
	platform::x11_put32 ( request, 0 );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );

}

void shell::x11_start_drag ( int32_t root_x, int32_t root_y, uint32_t direction ) {

	platform::x11_request request;

	platform::x11_begin ( request, 27, 0 );
	platform::x11_put32 ( request, 0 );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );
	platform::x11_begin ( request, 25, 0 );
	platform::x11_put32 ( request, x11.display.root );
	platform::x11_put32 ( request, 0x80000 | 0x100000 );
	platform::x11_put8 ( request, 33 );
	platform::x11_put8 ( request, 32 );
	platform::x11_put16 ( request, 0 );
	platform::x11_put32 ( request, x11.window );
	platform::x11_put32 ( request, x11.atoms.move_resize );
	platform::x11_put32 ( request, static_cast < uint32_t > ( root_x ) );
	platform::x11_put32 ( request, static_cast < uint32_t > ( root_y ) );
	platform::x11_put32 ( request, direction );
	platform::x11_put32 ( request, 1 );
	platform::x11_put32 ( request, 1 );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );
	platform::x11_flush ( x11.display );

}

int32_t shell::x11_edge_at ( int32_t x, int32_t y ) {

	if ( x11.maximized || is_fullscreen )
		return -1;

	bool left = x < x11_edge;
	bool right = x >= x11.width - x11_edge;
	bool top = y < x11_edge;
	bool bottom = y >= x11.height - x11_edge;

	if ( top && left )
		return 0;

	if ( top && right )
		return 2;

	if ( bottom && right )
		return 4;

	if ( bottom && left )
		return 6;

	if ( top )
		return 1;

	if ( right )
		return 3;

	if ( bottom )
		return 5;

	if ( left )
		return 7;

	return -1;

}

void shell::x11_update_cursor ( ) {

	int32_t wanted = 0;

	switch ( program->wanted_cursor ) {

		case plugin::pointer::TEXT:
			wanted = 1;
			break;

		case plugin::pointer::HAND:
			wanted = 2;
			break;

		case plugin::pointer::SIZE_WE:
			wanted = 3;
			break;

		case plugin::pointer::SIZE_NS:
			wanted = 4;
			break;

		default:
			break;

	}

	if ( wanted == x11.shown_cursor || !x11.cursors [ wanted ] )
		return;

	platform::x11_request request;

	platform::x11_begin ( request, 2, 0 );
	platform::x11_put32 ( request, x11.window );
	platform::x11_put32 ( request, 0x4000 );
	platform::x11_put32 ( request, x11.cursors [ wanted ] );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );
	x11.shown_cursor = wanted;

}

void shell::x11_present ( ) {

	int32_t frame_w = base::min ( x11.width, device->chrome.width );
	int32_t frame_h = base::min ( x11.height, device->chrome.height );

	if ( frame_w <= 0 || frame_h <= 0 || !device->chrome.pixels )
		return;

	render::pixel_target pixels;

	pixels.pixels = device->chrome.pixels;
	pixels.width = device->chrome.width;
	pixels.height = device->chrome.height;
	x11.frame_bytes.resize ( static_cast < size_t > ( frame_w ) * static_cast < size_t > ( frame_h ) * 4 );
	render::raster_bgra ( pixels, x11.frame_bytes.data ( ), frame_w * 4, frame_w, frame_h, render::color ( 0.0f, 0.0f, 0.0f, 1.0f ), false );

	int64_t room = static_cast < int64_t > ( x11.display.max_request ) * 4 - 24;
	int32_t rows = static_cast < int32_t > ( base::max ( room / ( static_cast < int64_t > ( frame_w ) * 4 ), static_cast < int64_t > ( 1 ) ) );

	for ( int32_t top = 0; top < frame_h; top += rows ) {

		int32_t count = base::min ( rows, frame_h - top );
		platform::x11_request request;

		platform::x11_begin ( request, 72, 2 );
		platform::x11_put32 ( request, x11.window );
		platform::x11_put32 ( request, x11.context );
		platform::x11_put16 ( request, static_cast < uint32_t > ( frame_w ) );
		platform::x11_put16 ( request, static_cast < uint32_t > ( count ) );
		platform::x11_put16 ( request, 0 );
		platform::x11_put16 ( request, static_cast < uint32_t > ( top ) );
		platform::x11_put8 ( request, 0 );
		platform::x11_put8 ( request, x11.display.depth );
		platform::x11_put16 ( request, 0 );
		platform::x11_put_bytes ( request, x11.frame_bytes.data ( ) + static_cast < size_t > ( top ) * static_cast < size_t > ( frame_w ) * 4, count * frame_w * 4 );
		platform::x11_end ( request );
		platform::x11_send ( x11.display, request );
		platform::x11_flush ( x11.display );

	}

}

void shell::x11_handle ( const platform::x11_event& event ) {

	const uint8_t* bytes = event.bytes;
	uint8_t code = bytes [ 0 ] & 0x7F;
	int32_t x = static_cast < int16_t > ( platform::x11_read16 ( bytes + 24 ) );
	int32_t y = static_cast < int16_t > ( platform::x11_read16 ( bytes + 26 ) );
	uint32_t state = platform::x11_read16 ( bytes + 28 );

	switch ( code ) {

		case 2:
		case 3: {

			uint32_t keysym = platform::x11_keysym ( x11.display, bytes [ 1 ], 0 );
			uint32_t virtual_key = platform::x11_virtual_key ( keysym );

			if ( code == 3 ) {

				if ( virtual_key )
					program->key_release ( virtual_key );

				break;

			}

			bool shift = ( state & 1 ) != 0;
			bool control = ( state & 4 ) != 0;
			bool alt = ( state & 8 ) != 0;

			if ( virtual_key )
				program->key ( virtual_key, control, shift, alt );

			uint32_t typed = platform::x11_character ( platform::x11_keysym ( x11.display, bytes [ 1 ], shift ? 1 : 0 ) );

			if ( ( state & 2 ) && typed < 0x80 ) {

				if ( typed >= 'a' && typed <= 'z' )
					typed -= 32;
				else if ( typed >= 'A' && typed <= 'Z' )
					typed += 32;

			}

			if ( typed && typed < 0x10000 && !control && !alt )
				program->character ( static_cast < wchar_t > ( typed ) );

			break;

		}

		case 4: {

			uint32_t button = bytes [ 1 ];

			if ( button == 4 || button == 5 ) {

				program->mouse_wheel ( button == 4 ? 1.0f : -1.0f );

				break;

			}

			if ( button == 1 ) {

				int32_t edge = x11_edge_at ( x, y );
				int32_t root_x = static_cast < int16_t > ( platform::x11_read16 ( bytes + 20 ) );
				int32_t root_y = static_cast < int16_t > ( platform::x11_read16 ( bytes + 22 ) );

				if ( edge >= 0 ) {

					x11_start_drag ( root_x, root_y, static_cast < uint32_t > ( edge ) );

					break;

				}

				if ( !is_fullscreen && program->caption_at ( static_cast < float > ( x ), static_cast < float > ( y ) ) ) {

					double now = base::seconds ( );

					if ( x11.last_caption_click >= 0.0 && now - x11.last_caption_click < 0.4 ) {

						x11.last_caption_click = -1.0;
						x11.maximized = !x11.maximized;
						x11_send_state ( x11.maximized ? 1u : 0u, x11.atoms.maximized_vertical, x11.atoms.maximized_horizontal );

					} else {

						x11.last_caption_click = now;
						x11_start_drag ( root_x, root_y, 8 );

					}

					break;

				}

				x11.button_held = true;
				program->mouse_move ( static_cast < float > ( x ), static_cast < float > ( y ) );
				program->mouse_button ( 0, true );

			} else if ( button == 3 )
				program->mouse_button ( 1, true );
			else if ( button == 2 )
				program->mouse_button ( 2, true );

			break;

		}

		case 5:

			if ( bytes [ 1 ] == 1 && x11.button_held ) {

				x11.button_held = false;
				program->mouse_button ( 0, false );

			}

			break;

		case 6:
			program->mouse_move ( static_cast < float > ( x ), static_cast < float > ( y ) );
			break;

		case 8:

			if ( !x11.button_held )
				program->mouse_leave ( );

			break;

		case 10:
			program->release_keys ( );
			break;

		case 12:
			program->pending = base::max ( program->pending, 2 );
			break;

		case 22: {

			int32_t made_w = static_cast < int32_t > ( platform::x11_read16 ( bytes + 20 ) );
			int32_t made_h = static_cast < int32_t > ( platform::x11_read16 ( bytes + 22 ) );

			if ( made_w > 0 && made_h > 0 && ( made_w != x11.width || made_h != x11.height ) ) {

				x11.width = made_w;
				x11.height = made_h;
				x11.maximized = made_w >= x11.display.screen_width - 2 * x11_edge && made_h >= x11.display.screen_height - 80;
				program->zoomed = x11.maximized;
				sync_size ( );

			}

			break;

		}

		case 33:

			if ( platform::x11_read32 ( bytes + 8 ) == x11.atoms.protocols && platform::x11_read32 ( bytes + 12 ) == x11.atoms.delete_window )
				x11.quit = true;

			break;

		case 34:
			platform::x11_load_keymap ( x11.display );
			break;

		default:
			break;

	}

}

void shell::sync_size ( ) {

	if ( x11.width > 0 && x11.height > 0 )
		program->resize ( x11.width, x11.height, 1.0f );

}

bool shell::start_window ( const wchar_t* open_path ) {

	device = new render::gpu ( );

	if ( !device->setup ( true ) || !platform::x11_open ( x11.display ) )
		return false;

	program = new app ( );
	program->light = system_light ( );

	x11_atoms& atoms = x11.atoms;

	atoms.protocols = platform::x11_atom ( x11.display, "WM_PROTOCOLS" );
	atoms.delete_window = platform::x11_atom ( x11.display, "WM_DELETE_WINDOW" );
	atoms.net_name = platform::x11_atom ( x11.display, "_NET_WM_NAME" );
	atoms.utf8 = platform::x11_atom ( x11.display, "UTF8_STRING" );
	atoms.motif_hints = platform::x11_atom ( x11.display, "_MOTIF_WM_HINTS" );
	atoms.net_state = platform::x11_atom ( x11.display, "_NET_WM_STATE" );
	atoms.maximized_vertical = platform::x11_atom ( x11.display, "_NET_WM_STATE_MAXIMIZED_VERT" );
	atoms.maximized_horizontal = platform::x11_atom ( x11.display, "_NET_WM_STATE_MAXIMIZED_HORZ" );
	atoms.fullscreen = platform::x11_atom ( x11.display, "_NET_WM_STATE_FULLSCREEN" );
	atoms.move_resize = platform::x11_atom ( x11.display, "_NET_WM_MOVERESIZE" );
	atoms.change_state = platform::x11_atom ( x11.display, "WM_CHANGE_STATE" );

	x11.width = base::min ( 1600, base::max ( x11.display.screen_width - 40, 960 ) );
	x11.height = base::min ( 960, base::max ( x11.display.screen_height - 80, 600 ) );
	x11.window = platform::x11_new_id ( x11.display );

	platform::x11_request request;

	platform::x11_begin ( request, 1, 0 );
	platform::x11_put32 ( request, x11.window );
	platform::x11_put32 ( request, x11.display.root );
	platform::x11_put16 ( request, static_cast < uint32_t > ( base::max ( ( x11.display.screen_width - x11.width ) / 2, 0 ) ) );
	platform::x11_put16 ( request, static_cast < uint32_t > ( base::max ( ( x11.display.screen_height - x11.height ) / 2, 0 ) ) );
	platform::x11_put16 ( request, static_cast < uint32_t > ( x11.width ) );
	platform::x11_put16 ( request, static_cast < uint32_t > ( x11.height ) );
	platform::x11_put16 ( request, 0 );
	platform::x11_put16 ( request, 1 );
	platform::x11_put32 ( request, 0 );
	platform::x11_put32 ( request, 0x2 | 0x800 );
	platform::x11_put32 ( request, 0x1C1D20 );
	platform::x11_put32 ( request, x11_event_mask );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );

	const char* title = "Kiln";
	const char* type_name = "kiln\0Kiln\0";
	uint32_t motif [ 5 ] = { 2, 0, 0, 0, 0 };

	x11_set_property ( 39, 31, 8, title, 4 );
	x11_set_property ( atoms.net_name, atoms.utf8, 8, title, 4 );
	x11_set_property ( 67, 31, 8, type_name, 10 );
	x11_set_property ( atoms.protocols, 4, 32, &atoms.delete_window, 1 );
	x11_set_property ( atoms.motif_hints, atoms.motif_hints, 32, motif, 5 );

	x11.context = platform::x11_new_id ( x11.display );
	platform::x11_begin ( request, 55, 0 );
	platform::x11_put32 ( request, x11.context );
	platform::x11_put32 ( request, x11.window );
	platform::x11_put32 ( request, 0x10000 );
	platform::x11_put32 ( request, 0 );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );

	x11.cursor_font = platform::x11_new_id ( x11.display );
	platform::x11_begin ( request, 45, 0 );
	platform::x11_put32 ( request, x11.cursor_font );
	platform::x11_put16 ( request, 6 );
	platform::x11_put16 ( request, 0 );
	platform::x11_put_text ( request, "cursor", 6 );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );

	uint32_t shapes [ x11_cursor_count ] = { 68, 152, 60, 108, 116 };

	for ( int32_t i = 0; i < x11_cursor_count; i++ ) {

		x11.cursors [ i ] = platform::x11_new_id ( x11.display );
		platform::x11_begin ( request, 94, 0 );
		platform::x11_put32 ( request, x11.cursors [ i ] );
		platform::x11_put32 ( request, x11.cursor_font );
		platform::x11_put32 ( request, x11.cursor_font );
		platform::x11_put16 ( request, shapes [ i ] );
		platform::x11_put16 ( request, shapes [ i ] + 1 );
		platform::x11_put16 ( request, 0 );
		platform::x11_put16 ( request, 0 );
		platform::x11_put16 ( request, 0 );
		platform::x11_put16 ( request, 0xFFFF );
		platform::x11_put16 ( request, 0xFFFF );
		platform::x11_put16 ( request, 0xFFFF );
		platform::x11_end ( request );
		platform::x11_send ( x11.display, request );

	}

	platform::x11_begin ( request, 8, 0 );
	platform::x11_put32 ( request, x11.window );
	platform::x11_end ( request );
	platform::x11_send ( x11.display, request );

	if ( !platform::x11_flush ( x11.display ) )
		return false;

	if ( !program->setup ( device ) )
		return false;

	sync_size ( );

	if ( command_argument ( L"--archive" ) )
		program->open_archive ( command_argument ( L"--archive" ) );

	if ( open_path )
		program->open_path ( open_path );

	render_main ( );

	return true;

}

void shell::run_loop ( ) {

	while ( !x11.quit ) {

		for ( int32_t i = 0; i < x11.display.events.count ( ); i++ )
			x11_handle ( x11.display.events [ static_cast < size_t > ( i ) ] );

		x11.display.events.clear ( );

		if ( x11.quit )
			break;

		if ( program->busy ( ) ) {

			render_main ( );

			if ( !platform::x11_pump ( x11.display, 0 ) )
				break;

			continue;

		}

		double wake = program->wake_after ( );
		int32_t timeout = wake > 0.0 ? static_cast < int32_t > ( wake * 1000.0 ) + 1 : -1;

		if ( !platform::x11_pump ( x11.display, timeout ) )
			break;

		if ( x11.display.events.empty ( ) )
			program->pending = base::max ( program->pending, 1 );

	}

	program->shutdown ( );
	platform::x11_close ( x11.display );

}

void shell::render_main ( ) {

	program->frame ( base::seconds ( ) );
	x11_present ( );
	x11_update_cursor ( );

	request asked = program->take_request ( );

	switch ( asked ) {

		case request::FULLSCREEN:
		case request::WINDOWED:
			set_fullscreen ( asked == request::FULLSCREEN );
			break;

		case request::OPEN_FILE:
		case request::OPEN_ARCHIVE:
			pick_file ( asked == request::OPEN_ARCHIVE );
			break;

		case request::BROWSE:
			pick_path ( );
			break;

		case request::CLOSE:
			x11.quit = true;
			break;

		case request::MINIMIZE:
			x11_send_state ( 3, 0, 0 );
			break;

		case request::MAXIMIZE:
			x11.maximized = !x11.maximized;
			x11_send_state ( x11.maximized ? 1u : 0u, x11.atoms.maximized_vertical, x11.atoms.maximized_horizontal );
			break;

		default:
			break;

	}

	platform::x11_flush ( x11.display );

}

void shell::pick_file ( bool archive_only ) {

	program->log ( plugin::note::INFO, archive_only ? L"On Linux, give the archive path as --archive <pak01_dir.vpk>." : L"On Linux, give the model or mesh path on the command line." );
	program->pending = base::max ( program->pending, 2 );

}

void shell::pick_path ( ) {

	program->log ( plugin::note::INFO, L"On Linux there is no file dialog yet: type or paste the path into the field." );
	program->path_picked ( nullptr );

}

void shell::set_fullscreen ( bool wanted ) {

	if ( wanted == is_fullscreen )
		return;

	is_fullscreen = wanted;
	x11_send_state ( wanted ? 1u : 0u, x11.atoms.fullscreen, 0 );

}

#endif