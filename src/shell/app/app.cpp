#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/widgets/widgets.h"
#include "shell/workspaces/workspaces.h"
#include "shell/kit/kit.h"
#include "shell/menus/menus.h"
#include "editor/core/core.h"
#include "effects/core/core.h"
#include "base/writer/writer.h"
#include "platform/keys/keys.h"
#include "base/clock/clock.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"
#include "base/files/files.h"

bool shell::app::setup ( render::gpu* device ) {

	gpu = device;

	if ( gpu && gpu->has_family ( theme::interface_family ) ) {

		base::copy_text ( theme::interface_family, gpu->font_names [ 0 ], 64 );
		gpu->set_fonts ( );

	}

	tool = models::create ( plugin::api_version );

	if ( !tool )
		return false;

	tool->attach ( *this );
	archive.edits = static_cast < models::editor* > ( tool );
	effects = particles::create ( plugin::api_version );

	if ( effects )
		effects->attach ( *this );

	return true;

}

void shell::app::shutdown ( ) {

	if ( effects ) {

		effects->detach ( );
		delete effects;
		effects = nullptr;

	}

	if ( tool ) {

		archive.edits = nullptr;
		tool->detach ( );
		delete tool;
		tool = nullptr;

	}

}

void shell::app::resize ( int32_t pixel_width, int32_t pixel_height, float scale ) {

	width = base::max ( pixel_width, 1 );
	height = base::max ( pixel_height, 1 );
	dpi = scale > 0.0f ? scale : 1.0f;
	w = static_cast < float > ( width ) / dpi;
	h = static_cast < float > ( height ) / dpi;
	pending = base::max ( pending, 2 );

}

uint64_t shell::app::make_id ( const char* name, int64_t index ) const {

	uint64_t hash = 0x6B696C6E5F736865ull;

	for ( ; name && *name; name++ ) {

		hash ^= static_cast < uint8_t > ( *name );
		hash *= 0x100000001B3ull;

	}

	hash ^= static_cast < uint64_t > ( index ) * 0x9E3779B97F4A7C15ull;
	hash *= 0x100000001B3ull;

	return hash ? hash : 1;

}

void shell::app::frame ( double seconds ) {

	if ( last < 0.0 )
		last = seconds;

	dt = fixed_step ? 1.0f / 60.0f : static_cast < float > ( base::clamp ( seconds - last, 0.0, 0.05 ) );
	last = seconds;
	clock = seconds;
	wanted_cursor = plugin::pointer::ARROW;
	w = static_cast < float > ( width ) / dpi;
	h = static_cast < float > ( height ) / dpi;
	frame_index++;

	begin_input ( );
	handle_keys ( );

	float strip_h = agent.serving && agent.on ? watch_strip_height : 0.0f;

	title_area = math::rect ( 0.0f, 0.0f, w, theme::header_height );
	status_area = math::rect ( 0.0f, h - theme::status_height - status_extra, w, theme::status_height + status_extra );
	menu_area = math::rect ( 0.0f, title_area.bottom ( ), w, menu_bar_height );
	work_area = math::rect ( 0.0f, menu_area.bottom ( ), w, status_area.y - strip_h - menu_area.bottom ( ) );
	agent_poll ( );
	watch_step ( clock );

	canvas.begin ( gpu, dpi, math::vec2 ( 0.0f, 0.0f ), static_cast < float > ( clock ) );
	canvas.fill ( math::rect ( 0.0f, 0.0f, w, h ), 0.0f, ink ( plugin::tone::BASE ) );

	plugin::tool* shown = active_tool ( );

	if ( shown && shown->fullscreen ( ) )
		shown->draw_fullscreen ( math::rect ( 0.0f, 0.0f, w, h ) );
	else {

		models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;

		if ( editor )
			editor->model_key_bindings = bindings_ready ? &bindings [ 0 ] [ 0 ] : nullptr;

		if ( editor && finder.built && finder.addons_seen != editor->model_addon_revision ) {

			build_finder ( );
			finder.query_seen = ~0u;

		}

		if ( console.open )
			draw_console ( work_area );
		else if ( shortcuts_open )
			draw_shortcuts ( work_area );
		else if ( assets_open )
			draw_asset_browser ( work_area );
		else if ( effects_shown ( ) )
			effects->draw ( work_area );
		else if ( editor && !editor->model_open && !editor->model_browsing )
			draw_start ( work_area );
		else if ( tool )
			tool->draw ( work_area );

		if ( editor && editor->model_here_request >= 0 ) {

			int32_t action = editor->model_here_request;

			editor->model_here_request = -1;
			run_action ( action );

		}

		draw_chrome ( );

		if ( strip_h > 0.0f )
			draw_watch_strip ( math::rect ( 0.0f, status_area.y - strip_h, w, strip_h ) );

		draw_menu_bar ( menu_area );
		draw_adjust ( );
		draw_tour ( );
		draw_menu_drop ( );

		if ( finder.open )
			draw_finder ( );

		if ( chooser.open )
			draw_chooser ( );

		draw_watch_overlay ( );

	}

	draw_tip ( );

	if ( focus_id && !focus_drawn ) {

		focus_id = 0;
		focused_field = nullptr;

	}

	focus_drawn = false;
	end_input ( );

	if ( gpu ) {

		gpu->next_frame ( );
		gpu->prepare ( width, height );

		if ( shown && shown->wants_scene ( ) )
			shown->render_scene ( );

		gpu->draw ( canvas, gpu->chrome, nullptr, true, ink ( plugin::tone::BASE ) );

	}

	if ( pending > 0 )
		pending--;

}

