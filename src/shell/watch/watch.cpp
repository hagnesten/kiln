#include "shell/watch/watch.h"
#include "shell/app/app.h"
#include "shell/mcp/mcp.h"
#include "shell/bridge/bridge.h"
#include "shell/theme/theme.h"
#include "shell/keymap/keymap.h"
#include "shell/style/icons/icons.h"
#include "platform/files/files.h"
#include "platform/desktop/desktop.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

const wchar_t* const shell::watch_paces [ watch_pace_count ] = { L"Slow", L"Normal", L"Fast" };

const float shell::watch_pace_scale [ watch_pace_count ] = { 1.8f, 1.0f, 0.45f };

uint32_t shell::watch_reader ( void* argument ) {

	watch_state& state = *static_cast < watch_state* > ( argument );
	int64_t input = platform::standard_input ( );
	char chunk [ 8192 ];

	while ( input >= 0 ) {

		int64_t got = platform::read_some ( input, chunk, sizeof ( chunk ) );

		if ( got <= 0 )
			break;

		state.gate.enter ( );

		for ( int64_t i = 0; i < got; i++ )
			state.inbox.push ( chunk [ i ] );

		state.gate.leave ( );

	}

	state.closed = 1;

	return 0;

}

float shell::watch_ease ( float t ) {

	t = base::clamp ( t, 0.0f, 1.0f );

	return t < 0.5f ? 4.0f * t * t * t : 1.0f - ( -2.0f * t + 2.0f ) * ( -2.0f * t + 2.0f ) * ( -2.0f * t + 2.0f ) * 0.5f;

}

void shell::app::agent_begin ( ) {

	if ( !command_flag ( L"--mcp" ) || !command_flag ( L"--window" ) )
		return;

	agent.serving = true;
	agent.on = command_flag ( L"--watch" );
	agent.output = platform::standard_output ( );
	agent.reader = platform::start_thread ( &watch_reader, &agent );

}

bool shell::app::agent_ready ( ) {

	if ( !agent.serving )
		return false;

	agent.gate.enter ( );

	bool ready = !agent.inbox.empty ( );

	agent.gate.leave ( );

	return ready || !agent.waiting.empty ( ) || agent.phase != watch_phase::IDLE;

}

void shell::app::agent_send ( json::writer& reply ) {

	if ( reply.size ( ) <= 2 || agent.output < 0 )
		return;

	platform::write ( agent.output, reply.text ( ), static_cast < uint64_t > ( reply.size ( ) ) );
	platform::write ( agent.output, "\n", 1 );

}

void shell::app::agent_poll ( ) {

	if ( !agent.serving )
		return;

	agent.gate.enter ( );

	for ( int32_t i = 0; i < agent.inbox.count ( ); i++ )
		agent.partial.push ( agent.inbox [ static_cast < size_t > ( i ) ] );

	agent.inbox.clear ( );
	agent.gate.leave ( );

	int32_t start = 0;

	for ( int32_t i = 0; i < agent.partial.count ( ); i++ ) {

		if ( agent.partial [ static_cast < size_t > ( i ) ] != '\n' )
			continue;

		agent_line ( agent.partial.data ( ) + start, i - start, true );
		start = i + 1;

	}

	base::list < char > rest;

	for ( int32_t i = start; i < agent.partial.count ( ); i++ )
		rest.push ( agent.partial [ static_cast < size_t > ( i ) ] );

	agent.partial = base::move ( rest );

}

