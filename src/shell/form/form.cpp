#include "shell/form/form.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

int32_t shell::read_numbers ( const wchar_t* text, double* out, int32_t room ) {

	int32_t count = 0;
	const wchar_t* at = text ? text : L"";

	while ( *at && count < room ) {

		while ( *at && !( ( *at >= L'0' && *at <= L'9' ) || *at == L'-' || *at == L'.' ) )
			at++;

		if ( !*at )
			break;

		wchar_t piece [ 48 ] = { };
		int32_t n = 0;

		while ( *at && n < 47 && ( ( *at >= L'0' && *at <= L'9' ) || *at == L'-' || *at == L'.' || *at == L'e' || *at == L'E' ) )
			piece [ n++ ] = *at++;

		double value = 0.0;

		if ( base::parse_real ( piece, value ) )
			out [ count++ ] = value;

	}

	return count;

}

void shell::hsv_to_rgb ( float h, float s, float v, float* rgb ) {

	float hue = ( h - math::floor ( h ) ) * 6.0f;
	int32_t sector = static_cast < int32_t > ( hue );
	float f = hue - static_cast < float > ( sector );
	float p = v * ( 1.0f - s );
	float q = v * ( 1.0f - s * f );
	float t = v * ( 1.0f - s * ( 1.0f - f ) );
	float table [ 6 ] [ 3 ] = { { v, t, p }, { q, v, p }, { p, v, t }, { p, q, v }, { t, p, v }, { v, p, q } };

	for ( int32_t k = 0; k < 3; k++ )
		rgb [ k ] = table [ base::clamp ( sector, 0, 5 ) ] [ k ];

}

void shell::rgb_to_hsv ( const float* rgb, float& h, float& s, float& v ) {

	float high = base::max ( rgb [ 0 ], base::max ( rgb [ 1 ], rgb [ 2 ] ) );
	float low = base::min ( rgb [ 0 ], base::min ( rgb [ 1 ], rgb [ 2 ] ) );
	float range = high - low;

	v = high;
	s = high > 0.0f ? range / high : 0.0f;
	h = 0.0f;

	if ( range <= 0.0f )
		return;

	if ( high == rgb [ 0 ] )
		h = ( rgb [ 1 ] - rgb [ 2 ] ) / range;
	else if ( high == rgb [ 1 ] )
		h = 2.0f + ( rgb [ 2 ] - rgb [ 0 ] ) / range;
	else
		h = 4.0f + ( rgb [ 0 ] - rgb [ 1 ] ) / range;

	h /= 6.0f;

	if ( h < 0.0f )
		h += 1.0f;

}