void shell::app::begin_input ( ) {

	hot = 0;
	scroll_hot = 0;

	if ( mouse_inside || mouse_down ) {

		for ( int32_t i = hits.count ( ) - 1; i >= 0; i-- ) {

			if ( hits [ static_cast < size_t > ( i ) ].area.contains ( mouse ) ) {

				hot = hits [ static_cast < size_t > ( i ) ].id;

				break;

			}

		}

		for ( int32_t i = scrolls.count ( ) - 1; i >= 0; i-- ) {

			if ( scrolls [ static_cast < size_t > ( i ) ].area.contains ( mouse ) ) {

				scroll_hot = scrolls [ static_cast < size_t > ( i ) ].id;

				break;

			}

		}

	}

	clicked_id = 0;

	if ( press_event ) {

		active_id = hot;

		if ( focus_id && hot != focus_id ) {

			focus_id = 0;
			focused_field = nullptr;

		}

	}

	if ( release_event && active_id && active_id == hot )
		clicked_id = active_id;

}

void shell::app::end_input ( ) {

	if ( release_event )
		active_id = 0;

	press_event = false;
	release_event = false;
	double_event = false;
	wheel_steps = 0.0f;
	keys.clear ( );
	typed.clear ( );
	hits = base::move ( next_hits );
	next_hits.clear ( );
	scrolls = base::move ( next_scrolls );
	next_scrolls.clear ( );

	if ( tip_candidate && tip_candidate == tip_id )
		tip_time += dt;
	else {

		tip_time = 0.0f;
		tip_id = tip_candidate;

	}

	if ( tip_candidate ) {

		tip_text = tip_candidate_text;
		tip_anchor = tip_candidate_anchor;

		if ( tip_time < 0.6f )
			pending = base::max ( pending, 1 );

	}

	tip_candidate = 0;

}

void shell::app::mouse_move ( float x, float y ) {

	mouse = math::vec2 ( x / dpi, y / dpi );
	mouse_inside = true;
	pending = base::max ( pending, 2 );

}

void shell::app::mouse_button ( int32_t button, bool down ) {

	if ( button != 0 ) {

		pending = base::max ( pending, 2 );

		return;

	}

	if ( down ) {

		double now_time = base::seconds ( );
		float dx = mouse.x - press_at.x;
		float dy = mouse.y - press_at.y;

		press_event = true;
		mouse_down = true;

		if ( now_time - last_press < 0.45 && dx * dx + dy * dy < 25.0f && !double_last )
			double_event = true;

		double_last = double_event;
		press_at = mouse;
		last_press = now_time;

	} else {

		release_event = true;
		mouse_down = false;

	}

	pending = base::max ( pending, 2 );

}