void shell::app::agent_line ( const char* line, int32_t length, bool may_queue ) {

	if ( length >= 3 && static_cast < uint8_t > ( line [ 0 ] ) == 0xEF && static_cast < uint8_t > ( line [ 1 ] ) == 0xBB && static_cast < uint8_t > ( line [ 2 ] ) == 0xBF ) {

		line += 3;
		length -= 3;

	}

	while ( length > 0 && ( line [ length - 1 ] == '\r' || line [ length - 1 ] == ' ' ) )
		length--;

	if ( length <= 0 )
		return;

	json::value message;
	json::writer reply;

	if ( !json::parse ( line, static_cast < size_t > ( length ), message ) ) {

		reply.raw ( "{\"jsonrpc\":\"2.0\",\"id\":null,\"error\":{\"code\":-32700,\"message\":\"Parse error\"}}" );
		agent_send ( reply );

		return;

	}

	const json::value* method = message.kind == json::type::OBJECT ? message.get ( "method" ) : nullptr;
	const char* verb = method ? method->string ( ) : "";

	if ( may_queue && agent.on && base::same_text ( verb, "tools/call" ) ) {

		base::list < char >& kept = agent.waiting.emplace ( );

		for ( int32_t i = 0; i < length; i++ )
			kept.push ( line [ i ] );

		pending = base::max ( pending, 2 );

		return;

	}

	if ( base::same_text ( verb, "initialize" ) ) {

		const json::value* params = message.get ( "params" );
		const json::value* client = params ? params->get ( "clientInfo" ) : nullptr;
		const json::value* name = client ? client->get ( "name" ) : nullptr;
		wchar_t wide [ 64 ] = { };

		if ( name && name->kind == json::type::STRING && json::to_wide ( name->string ( ), wide, 64 ) > 0 )
			agent.who = base::text ( wide );

	}

	base::list < wchar_t > said;

	if ( message.kind == json::type::ARRAY ) {

		reply.open_array ( );

		for ( const json::value& item : message.items )
			mcp_message ( *this, item, reply );

		reply.close_array ( );

	} else
		mcp_message ( *this, message, reply, &said );

	agent_send ( reply );

	if ( base::same_text ( verb, "tools/call" ) )
		watch_tell ( message, said );

	pending = base::max ( pending, 3 );

}

void shell::app::watch_tell ( const json::value& message, const base::list < wchar_t >& said ) {

	const json::value* params = message.get ( "params" );
	const json::value* name = params ? params->get ( "name" ) : nullptr;
	int32_t entry = name && name->kind == json::type::STRING ? finder_entry_of ( name->string ( ) ) : -1;
	wchar_t first [ 256 ] = { };
	base::writer line;

	if ( !said.empty ( ) )
		base::copy_first_line ( said.data ( ), first, 256 );

	line.add ( entry >= 0 ? finder.entries [ static_cast < size_t > ( entry ) ].title.get ( ) : L"A command" );

	if ( first [ 0 ] )
		line.add ( L": " ).add ( first );

	agent.words = base::text ( line.text ( ) );
	agent.done++;

}

void shell::app::watch_find_spot ( const char* name ) {

	wchar_t wanted [ 64 ] = { L'@' };
	int32_t n = 1;

	agent.want_menu = -1;
	agent.want_workspace = -1;
	agent.want_item [ 0 ] = 0;

	for ( const char* at = name; at && *at && n < 63; at++ )
		wanted [ n++ ] = static_cast < wchar_t > ( *at );

	wanted [ n ] = 0;

	for ( int32_t m = 0; m < menu_count && agent.want_menu < 0; m++ ) {

		wchar_t items [ menu_item_room ] [ 64 ];
		int32_t count = menu_items ( app_menus [ m ].items, items );

		for ( int32_t i = 0; i < count; i++ ) {

			bool match = base::same_text ( items [ i ], wanted );

			if ( !match && items [ i ] [ 0 ] != L'@' && items [ i ] [ 0 ] != L'-' ) {

				int32_t action = find_key_action ( items [ i ] );

				match = action >= 0 && key_actions [ action ].tool && base::same_text ( key_actions [ action ].tool, name ) && !key_actions [ action ].args;

			}

			if ( match ) {

				agent.want_menu = m;
				base::copy_text ( items [ i ], agent.want_item, 64 );

				break;

			}

		}

	}

	if ( agent.want_menu < 0 )
		return;

	for ( int32_t pass = 0; pass < 2 && agent.want_workspace < 0; pass++ )
		for ( int32_t ws = 0; ws < workspace_count && agent.want_workspace < 0; ws++ ) {

			if ( pass == 0 && ws != current_workspace )
				continue;

			wchar_t titles [ menu_item_room ] [ 64 ];
			int32_t count = menu_items ( workspace_menus [ ws ], titles );

			for ( int32_t i = 0; i < count; i++ )
				if ( base::same_text ( titles [ i ], app_menus [ agent.want_menu ].title ) )
					agent.want_workspace = ws;

		}

}

