#include "editor/views/render_strip/render_strip.h"
#include "base/writer/writer.h"

float models::editor::draw_render_queue ( math::rect area, float y ) {

	if ( !model_render_now.active && model_render_entries.empty ( ) )
		return y;

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	const render_task& task = model_render_now;
	base::writer status;
	base::writer note;
	int32_t height = base::max ( task.request.height, 1 );
	int32_t rows = base::min ( static_cast < int32_t > ( task.rows ), height );
	float share = task.active ? ( static_cast < float > ( task.frame ) + static_cast < float > ( rows ) / static_cast < float > ( height ) ) / static_cast < float > ( base::max ( task.request.frames, 1 ) ) : 0.0f;

	c.text ( L"RENDERING", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );

	if ( task.active )
		status.add ( L"Frame " ).number ( task.frame + 1 ).add ( L" of " ).number ( task.request.frames ).add ( L", " ).number ( static_cast < int32_t > ( share * 100.0f ) ).add ( L"%" );
	else
		status.add ( L"Starting" );

	if ( !model_render_entries.empty ( ) )
		status.add ( L", " ).number ( model_render_entries.count ( ) ).add ( L" waiting" );

	c.text ( status.text ( ), render::font::SMALL, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;

	const wchar_t* file = task.path.get ( ) ? task.path.get ( ) : L"";

	for ( const wchar_t* at = file; *at; at++ )
		if ( ( *at == L'\\' || *at == L'/' ) && at [ 1 ] )
			file = at + 1;

	if ( task.active )
		c.text ( file, render::font::SMALL, math::vec2 ( left, y + 8.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left - 84.0f );

	uint64_t cancel_id = make_id ( "model_render_cancel" );

	if ( button ( cancel_id, math::rect ( right - 78.0f, y, 78.0f, 24.0f ), L"Cancel", icons::CLOSE, false ) )
		model_render_queue ( L"clear", nullptr, task.request, -1, note );

	tip ( cancel_id, L"Stop the running render and drop the waiting ones", math::rect ( right - 78.0f, y, 78.0f, 24.0f ) );
	y += 30.0f;
	c.fill ( math::rect ( left, y, right - left, render_strip_bar ), 3.0f, ink ( tone::SUNKEN ) );
	c.fill ( math::rect ( left, y, ( right - left ) * base::clamp ( share, 0.0f, 1.0f ), render_strip_bar ), 3.0f, ink ( tone::ACCENT ) );
	y += render_strip_bar + 12.0f;
	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y + 8.0f;

}