void shell::app::mouse_leave ( ) {

	mouse_inside = false;

	if ( !mouse_down )
		mouse = math::vec2 ( -1000.0f, -1000.0f );

	pending = base::max ( pending, 2 );

}

void shell::app::mouse_wheel ( float steps ) {

	wheel_steps += steps;
	pending = base::max ( pending, 2 );

}

void shell::app::key ( uint32_t code, bool control, bool shift, bool alt ) {

	keys_held [ code & 0xFF ] = true;
	keys.push ( code );
	key_control = control;
	key_shift = shift;
	key_alt = alt;
	caret_time = base::seconds ( );
	pending = base::max ( pending, 2 );

}

void shell::app::key_release ( uint32_t code ) {

	keys_held [ code & 0xFF ] = false;

}

void shell::app::release_keys ( ) {

	for ( bool& held : keys_held )
		held = false;

}

void shell::app::character ( wchar_t value ) {

	typed.push ( value );
	caret_time = base::seconds ( );
	pending = base::max ( pending, 2 );

}

bool shell::app::busy ( ) const {

	return pending > 0 || mouse_down || watch_busy ( );

}

double shell::app::wake_after ( ) const {

	plugin::tool* shown = active_tool ( );
	double wake = shown ? shown->wake ( clock ) : -1.0;

	if ( agent.serving && ( wake <= 0.0 || wake > 0.05 ) )
		wake = 0.05;

	return wake;

}

bool shell::app::idle_wanted ( ) {

	if ( !agent.serving )
		return true;

	plugin::tool* shown = active_tool ( );

	return agent_ready ( ) || ( shown && shown->wake ( clock ) > 0.0 );

}

shell::request shell::app::take_request ( ) {

	request asked = pending_request;

	pending_request = request::NONE;

	return asked;

}

void shell::app::set_light ( bool wanted ) {

	light = wanted;
	pending = base::max ( pending, 2 );

}

plugin::widget& shell::app::state ( uint64_t id ) {

	uint32_t slot = static_cast < uint32_t > ( id % static_cast < uint64_t > ( widget_room ) );

	for ( int32_t probe = 0; probe < widget_room; probe++ ) {

		plugin::widget& item = widgets [ slot ];

		if ( item.id == id ) {

			item.seen = frame_index;

			return item;

		}

		if ( item.id == 0 || item.seen + 600 < frame_index ) {

			item = plugin::widget ( );
			item.id = id;
			item.seen = frame_index;

			return item;

		}

		slot = ( slot + 1 ) % static_cast < uint32_t > ( widget_room );

	}

	return widgets [ id % static_cast < uint64_t > ( widget_room ) ];

}

bool shell::app::interact ( uint64_t id, math::rect area, plugin::widget& item ) {

	hit_rect entry;

	entry.id = id;
	entry.area = area;
	next_hits.push ( entry );
	item.hover = hot == id ? 1.0f : 0.0f;
	item.press = active_id == id && mouse_down && hot == id ? 1.0f : 0.0f;

	return clicked_id == id;

}

bool shell::app::over ( math::rect area ) const {

	return mouse_inside && area.contains ( mouse );

}

void shell::app::scroll_region ( uint64_t id, math::rect area ) {

	hit_rect entry;

	entry.id = id;
	entry.area = area;
	next_scrolls.push ( entry );

}

float shell::app::take_wheel ( uint64_t id ) {

	if ( scroll_hot != id || wheel_steps == 0.0f )
		return 0.0f;

	float value = wheel_steps;

	wheel_steps = 0.0f;

	return value;

}

void shell::app::tip ( uint64_t id, const wchar_t* text_value, math::rect anchor ) {

	if ( hot != id || !text_value || mouse_down )
		return;

	tip_candidate = id;
	tip_candidate_text = text_value;
	tip_candidate_anchor = anchor;

}

