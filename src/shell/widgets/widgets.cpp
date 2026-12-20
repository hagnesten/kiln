#include "shell/widgets/widgets.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "platform/desktop/desktop.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

bool shell::word_char ( wchar_t value ) {

	return ( value >= L'0' && value <= L'9' ) || ( value >= L'a' && value <= L'z' ) || ( value >= L'A' && value <= L'Z' ) || value == L'_';

}

void shell::field_erase ( plugin::field& value, int32_t from, int32_t to ) {

	if ( from > to )
		base::swap ( from, to );

	from = base::clamp ( from, 0, value.length );
	to = base::clamp ( to, 0, value.length );

	for ( int32_t i = to; i <= value.length; i++ )
		value.text [ from + i - to ] = value.text [ i ];

	value.length -= to - from;
	value.caret = from;
	value.anchor = from;
	value.revision++;

}

void shell::field_insert ( plugin::field& value, const wchar_t* text_value ) {

	if ( value.caret != value.anchor )
		field_erase ( value, value.caret, value.anchor );

	int32_t count = base::min ( base::text_length ( text_value ), 254 - value.length );

	if ( count <= 0 )
		return;

	for ( int32_t i = value.length; i >= value.caret; i-- )
		value.text [ i + count ] = value.text [ i ];

	for ( int32_t i = 0; i < count; i++ )
		value.text [ value.caret + i ] = text_value [ i ];

	value.length += count;
	value.caret += count;
	value.anchor = value.caret;
	value.revision++;

}

void shell::app::copy_text ( const wchar_t* value ) {

	platform::clipboard_put ( window, value, base::text_length ( value ) );

}

void shell::app::set_field_text ( plugin::field& value, const wchar_t* text_value ) {

	int32_t length = 0;

	for ( ; text_value && text_value [ length ] && length < 255; length++ )
		value.text [ length ] = text_value [ length ];

	value.text [ length ] = 0;
	value.length = length;
	value.caret = length;
	value.anchor = length;
	value.scroll = 0.0f;
	value.revision++;

}

bool shell::app::focused ( const plugin::field& value ) const {

	return focused_field == &value;

}

void shell::app::focus ( uint64_t id, plugin::field& value, bool select ) {

	focus_id = id;
	focused_field = &value;
	caret_time = clock;
	value.caret = value.length;
	value.anchor = select ? 0 : value.length;
	value.glide = -1.0f;
	pending = base::max ( pending, 2 );

}

bool shell::app::editing ( ) const {

	return focused_field != nullptr;

}

bool shell::app::edit_keys ( plugin::field& value, uint32_t code ) {

	int32_t low = base::min ( value.caret, value.anchor );
	int32_t high = base::max ( value.caret, value.anchor );

	auto move_to = [ & ] ( int32_t target ) {

		value.caret = base::clamp ( target, 0, value.length );

		if ( !key_shift )
			value.anchor = value.caret;

	};

	auto word_left = [ & ] ( int32_t at ) {

		while ( at > 0 && !word_char ( value.text [ at - 1 ] ) )
			at--;

		while ( at > 0 && word_char ( value.text [ at - 1 ] ) )
			at--;

		return at;

	};

	auto word_right = [ & ] ( int32_t at ) {

		while ( at < value.length && !word_char ( value.text [ at ] ) )
			at++;

		while ( at < value.length && word_char ( value.text [ at ] ) )
			at++;

		return at;

	};

	switch ( code ) {

		case keys::LEFT:
			move_to ( !key_shift && low != high ? low : ( key_control ? word_left ( value.caret ) : value.caret - 1 ) );
			return true;

		case keys::RIGHT:
			move_to ( !key_shift && low != high ? high : ( key_control ? word_right ( value.caret ) : value.caret + 1 ) );
			return true;

		case keys::HOME:
			move_to ( 0 );
			return true;

		case keys::END:
			move_to ( value.length );
			return true;

		case keys::BACK:

			if ( low != high )
				field_erase ( value, low, high );
			else if ( value.caret > 0 )
				field_erase ( value, key_control ? word_left ( value.caret ) : value.caret - 1, value.caret );

			return true;

		case keys::DELETE_KEY:

			if ( low != high )
				field_erase ( value, low, high );
			else if ( value.caret < value.length )
				field_erase ( value, value.caret, key_control ? word_right ( value.caret ) : value.caret + 1 );

			return true;

		case 'A':

			if ( !key_control )
				return false;

			value.anchor = 0;
			value.caret = value.length;

			return true;

		case 'C':
		case 'X':

			if ( !key_control )
				return false;

			if ( low != high ) {

				wchar_t piece [ 256 ];
				int32_t count = high - low;

				for ( int32_t i = 0; i < count; i++ )
					piece [ i ] = value.text [ low + i ];

				piece [ count ] = 0;
				copy_text ( piece );

				if ( code == 'X' )
					field_erase ( value, low, high );

			}

			return true;

		case 'V': {

			if ( !key_control )
				return false;

			base::list < wchar_t > taken;

			if ( platform::clipboard_take ( window, taken ) ) {

				wchar_t clip [ 256 ];
				int32_t i = 0;

				for ( ; i < taken.count ( ) && taken [ static_cast < size_t > ( i ) ] && i < 255; i++ ) {

					wchar_t c = taken [ static_cast < size_t > ( i ) ];

					clip [ i ] = c == L'\r' || c == L'\n' || c == L'\t' ? L' ' : c;

				}

				clip [ i ] = 0;
				field_insert ( value, clip );

			}

			return true;

		}

		case keys::RETURN:
			field_submit = true;
			return true;

		case keys::ESCAPE:
			value.cancelled = true;
			focus_id = 0;
			focused_field = nullptr;
			return true;

		default:
			return false;

	}

}

