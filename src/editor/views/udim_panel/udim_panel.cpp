#include "editor/views/udim_panel/udim_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_udim_panel ( math::rect area, float y ) {

	const assets::model_part* part = udim_part ( nullptr );

	if ( !part )
		return y;

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	base::writer note;
	base::writer status;
	base::list < int32_t > tiles;
	const udim_set* tiled = udim_for ( part->material.get ( ) );

	udim_tiles_of ( part->material.get ( ), tiles );
	status.number ( tiles.count ( ) ).add ( tiles.count ( ) == 1 ? L" tile" : L" tiles" ).add ( tiled ? L", tiled" : L"" );

	if ( !model_udim_field.length && tiled && !tiled->pattern.empty ( ) )
		set_field_text ( model_udim_field, tiled->pattern.get ( ) );

	c.text ( L"UDIM TILES", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( status.text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;
	y += c.paragraph ( L"UVs past the first square land on further tiles: 1001 is the first, 1002 the one to the right, 1011 the one above it. Each tile gets its own image, painted together and saved as name.1001.png, name.1002.png and so on.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	model_udim_field.browse = plugin::browse_save;
	model_udim_field.browse_types = L"*.png;*.jpg;*.tga";
	text_field ( make_id ( "model_udim_pattern" ), model_udim_field, math::rect ( left, y, right - left, 24.0f ), L"C:\\art\\body.<UDIM>.png", icons::FOLDER, render::font::SMALL );
	y += 32.0f;

	const wchar_t* labels [ 3 ] = { L"New tiles", L"Load", L"Save" };
	const wchar_t* ops [ 3 ] = { L"new", L"load", L"save" };
	const wchar_t* tips [ 3 ] = { L"Give every tile the UVs reach its own blank image to paint on", L"Read one image per tile from the pattern", L"Write each tile to the pattern, one file per tile" };

	for ( int32_t k = 0; k < 3; k++ ) {

		uint64_t id = make_id ( "model_udim_button", k );
		math::rect box ( left + static_cast < float > ( k ) * ( third + 6.0f ), y, third, udim_button_height );

		if ( button ( id, box, labels [ k ], k == 0 ? icons::ADD : ( k == 1 ? icons::FOLDER : icons::CHECK ), false ) )
			model_udim ( ops [ k ], part->material.get ( ), model_udim_field.length ? model_udim_field.text : nullptr, 0.0, note );

		tip ( id, tips [ k ], box );

	}

	y += udim_button_height + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}