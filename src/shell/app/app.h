#pragma once

#include "shell/api/api.h"
#include "shell/finder/finder.h"
#include "shell/keymap/keymap.h"
#include "shell/console/console.h"
#include "shell/chooser/chooser.h"
#include "shell/watch/watch.h"
#include "base/json/json.h"
#include "base/writer/writer.h"
#include "render/gpu/gpu.h"
#include "render/canvas/canvas.h"
#include "editor/shared/local_archive/local_archive.h"
#include "editor/shared/asset_entry/asset_entry.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace shell {

	constexpr int32_t widget_room = 4096;

	constexpr int32_t log_room = 64;

	enum class request : int32_t {

		NONE,
		OPEN_FILE,
		OPEN_ARCHIVE,
		BROWSE,
		FULLSCREEN,
		WINDOWED,
		CLOSE,
		MINIMIZE,
		MAXIMIZE,

	};

	struct hit_rect {

		uint64_t id = 0;
		math::rect area;

	};

	struct log_line {

		plugin::note kind = plugin::note::INFO;
		base::text text;
		double clock = 0.0;

	};

	class app : public plugin::host, public plugin::painter {

	public:

		bool setup ( render::gpu* device );

		void shutdown ( );

		void resize ( int32_t pixel_width, int32_t pixel_height, float scale );

		void frame ( double seconds );

		void mouse_move ( float x, float y );

		void mouse_button ( int32_t button, bool down );

		void mouse_leave ( );

		void mouse_wheel ( float steps );

		void key ( uint32_t code, bool control, bool shift, bool alt );

		void key_release ( uint32_t code );

		void release_keys ( );

		void character ( wchar_t value );

		bool busy ( ) const;

		double wake_after ( ) const;

		request take_request ( );

		bool text_command ( const wchar_t* word, const wchar_t* rest );

		bool open_path ( const wchar_t* path );

		bool open_archive ( const wchar_t* path );

		void file_picked ( const wchar_t* path );

		void path_picked ( const wchar_t* path );

		plugin::field* browse_target = nullptr;

		void set_light ( bool wanted );

		uint64_t make_id ( const char* name, int64_t index = 0 ) const;

		void draw_chrome ( );

		float draw_window_buttons ( math::rect head );

		bool caption_at ( float pixel_x, float pixel_y ) const;

		void draw_logo ( math::rect tile );

		void draw_start ( math::rect area );

		void apply_workspace ( int32_t index );

		bool effects_shown ( ) const;

		bool idle_wanted ( );

		void agent_begin ( );

		bool agent_ready ( );

		void agent_poll ( );

		void agent_line ( const char* line, int32_t length, bool may_queue );

		void agent_send ( json::writer& reply );

		void watch_tell ( const json::value& message, const base::list < wchar_t >& said );

		void watch_find_spot ( const char* name );

		void watch_go ( watch_phase next, double now );

		void watch_run_current ( double now );

		bool watch_busy ( ) const;

		void watch_step ( double now );

		void watch_toggle ( );

		void draw_watch_strip ( math::rect bar );

		void draw_watch_overlay ( );

		plugin::tool* active_tool ( ) const;

		void build_finder ( );

		void filter_finder ( );

		void open_finder ( const wchar_t* query );

		void close_finder ( );

		void finder_form ( int32_t entry );

		bool run_finder ( );

		void finder_pin ( int32_t entry );

		bool finder_key ( uint32_t code );

		void draw_finder ( );

		void draw_finder_button ( math::rect area );

		void reset_bindings ( );

		int32_t finder_entry_of ( const char* name );

		bool call_tool ( int32_t entry, const plugin::mcp_argument* args, int32_t count, base::text& reply );

		void open_finder_at ( int32_t entry, const wchar_t* args );

		void run_action ( int32_t action );

		int32_t action_for_key ( uint32_t code );

		bool keymap_key ( uint32_t code );

		void action_shortcut ( int32_t action, base::writer& out );

		int32_t menu_tool_entry ( const wchar_t* item );

		void menu_activate ( const wchar_t* item );

		void draw_menu_bar ( math::rect bar );

		void draw_menu_drop ( );

		void ensure_bindings ( );

		bool settings_file ( const wchar_t* name, base::writer& out );

		void load_finder_marks ( );

		void save_finder_marks ( );

		void context_hint ( base::writer& out );

		void key_hint ( base::writer& out, const wchar_t* action, const wchar_t* verb );

		void draw_tour ( );

		void adjust_record ( int32_t entry, int32_t before, const plugin::mcp_argument* args, int32_t count );

		bool adjust_apply ( );

		void draw_adjust ( );

		float draw_input ( uint64_t id, const finder_input& input, plugin::field& value, math::rect area, bool& submitted );

		void finish_tour ( );

		void load_bindings ( );

		void save_bindings ( );

		bool shortcut_capture_key ( uint32_t code );

		void draw_shortcuts ( math::rect area );

		void draw_asset_browser ( math::rect area );

		void open_asset_browser ( const wchar_t* folder );

		void scan_asset_folder ( );

		void open_chooser ( int32_t purpose );

		void chooser_enter ( const wchar_t* folder );

		void chooser_filter ( );

		void close_chooser ( bool given );

		void chooser_accept ( );

		bool chooser_key ( uint32_t code );

		void draw_chooser ( );

		chooser_state chooser;

		void draw_console ( math::rect area );

		void console_print ( const wchar_t* text, console_kind kind );

		bool console_run ( const wchar_t* line, int32_t depth );

		bool console_call ( int32_t entry, const wchar_t* rest );

		void console_help ( const wchar_t* topic );

		bool console_key ( uint32_t code );

		void console_complete ( );

		void console_toggle ( );

		console_state console;

		void draw_tip ( );

		void handle_keys ( );

		bool edit_keys ( plugin::field& value, uint32_t code );

		void copy_text ( const wchar_t* value );

		void begin_input ( );

		void end_input ( );

		uint32_t version ( ) const override;

		plugin::painter& paint ( ) override;

		const plugin::input& now ( ) const override;

		render::color ink ( plugin::tone value ) const override;

		plugin::widget& state ( uint64_t id ) override;

		bool interact ( uint64_t id, math::rect area, plugin::widget& item ) override;

		bool over ( math::rect area ) const override;

		void scroll_region ( uint64_t id, math::rect area ) override;

		float take_wheel ( uint64_t id ) override;

		void tip ( uint64_t id, const wchar_t* text, math::rect anchor ) override;

		bool icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text ) override;

		bool button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary ) override;

		bool text_field ( uint64_t id, plugin::field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, render::font role ) override;

		void set_field_text ( plugin::field& value, const wchar_t* text ) override;

		bool focused ( const plugin::field& value ) const override;

		void focus ( uint64_t id, plugin::field& value, bool select ) override;

		bool editing ( ) const override;

		bool chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled ) override;

		float chip_width ( const wchar_t* label ) override;

		int32_t list ( const char* name, math::rect area, plugin::scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) override;

		void scrollbar ( uint64_t id, math::rect track, plugin::scroller& item, float content, float page ) override;

		bool splitter ( uint64_t id, math::rect area, bool vertical ) override;

		void cursor ( plugin::pointer kind ) override;

		void redraw ( int32_t frames ) override;

		void ask ( plugin::request kind, const wchar_t* filter ) override;

		void log ( plugin::note kind, const wchar_t* text ) override;

		void remember_recent ( const wchar_t* path ) override;

		bool binary_loaded ( ) const override;

		void show ( plugin::tool& owner ) override;

		bool shown ( const plugin::tool& owner ) const override;

		void* service ( const wchar_t* name ) override;

		const wchar_t* argument ( const wchar_t* name ) const override;

		bool scene_ready ( ) const override;

		bool scene_claim ( const void* who ) override;

		void scene_size ( int32_t scene_width, int32_t scene_height ) override;

		bool scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count ) override;

		bool scene_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format ) override;

		void scene_forget_textures ( ) override;

		void scene_parts ( const int32_t* parts, int32_t count ) override;

		bool scene_lines ( const float* vertices, int32_t count ) override;

		bool scene_update_vertices ( const float* vertices, int32_t count ) override;

		bool scene_update_range ( const float* vertices, int32_t first, int32_t count ) override;

		bool scene_render ( const float* matrix, const float* light_dir, const float* eye, int32_t scene_width, int32_t scene_height, render::color background ) override;

		void scene_mode ( plugin::scene_view mode ) override;

		void scene_material_flags ( int32_t material, int32_t flags ) override;

		bool scene_environment ( const float* levels, int32_t count ) override;

		bool scene_vertex_colors ( const float* colors, int32_t vertex_count ) override;

		void scene_environment_look ( const float* settings ) override;

		void scene_shadow_bounds ( const float* center, float radius, bool enabled ) override;

		void scene_show_mesh ( bool shown_mesh ) override;

		bool particle_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format ) override;

		bool particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count ) override;

		bool picture_upload ( const uint8_t* bgra, int32_t picture_width, int32_t picture_height ) override;

		void picture_forget ( ) override;

		uint32_t picture_stamp ( ) const override;

		bool scene_read ( uint8_t* bgra, int32_t room, int32_t& read_width, int32_t& read_height ) override;

		float text ( const wchar_t* value, render::font role, math::vec2 at, render::color tint, render::align placement, float max_width ) override;

		float measure ( const wchar_t* value, render::font role ) override;

		float name_text ( const wchar_t* value, render::font role, math::vec2 at, render::color tint, float max_width ) override;

		float paragraph ( const wchar_t* value, render::font role, math::vec2 at, float max_width, render::color tint ) override;

		void fill ( math::rect area, float radius, render::color tint ) override;

		void outline ( math::rect area, float radius, render::color inside, float line_width, render::color border ) override;

		void icon ( uint32_t code, math::vec2 center, float size, render::color tint ) override;

		void circle ( math::vec2 center, float radius, render::color tint ) override;

		void ring ( math::vec2 center, float radius, float line_width, float start, float sweep, render::color tint ) override;

		void line ( math::vec2 from, math::vec2 to, float line_width, render::color tint ) override;

		void push_clip ( math::rect area ) override;

		void pop_clip ( ) override;

		void push_alpha ( float alpha ) override;

		void pop ( ) override;

		void scene ( math::rect area, float radius, float alpha ) override;

		void picture ( math::rect area, math::rect uv, bool sharp, float light_level, float dark_level ) override;

		render::gpu* gpu = nullptr;
		render::canvas canvas;
		plugin::tool* tool = nullptr;
		plugin::tool* effects = nullptr;
		void* window = nullptr;
		int32_t width = 0;
		int32_t height = 0;
		float dpi = 1.0f;
		float w = 0.0f;
		float h = 0.0f;
		bool light = false;
		bool fixed_step = false;
		bool fullscreen = false;
		bool zoomed = false;
		int32_t pending = 2;
		double clock = 0.0;
		double last = -1.0;
		float dt = 0.0f;
		uint32_t frame_index = 0;
		math::vec2 mouse = math::vec2 ( -1000.0f, -1000.0f );
		math::vec2 press_at;
		bool mouse_down = false;
		bool mouse_inside = false;
		bool press_event = false;
		bool release_event = false;
		bool double_event = false;
		bool double_last = false;
		double last_press = -1.0;
		bool key_control = false;
		bool key_shift = false;
		bool key_alt = false;
		bool keys_held [ 256 ] = { };
		base::list < uint32_t > keys;
		base::list < wchar_t > typed;
		float wheel_steps = 0.0f;
		uint64_t hot = 0;
		uint64_t scroll_hot = 0;
		uint64_t active_id = 0;
		uint64_t clicked_id = 0;
		uint64_t focus_id = 0;
		plugin::field* focused_field = nullptr;
		bool focus_drawn = false;
		bool field_submit = false;
		double caret_time = 0.0;
		base::list < hit_rect > hits;
		base::list < hit_rect > next_hits;
		base::list < hit_rect > scrolls;
		base::list < hit_rect > next_scrolls;
		plugin::widget widgets [ widget_room ];
		uint64_t tip_id = 0;
		uint64_t tip_candidate = 0;
		const wchar_t* tip_text = nullptr;
		const wchar_t* tip_candidate_text = nullptr;
		math::rect tip_anchor;
		math::rect tip_candidate_anchor;
		float tip_time = 0.0f;
		plugin::pointer wanted_cursor = plugin::pointer::ARROW;
		request pending_request = request::NONE;
		base::text file_filter;
		uint32_t picture_counter = 0;
		const void* scene_owner = nullptr;
		log_line logs [ log_room ];
		int32_t log_count = 0;
		int32_t current_workspace = 0;
		base::text archive_path;
		services::local_archive archive;
		math::rect title_area;
		math::rect status_area;
		float status_extra = 0.0f;
		math::rect work_area;
		mutable plugin::input live;
		finder_state finder;
		watch_state agent;
		key_chord bindings [ key_action_count ] [ 2 ];
		bool bindings_ready = false;
		bool shortcuts_open = false;
		int32_t tour_step = -1;
		int32_t menu_open = -1;
		math::rect menu_anchor;
		math::rect menu_area;
		plugin::field shortcuts_query;
		int32_t shortcut_action = -1;
		int32_t shortcut_slot = 0;
		plugin::scroller shortcuts_scroll;
		base::text shortcuts_note;
		bool assets_open = false;
		plugin::field assets_folder;
		plugin::field assets_query;
		plugin::scroller assets_scroll;
		int32_t assets_kind = -1;

		base::text assets_tag;
		int32_t assets_pick = -1;
		base::list < models::asset_entry > asset_items;
		base::text assets_note;
		bool tour_checked = false;
		int32_t adjust_entry = -1;
		int32_t adjust_at = -1;
		bool adjust_folded = false;
		float adjust_content = 0.0f;
		plugin::field adjust_values [ finder_input_room ];
		uint64_t drag_id = 0;
		double drag_start = 0.0;
		uint64_t picker_id = 0;

	};

}