bool shell::app::button ( uint64_t id, math::rect area, const wchar_t* label, uint32_t glyph, bool primary ) {

	plugin::widget& item = state ( id );
	bool clicked = interact ( id, area, item );
	render::color face = primary ? ink ( plugin::tone::ACCENT ) : ink ( plugin::tone::RAISED );
	render::color label_ink = primary ? ink ( plugin::tone::ACCENT_INK ) : ink ( plugin::tone::INK );

	if ( primary )
		face = render::mix ( face, render::rgb ( light ? 0x000000 : 0xFFFFFF ), 0.08f * item.hover - 0.1f * item.press );

	canvas.outline ( area, theme::radius, face, 1.0f, primary ? face : ink ( plugin::tone::LINE_STRONG ) );

	if ( !primary )
		canvas.fill ( area, theme::radius, ink ( plugin::tone::HOVER ).fade ( item.hover + item.press ) );

	float label_w = canvas.measure ( label, render::font::UI_STRONG );
	float glyph_w = glyph ? 22.0f : 0.0f;
	float x = math::round ( area.center ( ).x - ( label_w + glyph_w ) * 0.5f );

	if ( glyph )
		canvas.icon ( glyph, math::vec2 ( x + 7.0f, area.center ( ).y ), 14.0f, label_ink );

	canvas.text ( label, render::font::UI_STRONG, math::vec2 ( x + glyph_w, area.center ( ).y ), label_ink );

	if ( item.hover > 0.5f )
		wanted_cursor = plugin::pointer::HAND;

	return clicked;

}

bool shell::app::icon_button ( uint64_t id, math::vec2 center, float size, uint32_t glyph, float glyph_size, const wchar_t* text_value ) {

	plugin::widget& item = state ( id );
	math::rect area ( center.x - size * 0.5f, center.y - size * 0.5f, size, size );
	bool clicked = interact ( id, area, item );

	canvas.fill ( area, theme::radius, ink ( plugin::tone::HOVER ).fade ( item.hover + item.press ) );
	canvas.icon ( glyph, center, glyph_size, render::mix ( ink ( plugin::tone::INK_SOFT ), ink ( plugin::tone::INK ), item.hover ) );
	tip ( id, text_value, area );

	return clicked;

}

