#include "editor/views/modifier_panel/modifier_panel.h"
#include "editor/views/scene_inspector/scene_inspector.h"
#include "assets/modifiers/stack/stack.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::editor::modifier_fields_fill ( int32_t object ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];

	for ( int32_t m = 0; m < assets::modifier_stack_limit; m++ )
		for ( int32_t k = 0; k < modifier_field_room; k++ ) {

			base::writer text;

			if ( m < item.modifiers.count ( ) ) {

				const assets::modifier_spec& spec = item.modifiers [ static_cast < size_t > ( m ) ];

				if ( k < assets::modifier_value_count )
					vector_text ( &spec.values [ k ], 1, text );
				else
					text.add ( spec.target.get ( ) );

			}

			set_field_text ( model_modifier_fields [ m * modifier_field_room + k ], text.text ( ) );

		}

	model_modifier_fields_for = object;
	model_modifier_fields_revision = model_scene_revision;

}

float models::editor::draw_modifier_panel ( math::rect area, float y, int32_t object ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	bool editing_field = false;
	base::writer note;

	for ( const plugin::field& value : model_modifier_fields )
		editing_field = editing_field || focused ( value );

	if ( model_modifier_fields_for != object || ( model_modifier_fields_revision != model_scene_revision && !editing_field ) )
		modifier_fields_fill ( object );

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( L"MODIFIERS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );

	const assets::mod_mesh& result = scene_mesh ( object );
	base::writer summary;

	summary.number ( result.triangles.count ( ) / 3 ).add ( L" triangles" );
	c.text ( summary.text ( ), render::font::SMALL, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;

	if ( object < model_object_caches.count ( ) && !model_object_caches [ static_cast < size_t > ( object ) ].problem.empty ( ) ) {

		base::writer skipped;

		skipped.add ( L"Skipped " ).add ( model_object_caches [ static_cast < size_t > ( object ) ].problem.get ( ) );
		y += c.paragraph ( skipped.text ( ), render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::DANGER ) ) + 4.0f;

	}

	if ( item.modifiers.empty ( ) ) {

		c.paragraph ( L"None yet. Modifiers change how the object looks without touching its own triangles. Pick one below to add it.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) );
		y += 34.0f;

	}

	for ( int32_t m = 0; m < item.modifiers.count ( ) && m < assets::modifier_stack_limit; m++ ) {

		assets::modifier_spec& spec = item.modifiers [ static_cast < size_t > ( m ) ];
		const assets::modifier_info& info = assets::modifier_infos [ static_cast < int32_t > ( spec.kind ) ];
		math::rect head ( left, y, right - left, modifier_row );
		float icons_x = right - 12.0f;
		const wchar_t* ops [ 5 ] = { L"remove", L"apply", L"down", L"up", spec.enabled ? L"disable" : L"enable" };
		const uint32_t glyphs [ 5 ] = { icons::CLOSE, icons::CHECK, icons::CHEVRON_DOWN, icons::ARROW_UP, icons::VIEW };
		const wchar_t* tips [ 5 ] = { L"Remove this modifier", L"Apply: bake the stack up to here into the object's own triangles", L"Move down the stack", L"Move up the stack", spec.enabled ? L"Turn off without removing it" : L"Turn it back on" };

		c.fill ( head, metric::radius, ink ( tone::RAISED ) );
		c.text ( info.name, render::font::SMALL_STRONG, math::vec2 ( left + 8.0f, y + modifier_row * 0.5f ), spec.enabled ? ink ( tone::INK ) : ink ( tone::INK_FAINT ) );

		for ( int32_t b = 0; b < 5; b++ ) {

			if ( icon_button ( make_id ( "model_modifier_op", m * 8 + b ), math::vec2 ( icons_x, y + modifier_row * 0.5f ), 20.0f, glyphs [ b ], 10.0f, tips [ b ] ) )
				model_modifier ( ops [ b ], item.name.get ( ), nullptr, nullptr, nullptr, m, note );

			icons_x -= 22.0f;

		}

		if ( note.size ( ) )
			break;

		y += modifier_row + 4.0f;

		float column = math::floor ( ( right - left - 8.0f ) * 0.5f );
		int32_t shown = 0;

		for ( int32_t k = 0; k < assets::modifier_value_count; k++ ) {

			if ( !info.fields [ k ] )
				continue;

			float x = left + ( shown % 2 ) * ( column + 8.0f );
			plugin::field& value = model_modifier_fields [ m * modifier_field_room + k ];

			c.text ( info.fields [ k ], render::font::TINY, math::vec2 ( x, y + 6.0f ), ink ( tone::INK_SOFT ) );

			if ( text_field ( make_id ( "model_modifier_value", m * 8 + k ), value, math::rect ( x, y + 12.0f, column, scene_field_height ), L"a number", 0, render::font::SMALL ) ) {

				base::writer values;

				for ( int32_t j = 0; j < assets::modifier_value_count; j++ )
					values.add ( j ? L" " : L"" ).add ( model_modifier_fields [ m * modifier_field_room + j ].length ? model_modifier_fields [ m * modifier_field_room + j ].text : L"0" );

				model_modifier ( L"set", item.name.get ( ), nullptr, values.text ( ), nullptr, m, note );

			}

			shown++;

			if ( shown % 2 == 0 )
				y += scene_field_height + 16.0f;

		}

		if ( shown % 2 )
			y += scene_field_height + 16.0f;

		if ( info.target ) {

			plugin::field& value = model_modifier_fields [ m * modifier_field_room + assets::modifier_value_count ];

			c.text ( info.target, render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );

			if ( text_field ( make_id ( "model_modifier_target", m ), value, math::rect ( left, y + 12.0f, right - left, scene_field_height ), L"name", 0, render::font::SMALL ) )
				model_modifier ( L"set", item.name.get ( ), nullptr, nullptr, value.text, m, note );

			y += scene_field_height + 16.0f;

		}

		y += 6.0f;

	}

	c.text ( L"ADD", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 14.0f;

	float x = left;

	for ( int32_t k = 0; k < assets::modifier_kind_count; k++ ) {

		const assets::modifier_info& info = assets::modifier_infos [ k ];
		float chip_w = math::ceil ( chip_width ( info.name ) );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += modifier_chip + 4.0f;

		}

		uint64_t id = make_id ( "model_modifier_add", k );

		c.outline ( math::rect ( x, y, chip_w, modifier_chip ), metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, math::rect ( x, y, chip_w, modifier_chip ), info.name, false, true ) )
			model_modifier ( L"add", item.name.get ( ), info.name, nullptr, nullptr, -1, note );

		tip ( id, info.about, math::rect ( x, y, chip_w, modifier_chip ) );
		x += chip_w + 4.0f;

	}

	y += modifier_chip + 10.0f;

	if ( note.size ( ) ) {

		model_save_note = base::text ( note.text ( ) );
		modifier_fields_fill ( object );

	}

	return y;

}