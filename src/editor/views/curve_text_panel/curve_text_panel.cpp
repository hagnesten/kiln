#include "editor/views/curve_text_panel/curve_text_panel.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_curve_text_panel ( math::rect area, float y, int32_t object ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	bool curve = item.generator.kind == generator_kind::CURVE;
	bool text = item.generator.kind == generator_kind::TEXT;

	if ( !curve && !text )
		return y;

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;

	if ( model_curve_text_for != object ) {

		set_field_text ( model_curve_text_fields [ 0 ], item.generator.follow.get ( ) ? item.generator.follow.get ( ) : L"" );
		set_field_text ( model_curve_text_fields [ 1 ], item.generator.fonts.get ( ) ? item.generator.fonts.get ( ) : L"" );
		set_field_text ( model_curve_text_fields [ 2 ], item.generator.letter_fonts.get ( ) ? item.generator.letter_fonts.get ( ) : L"" );
		model_curve_text_for = object;

	}

	if ( curve ) {

		c.text ( L"BEVEL PROFILE", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
		y += 16.0f;
		y += c.paragraph ( L"The shape swept along the curve, sized by its radius. Another curve object's name in the field uses its points as the profile.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

		const wchar_t* shapes [ 6 ] = { L"round", L"square", L"star", L"diamond", L"gear", L"half" };
		float x = left;

		for ( int32_t k = 0; k < 6; k++ ) {

			float chip_w = math::ceil ( chip_width ( shapes [ k ] ) );
			uint64_t id = make_id ( "model_profile_chip", k );
			bool picked = k == 0 ? item.generator.profile.empty ( ) : base::same_text ( item.generator.profile.get ( ), shapes [ k ] );

			if ( x + chip_w > right ) {

				x = left;
				y += curve_text_chip + 4.0f;

			}

			math::rect box ( x, y, chip_w, curve_text_chip );

			c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

			if ( gauge_chip ( id, box, shapes [ k ], picked, true ) )
				model_curve_text ( L"profile", item.name.get ( ), shapes [ k ], nullptr, note );

			x += chip_w + 4.0f;

		}

		y += curve_text_chip + 8.0f;

		if ( text_field ( make_id ( "model_profile_object" ), model_curve_text_fields [ 3 ], math::rect ( left, y, right - left, 24.0f ), L"or a profile curve's name", icons::BRANCH, render::font::SMALL ) && model_curve_text_fields [ 3 ].length )
			model_curve_text ( L"profile", item.name.get ( ), model_curve_text_fields [ 3 ].text, nullptr, note );

		y += 34.0f;

	} else {

		c.text ( L"PATH AND FONTS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
		y += 16.0f;
		y += c.paragraph ( L"Follow names a curve object for the letters to stand on. Fonts lists .ttf or .otf files separated by |, and letters gives each letter a digit: 0 the interface font, 1 the first listed font and so on.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

		const wchar_t* captions [ 3 ] = { L"follow", L"fonts", L"letters" };
		const wchar_t* hints [ 3 ] = { L"curve object", L"C:\\Windows\\Fonts\\georgia.ttf", L"0011" };
		bool entered [ 3 ] = { };

		for ( int32_t k = 0; k < 3; k++ ) {

			c.text ( captions [ k ], render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );
			entered [ k ] = text_field ( make_id ( "model_curve_text_field", k ), model_curve_text_fields [ k ], math::rect ( left, y + 12.0f, right - left, 24.0f ), hints [ k ], 0, render::font::SMALL );
			y += 42.0f;

		}

		if ( entered [ 0 ] )
			model_curve_text ( L"follow", item.name.get ( ), model_curve_text_fields [ 0 ].text, nullptr, note );

		if ( entered [ 1 ] || entered [ 2 ] )
			model_curve_text ( L"fonts", item.name.get ( ), model_curve_text_fields [ 1 ].text, model_curve_text_fields [ 2 ].text, note );

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}