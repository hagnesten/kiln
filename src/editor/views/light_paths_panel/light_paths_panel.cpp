#include "editor/views/light_paths_panel/light_paths_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_light_link_panel ( math::rect area, float y, int32_t light ) {

	const scene_light& item = model_lights [ static_cast < size_t > ( light ) ];
	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;

	if ( model_light_link_for != light ) {

		set_field_text ( model_light_link_field, item.linked.get ( ) ? item.linked.get ( ) : L"" );
		model_light_link_for = light;

	}

	c.text ( L"LIGHT LINKING", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"Choose which objects this light reaches: only the listed ones, or everything except them. Separate names with commas; model is the open model and floor the studio floor.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	const wchar_t* chips [ 3 ] = { L"everything", L"only", L"except" };
	bool lit [ 3 ] = { item.linked.empty ( ), !item.linked.empty ( ) && !item.exclude, !item.linked.empty ( ) && item.exclude };
	float x = left;

	for ( int32_t k = 0; k < 3; k++ ) {

		float chip_w = math::ceil ( chip_width ( chips [ k ] ) );
		uint64_t id = make_id ( "model_light_link_chip", k );
		math::rect box ( x, y, chip_w, light_paths_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, chips [ k ], lit [ k ], true ) ) {

			if ( k == 0 )
				model_light_link ( L"clear", item.name.get ( ), nullptr, note );
			else if ( model_light_link_field.length )
				model_light_link ( k == 1 ? L"only" : L"except", item.name.get ( ), model_light_link_field.text, note );
			else
				note.add ( L"Type the object names first." );

		}

		x += chip_w + 4.0f;

	}

	y += light_paths_chip + 6.0f;

	if ( text_field ( make_id ( "model_light_link_field" ), model_light_link_field, math::rect ( left, y, right - left, light_link_field ), L"object names, model, floor", icons::LINK, render::font::SMALL ) && model_light_link_field.length )
		model_light_link ( item.exclude ? L"except" : L"only", item.name.get ( ), model_light_link_field.text, note );

	y += light_link_field + 10.0f;

	if ( note.size ( ) ) {

		model_light_link_for = -1;
		model_save_note = base::text ( note.text ( ) );

	}

	return y;

}

float models::editor::draw_holdout_panel ( math::rect area, float y, int32_t object ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;

	c.text ( L"IN RENDERS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"A holdout cuts a see-through hole where the object is. A shadow catcher shows only the shadows falling on it, for putting renders over photos.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	const wchar_t* chips [ 3 ] = { L"normal", L"holdout", L"shadow catcher" };
	const wchar_t* ops [ 3 ] = { L"normal", L"holdout", L"catcher" };
	bool lit [ 3 ] = { !item.holdout && !item.catcher, item.holdout, item.catcher };
	float x = left;

	for ( int32_t k = 0; k < 3; k++ ) {

		float chip_w = math::ceil ( chip_width ( chips [ k ] ) );
		uint64_t id = make_id ( "model_holdout_chip", k );
		math::rect box ( x, y, chip_w, light_paths_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, chips [ k ], lit [ k ], true ) )
			model_holdout ( ops [ k ], item.name.get ( ), note );

		x += chip_w + 4.0f;

	}

	y += light_paths_chip + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}