void shell::app::handle_keys ( ) {

	field_submit = false;

	if ( focused_field ) {

		for ( wchar_t value : typed ) {

			if ( value < 32 || value == 127 )
				continue;

			wchar_t single [ 2 ] = { value, 0 };

			field_insert ( *focused_field, single );

		}

	}

	typed.clear ( );

	for ( uint32_t code : keys ) {

		if ( shortcut_capture_key ( code ) )
			continue;

		if ( chooser_key ( code ) )
			continue;

		if ( chooser.open ) {

			if ( focused_field )
				edit_keys ( *focused_field, code );

			continue;

		}

		if ( shortcuts_open && !finder.open && menu_open < 0 && !focused_field && code == keys::ESCAPE ) {

			shortcuts_open = false;

			continue;

		}

		if ( assets_open && !shortcuts_open && !finder.open && menu_open < 0 && !focused_field && code == keys::ESCAPE ) {

			assets_open = false;

			continue;

		}

		if ( menu_open >= 0 && code == keys::ESCAPE ) {

			menu_open = -1;

			continue;

		}

		if ( finder_key ( code ) )
			continue;

		if ( console_key ( code ) )
			continue;

		if ( focused_field && edit_keys ( *focused_field, code ) )
			continue;

		if ( finder.open )
			continue;

		if ( active_tool ( ) && active_tool ( )->key ( code ) )
			continue;

		if ( keymap_key ( code ) )
			continue;

		if ( code == keys::ESCAPE && focused_field ) {

			focus_id = 0;
			focused_field = nullptr;

		}

	}

	keys.clear ( );

}

bool shell::app::text_command ( const wchar_t* word, const wchar_t* rest ) {

	if ( base::same_text ( word, L"finder" ) ) {

		open_finder ( rest );

		return true;

	}

	if ( base::same_text ( word, L"chooser" ) ) {

		while ( rest && *rest == L' ' )
			rest++;

		if ( rest && base::same_text ( rest, L"close" ) )
			close_chooser ( false );
		else {

			if ( rest && *rest )
				set_field_text ( chooser.folder, rest );

			open_chooser ( chooser_for_model );

		}

		return true;

	}

	if ( base::same_text ( word, L"tour" ) ) {

		tour_checked = true;
		tour_step = rest && *rest >= L'1' && *rest <= L'9' ? *rest - L'1' : 0;
		pending = base::max ( pending, 3 );

		return true;

	}

	if ( base::same_text ( word, L"shortcuts" ) ) {

		shortcuts_open = !shortcuts_open;
		console.open = false;
		pending = base::max ( pending, 3 );

		return true;

	}

	if ( base::same_text ( word, L"assetbrowser" ) ) {

		while ( rest && *rest == L' ' )
			rest++;

		if ( rest && base::same_text ( rest, L"close" ) )
			assets_open = false;
		else
			open_asset_browser ( rest && *rest ? rest : nullptr );

		console.open = false;
		pending = base::max ( pending, 3 );

		return true;

	}

	if ( base::same_text ( word, L"console" ) ) {

		if ( rest && *rest ) {

			if ( !console.open )
				console_toggle ( );

			base::writer echo;

			echo.add ( L"> " ).add ( rest );
			console_print ( echo.text ( ), console_kind::INPUT );
			console_run ( rest, 0 );

		} else
			console_toggle ( );

		return true;

	}

	if ( base::same_text ( word, L"assets" ) || base::same_text ( word, L"archive" ) ) {

		plugin::words line = { rest };
		wchar_t path [ 600 ] = { };

		line.next ( path, 600 );

		if ( base::same_text ( path, L"@archive" ) ) {

			const wchar_t* named = argument ( L"--archive" );

			if ( !named )
				named = argument ( L"--particle-archive" );

			if ( named )
				base::copy_text ( named, path, 600 );

		}

		open_archive ( path );

		wchar_t entry [ 600 ] = { };

		if ( line.next ( entry, 600 ) && tool ) {

			base::writer command;

			command.add ( entry );
			tool->script ( L"modelopen", command.text ( ) );

		}

		pending = base::max ( pending, 2 );

		return true;

	}

	if ( base::same_text ( word, L"plugin" ) )
		return true;

	if ( base::same_text ( word, L"workspace" ) ) {

		apply_workspace ( find_workspace ( rest ) );

		return true;

	}

	if ( base::same_text ( word, L"theme" ) ) {

		plugin::words line = { rest };
		wchar_t name [ 32 ] = { };

		line.next ( name, 32 );
		set_light ( base::same_text ( name, L"light" ) );

		return true;

	}

	if ( tool && tool->script ( word, rest ) )
		return true;

	return effects && effects->script ( word, rest );

}

