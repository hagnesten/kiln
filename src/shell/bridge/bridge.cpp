#include "shell/bridge/bridge.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/workspaces/workspaces.h"
#include "editor/shared/services/services.h"
#include "platform/process/process.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

const wchar_t* shell::command_argument ( const wchar_t* name ) {

	wchar_t** values = nullptr;
	int32_t count = platform::arguments ( values );

	for ( int32_t i = 1; values && i + 1 < count; i++ )
		if ( base::same_text ( values [ i ], name ) )
			return values [ i + 1 ];

	return nullptr;

}

bool shell::command_flag ( const wchar_t* name ) {

	wchar_t** values = nullptr;
	int32_t count = platform::arguments ( values );

	for ( int32_t i = 1; values && i < count; i++ )
		if ( base::same_text ( values [ i ], name ) )
			return true;

	return false;

}

uint32_t shell::app::version ( ) const {

	return plugin::api_version;

}

plugin::painter& shell::app::paint ( ) {

	return *this;

}

const plugin::input& shell::app::now ( ) const {

	live.mouse = mouse;
	live.press_at = press_at;
	live.mouse_down = mouse_down;
	live.press_event = press_event;
	live.mouse_inside = mouse_inside;
	live.shift = key_shift;
	live.control = key_control;
	live.alt = key_alt;
	live.active_id = active_id;
	live.clock = clock;
	live.dpi = dpi;
	live.held = keys_held;

	return live;

}

render::color shell::app::ink ( plugin::tone value ) const {

	return theme::tone_color ( value, light );

}

void shell::app::cursor ( plugin::pointer kind ) {

	wanted_cursor = kind;

}

void shell::app::redraw ( int32_t frames ) {

	pending = base::max ( pending, frames );

}

void shell::app::ask ( plugin::request kind, const wchar_t* filter ) {

	switch ( kind ) {

		case plugin::request::FULLSCREEN:
			fullscreen = true;
			pending_request = request::FULLSCREEN;
			break;

		case plugin::request::WINDOWED:
			fullscreen = false;
			pending_request = request::WINDOWED;
			break;

		case plugin::request::OPEN_FILE:
			file_filter = base::text ( filter ? filter : L"" );
			pending_request = request::OPEN_FILE;
			break;

		default:
			break;

	}

}

void shell::app::log ( plugin::note kind, const wchar_t* text_value ) {

	if ( log_count == log_room ) {

		for ( int32_t i = 1; i < log_room; i++ )
			logs [ i - 1 ] = logs [ i ];

		log_count--;

	}

	log_line& line = logs [ log_count++ ];

	line.kind = kind;
	line.text = base::text ( text_value ? text_value : L"" );
	line.clock = clock;
	pending = base::max ( pending, 2 );

}

void shell::app::remember_recent ( const wchar_t* ) {

}

bool shell::app::binary_loaded ( ) const {

	return false;

}

void shell::app::show ( plugin::tool& owner ) {

	if ( &owner == effects && !effects_shown ( ) )
		apply_workspace ( static_cast < int32_t > ( workspace::EFFECTS ) );

	pending = base::max ( pending, 2 );

}

bool shell::app::shown ( const plugin::tool& owner ) const {

	return &owner == effects ? effects_shown ( ) : !effects_shown ( );

}

void* shell::app::service ( const wchar_t* name ) {

	if ( base::same_text ( name, services::archive_name ) )
		return archive.ready ? static_cast < services::archive_access* > ( &archive ) : nullptr;

	if ( base::same_text ( name, services::model_editor_name ) && tool )
		return tool->service ( name );

	if ( base::same_text ( name, services::particle_editor_name ) && effects )
		return effects->service ( name );

	return nullptr;

}

const wchar_t* shell::app::argument ( const wchar_t* name ) const {

	return command_argument ( name );

}

bool shell::app::scene_ready ( ) const {

	return gpu && gpu->scene_ready ( );

}

bool shell::app::scene_claim ( const void* who ) {

	if ( scene_owner == who )
		return false;

	scene_owner = who;

	return true;

}

void shell::app::scene_size ( int32_t, int32_t ) {

}

bool shell::app::scene_mesh ( const float* vertices, int32_t vertex_count, const uint32_t* indices, int32_t index_count ) {

	return gpu && gpu->scene_mesh ( vertices, vertex_count, indices, index_count );

}

bool shell::app::scene_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format ) {

	return gpu && gpu->scene_texture ( slot, data, texture_width, texture_height, format );

}

void shell::app::scene_forget_textures ( ) {

	if ( gpu )
		gpu->scene_forget_textures ( );

}

void shell::app::scene_parts ( const int32_t* parts, int32_t count ) {

	if ( gpu )
		gpu->scene_parts ( parts, count );

}

bool shell::app::scene_lines ( const float* vertices, int32_t count ) {

	return gpu && gpu->scene_lines ( vertices, count );

}

bool shell::app::scene_update_range ( const float* vertices, int32_t first, int32_t count ) {

	return gpu && gpu->scene_update_range ( vertices, first, count );

}

bool shell::app::scene_update_vertices ( const float* vertices, int32_t count ) {

	return gpu && gpu->scene_update_vertices ( vertices, count );

}

bool shell::app::scene_render ( const float* matrix, const float* light_dir, const float* eye, int32_t scene_width, int32_t scene_height, render::color background ) {

	return gpu && gpu->scene_render ( matrix, light_dir, eye, scene_width, scene_height, background );

}

