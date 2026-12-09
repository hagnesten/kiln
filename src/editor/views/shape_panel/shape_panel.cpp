#include "editor/views/shape_panel/shape_panel.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_shape_panel ( math::rect area, float y, int32_t object ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	base::writer note;
	base::text name ( item.name.get ( ) );

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( L"SHAPE KEYS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( base::writer ( ).number ( item.shapes.count ( ) ).add ( item.shapes.count ( ) == 1 ? L" shape" : L" shapes" ).text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;

	if ( item.shapes.empty ( ) )
		y += c.paragraph ( L"A shape key is another form of this mesh that blends in by a weight from 0 to 1, keyed over time. Name one and pick how it changes the mesh.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	const wchar_t* weights [ 3 ] = { L"0", L"0.5", L"1" };
	float chip_room = 0.0f;

	for ( const wchar_t* label : weights )
		chip_room += math::ceil ( chip_width ( label ) ) + 4.0f;

	chip_room += math::ceil ( chip_width ( L"Key" ) );

	for ( int32_t s = 0; s < item.shapes.count ( ); s++ ) {

		scene_shape& shape = item.shapes [ static_cast < size_t > ( s ) ];
		base::text shape_name ( shape.name.get ( ) );
		float x = right - chip_room;

		c.text ( shape_name.get ( ), render::font::SMALL, math::vec2 ( left, y + shape_row_height * 0.5f ), ink ( tone::INK ), render::align::LEFT, x - left - 52.0f );
		c.text ( base::writer ( ).fixed ( shape.weight, 2 ).text ( ), render::font::SMALL, math::vec2 ( x - 8.0f, y + shape_row_height * 0.5f ), ink ( tone::INK_SOFT ), render::align::RIGHT );

		for ( int32_t w = 0; w < 3; w++ ) {

			float chip_w = math::ceil ( chip_width ( weights [ w ] ) );
			uint64_t id = make_id ( "model_shape_weight", s * 4 + w );
			math::rect box ( x, y + 2.0f, chip_w, shape_row_height - 4.0f );

			c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

			if ( gauge_chip ( id, box, weights [ w ], math::abs ( shape.weight - 0.5f * static_cast < float > ( w ) ) < 1e-3f, true ) ) {

				shape.weight = 0.5f * static_cast < float > ( w );
				model_scene_revision++;
				note.add ( L"Shape " ).add ( shape_name.get ( ) ).add ( L" weight " ).fixed ( shape.weight, 2 );

			}

			tip ( id, base::writer ( ).add ( L"Blend " ).add ( shape_name.get ( ) ).add ( L" in by " ).add ( weights [ w ] ).text ( ), box );
			x += chip_w + 4.0f;

		}

		uint64_t key_id = make_id ( "model_shape_key", s );
		math::rect key_box ( x, y + 2.0f, math::ceil ( chip_width ( L"Key" ) ), shape_row_height - 4.0f );

		c.outline ( key_box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( key_id, key_box, L"Key", false, true ) ) {

			base::writer property;
			base::writer values;

			property.add ( L"shape:" ).add ( shape_name.get ( ) );
			values.fixed ( model_scene_time, 2 ).add ( L" " ).fixed ( shape.weight, 3 );
			model_scene_animate ( L"key", name.get ( ), property.text ( ), values.text ( ), -1.0, note );

		}

		tip ( key_id, L"Key this weight at the current frame, so the shape blends over time", key_box );
		y += shape_row_height;

	}

	y += 4.0f;

	float field_w = math::floor ( ( right - left ) * 0.38f );

	text_field ( make_id ( "model_shape_name" ), model_shape_name_field, math::rect ( left, y, field_w, 24.0f ), L"Shape name", icons::TAG, render::font::SMALL );

	const wchar_t* kinds [ 3 ] = { L"Inflate", L"Squash", L"Twist" };
	const wchar_t* recipes [ 3 ] = { L"inflate 1", L"squash 0.5", L"twist 45" };
	const wchar_t* kind_tips [ 3 ] = { L"Add a shape that swells the mesh outward along its normals", L"Add a shape that squashes the mesh to half its height", L"Add a shape that twists the mesh 45 degrees around its upright axis" };
	float x = left + field_w + 6.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		float chip_w = math::ceil ( chip_width ( kinds [ k ] ) );
		uint64_t id = make_id ( "model_shape_add", k );
		math::rect box ( x, y + 1.0f, chip_w, 22.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, kinds [ k ], false, true ) ) {

			base::writer shape_name;

			if ( model_shape_name_field.length )
				shape_name.add ( model_shape_name_field.text );
			else
				shape_name.add ( recipes [ k ] );

			wchar_t cut [ 32 ] = { };
			const wchar_t* from = shape_name.text ( );

			for ( int32_t n = 0; n < 31 && from [ n ] && from [ n ] != L' '; n++ )
				cut [ n ] = from [ n ];

			model_scene_animate ( L"shape_add", name.get ( ), cut, recipes [ k ], -1.0, note );
			set_field_text ( model_shape_name_field, L"" );

		}

		tip ( id, kind_tips [ k ], box );
		x += chip_w + 4.0f;

	}

	y += 34.0f;
	c.text ( L"ACTIONS AND STRIPS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( base::writer ( ).number ( model_strips.count ( ) ).add ( model_strips.count ( ) == 1 ? L" strip" : L" strips" ).text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;
	y += c.paragraph ( L"Gather this object's keys into a named action, then place the action as strips on the timeline to repeat, retime or layer it.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;
	text_field ( make_id ( "model_action_name" ), model_action_field, math::rect ( left, y, right - left, 24.0f ), L"Action name, like walk", icons::TAG, render::font::SMALL );
	y += 30.0f;

	float half = math::floor ( ( right - left - 6.0f ) * 0.5f );
	math::rect gather ( left, y, half, 26.0f );
	math::rect place ( left + half + 6.0f, y, half, 26.0f );

	if ( button ( make_id ( "model_action_gather" ), gather, L"Keys into action", icons::LAYERS, false ) && model_action_field.length )
		model_scene_animate ( L"action", name.get ( ), nullptr, model_action_field.text, -1.0, note );

	tip ( make_id ( "model_action_gather" ), L"Move every key of this object into the named action", gather );

	if ( button ( make_id ( "model_action_strip" ), place, L"Strip at this frame", icons::ADD, false ) && model_action_field.length ) {

		base::writer values;

		values.add ( model_action_field.text ).add ( L" " ).fixed ( model_scene_time, 1 );
		model_scene_animate ( L"strip", nullptr, nullptr, values.text ( ), -1.0, note );

	}

	tip ( make_id ( "model_action_strip" ), L"Play the named action as a strip starting at the current frame; strips show in the timeline as NLA rows", place );
	y += 32.0f;

	int32_t remove_at = -1;

	for ( int32_t s = 0; s < model_strips.count ( ); s++ ) {

		const scene_strip& strip = model_strips [ static_cast < size_t > ( s ) ];

		c.text ( base::writer ( ).add ( strip.action.get ( ) ).add ( L"  from " ).fixed ( strip.start, 0 ).add ( L", x" ).number ( strip.repeat ).add ( strip.add ? L", added" : L"" ).text ( ), render::font::SMALL, math::vec2 ( left, y + shape_row_height * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 28.0f );

		if ( icon_button ( make_id ( "model_strip_remove", s ), math::vec2 ( right - 10.0f, y + shape_row_height * 0.5f ), 20.0f, icons::REMOVE, 10.0f, L"Remove this strip" ) )
			remove_at = s;

		y += shape_row_height;

	}

	if ( remove_at >= 0 )
		model_scene_animate ( L"unstrip", nullptr, nullptr, nullptr, static_cast < double > ( remove_at ), note );

	y += 8.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}