void shell::app::watch_go ( watch_phase next, double now ) {

	agent.from = agent.at;
	agent.phase = next;
	agent.phase_began = now;

	if ( next == watch_phase::PRESS_TAB || next == watch_phase::PRESS_ITEM )
		agent.pressed_at = now;

	pending = base::max ( pending, 2 );

}

void shell::app::watch_run_current ( double now ) {

	menu_open = -1;
	agent_line ( agent.current.data ( ), agent.current.count ( ), false );
	agent.current.clear ( );
	agent.lit_area = work_area;
	agent.lit_at = now;
	watch_go ( watch_phase::SHOW, now );

}

bool shell::app::watch_busy ( ) const {

	if ( !agent.serving )
		return false;

	return agent.phase != watch_phase::IDLE || ( agent.on && !agent.paused && !agent.waiting.empty ( ) ) || ( !agent.on && !agent.waiting.empty ( ) ) || clock - agent.lit_at < 2.5;

}

void shell::app::watch_step ( double now ) {

	if ( !agent.serving )
		return;

	if ( !agent.on ) {

		if ( agent.phase != watch_phase::IDLE && !agent.current.empty ( ) )
			watch_run_current ( now );

		agent.phase = watch_phase::IDLE;

		while ( !agent.waiting.empty ( ) ) {

			base::list < char > line = base::move ( agent.waiting [ 0 ] );

			agent.waiting.remove_at ( 0 );
			agent_line ( line.data ( ), line.count ( ), false );

		}

		return;

	}

	float scale = watch_pace_scale [ base::clamp ( agent.pace, 0, watch_pace_count - 1 ) ];
	float travel = 0.42f * scale;
	float press = 0.16f * scale;
	float elapsed = static_cast < float > ( now - agent.phase_began );

	if ( !agent.cursor_seen ) {

		agent.at = math::vec2 ( work_area.center ( ).x, work_area.bottom ( ) - 40.0f );
		agent.cursor_seen = true;

	}

	switch ( agent.phase ) {

		case watch_phase::IDLE: {

			if ( agent.paused || agent.waiting.empty ( ) )
				return;

			agent.current = base::move ( agent.waiting [ 0 ] );
			agent.waiting.remove_at ( 0 );

			json::value message;
			const json::value* params = nullptr;
			const json::value* name = nullptr;

			if ( json::parse ( agent.current.data ( ), static_cast < size_t > ( agent.current.count ( ) ), message ) ) {

				params = message.get ( "params" );
				name = params ? params->get ( "name" ) : nullptr;

			}

			watch_find_spot ( name && name->kind == json::type::STRING ? name->string ( ) : "" );

			if ( agent.want_workspace >= 0 && agent.want_workspace != current_workspace )
				watch_go ( watch_phase::TO_TAB, now );
			else if ( agent.want_menu >= 0 )
				watch_go ( watch_phase::TO_MENU, now );
			else
				watch_go ( watch_phase::TO_ITEM, now );

			return;

		}

		case watch_phase::TO_TAB:
		case watch_phase::TO_MENU:
		case watch_phase::TO_ITEM: {

			if ( agent.phase == watch_phase::TO_TAB )
				agent.target = agent.tab_cells [ agent.want_workspace ].center ( );
			else if ( agent.phase == watch_phase::TO_MENU )
				agent.target = agent.menu_cells [ agent.want_menu ].center ( );
			else
				agent.target = agent.want_menu >= 0 && agent.item_seen ? math::vec2 ( agent.item_cell.x + 46.0f, agent.item_cell.center ( ).y ) : work_area.center ( );

			float t = watch_ease ( elapsed / travel );

			agent.at = math::vec2 ( agent.from.x + ( agent.target.x - agent.from.x ) * t, agent.from.y + ( agent.target.y - agent.from.y ) * t );

			if ( elapsed < travel )
				return;

			agent.at = agent.target;

			if ( agent.phase == watch_phase::TO_TAB )
				watch_go ( watch_phase::PRESS_TAB, now );
			else if ( agent.phase == watch_phase::TO_MENU ) {

				menu_open = agent.want_menu;
				agent.item_seen = false;
				watch_go ( watch_phase::OPEN_MENU, now );

			} else
				watch_go ( watch_phase::PRESS_ITEM, now );

			return;

		}

		case watch_phase::PRESS_TAB:

			if ( elapsed < press )
				return;

			apply_workspace ( agent.want_workspace );
			watch_go ( watch_phase::TO_MENU, now );

			return;

		case watch_phase::OPEN_MENU:

			if ( menu_open != agent.want_menu )
				menu_open = agent.want_menu;

			if ( elapsed < press * 1.5f && !( agent.item_seen && elapsed > press ) )
				return;

			watch_go ( watch_phase::TO_ITEM, now );

			return;

		case watch_phase::PRESS_ITEM:

			if ( elapsed < press )
				return;

			watch_run_current ( now );

			return;

		case watch_phase::SHOW:

			if ( elapsed < 0.55f * scale )
				return;

			agent.phase = watch_phase::IDLE;
			pending = base::max ( pending, 2 );

			return;

	}

}