void shell::shape_input ( const wchar_t* about, bool number, bool flag, input_shape& out ) {

	out = input_shape ( );

	const wchar_t* text = about ? about : L"";
	int32_t length = base::text_length ( text );
	const wchar_t* fallback_at = nullptr;

	for ( int32_t i = 0; i + 8 <= length && !fallback_at; i++ )
		if ( base::starts_with ( text + i, length - i, L"default " ) )
			fallback_at = text + i + 8;

	if ( fallback_at ) {

		double values [ 1 ] = { };

		if ( ( *fallback_at >= L'0' && *fallback_at <= L'9' ) || *fallback_at == L'-' || *fallback_at == L'.' ) {

			out.has_fallback = read_numbers ( fallback_at, values, 1 ) == 1;
			out.fallback = values [ 0 ];

		}

	}

	if ( flag || base::starts_with ( text, length, L"true " ) ) {

		out.kind = input_kind::FLAG;
		out.choices.push ( base::text ( L"true" ) );
		out.choices.push ( base::text ( L"false" ) );

		return;

	}

	if ( base::starts_with ( text, length, L"r g b" ) ) {

		out.kind = input_kind::COLOR;

		return;

	}

	if ( base::starts_with ( text, length, L"x y z" ) ) {

		out.kind = input_kind::VECTOR;

		return;

	}

	if ( number ) {

		out.kind = input_kind::NUMBER;

		return;

	}

	wchar_t buffer [ 512 ] = { };
	wchar_t fallback_word [ 32 ] = { };
	int32_t n = 0;

	for ( const wchar_t* at = text; *at && n < 511; at++ ) {

		if ( *at == L'.' && ( at [ 1 ] == L' ' || !at [ 1 ] ) )
			break;

		if ( *at == L':' || *at == L';' )
			break;

		if ( base::starts_with ( at, base::text_length ( at ), L", default " ) ) {

			int32_t w = 0;

			at += 10;

			while ( *at && *at != L',' && *at != L' ' && *at != L'.' && w < 31 )
				fallback_word [ w++ ] = *at++;

			break;

		}

		if ( base::starts_with ( at, base::text_length ( at ), L" or " ) ) {

			buffer [ n++ ] = L',';
			at += 3;

			continue;

		}

		buffer [ n++ ] = *at;

	}

	buffer [ n ] = 0;

	base::list < base::text > words;
	int32_t picked = -1;
	bool clean = true;
	const wchar_t* at = buffer;

	while ( *at && clean ) {

		wchar_t word [ 64 ] = { };
		int32_t w = 0;

		while ( *at == L' ' || *at == L',' )
			at++;

		while ( *at && *at != L',' && w < 63 )
			word [ w++ ] = *at++;

		while ( w > 0 && word [ w - 1 ] == L' ' )
			word [ --w ] = 0;

		if ( !w )
			continue;

		if ( w > 10 && base::same_text ( word + w - 10, L" (default)" ) ) {

			w -= 10;
			word [ w ] = 0;
			picked = words.count ( );

		}

		for ( int32_t c = 0; c < w && clean; c++ ) {

			wchar_t ch = word [ c ];

			clean = ( ch >= L'a' && ch <= L'z' ) || ( ch >= L'A' && ch <= L'Z' ) || ( ch >= L'0' && ch <= L'9' ) || ch == L'_' || ch == L'.' || ch == L'-';

		}

		clean = clean && w <= choice_letters && words.count ( ) < choice_room;

		if ( clean )
			words.push ( base::text ( word ) );

	}

	if ( !clean || words.count ( ) < 2 )
		return;

	out.kind = input_kind::CHOICE;
	out.choices = words;
	out.fallback_choice = picked;

	for ( int32_t i = 0; fallback_word [ 0 ] && i < words.count ( ); i++ )
		if ( base::same_text ( words [ static_cast < size_t > ( i ) ].get ( ), fallback_word ) )
			out.fallback_choice = i;

}

