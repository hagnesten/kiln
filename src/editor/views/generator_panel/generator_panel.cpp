#include "editor/views/generator_panel/generator_panel.h"
#include "editor/views/scene_inspector/scene_inspector.h"
#include "editor/tools/generators/generators.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_generator_panel ( math::rect area, float y, int32_t object ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	base::writer note;
	int32_t current = static_cast < int32_t > ( item.generator.kind );
	bool editing = focused ( model_generator_source );

	for ( const plugin::field& value : model_generator_fields )
		editing = editing || focused ( value );

	if ( ( model_generator_for != object || model_generator_revision != model_scene_revision ) && !editing ) {

		set_field_text ( model_generator_source, item.generator.source.get ( ) ? item.generator.source.get ( ) : L"" );

		for ( int32_t k = 0; k < generator_value_count; k++ )
			set_field_text ( model_generator_fields [ k ], base::writer ( ).fixed ( item.generator.values [ k ], 2 ).text ( ) );

		model_generator_for = object;
		model_generator_revision = model_scene_revision;

	}

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( L"GENERATED FROM", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;

	float x = left;

	for ( int32_t k = 0; k < generator_kind_count; k++ ) {

		const wchar_t* label = generator_infos [ k ].name;
		float chip_w = math::ceil ( chip_width ( label ) );
		uint64_t id = make_id ( "model_generator_kind", k );
		math::rect box ( x, y, chip_w, generator_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, label, current == k, true ) && current != k )
			model_generate ( L"set", item.name.get ( ), label, nullptr, nullptr, nullptr, note );

		tip ( id, generator_infos [ k ].about, box );
		x += chip_w + 4.0f;

	}

	y += generator_chip + 8.0f;

	if ( current == 0 ) {

		if ( note.size ( ) )
			model_save_note = base::text ( note.text ( ) );

		return y;

	}

	c.paragraph ( generator_infos [ current ].about, render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) );
	y += 34.0f;
	c.text ( current == static_cast < int32_t > ( generator_kind::TEXT ) ? L"text" : L"control empties, comma separated", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );

	if ( text_field ( make_id ( "model_generator_source" ), model_generator_source, math::rect ( left, y + 12.0f, right - left, scene_field_height ), current == static_cast < int32_t > ( generator_kind::TEXT ) ? L"Type the lettering" : L"Empty for built-in points", 0, render::font::SMALL ) )
		model_generate ( L"set", item.name.get ( ), nullptr, model_generator_source.text, nullptr, nullptr, note );

	y += scene_field_height + 18.0f;

	float column = math::floor ( ( right - left - 8.0f ) * 0.5f );
	int32_t shown = 0;

	for ( int32_t k = 0; k < generator_value_count; k++ ) {

		if ( !generator_infos [ current ].fields [ k ] )
			continue;

		float fx = left + ( shown % 2 ) * ( column + 8.0f );

		c.text ( generator_infos [ current ].fields [ k ], render::font::TINY, math::vec2 ( fx, y + 6.0f ), ink ( tone::INK_SOFT ) );

		if ( text_field ( make_id ( "model_generator_value", k ), model_generator_fields [ k ], math::rect ( fx, y + 12.0f, column, scene_field_height ), L"a number", 0, render::font::SMALL ) ) {

			base::writer values;

			for ( int32_t j = 0; j < generator_value_count; j++ )
				values.add ( j ? L" " : L"" ).add ( model_generator_fields [ j ].length ? model_generator_fields [ j ].text : L"0" );

			model_generate ( L"set", item.name.get ( ), nullptr, nullptr, values.text ( ), nullptr, note );

		}

		shown++;

		if ( shown % 2 == 0 )
			y += scene_field_height + 16.0f;

	}

	if ( shown % 2 )
		y += scene_field_height + 16.0f;

	if ( button ( make_id ( "model_generator_convert" ), math::rect ( left, y, right - left, 28.0f ), L"Convert to mesh", icons::LAYERS, false ) )
		model_generate ( L"convert", item.name.get ( ), nullptr, nullptr, nullptr, nullptr, note );

	y += 38.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}