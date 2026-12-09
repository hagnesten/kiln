#include "editor/views/vertex_paint_view/vertex_paint_view.h"
#include "editor/tools/vertex_paint/vertex_paint.h"
#include "editor/shared/model_scene/model_scene.h"
#include "render/trace/scene/scene.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::editor::vertex_paint_input ( math::rect view, uint64_t viewport_id ) {

	if ( !model_vpaint_on || key_alt )
		return false;

	auto dab = [ & ] ( ) {

		float origin [ 3 ];
		float direction [ 3 ];
		float point [ 3 ];

		if ( !screen_ray ( mouse, view, origin, direction ) || !vertex_paint_hit ( origin, direction, point ) )
			return;

		if ( model_vpaint_has_last ) {

			float dx = point [ 0 ] - model_vpaint_last [ 0 ];
			float dy = point [ 1 ] - model_vpaint_last [ 1 ];
			float dz = point [ 2 ] - model_vpaint_last [ 2 ];

			if ( math::sqrt ( dx * dx + dy * dy + dz * dz ) < model_vpaint_radius * vertex_paint_spacing )
				return;

		}

		for ( int32_t k = 0; k < 3; k++ )
			model_vpaint_last [ k ] = point [ k ];

		model_vpaint_has_last = true;

		if ( vertex_paint_dab ( point ) > 0 )
			model_vpaint_dabs++;

	};

	if ( press_event && active_id ( ) == viewport_id && view.contains ( mouse ) ) {

		model_vpaint_painting = true;
		model_vpaint_has_last = false;
		model_vpaint_dabs = 0;
		dab ( );
		redraw ( 2 );

		return true;

	}

	if ( !model_vpaint_painting )
		return false;

	if ( mouse_down ) {

		dab ( );
		redraw ( 2 );

		return true;

	}

	model_vpaint_painting = false;
	model_vpaint_has_last = false;
	model_save_note = base::text ( base::writer ( ).add ( L"Painted vertex colours in " ).number ( model_vpaint_dabs ).add ( L" dabs" ).text ( ) );
	redraw ( 2 );

	return true;

}

void models::editor::draw_vertex_paint_ring ( math::rect view ) {

	if ( !model_vpaint_on || !view.contains ( mouse ) )
		return;

	float origin [ 3 ];
	float direction [ 3 ];
	float point [ 3 ];

	if ( !screen_ray ( mouse, view, origin, direction ) || !vertex_paint_hit ( origin, direction, point ) )
		return;

	float edge [ 3 ] = { point [ 0 ] + model_vpaint_radius, point [ 1 ], point [ 2 ] };
	math::vec2 middle;
	math::vec2 rim;

	if ( !stage::project_point ( model_frame, view, point, middle ) || !stage::project_point ( model_frame, view, edge, rim ) )
		return;

	float pixels = base::max ( 3.0f, math::sqrt ( ( rim.x - middle.x ) * ( rim.x - middle.x ) + ( rim.y - middle.y ) * ( rim.y - middle.y ) ) );
	plugin::painter& c = paint ( );
	render::color tint ( render::linear_to_srgb ( model_vpaint_color [ 0 ] ), render::linear_to_srgb ( model_vpaint_color [ 1 ] ), render::linear_to_srgb ( model_vpaint_color [ 2 ] ), 1.0f );

	c.ring ( middle, pixels, vertex_ring_width, 0.0f, 6.2831853f, ink ( tone::INK ).fade ( 0.8f ) );
	c.circle ( middle, 3.0f, tint );

}

