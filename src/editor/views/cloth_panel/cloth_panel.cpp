#include "editor/views/cloth_panel/cloth_panel.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_cloth_panel ( math::rect area, float y, int32_t object ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];

	if ( item.sim.kind != assets::sim_kind::CLOTH )
		return y;

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float half = math::floor ( ( right - left - 6.0f ) / 2.0f );
	base::writer note;

	c.text ( L"PINS AND SEWING", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( base::writer ( ).number ( item.sim.pins.count ( ) / 4 ).add ( L" pins" ).text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;
	y += c.paragraph ( L"Pins hold every vertex inside a sphere still; put the 3D cursor where the cloth should hang from. Sewing (the last value above) pulls open borders that lie closer than that distance to another border together.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	uint64_t pin_id = make_id ( "model_cloth_pin" );
	uint64_t clear_id = make_id ( "model_cloth_clear" );
	math::rect pin_box ( left, y, half, cloth_button_height );
	math::rect clear_box ( left + half + 6.0f, y, half, cloth_button_height );

	if ( button ( pin_id, pin_box, L"Pin at cursor", icons::MAP_PIN, false ) )
		model_cloth ( L"pin", item.name.get ( ), nullptr, 0.0, 0.0, note );

	tip ( pin_id, L"Hold the cloth still inside a sphere around the 3D cursor", pin_box );

	if ( button ( clear_id, clear_box, L"Clear pins", icons::REMOVE, false ) )
		model_cloth ( L"clear", item.name.get ( ), nullptr, 0.0, 0.0, note );

	tip ( clear_id, L"Let every pinned vertex move again", clear_box );
	y += cloth_button_height + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}