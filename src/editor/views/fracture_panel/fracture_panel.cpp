#include "editor/views/fracture_panel/fracture_panel.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

float models::editor::draw_fracture_panel ( math::rect area, float y, int32_t object ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;

	c.text ( L"FRACTURE", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"Break the object into closed Voronoi pieces that become rigid bodies; the original is hidden. Bake the simulation to watch them fall.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	c.text ( L"pieces", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );

	bool entered = text_field ( make_id ( "model_fracture_pieces" ), model_fracture_field, math::rect ( left, y + 12.0f, fracture_field_width, 24.0f ), L"12", 0, render::font::SMALL );
	uint64_t break_id = make_id ( "model_fracture_go" );
	math::rect go ( left + fracture_field_width + 6.0f, y + 12.0f, right - left - fracture_field_width - 6.0f, 24.0f );

	if ( button ( break_id, go, L"Break into pieces", icons::TILES, false ) || entered ) {

		double pieces = fracture_default_pieces;

		if ( model_fracture_field.length )
			base::parse_real ( model_fracture_field.text, pieces );

		model_fracture ( model_objects [ static_cast < size_t > ( object ) ].name.get ( ), static_cast < int32_t > ( pieces ), 1, 0.02, true, note );

	}

	tip ( break_id, L"Split along Voronoi cells around random points inside the object, capping every cut so each piece is solid", go );
	y += 46.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}