float models::editor::draw_vertex_paint_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;

	c.text ( L"VERTEX PAINT", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( base::writer ( ).number ( assets::count_tinted ( model_mesh ) ).add ( L" coloured" ).text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;
	y += c.paragraph ( L"Drag on the model to colour its vertices; the colour blends across each face. The ring shows the brush size. Alt+drag orbits.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	const wchar_t* captions [ 3 ] = { L"colour", L"radius", L"strength" };
	const wchar_t* hints [ 3 ] = { L"d23c1e", L"4", L"0.6" };
	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	bool entered = false;

	float shown [ 5 ] = { model_vpaint_color [ 0 ], model_vpaint_color [ 1 ], model_vpaint_color [ 2 ], model_vpaint_radius, model_vpaint_strength };
	bool stale = !model_vpaint_fields [ 1 ].length;

	for ( int32_t k = 0; k < 5; k++ ) {

		stale = stale || shown [ k ] != model_vpaint_synced [ k ];
		model_vpaint_synced [ k ] = shown [ k ];

	}

	if ( stale ) {

		base::writer hex;
		const wchar_t* digits = L"0123456789abcdef";

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t byte = base::clamp ( math::round_int ( render::linear_to_srgb ( model_vpaint_color [ k ] ) * 255.0f ), 0, 255 );
			wchar_t pair [ 3 ] = { digits [ byte >> 4 ], digits [ byte & 15 ], 0 };

			hex.add ( pair );

		}

		set_field_text ( model_vpaint_fields [ 0 ], hex.text ( ) );
		set_field_text ( model_vpaint_fields [ 1 ], base::writer ( ).fixed ( model_vpaint_radius, 2 ).text ( ) );
		set_field_text ( model_vpaint_fields [ 2 ], base::writer ( ).fixed ( model_vpaint_strength, 2 ).text ( ) );

	}

	for ( int32_t f = 0; f < 3; f++ ) {

		float fx = left + static_cast < float > ( f ) * ( third + 6.0f );

		c.text ( captions [ f ], render::font::TINY, math::vec2 ( fx, y + 6.0f ), ink ( tone::INK_SOFT ) );
		entered = text_field ( make_id ( "model_vpaint_field", f ), model_vpaint_fields [ f ], math::rect ( fx, y + 12.0f, third, 24.0f ), hints [ f ], 0, render::font::SMALL ) || entered;

	}

	if ( entered ) {

		double values [ 2 ] = { 0.0, -1.0 };

		for ( int32_t f = 1; f < 3; f++ )
			if ( model_vpaint_fields [ f ].length )
				base::parse_real ( model_vpaint_fields [ f ].text, values [ f - 1 ] );

		model_vertex_colors ( L"set", model_vpaint_fields [ 0 ].length ? model_vpaint_fields [ 0 ].text : nullptr, values [ 0 ], values [ 1 ], nullptr, note );

	}

	y += 44.0f;
	c.fill ( math::rect ( left, y, right - left, 6.0f ), metric::radius, render::color ( render::linear_to_srgb ( model_vpaint_color [ 0 ] ), render::linear_to_srgb ( model_vpaint_color [ 1 ] ), render::linear_to_srgb ( model_vpaint_color [ 2 ] ), 1.0f ) );
	y += 14.0f;

	float half = math::floor ( ( right - left - 6.0f ) / 2.0f );
	uint64_t fill_id = make_id ( "model_vpaint_fill" );
	uint64_t clear_id = make_id ( "model_vpaint_clear" );

	if ( button ( fill_id, math::rect ( left, y, half, 26.0f ), L"Fill", icons::COLOR, false ) )
		model_vertex_colors ( L"fill", nullptr, 0.0, -1.0, nullptr, note );

	tip ( fill_id, L"Colour the selected vertices, or every vertex when none is selected, by the strength", math::rect ( left, y, half, 26.0f ) );

	if ( button ( clear_id, math::rect ( left + half + 6.0f, y, half, 26.0f ), L"Clear colours", icons::REMOVE, false ) )
		model_vertex_colors ( L"clear", nullptr, 0.0, -1.0, nullptr, note );

	tip ( clear_id, L"Make every vertex white again", math::rect ( left + half + 6.0f, y, half, 26.0f ) );
	y += 34.0f;

	if ( button ( make_id ( "model_vpaint_off" ), math::rect ( left, y, right - left, 26.0f ), L"Stop vertex paint", icons::CLOSE, false ) )
		model_vertex_colors ( L"off", nullptr, 0.0, -1.0, nullptr, note );

	y += 34.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}