#include "editor/views/realtime_panel/realtime_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_realtime_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;
	bool showing = model_live_on && model_live_engine == 1;
	const wchar_t* chips [ 7 ] = { L"on", L"use for renders", L"reflections", L"occlusion", L"bloom", L"soft shadows", L"light probes" };
	const wchar_t* ops [ 7 ] = { L"toggle", L"render", L"reflections", L"occlusion", L"bloom", L"shadows", L"probes" };
	const wchar_t* tips [ 7 ] = { L"Show the real-time render in the viewport", L"Render pictures and video with the real-time engine instead of the path tracer", L"Reflections of what is on screen, with the sky where nothing is", L"Darken creases and contact areas", L"Glow around very bright areas", L"Shadows with soft edges from every light, sized by the light", L"Bounced light from a grid of probes baked through the scene" };
	const bool lit [ 7 ] = { showing, model_render_settings.realtime, model_realtime_look.reflections, model_realtime_look.occlusion, model_realtime_look.bloom, model_realtime_look.shadows, model_realtime_look.probes };
	float x = left;

	c.text ( L"REAL-TIME RENDER", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( showing ? L"showing" : L"off", render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;
	y += c.paragraph ( L"The Realtime view lights the scene in a fraction of a second: soft shadows, bounced light from probes, ambient occlusion, reflections and bloom. It uses the same lights, materials and sky as the path tracer, so it is a fast stand-in for the final look.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	for ( int32_t k = 0; k < 7; k++ ) {

		float chip_w = math::ceil ( chip_width ( chips [ k ] ) );
		uint64_t id = make_id ( "model_realtime_chip", k );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += realtime_chip + 4.0f;

		}

		math::rect box ( x, y, chip_w, realtime_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, chips [ k ], lit [ k ], true ) )
			model_realtime ( ops [ k ], k == 0 ? 0.0 : ( k == 1 ? ( model_render_settings.realtime ? 0.0 : 1.0 ) : -1.0 ), note );

		tip ( id, tips [ k ], box );
		x += chip_w + 4.0f;

	}

	y += realtime_chip + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}