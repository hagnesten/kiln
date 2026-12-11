#include "editor/views/section/section.h"

float models::editor::section ( float left, float right, float y, const wchar_t* title, const wchar_t* status ) {

	plugin::painter& c = paint ( );

	c.fill ( math::rect ( left, math::round ( y ), right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y = math::round ( y ) + section_lead;

	float status_w = status && *status ? math::ceil ( c.measure ( status, render::font::TINY ) ) + 8.0f : 0.0f;

	c.text ( title, render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left - status_w );

	if ( status && *status )
		c.text ( status, render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

	return y + section_caption;

}