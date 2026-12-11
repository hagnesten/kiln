#include "editor/views/line_art_panel/line_art_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_line_art_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	render::line_art_settings& s = model_line_art;
	base::writer note;

	if ( model_line_art_for != 0 ) {

		set_field_text ( model_line_art_fields [ 0 ], base::writer ( ).fixed ( s.thickness, 1 ).text ( ) );
		set_field_text ( model_line_art_fields [ 1 ], base::writer ( ).fixed ( s.crease_angle, 0 ).text ( ) );
		set_field_text ( model_line_art_fields [ 2 ], base::writer ( ).fixed ( s.color [ 0 ], 2 ).add ( L" " ).fixed ( s.color [ 1 ], 2 ).add ( L" " ).fixed ( s.color [ 2 ], 2 ).text ( ) );
		model_line_art_for = 0;

	}

	c.text ( L"LINE ART", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( model_line_art_on ? L"drawn on renders" : L"off", render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;
	y += c.paragraph ( L"Inks outlines over every render, like a drawing: silhouettes where a surface ends, creases at sharp edges, borders where materials or objects meet. Paper turns the shading white for a pure line drawing.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	const wchar_t* chips [ 5 ] = { L"on", L"silhouettes", L"creases", L"borders", L"paper" };
	bool lit [ 5 ] = { model_line_art_on, s.silhouette, s.crease, s.border, s.paper > 0.5f };
	float x = left;

	for ( int32_t k = 0; k < 5; k++ ) {

		float chip_w = math::ceil ( chip_width ( chips [ k ] ) );
		uint64_t id = make_id ( "model_line_art_chip", k );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += line_art_chip + 4.0f;

		}

		math::rect box ( x, y, chip_w, line_art_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, chips [ k ], lit [ k ], true ) ) {

			if ( k == 0 )
				model_line_art_op ( L"toggle", nullptr, nullptr, nullptr, note );
			else if ( k == 4 )
				model_line_art_op ( L"set", nullptr, base::writer ( ).fixed ( s.thickness, 2 ).add ( L" " ).fixed ( s.crease_angle, 1 ).add ( s.paper > 0.5f ? L" 0" : L" 1" ).text ( ), nullptr, note );
			else {

				bool next [ 3 ] = { s.silhouette, s.crease, s.border };
				base::writer kinds;

				next [ k - 1 ] = !next [ k - 1 ];

				if ( next [ 0 ] )
					kinds.add ( L"silhouette," );

				if ( next [ 1 ] )
					kinds.add ( L"crease," );

				if ( next [ 2 ] )
					kinds.add ( L"border" );

				if ( kinds.size ( ) )
					model_line_art_op ( L"set", kinds.text ( ), nullptr, nullptr, note );

			}

		}

		x += chip_w + 4.0f;

	}

	y += line_art_chip + 8.0f;

	const wchar_t* captions [ line_art_field_count ] = { L"thickness px", L"crease angle", L"ink r g b" };
	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	bool entered = false;

	for ( int32_t f = 0; f < line_art_field_count; f++ ) {

		float fx = left + static_cast < float > ( f ) * ( third + 6.0f );

		c.text ( captions [ f ], render::font::TINY, math::vec2 ( fx, y + 6.0f ), ink ( tone::INK_SOFT ) );
		entered = text_field ( make_id ( "model_line_art_field", f ), model_line_art_fields [ f ], math::rect ( fx, y + 12.0f, third, 24.0f ), L"", 0, render::font::SMALL ) || entered;

	}

	if ( entered ) {

		base::writer values;

		values.add ( model_line_art_fields [ 0 ].text ).add ( L" " ).add ( model_line_art_fields [ 1 ].text ).add ( L" " ).fixed ( s.paper, 2 );
		model_line_art_op ( L"set", nullptr, values.text ( ), model_line_art_fields [ 2 ].text, note );

	}

	y += 44.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}