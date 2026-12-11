#include "editor/views/dynamic_paint_panel/dynamic_paint_panel.h"
#include "base/writer/writer.h"

float models::editor::draw_dynamic_paint_panel ( math::rect area, float y, int32_t object ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;

	c.text ( L"DYNAMIC PAINT", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"Use this object as a brush: step through the scene's frames and color the model's vertices wherever the object passes within the radius.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	c.text ( L"color r g b", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );

	bool entered = text_field ( make_id ( "model_dynamic_paint_color" ), model_dynamic_paint_field, math::rect ( left, y + 12.0f, dynamic_paint_field_width, 24.0f ), L"0.85 0.1 0.08", icons::COLOR, render::font::SMALL );
	uint64_t go_id = make_id ( "model_dynamic_paint_go" );
	math::rect go ( left + dynamic_paint_field_width + 6.0f, y + 12.0f, right - left - dynamic_paint_field_width - 6.0f, 24.0f );

	if ( button ( go_id, go, L"Paint along its path", icons::PENCIL, false ) || entered )
		model_dynamic_paint ( model_objects [ static_cast < size_t > ( object ) ].name.get ( ), model_dynamic_paint_field.length ? model_dynamic_paint_field.text : nullptr, 0.0, 0.0, -1, -1, note );

	tip ( go_id, L"Bake a paint trail into the model's vertex colors over the scene's frame range", go );
	y += 46.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}