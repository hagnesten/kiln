#include "editor/views/retopo_panel/retopo_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_retopo_panel ( math::rect area, float y, int32_t object ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	bool drawn = item.path.size ( ) && base::same_text ( item.path.get ( ), L"retopology" );

	if ( item.triangles.count ( ) < 3 && !drawn )
		return y;

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	bool mine = model_retopo_on && ( drawn || ( model_retopo_target.size ( ) && base::same_text ( model_retopo_target.get ( ), item.name.get ( ) ) ) );
	const wchar_t* target = drawn && model_retopo_target.size ( ) ? model_retopo_target.get ( ) : item.name.get ( );
	base::writer note;
	base::writer drawn_name;

	if ( drawn )
		drawn_name.add ( item.name.get ( ) );
	else
		drawn_name.add ( item.name.get ( ) ).add ( L"_retopo" );

	c.text ( L"RETOPOLOGY", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( drawn ? L"This mesh was drawn on another object's surface. Relax evens out its inner corners and Snap pulls every corner back onto the surface." : L"Draw clean faces on this object's surface: click four points for a quad, Shift+click the third for a triangle, Ctrl+click to start a new strip. The new mesh is a separate object.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	const wchar_t* labels [ 3 ] = { mine ? L"Stop" : L"Draw", L"Relax", L"Snap" };
	const uint32_t glyphs [ 3 ] = { icons::PENCIL, icons::REFRESH, icons::BRANCH };
	const wchar_t* tips [ 3 ] = { L"Click on the surface in the viewport to add faces", L"Even out the drawn mesh while keeping it on the surface", L"Pull every drawn corner onto the surface" };

	for ( int32_t k = 0; k < 3; k++ ) {

		uint64_t id = make_id ( "model_retopo_tool", k );
		math::rect box ( left + static_cast < float > ( k ) * ( third + 6.0f ), y, third, retopo_button_height );

		if ( button ( id, box, labels [ k ], glyphs [ k ], k == 0 && mine ) ) {

			if ( k == 0 )
				model_retopo ( mine ? L"off" : L"draw", target, drawn_name.text ( ), nullptr, 0.0, note );
			else
				model_retopo ( k == 1 ? L"relax" : L"snap", target, drawn_name.text ( ), nullptr, 0.0, note );

		}

		tip ( id, tips [ k ], box );

	}

	y += retopo_button_height + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}