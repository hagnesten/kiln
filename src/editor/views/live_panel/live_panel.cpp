#include "editor/views/live_panel/live_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_live_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;
	base::writer status;

	status.add ( model_live_on ? L"" : L"off" );

	if ( model_live_on )
		status.number ( model_live_samples ).add ( L" of " ).number ( model_live_goal ).add ( L" samples" );

	c.text ( L"LIVE PATH TRACING", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( status.text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;
	y += c.paragraph ( L"The Traced view path traces the viewport with these render settings and lights, one sample at a time, and starts over whenever you move the view or edit anything, so you see the final look while you work.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;

	const wchar_t* chips [ 7 ] = { L"on", L"128", L"256", L"1024", L"25%", L"40%", L"70%" };
	const int32_t goals [ 3 ] = { 128, 256, 1024 };
	const float scales [ 3 ] = { 0.25f, 0.4f, 0.7f };
	float x = left;

	for ( int32_t k = 0; k < 7; k++ ) {

		bool lit = k == 0 ? model_live_on : ( k < 4 ? model_live_goal == goals [ k - 1 ] : math::abs ( model_live_scale - scales [ k - 4 ] ) < 0.01f );
		float chip_w = math::ceil ( chip_width ( chips [ k ] ) );
		uint64_t id = make_id ( "model_live_chip", k );

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += live_chip + 4.0f;

		}

		math::rect box ( x, y, chip_w, live_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, chips [ k ], lit, true ) ) {

			if ( k == 0 )
				model_live_trace ( L"toggle", 0.0, note );
			else if ( k < 4 )
				model_live_trace ( L"samples", static_cast < double > ( goals [ k - 1 ] ), note );
			else
				model_live_trace ( L"scale", static_cast < double > ( scales [ k - 4 ] ), note );

		}

		tip ( id, k == 0 ? L"Path trace the viewport live" : ( k < 4 ? L"Samples to stop refining at" : L"Share of the viewport's pixels to trace" ), box );
		x += chip_w + 4.0f;

	}

	y += live_chip + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}