bool shell::app::effects_shown ( ) const {

	return effects && current_workspace == static_cast < int32_t > ( workspace::EFFECTS );

}

plugin::tool* shell::app::active_tool ( ) const {

	return effects_shown ( ) ? effects : tool;

}

bool shell::app::open_archive ( const wchar_t* path ) {

	if ( !path || !path [ 0 ] )
		return false;

	if ( !archive.open ( path ) ) {

		log ( plugin::note::FAIL, L"Could not open that archive." );

		return false;

	}

	archive_path = base::text ( path );

	base::writer line;

	line.add ( L"Opened " ).add ( path ).add ( L": " ).grouped ( static_cast < uint64_t > ( archive.files.entries.count ( ) ) ).add ( L" files" );
	log ( plugin::note::GOOD, line.text ( ) );

	return true;

}

bool shell::app::open_path ( const wchar_t* path ) {

	if ( !path || !path [ 0 ] )
		return false;

	if ( tool && tool->claims ( path ) )
		return tool->open ( path );

	if ( effects && effects->claims ( path ) ) {

		apply_workspace ( static_cast < int32_t > ( workspace::EFFECTS ) );

		return effects->open ( path );

	}

	if ( tool && ( base::ends_with_folded ( path, L".vmdl_c" ) || base::ends_with_folded ( path, L".vmdl" ) ) ) {

		models::editor* editor = static_cast < models::editor* > ( tool );
		const assets::asset_archive* opened = archive.archive ( );
		base::writer slashed;

		for ( const wchar_t* at = path; *at; at++ )
			slashed.add ( *at == L'\\' ? L'/' : *at );

		int32_t length = slashed.size ( );

		for ( int32_t i = 0; opened && i < opened->entries.count ( ); i++ ) {

			const wchar_t* entry = opened->entries [ static_cast < size_t > ( i ) ].path.get ( );
			int32_t size = base::text_length ( entry );
			bool same = size > 0 && size < length && slashed.text ( ) [ length - size - 1 ] == L'/' && base::ends_with_folded ( slashed.text ( ), entry );

			if ( same && editor->open_model_entry ( i ) ) {

				log ( plugin::note::GOOD, base::writer ( ).add ( L"Opened " ).add ( entry ).text ( ) );

				return true;

			}

		}

		base::list < char > bytes;

		if ( files::read ( path, bytes ) && editor->open_model_bytes ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), path ) ) {

			log ( plugin::note::GOOD, base::writer ( ).add ( L"Opened " ).add ( path ).text ( ) );

			return true;

		}

		log ( plugin::note::FAIL, L"Could not open that model." );

		return false;

	}

	if ( base::ends_with_folded ( path, L".kiln" ) && tool ) {

		models::editor* editor = static_cast < models::editor* > ( tool );
		base::writer note;
		bool done = editor->model_project_open ( path, note );

		log ( done ? plugin::note::GOOD : plugin::note::FAIL, note.text ( ) );

		return done;

	}

	const wchar_t* meshes [ 11 ] = { L".glb", L".gltf", L".fbx", L".obj", L".smd", L".dmx", L".stl", L".ply", L".dae", L".usda", L".usd" };

	for ( const wchar_t* ending : meshes )
		if ( base::ends_with_folded ( path, ending ) && tool ) {

			models::editor* editor = static_cast < models::editor* > ( tool );
			base::writer note;
			bool done = editor->model_import_new ( path, nullptr, nullptr, note );

			log ( done ? plugin::note::GOOD : plugin::note::FAIL, note.text ( ) );

			return done;

		}

	return open_archive ( path );

}

void shell::app::file_picked ( const wchar_t* path ) {

	open_path ( path );

}