void shell::app::scene_mode ( plugin::scene_view mode ) {

	if ( gpu )
		gpu->scene_mode ( static_cast < render::scene_view > ( mode ) );

}

void shell::app::scene_material_flags ( int32_t material, int32_t flags ) {

	if ( gpu )
		gpu->scene_material_flags ( material, flags );

}

bool shell::app::scene_environment ( const float* levels, int32_t count ) {

	return gpu && gpu->scene_environment ( levels, count );

}

bool shell::app::scene_vertex_colors ( const float* colors, int32_t vertex_count ) {

	return gpu && gpu->scene_vertex_colors ( colors, vertex_count );

}

void shell::app::scene_environment_look ( const float* settings ) {

	if ( gpu )
		gpu->scene_environment_look ( settings );

}

void shell::app::scene_shadow_bounds ( const float* center, float radius, bool enabled ) {

	if ( gpu )
		gpu->scene_shadow_bounds ( center, radius, enabled );

}

void shell::app::scene_show_mesh ( bool shown_mesh ) {

	if ( gpu )
		gpu->scene_show_mesh ( shown_mesh );

}

bool shell::app::particle_texture ( int32_t slot, const uint8_t* data, int32_t texture_width, int32_t texture_height, int32_t format ) {

	return gpu && gpu->particle_texture ( slot, data, texture_width, texture_height, format );

}

bool shell::app::particle_upload ( const float* vertices, int32_t count, const int32_t* batches, int32_t batch_count ) {

	return gpu && gpu->particle_upload ( vertices, count, batches, batch_count );

}

bool shell::app::picture_upload ( const uint8_t* bgra, int32_t picture_width, int32_t picture_height ) {

	picture_counter++;

	return gpu && gpu->picture_upload ( bgra, picture_width, picture_height );

}

void shell::app::picture_forget ( ) {

	picture_counter++;

	if ( gpu )
		gpu->picture_forget ( );

}

uint32_t shell::app::picture_stamp ( ) const {

	return picture_counter;

}

bool shell::app::scene_read ( uint8_t* bgra, int32_t room, int32_t& read_width, int32_t& read_height ) {

	base::list < uint8_t > pixels;

	read_width = 0;
	read_height = 0;

	if ( !gpu || !gpu->scene_read ( pixels, read_width, read_height ) || !bgra || room < pixels.count ( ) )
		return false;

	for ( int32_t i = 0; i < pixels.count ( ); i++ )
		bgra [ i ] = pixels [ static_cast < size_t > ( i ) ];

	return true;

}

float shell::app::text ( const wchar_t* value, render::font role, math::vec2 at, render::color tint, render::align placement, float max_width ) {

	return canvas.text ( value, role, at, tint, placement, max_width );

}

float shell::app::measure ( const wchar_t* value, render::font role ) {

	return canvas.measure ( value, role );

}

float shell::app::name_text ( const wchar_t* value, render::font role, math::vec2 at, render::color tint, float max_width ) {

	bool audited = canvas.audit;

	canvas.audit = false;

	float drawn = canvas.text ( value, role, at, tint, render::align::LEFT, max_width );

	canvas.audit = audited;

	return drawn;

}

float shell::app::paragraph ( const wchar_t* value, render::font role, math::vec2 at, float max_width, render::color tint ) {

	return canvas.paragraph ( value, role, at, max_width, tint );

}

void shell::app::fill ( math::rect area, float radius, render::color tint ) {

	canvas.fill ( area, radius, tint );

}

void shell::app::outline ( math::rect area, float radius, render::color inside, float line_width, render::color border ) {

	canvas.outline ( area, radius, inside, line_width, border );

}

void shell::app::icon ( uint32_t code, math::vec2 center, float size, render::color tint ) {

	canvas.icon ( code, center, size, tint );

}

void shell::app::circle ( math::vec2 center, float radius, render::color tint ) {

	canvas.circle ( center, radius, tint );

}

void shell::app::ring ( math::vec2 center, float radius, float line_width, float start, float sweep, render::color tint ) {

	canvas.ring ( center, radius, line_width, start, sweep, tint );

}

void shell::app::line ( math::vec2 from, math::vec2 to, float line_width, render::color tint ) {

	float dx = to.x - from.x;
	float dy = to.y - from.y;
	float length = math::sqrt ( dx * dx + dy * dy );

	if ( length < 1e-4f )
		return;

	float nx = -dy / length * line_width * 0.5f;
	float ny = dx / length * line_width * 0.5f;

	canvas.polygon ( math::vec2 ( from.x + nx, from.y + ny ), math::vec2 ( to.x + nx, to.y + ny ), math::vec2 ( to.x - nx, to.y - ny ), math::vec2 ( from.x - nx, from.y - ny ), 0.0f, tint );

}

void shell::app::push_clip ( math::rect area ) {

	canvas.push_clip ( area );

}

void shell::app::pop_clip ( ) {

	canvas.pop_clip ( );

}

void shell::app::push_alpha ( float alpha ) {

	canvas.push_alpha ( alpha );

}

void shell::app::pop ( ) {

	canvas.pop ( );

}

void shell::app::scene ( math::rect area, float radius, float alpha ) {

	canvas.scene ( area, radius, alpha );

}

void shell::app::picture ( math::rect area, math::rect uv, bool sharp, float light_level, float dark_level ) {

	canvas.picture ( area, uv, sharp, light_level, dark_level );

}