bool shell::app::text_field ( uint64_t id, plugin::field& value, math::rect area, const wchar_t* placeholder, uint32_t glyph, render::font role ) {

	bool was_picked = value.picked;

	value.picked = false;

	if ( value.browse && area.w >= 140.0f ) {

		float side = area.h;
		const wchar_t* tips [ 4 ] = { L"", L"Browse for a file", L"Browse for a folder", L"Browse for where to save" };

		area.w -= side + 4.0f;

		if ( icon_button ( id ^ 0x9E3779B97F4A7C15ull, math::vec2 ( area.right ( ) + 4.0f + side * 0.5f, area.center ( ).y ), side, icons::FOLDER_OPEN, 11.0f, tips [ base::clamp ( value.browse, 0, 3 ) ] ) ) {

			browse_target = &value;
			pending_request = request::BROWSE;

		}

	}

	plugin::widget& item = state ( id );
	bool focused_now = focus_id == id;

	interact ( id, area, item );

	if ( item.hover > 0.5f )
		wanted_cursor = plugin::pointer::TEXT;

	float pad = value.inset >= 0.0f ? value.inset : ( glyph ? 24.0f : 8.0f );
	float inner = area.w - pad - 10.0f;
	math::vec2 base_at ( area.x + pad, area.center ( ).y );
	wchar_t prefix [ 256 ];

	auto width_to = [ & ] ( int32_t count ) {

		for ( int32_t k = 0; k < count; k++ )
			prefix [ k ] = value.text [ k ];

		prefix [ count ] = 0;

		return canvas.measure ( prefix, role );

	};

	auto index_at = [ & ] ( float x ) {

		float local = x - base_at.x + value.scroll;
		int32_t best = value.length;
		float before = 0.0f;

		for ( int32_t i = 0; i <= value.length; i++ ) {

			float here = width_to ( i );

			if ( here >= local ) {

				best = local - before < here - local ? base::max ( i - 1, 0 ) : i;

				break;

			}

			before = here;

		}

		return best;

	};

	if ( value.place_caret && focused_now ) {

		value.place_caret = false;
		value.caret = index_at ( mouse.x );
		value.anchor = value.caret;
		caret_time = clock;

	}

	if ( active_id == id && press_event ) {

		bool again = focused_now && clock - value.press_time < field_double_click && math::abs ( mouse.x - value.press_x ) < 4.0f;

		if ( !focused_now )
			focus ( id, value, false );

		int32_t best = index_at ( mouse.x );

		if ( again ) {

			int32_t from = base::min ( best, value.length );
			int32_t to = from;

			while ( from > 0 && ( word_char ( value.text [ from - 1 ] ) || value.text [ from - 1 ] == L'.' ) )
				from--;

			while ( to < value.length && ( word_char ( value.text [ to ] ) || value.text [ to ] == L'.' ) )
				to++;

			if ( from > 0 && from < to && value.text [ from - 1 ] == L'-' && ( from == 1 || !word_char ( value.text [ from - 2 ] ) ) )
				from--;

			if ( from == to ) {

				from = 0;
				to = value.length;

			}

			value.anchor = from;
			value.caret = to;
			value.press_time = -10.0;

		} else {

			value.caret = best;

			if ( !key_shift )
				value.anchor = best;

			value.press_time = clock;
			value.press_x = mouse.x;

		}

		focused_now = true;
		caret_time = clock;

	} else if ( active_id == id && mouse_down && focused_now && value.press_time > 0.0 && math::abs ( mouse.x - value.press_x ) >= 3.0f ) {

		value.caret = index_at ( mouse.x );
		caret_time = clock;

	}

	if ( focused_now )
		focus_drawn = true;

	item.value = focused_now ? 1.0f : 0.0f;

	canvas.outline ( area, theme::radius, ink ( plugin::tone::SUNKEN ), 1.0f, render::mix ( ink ( plugin::tone::LINE ), ink ( plugin::tone::SELECT_LINE ), item.value ) );

	if ( glyph )
		canvas.icon ( glyph, math::vec2 ( area.x + 12.0f, area.center ( ).y ), 11.0f, ink ( plugin::tone::INK_FAINT ) );

	canvas.push_clip ( math::rect ( area.x + pad - 2.0f, area.y, inner + 4.0f, area.h ) );

	if ( !value.length )
		canvas.text ( placeholder, render::font::UI, base_at, ink ( plugin::tone::INK_FAINT ) );
	else {

		float caret_x = focused_now ? width_to ( value.caret ) : 0.0f;

		if ( caret_x - value.scroll > inner )
			value.scroll = caret_x - inner;
		else if ( caret_x - value.scroll < 0.0f )
			value.scroll = caret_x;

		if ( !focused_now )
			value.scroll = 0.0f;

		if ( focused_now && value.caret != value.anchor ) {

			float a = width_to ( base::min ( value.caret, value.anchor ) );
			float b = width_to ( base::max ( value.caret, value.anchor ) );

			float select_h = base::max ( base::min ( area.h - 6.0f, 19.0f ), base::min ( area.h - 2.0f, 14.0f ) );

			canvas.fill ( math::rect ( base_at.x + a - value.scroll, math::round ( area.center ( ).y - select_h * 0.5f ), b - a, select_h ), 0.0f, ink ( plugin::tone::SELECT ) );

		}

		bool audited = canvas.audit;

		canvas.audit = false;
		canvas.text ( value.text, role, math::vec2 ( base_at.x - value.scroll, base_at.y ), ink ( plugin::tone::INK ) );
		canvas.audit = audited;

	}

	if ( focused_now ) {

		float caret_x = value.caret > 0 ? width_to ( value.caret ) : 0.0f;
		double since = clock - caret_time;
		float glow = since < caret_hold || since >= 30.0 ? 1.0f : 0.5f + 0.5f * math::cos ( static_cast < float > ( since - caret_hold ) * caret_pulse_speed );
		float target = base_at.x + caret_x - value.scroll;
		float step = static_cast < float > ( clock - value.glide_clock );

		if ( value.glide < 0.0f || step > 0.25f || step < 0.0f )
			value.glide = target;
		else
			value.glide += ( target - value.glide ) * ( 1.0f - math::exp ( -step / caret_glide_time ) );

		if ( math::abs ( target - value.glide ) < 0.3f )
			value.glide = target;

		value.glide_clock = clock;

		float caret_h = base::max ( base::min ( area.h - 6.0f, 15.0f ), base::min ( area.h - 2.0f, 12.0f ) );

		if ( static_cast < int32_t > ( caret_h ) % 2 == 0 )
			caret_h += 1.0f;

		canvas.fill ( math::rect ( math::round ( value.glide - 0.5f ), math::round ( area.center ( ).y - caret_h * 0.5f ), 1.0f, caret_h ), 0.0f, ink ( plugin::tone::INK ).fade ( caret_floor + ( 1.0f - caret_floor ) * glow ) );

		if ( since < 30.0 || value.glide != target )
			pending = base::max ( pending, 1 );

	}

	canvas.pop_clip ( );

	bool submitted = focused_now && field_submit;

	if ( submitted )
		field_submit = false;

	return submitted || was_picked;

}