void shell::app::watch_toggle ( ) {

	if ( !agent.serving ) {

		log ( plugin::note::WARN, L"Watch mode shows an agent's work: start Kiln with --mcp --window for an MCP client to drive it." );

		return;

	}

	agent.on = !agent.on;
	agent.paused = false;
	log ( plugin::note::INFO, agent.on ? L"Watch mode on: agent calls play out in the window one at a time." : L"Watch mode off: agent calls run at once." );
	pending = base::max ( pending, 3 );

}

void shell::app::draw_watch_strip ( math::rect bar ) {

	canvas.fill ( bar, 0.0f, ink ( plugin::tone::PANEL ) );
	canvas.fill ( math::rect ( bar.x, bar.y, bar.w, 1.0f ), 0.0f, ink ( plugin::tone::LINE ) );

	float middle = bar.center ( ).y;
	float right = bar.right ( ) - 16.0f;

	if ( icon_button ( make_id ( "watch_stop" ), math::vec2 ( right, middle ), 24.0f, icons::STOP, 11.0f, L"Stop watching: the waiting calls run at once (Ctrl+Shift+W turns it back on)" ) ) {

		agent.on = false;
		pending = base::max ( pending, 3 );

	}

	right -= 28.0f;

	if ( icon_button ( make_id ( "watch_pause" ), math::vec2 ( right, middle ), 24.0f, agent.paused ? icons::PLAY : icons::PAUSE, 11.0f, agent.paused ? L"Resume: play the waiting calls" : L"Pause: hold the waiting calls" ) ) {

		agent.paused = !agent.paused;
		pending = base::max ( pending, 3 );

	}

	right -= 22.0f;

	for ( int32_t i = watch_pace_count - 1; i >= 0; i-- ) {

		float chip_w = chip_width ( watch_paces [ i ] );
		math::rect cell ( right - chip_w, middle - 10.0f, chip_w, 20.0f );

		if ( chip ( make_id ( "watch_pace", i ), cell, watch_paces [ i ], agent.pace == i, true ) ) {

			agent.pace = i;
			pending = base::max ( pending, 2 );

		}

		right = cell.x - 4.0f;

	}

	right -= 10.0f;

	base::writer count;

	if ( agent.paused )
		count.add ( L"Paused, " );

	count.number ( static_cast < int64_t > ( agent.waiting.count ( ) ) ).add ( agent.waiting.count ( ) == 1 ? L" waiting" : L" waiting" );

	float count_w = canvas.text ( count.text ( ), render::font::SMALL, math::vec2 ( right, middle ), ink ( agent.paused ? plugin::tone::WARNING : plugin::tone::INK_FAINT ), render::align::RIGHT );

	right -= count_w + 18.0f;

	float x = bar.x + 14.0f;
	float glow = agent.phase == watch_phase::IDLE ? 0.45f : 0.65f + 0.35f * math::sin ( static_cast < float > ( clock ) * 7.0f );

	canvas.circle ( math::vec2 ( x + 3.0f, middle ), 4.0f, ink ( agent.paused ? plugin::tone::WARNING : plugin::tone::ACCENT ).fade ( glow ) );
	x += 14.0f;

	const wchar_t* who = agent.who.empty ( ) ? L"Agent" : agent.who.get ( );
	float who_w = canvas.text ( who, render::font::UI, math::vec2 ( x, middle ), ink ( plugin::tone::INK ), render::align::LEFT, 160.0f );

	x += who_w + 12.0f;

	const wchar_t* said = agent.words.empty ( ) ? L"Waiting for the first call" : agent.words.get ( );

	canvas.text ( said, render::font::SMALL, math::vec2 ( x, middle ), ink ( agent.words.empty ( ) ? plugin::tone::INK_FAINT : plugin::tone::INK_SOFT ), render::align::LEFT, base::max ( right - x, 40.0f ) );

}

