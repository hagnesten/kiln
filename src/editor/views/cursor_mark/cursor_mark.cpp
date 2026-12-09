#include "editor/views/cursor_mark/cursor_mark.h"
#include "base/math/math.h"

void models::editor::draw_cursor_mark ( math::rect view ) {

	if ( !model_cursor_shown )
		return;

	plugin::painter& c = paint ( );
	float point [ 3 ] = { model_cursor_point [ 0 ], model_cursor_point [ 2 ], -model_cursor_point [ 1 ] };
	math::vec2 at;

	if ( !stage::project_point ( model_frame, view, point, at ) || !view.contains ( at ) )
		return;

	float sweep = 6.2831853f / static_cast < float > ( cursor_mark_dashes );

	c.push_clip ( view );

	for ( int32_t d = 0; d < cursor_mark_dashes; d++ )
		c.ring ( at, cursor_mark_radius, 2.0f, sweep * static_cast < float > ( d ), sweep, d % 2 ? render::color ( 1.0f, 1.0f, 1.0f, 0.95f ) : render::color ( 0.86f, 0.22f, 0.2f, 0.95f ) );

	c.line ( math::vec2 ( at.x - cursor_mark_radius - 6.0f, at.y ), math::vec2 ( at.x - cursor_mark_radius + 3.0f, at.y ), 1.5f, ink ( tone::INK ) );
	c.line ( math::vec2 ( at.x + cursor_mark_radius - 3.0f, at.y ), math::vec2 ( at.x + cursor_mark_radius + 6.0f, at.y ), 1.5f, ink ( tone::INK ) );
	c.line ( math::vec2 ( at.x, at.y - cursor_mark_radius - 6.0f ), math::vec2 ( at.x, at.y - cursor_mark_radius + 3.0f ), 1.5f, ink ( tone::INK ) );
	c.line ( math::vec2 ( at.x, at.y + cursor_mark_radius - 3.0f ), math::vec2 ( at.x, at.y + cursor_mark_radius + 6.0f ), 1.5f, ink ( tone::INK ) );
	c.pop_clip ( );

}