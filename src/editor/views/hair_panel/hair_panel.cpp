#include "editor/views/hair_panel/hair_panel.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_hair_panel ( math::rect area, float y, int32_t object ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];

	if ( item.sim.kind != assets::sim_kind::HAIR )
		return y;

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	bool mine = model_groom_on && model_groom_object == object;
	base::writer note;

	c.text ( L"GROOMING", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"Comb drags the strands under the ring the way you drag; Cut shortens every strand the ring touches. Alt+drag still orbits. Reset grows the hair back.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	const wchar_t* labels [ 3 ] = { L"Comb", L"Cut", L"Reset" };
	const uint32_t glyphs [ 3 ] = { icons::PENCIL, icons::CANCEL, icons::REFRESH };
	const wchar_t* tips [ 3 ] = { L"Brush the hair in the viewport to comb it", L"Brush the hair in the viewport to cut it shorter", L"Forget every comb and cut" };

	for ( int32_t k = 0; k < 3; k++ ) {

		uint64_t id = make_id ( "model_hair_tool", k );
		math::rect box ( left + static_cast < float > ( k ) * ( third + 6.0f ), y, third, hair_button_height );
		bool lit = mine && ( ( k == 0 && !model_groom_cut ) || ( k == 1 && model_groom_cut ) );

		if ( button ( id, box, labels [ k ], glyphs [ k ], lit ) ) {

			if ( k == 2 )
				model_hair ( L"reset", item.name.get ( ), nullptr, nullptr, 0.0, 0.0, note );
			else if ( lit )
				model_hair ( L"off", item.name.get ( ), nullptr, nullptr, 0.0, 0.0, note );
			else
				model_hair ( k == 0 ? L"comb_brush" : L"cut_brush", item.name.get ( ), nullptr, nullptr, 0.0, 0.0, note );

		}

		tip ( id, tips [ k ], box );

	}

	y += hair_button_height + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}