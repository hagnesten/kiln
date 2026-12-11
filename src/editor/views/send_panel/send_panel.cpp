#include "editor/views/send_panel/send_panel.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_send_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float x = left;
	int32_t target = base::clamp ( model_send_target, 0, game_target_count - 1 );
	bool source2 = game_targets [ target ].format == send_format::SOURCE2;

	y = section ( left, right, y, L"SEND TO A GAME", nullptr );

	float chip_w = math::floor ( ( right - left - static_cast < float > ( send_chip_columns - 1 ) * 4.0f ) / static_cast < float > ( send_chip_columns ) );
	int32_t chip_rows = ( game_target_count + send_chip_columns - 1 ) / send_chip_columns;

	for ( int32_t k = 0; k < game_target_count; k++ ) {

		uint64_t id = make_id ( "model_send_target", k );
		math::rect box ( x + static_cast < float > ( k % send_chip_columns ) * ( chip_w + 4.0f ), y + static_cast < float > ( k / send_chip_columns ) * ( send_chip_height + 4.0f ), chip_w, send_chip_height );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, game_targets [ k ].name, target == k, true ) )
			model_send_target = k;

		tip ( id, game_targets [ k ].title, box );

	}

	y += static_cast < float > ( chip_rows ) * ( send_chip_height + 4.0f ) + 4.0f;
	y += c.paragraph ( game_targets [ target ].explain, render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	float addon_w = source2 ? 96.0f : 0.0f;
	float folder_w = right - left - ( source2 ? addon_w + 6.0f : 0.0f );

	c.text ( source2 || game_targets [ target ].format == send_format::SOURCE1 ? L"install folder" : L"project folder", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );

	if ( source2 )
		c.text ( L"addon", render::font::TINY, math::vec2 ( left + folder_w + 6.0f, y + 6.0f ), ink ( tone::INK_SOFT ) );

	model_send_fields [ 0 ].browse = plugin::browse_folder;
	text_field ( make_id ( "model_send_folder" ), model_send_fields [ 0 ], math::rect ( left, y + 12.0f, folder_w, 24.0f ), source2 ? L"from the open archive" : L"folder of the project", icons::FOLDER, render::font::SMALL );

	if ( source2 )
		text_field ( make_id ( "model_send_addon" ), model_send_fields [ 1 ], math::rect ( left + folder_w + 6.0f, y + 12.0f, addon_w, 24.0f ), L"kiln", 0, render::font::SMALL );

	y += 44.0f;

	uint64_t send_id = make_id ( "model_send_go" );
	math::rect go ( left, y, right - left, 26.0f );

	if ( button ( send_id, go, base::writer ( ).add ( L"Send to " ).add ( game_targets [ target ].title ).text ( ), icons::EXPORT, true ) ) {

		base::long_writer note;

		model_send_to_game ( game_targets [ target ].name, model_send_fields [ 0 ].length ? model_send_fields [ 0 ].text : nullptr, model_send_fields [ 1 ].length ? model_send_fields [ 1 ].text : nullptr, note );
		model_save_note = base::text ( note.text ( ) );

	}

	tip ( send_id, L"Write the model where the game or engine picks it up, in its format, units and folders, in one step", go );

	return y + 36.0f;

}