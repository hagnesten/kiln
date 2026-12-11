#include "editor/views/pencil_mod_panel/pencil_mod_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_pencil_mod_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;

	c.text ( L"PENCIL MODIFIERS AND EFFECTS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"They change how the strokes look without touching the drawing, top to bottom, on every layer or one. Effects add a shadow, glow or outline behind the lines.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	float x = left;

	for ( int32_t k = 0; k < assets::pencil_mod_count; k++ ) {

		const assets::pencil_mod_info& info = assets::pencil_mod_infos [ k ];
		float chip_w = math::ceil ( chip_width ( info.name ) );
		uint64_t id = make_id ( "model_pencil_mod_add", k );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += pencil_mod_chip + 4.0f;

		}

		math::rect box ( x, y, chip_w, pencil_mod_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( info.effect ? tone::ACCENT_SOFT : tone::LINE ) );

		if ( gauge_chip ( id, box, info.name, false, true ) )
			model_pencil_modifier ( L"add", info.name, nullptr, nullptr, -1, note );

		tip ( id, info.about, box );
		x += chip_w + 4.0f;

	}

	y += pencil_mod_chip + 10.0f;

	for ( int32_t i = 0; i < model_pencil_mods.count ( ); i++ ) {

		const assets::pencil_mod& mod = model_pencil_mods [ static_cast < size_t > ( i ) ];
		const assets::pencil_mod_info& info = assets::pencil_mod_infos [ static_cast < int32_t > ( mod.kind ) ];
		math::rect row ( left, y, right - left, pencil_mod_row );
		uint64_t row_id = make_id ( "model_pencil_mod_row", i );
		plugin::widget& state_of = state ( row_id );
		bool picked = i == model_pencil_mod_pick;
		base::writer label;

		if ( interact ( row_id, math::rect ( row.x + 24.0f, row.y, row.w - 96.0f, row.h ), state_of ) )
			model_pencil_mod_pick = i;

		if ( picked )
			c.fill ( row, metric::radius, ink ( tone::SELECT ) );
		else if ( state_of.hover > 0.5f )
			c.fill ( row, metric::radius, ink ( tone::HOVER ) );

		if ( icon_button ( make_id ( "model_pencil_mod_on", i ), math::vec2 ( row.x + 12.0f, row.y + row.h * 0.5f ), 22.0f, mod.enabled ? icons::CHECK : icons::CANCEL, 10.0f, mod.enabled ? L"On: click to turn this modifier off" : L"Off: click to turn this modifier on" ) )
			model_pencil_modifier ( L"toggle", nullptr, nullptr, nullptr, i, note );

		label.add ( info.name ).add ( L"  " ).add ( mod.layer.empty ( ) ? L"every layer" : mod.layer.get ( ) );
		c.text ( label.text ( ), render::font::SMALL, math::vec2 ( row.x + 28.0f, row.y + row.h * 0.5f ), mod.enabled ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, row.w - 110.0f );

		if ( icon_button ( make_id ( "model_pencil_mod_up", i ), math::vec2 ( row.right ( ) - 60.0f, row.y + row.h * 0.5f ), 22.0f, icons::CHEVRON_UP, 10.0f, L"Apply this modifier earlier" ) )
			model_pencil_modifier ( L"up", nullptr, nullptr, nullptr, i, note );

		if ( icon_button ( make_id ( "model_pencil_mod_down", i ), math::vec2 ( row.right ( ) - 36.0f, row.y + row.h * 0.5f ), 22.0f, icons::CHEVRON_DOWN, 10.0f, L"Apply this modifier later" ) )
			model_pencil_modifier ( L"down", nullptr, nullptr, nullptr, i, note );

		if ( icon_button ( make_id ( "model_pencil_mod_remove", i ), math::vec2 ( row.right ( ) - 12.0f, row.y + row.h * 0.5f ), 22.0f, icons::CLOSE, 10.0f, L"Remove this modifier" ) )
			model_pencil_modifier ( L"remove", nullptr, nullptr, nullptr, i, note );

		y += pencil_mod_row + 2.0f;

	}

	if ( model_pencil_mod_pick >= 0 && model_pencil_mod_pick < model_pencil_mods.count ( ) ) {

		const assets::pencil_mod& mod = model_pencil_mods [ static_cast < size_t > ( model_pencil_mod_pick ) ];
		const assets::pencil_mod_info& info = assets::pencil_mod_infos [ static_cast < int32_t > ( mod.kind ) ];
		base::writer caption;
		base::writer current;

		for ( int32_t v = 0; v < assets::pencil_mod_values; v++ )
			if ( info.values [ v ] [ 0 ] ) {

				caption.add ( caption.size ( ) ? L" " : L"" ).add ( info.values [ v ] );
				current.add ( current.size ( ) ? L" " : L"" ).fixed ( mod.values [ v ], 2 );

			}

		if ( model_pencil_mod_field_for != model_pencil_mod_pick ) {

			set_field_text ( model_pencil_mod_field, current.text ( ) );
			model_pencil_mod_field_for = model_pencil_mod_pick;

		}

		y += 4.0f;
		c.text ( caption.text ( ), render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );

		if ( text_field ( make_id ( "model_pencil_mod_values" ), model_pencil_mod_field, math::rect ( left, y + 12.0f, right - left, 24.0f ), current.text ( ), 0, render::font::SMALL ) && model_pencil_mod_field.length )
			model_pencil_modifier ( L"set", nullptr, nullptr, model_pencil_mod_field.text, model_pencil_mod_pick, note );

		y += 42.0f;
		y += c.paragraph ( info.about, render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) ) + 8.0f;

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}