float shell::app::draw_input ( uint64_t id, const finder_input& input, plugin::field& value, math::rect area, bool& submitted ) {

	const input_shape& shape = input.shape;

	if ( shape.kind == input_kind::CHOICE || shape.kind == input_kind::FLAG ) {

		float x = area.x;
		float y = area.y;

		for ( int32_t i = 0; i < shape.choices.count ( ); i++ ) {

			const wchar_t* label = shape.kind == input_kind::FLAG ? ( i ? L"no" : L"yes" ) : shape.choices [ static_cast < size_t > ( i ) ].get ( );
			float chip_w = math::ceil ( chip_width ( label ) );

			if ( x + chip_w > area.right ( ) && x > area.x ) {

				x = area.x;
				y += form_chip_height + 6.0f;

			}

			bool picked = value.length ? base::same_text ( value.text, shape.choices [ static_cast < size_t > ( i ) ].get ( ) ) : i == shape.fallback_choice;

			if ( !picked )
				canvas.outline ( math::rect ( x, y, chip_w, form_chip_height ), theme::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( plugin::tone::LINE ) );

			if ( chip ( id + static_cast < uint64_t > ( i ) * 0x9E37ull + 1, math::rect ( x, y, chip_w, form_chip_height ), label, picked, true ) )
				set_field_text ( value, picked && value.length ? L"" : shape.choices [ static_cast < size_t > ( i ) ].get ( ) );

			x += chip_w + 6.0f;

		}

		return y + form_chip_height - area.y;

	}

	if ( shape.kind == input_kind::NUMBER ) {

		float dx = mouse.x - press_at.x;

		if ( active_id == id && mouse_down && ( drag_id == id || math::abs ( dx ) > 3.0f ) ) {

			if ( drag_id != id ) {

				double start = shape.fallback;

				read_numbers ( value.text, &start, 1 );
				drag_id = id;
				drag_start = start;

			}

			double step = base::max ( math::abs ( static_cast < float > ( drag_start ) ), 1.0f ) * 0.01;
			double moved = drag_start + static_cast < double > ( dx ) * step;
			base::writer text;
			bool whole = drag_start == static_cast < double > ( static_cast < int64_t > ( drag_start ) ) && math::abs ( static_cast < float > ( step ) ) >= 0.999f;

			if ( whole )
				text.number ( static_cast < int64_t > ( moved < 0.0 ? moved - 0.5 : moved + 0.5 ) );
			else
				text.fixed ( moved, 3 );

			set_field_text ( value, text.text ( ) );

			if ( focused_field == &value ) {

				focused_field = nullptr;
				focus_id = 0;

			}

			pending = base::max ( pending, 2 );

		} else if ( drag_id == id && !mouse_down )
			drag_id = 0;

		base::writer hint;

		if ( shape.has_fallback )
			hint.add ( L"default " ).fixed ( shape.fallback, shape.fallback == static_cast < double > ( static_cast < int64_t > ( shape.fallback ) ) ? 0 : 2 );
		else
			hint.add ( L"a number" );

		hint.add ( L", drag sideways" );

		if ( text_field ( id, value, math::rect ( area.x, area.y, area.w, finder_field ), hint.text ( ), 0, render::font::UI ) )
			submitted = true;

		if ( over ( math::rect ( area.x, area.y, area.w, finder_field ) ) && focused_field != &value )
			wanted_cursor = plugin::pointer::SIZE_WE;

		return finder_field;

	}

	if ( shape.kind == input_kind::COLOR ) {

		double numbers [ 3 ] = { 1.0, 1.0, 1.0 };
		float rgb [ 3 ] = { 1.0f, 1.0f, 1.0f };
		int32_t given = read_numbers ( value.text, numbers, 3 );

		for ( int32_t k = 0; k < 3 && given == 3; k++ )
			rgb [ k ] = static_cast < float > ( base::clamp ( numbers [ k ], 0.0, 1.0 ) );

		math::rect swatch ( area.x, area.y + 1.0f, form_swatch, form_swatch );
		uint64_t swatch_id = id + 0x51ull;
		plugin::widget& swatch_item = state ( swatch_id );

		if ( interact ( swatch_id, swatch, swatch_item ) )
			picker_id = picker_id == id ? 0 : id;

		canvas.outline ( swatch, theme::radius, render::color ( rgb [ 0 ], rgb [ 1 ], rgb [ 2 ], 1.0f ), 1.0f, ink ( plugin::tone::LINE_STRONG ) );
		tip ( swatch_id, L"Pick a color", swatch );

		if ( text_field ( id, value, math::rect ( area.x + form_swatch + 8.0f, area.y, area.w - form_swatch - 8.0f, finder_field ), L"r g b from 0 to 1, or click the swatch", 0, render::font::UI ) )
			submitted = true;

		if ( picker_id != id )
			return finder_field;

		float top = area.y + finder_field + 6.0f;
		math::rect square ( area.x, top, area.w, picker_height );
		math::rect hue_bar ( area.x, square.bottom ( ) + 6.0f, area.w, picker_hue );
		float h = 0.0f;
		float s = 0.0f;
		float v = 0.0f;

		rgb_to_hsv ( rgb, h, s, v );

		for ( int32_t c = 0; c < picker_columns; c++ )
			for ( int32_t r = 0; r < picker_rows; r++ ) {

				float cell_rgb [ 3 ];

				hsv_to_rgb ( h, ( static_cast < float > ( c ) + 0.5f ) / picker_columns, 1.0f - ( static_cast < float > ( r ) + 0.5f ) / picker_rows, cell_rgb );
				canvas.fill ( math::rect ( square.x + square.w * c / picker_columns, square.y + square.h * r / picker_rows, square.w / picker_columns + 0.5f, square.h / picker_rows + 0.5f ), 0.0f, render::color ( cell_rgb [ 0 ], cell_rgb [ 1 ], cell_rgb [ 2 ], 1.0f ) );

			}

		for ( int32_t c = 0; c < picker_columns; c++ ) {

			float cell_rgb [ 3 ];

			hsv_to_rgb ( ( static_cast < float > ( c ) + 0.5f ) / picker_columns, 1.0f, 1.0f, cell_rgb );
			canvas.fill ( math::rect ( hue_bar.x + hue_bar.w * c / picker_columns, hue_bar.y, hue_bar.w / picker_columns + 0.5f, hue_bar.h ), 0.0f, render::color ( cell_rgb [ 0 ], cell_rgb [ 1 ], cell_rgb [ 2 ], 1.0f ) );

		}

		canvas.ring ( math::vec2 ( square.x + s * square.w, square.y + ( 1.0f - v ) * square.h ), 5.0f, 1.5f, 0.0f, 1.0f, v > 0.5f ? render::color ( 0.0f, 0.0f, 0.0f, 1.0f ) : render::color ( 1.0f, 1.0f, 1.0f, 1.0f ) );
		canvas.fill ( math::rect ( hue_bar.x + h * hue_bar.w - 1.0f, hue_bar.y - 2.0f, 3.0f, hue_bar.h + 4.0f ), 1.0f, ink ( plugin::tone::INK ) );

		uint64_t square_id = id + 0x52ull;
		uint64_t hue_id = id + 0x53ull;
		bool changed = false;

		interact ( square_id, square, state ( square_id ) );
		interact ( hue_id, hue_bar, state ( hue_id ) );

		if ( active_id == square_id && mouse_down ) {

			s = base::clamp ( ( mouse.x - square.x ) / square.w, 0.0f, 1.0f );
			v = base::clamp ( 1.0f - ( mouse.y - square.y ) / square.h, 0.0f, 1.0f );
			changed = true;

		}

		if ( active_id == hue_id && mouse_down ) {

			h = base::clamp ( ( mouse.x - hue_bar.x ) / hue_bar.w, 0.0f, 0.999f );
			s = s > 0.0f ? s : 1.0f;
			v = v > 0.0f ? v : 1.0f;
			changed = true;

		}

		if ( changed ) {

			base::writer text;

			hsv_to_rgb ( h, s, v, rgb );
			text.fixed ( rgb [ 0 ], 3 ).add ( L" " ).fixed ( rgb [ 1 ], 3 ).add ( L" " ).fixed ( rgb [ 2 ], 3 );
			set_field_text ( value, text.text ( ) );
			pending = base::max ( pending, 2 );

		}

		return hue_bar.bottom ( ) - area.y;

	}

	const wchar_t* named = input.name.get ( ) ? input.name.get ( ) : L"";
	bool wants_folder = base::same_text ( named, L"folder" ) || base::same_text ( named, L"directory" ) || base::same_text ( named, L"root" );
	bool wants_save = base::same_text ( named, L"output" );
	bool wants_file = base::same_text ( named, L"file" ) || base::same_text ( named, L"pattern" ) || base::same_text ( named, L"image" ) || base::same_text ( named, L"sound" );

	value.browse = wants_folder ? plugin::browse_folder : wants_save ? plugin::browse_save : wants_file ? plugin::browse_file : 0;

	if ( text_field ( id, value, math::rect ( area.x, area.y, area.w, finder_field ), input.shape.kind == input_kind::VECTOR ? L"x y z" : input.flag ? L"true or false" : L"type a value", 0, render::font::UI ) )
		submitted = true;

	return finder_field;

}