void shell::app::draw_watch_overlay ( ) {

	if ( !agent.serving || !agent.on || !agent.cursor_seen )
		return;

	double now = clock;
	float lit = 1.0f - static_cast < float > ( ( now - agent.lit_at ) / 0.9 );

	if ( lit > 0.0f ) {

		render::color edge = ink ( plugin::tone::ACCENT ).fade ( lit );

		canvas.outline ( agent.lit_area, 6.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 2.0f, edge );

	}

	float idle = agent.phase == watch_phase::IDLE && agent.waiting.empty ( ) ? static_cast < float > ( now - agent.lit_at ) - 1.4f : 0.0f;
	float alpha = base::clamp ( 1.0f - idle, 0.0f, 1.0f );

	if ( alpha <= 0.0f )
		return;

	float press = static_cast < float > ( now - agent.pressed_at ) / 0.35f;

	if ( press >= 0.0f && press < 1.0f )
		canvas.ring ( agent.at, 5.0f + 13.0f * press, 2.0f, 0.0f, 6.2831853f, ink ( plugin::tone::ACCENT ).fade ( ( 1.0f - press ) * alpha ) );

	math::vec2 p = agent.at;
	math::vec2 tip ( p.x, p.y );
	math::vec2 base_left ( p.x, p.y + 17.0f );
	math::vec2 notch ( p.x + 4.6f, p.y + 13.0f );
	math::vec2 wing ( p.x + 12.0f, p.y + 12.0f );

	canvas.polygon ( math::vec2 ( tip.x + 1.0f, tip.y + 1.5f ), math::vec2 ( base_left.x + 1.0f, base_left.y + 1.5f ), math::vec2 ( notch.x + 1.0f, notch.y + 1.5f ), math::vec2 ( wing.x + 1.0f, wing.y + 1.5f ), 0.6f, render::color ( 0.0f, 0.0f, 0.0f, 0.35f * alpha ) );
	canvas.polygon ( math::vec2 ( tip.x - 1.2f, tip.y - 2.0f ), math::vec2 ( base_left.x - 1.2f, base_left.y + 1.6f ), math::vec2 ( notch.x, notch.y + 1.4f ), math::vec2 ( wing.x + 2.0f, wing.y + 0.6f ), 0.6f, ink ( plugin::tone::BASE ).fade ( alpha ) );
	canvas.polygon ( tip, base_left, notch, wing, 0.6f, ink ( plugin::tone::ACCENT ).fade ( alpha ) );

	const wchar_t* who = agent.who.empty ( ) ? L"Agent" : agent.who.get ( );
	float label_w = math::ceil ( canvas.measure ( who, render::font::SMALL ) ) + 14.0f;
	math::rect label ( math::round ( p.x + 13.0f ), math::round ( p.y + 16.0f ), label_w, 18.0f );

	canvas.fill ( label, theme::radius, ink ( plugin::tone::ACCENT ).fade ( alpha ) );
	canvas.text ( who, render::font::SMALL, math::vec2 ( label.x + 7.0f, label.center ( ).y ), ink ( plugin::tone::ACCENT_INK ).fade ( alpha ) );

}