void shell::app::path_picked ( const wchar_t* path ) {

	if ( browse_target && path && *path ) {

		set_field_text ( *browse_target, path );
		browse_target->picked = true;

	}

	browse_target = nullptr;
	pending = base::max ( pending, 3 );

}

bool shell::app::chip ( uint64_t id, math::rect area, const wchar_t* label, bool picked, bool enabled ) {

	plugin::widget& item = state ( id );

	area = math::rect ( math::round ( area.x ), math::round ( area.y ), math::round ( area.w ), math::round ( area.h ) );

	bool clicked = interact ( id, area, item ) && enabled;
	float label_w = canvas.measure ( label, render::font::SMALL );

	canvas.fill ( area, theme::radius, picked ? ink ( plugin::tone::ACCENT_SOFT ) : ( item.hover > 0.5f && enabled ? ink ( plugin::tone::HOVER ) : render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) ) );
	canvas.text ( label, render::font::SMALL, math::vec2 ( area.x + math::floor ( ( area.w - label_w ) * 0.5f + 0.5f ), area.center ( ).y ), picked ? ink ( plugin::tone::INK ) : ( enabled ? ink ( plugin::tone::INK_SOFT ) : ink ( plugin::tone::INK_FAINT ) ) );

	if ( item.hover > 0.5f && enabled )
		wanted_cursor = plugin::pointer::HAND;

	return clicked;

}

float shell::app::chip_width ( const wchar_t* label ) {

	return math::ceil ( canvas.measure ( label, render::font::SMALL ) ) + 16.0f;

}

int32_t shell::app::list ( const char* name, math::rect area, plugin::scroller& scroll, int32_t total, int32_t& first, float& shift, bool& doubled ) {

	uint64_t id = make_id ( name );
	plugin::widget& surface = state ( id );
	float visible = area.h / list_row;
	float pixels = base::max ( list_row * dpi, 0.001f );

	scroll_region ( id, area );
	scroll.target -= take_wheel ( id ) * 3.0f;
	scroll.limit = base::max ( static_cast < float > ( total ) - visible + 1.0f, 0.0f );
	scroll.target = base::clamp ( scroll.target, 0.0f, scroll.limit );
	scroll.offset = scroll.target;
	scroll.shown = math::round ( scroll.offset * pixels ) / pixels;

	float offset = base::max ( scroll.shown, 0.0f );

	first = static_cast < int32_t > ( offset );
	shift = ( offset - static_cast < float > ( first ) ) * list_row;
	doubled = false;
	interact ( id, area, surface );

	if ( active_id == id && press_event ) {

		int32_t row = first + static_cast < int32_t > ( ( mouse.y - area.y + shift ) / list_row );

		if ( row >= 0 && row < total ) {

			doubled = double_event;

			return row;

		}

	}

	return -1;

}

