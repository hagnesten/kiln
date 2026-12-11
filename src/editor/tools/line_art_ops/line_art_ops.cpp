#include "editor/tools/line_art_ops/line_art_ops.h"
#include "editor/tools/material_slots/material_slots.h"
#include "editor/tools/scene_anim_ops/scene_anim_ops.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::editor::line_art_describe ( base::writer& note ) {

	const render::line_art_settings& s = model_line_art;

	note.add ( L"Line art " ).add ( model_line_art_on ? L"on" : L"off" ).add ( L": " );
	note.add ( s.silhouette ? L"silhouettes " : L"" ).add ( s.crease ? L"creases " : L"" ).add ( s.border ? L"borders " : L"" );
	note.add ( L"at " ).fixed ( s.thickness, 1 ).add ( L" px, creases over " ).fixed ( s.crease_angle, 0 ).add ( L" degrees, ink " ).fixed ( s.color [ 0 ], 2 ).add ( L" " ).fixed ( s.color [ 1 ], 2 ).add ( L" " ).fixed ( s.color [ 2 ], 2 );
	note.add ( s.paper > 0.0f ? L", on paper " : L"" );

	if ( s.paper > 0.0f )
		note.fixed ( s.paper, 2 );

	if ( model_line_art_last.inked > 0 )
		note.add ( L"; the last render inked " ).number ( model_line_art_last.inked ).add ( L" pixels" );

}

bool models::editor::model_line_art_op ( const wchar_t* op, const wchar_t* kinds, const wchar_t* values, const wchar_t* color, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	render::line_art_settings& s = model_line_art;

	if ( base::same_text ( verb, L"on" ) || base::same_text ( verb, L"off" ) || base::same_text ( verb, L"toggle" ) ) {

		model_line_art_on = base::same_text ( verb, L"toggle" ) ? !model_line_art_on : base::same_text ( verb, L"on" );
		line_art_describe ( note );
		note.add ( model_line_art_on ? L". Every render draws it over the image." : L"." );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"paper" ) ) {

		s.paper = s.paper > 0.5f ? 0.0f : 1.0f;
		model_line_art_on = model_line_art_on || s.paper > 0.5f;
		model_line_art_for = -1;
		line_art_describe ( note );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"set" ) ) {

		if ( kinds && *kinds ) {

			bool silhouette = false;
			bool crease = false;
			bool border = false;

			for ( const wchar_t* at = kinds; *at; ) {

				wchar_t piece [ 32 ] = { };
				int32_t n = 0;

				while ( *at == L' ' || *at == L',' || *at == L'|' )
					at++;

				while ( *at && *at != L' ' && *at != L',' && *at != L'|' && n < 31 )
					piece [ n++ ] = *at++;

				if ( !n )
					continue;

				if ( base::same_text ( piece, L"silhouette" ) || base::same_text ( piece, L"silhouettes" ) )
					silhouette = true;
				else if ( base::same_text ( piece, L"crease" ) || base::same_text ( piece, L"creases" ) )
					crease = true;
				else if ( base::same_text ( piece, L"border" ) || base::same_text ( piece, L"borders" ) )
					border = true;
				else if ( base::same_text ( piece, L"all" ) )
					silhouette = crease = border = true;
				else {

					note.add ( L"Line kinds are silhouette, crease, border or all." );

					return false;

				}

			}

			s.silhouette = silhouette;
			s.crease = crease;
			s.border = border;

		}

		if ( values && *values ) {

			float read [ 4 ] = { s.thickness, s.crease_angle, s.paper, s.depth_gap };

			if ( scene_read_numbers ( values, read, 4 ) < 1 ) {

				note.add ( L"Give values as thickness [crease angle] [paper] [depth gap]." );

				return false;

			}

			s.thickness = base::clamp ( read [ 0 ], 0.5f, render::line_art_thickest );
			s.crease_angle = base::clamp ( read [ 1 ], 1.0f, 179.0f );
			s.paper = base::clamp ( read [ 2 ], 0.0f, 1.0f );
			s.depth_gap = base::clamp ( read [ 3 ], 0.001f, 1.0f );

		}

		if ( color && *color && !parse_slot_color ( color, s.color ) ) {

			note.add ( L"Colors are r g b from 0 to 1, or hex like 1a1a1e." );

			return false;

		}

		model_line_art_for = -1;
		line_art_describe ( note );
		redraw ( 2 );

		return true;

	}

	if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, on, off, toggle or set." );

		return false;

	}

	line_art_describe ( note );

	return true;

}