void shell::app::scrollbar ( uint64_t id, math::rect track, plugin::scroller& item, float content, float page ) {

	if ( content <= page + 0.5f || track.h < 20.0f )
		return;

	plugin::widget& bar = state ( id );
	float ratio = base::clamp ( page / content, 0.04f, 1.0f );
	float thumb_h = base::max ( track.h * ratio, 24.0f );
	float limit = base::max ( content - page, 1.0f );
	float travel = track.h - thumb_h;
	float thumb_y = track.y + travel * base::clamp ( item.offset / limit, 0.0f, 1.0f );

	interact ( id, math::rect ( track.right ( ) - 12.0f, track.y, 12.0f, track.h ), bar );

	bool dragging = active_id == id && mouse_down;

	if ( dragging ) {

		if ( press_event )
			bar.value = mouse.y - thumb_y;

		item.target = base::clamp ( ( mouse.y - bar.value - track.y ) / base::max ( travel, 1.0f ), 0.0f, 1.0f ) * limit;
		item.offset = item.target;

	} else if ( clicked_id == id && !( mouse.y >= thumb_y && mouse.y < thumb_y + thumb_h ) )
		item.target += mouse.y < thumb_y ? -page : page;

	bool lit = bar.hover > 0.5f || dragging;

	canvas.fill ( math::rect ( track.right ( ) - 7.0f, thumb_y + 2.0f, 5.0f, thumb_h - 4.0f ), 2.0f, ink ( plugin::tone::INK_FAINT ).fade ( lit ? 0.8f : 0.4f ) );

}

bool shell::app::splitter ( uint64_t id, math::rect area, bool vertical ) {

	plugin::widget& item = state ( id );

	interact ( id, area, item );

	bool dragging = active_id == id && mouse_down;

	if ( item.hover > 0.5f || dragging )
		wanted_cursor = vertical ? plugin::pointer::SIZE_WE : plugin::pointer::SIZE_NS;

	float glow = base::max ( item.hover, dragging ? 1.0f : 0.0f );

	if ( glow > 0.01f ) {

		math::rect line = vertical ? math::rect ( area.center ( ).x - 1.0f, area.y, 2.0f, area.h ) : math::rect ( area.x, area.center ( ).y - 1.0f, area.w, 2.0f );

		canvas.fill ( line, 0.0f, ink ( plugin::tone::SELECT_LINE ).fade ( glow * 0.8f ) );

	}

	return dragging;

}

void shell::app::draw_tip ( ) {

	if ( !tip_id || !tip_text || tip_time < tip_delay )
		return;

	float text_w = canvas.measure ( tip_text, render::font::SMALL );
	bool wrapped = text_w > tip_wrap_width;
	float inner_w = wrapped ? tip_wrap_width : text_w;
	float text_h = wrapped ? canvas.paragraph ( tip_text, render::font::SMALL, math::vec2 ( 0.0f, 0.0f ), inner_w, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ) ) : 0.0f;
	float bw = math::ceil ( inner_w ) + 14.0f;
	float bh = wrapped ? math::ceil ( text_h ) + 10.0f : 20.0f;
	float x = math::round ( base::clamp ( tip_anchor.center ( ).x - bw * 0.5f, 6.0f, w - bw - 6.0f ) );
	float y = math::round ( tip_anchor.bottom ( ) + 4.0f );

	if ( tip_anchor.w >= tip_side_width && tip_anchor.right ( ) + bw + 10.0f < w ) {

		x = math::round ( tip_anchor.right ( ) + 8.0f );
		y = math::round ( base::min ( tip_anchor.y, h - bh - 4.0f ) );

	} else if ( y + bh > h - 4.0f )
		y = math::round ( tip_anchor.y - bh - 4.0f );

	canvas.outline ( math::rect ( x, y, bw, bh ), theme::radius, ink ( plugin::tone::RAISED ), 1.0f, ink ( plugin::tone::LINE_STRONG ) );

	if ( wrapped )
		canvas.paragraph ( tip_text, render::font::SMALL, math::vec2 ( x + 7.0f, y + 5.0f ), inner_w, ink ( plugin::tone::INK ) );
	else
		canvas.text ( tip_text, render::font::SMALL, math::vec2 ( x + 7.0f, y + bh * 0.5f ), ink ( plugin::tone::INK ) );

}