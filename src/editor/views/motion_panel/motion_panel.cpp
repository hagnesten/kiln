#include "editor/views/motion_panel/motion_panel.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_motion_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float half = math::floor ( ( right - left - 6.0f ) / 2.0f );
	base::writer note;

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 10.0f;
	c.text ( L"MOTION PATHS AND GHOSTS", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"Paths trace every moving object, light, camera and empty across the frame range, with a larger mark on each key. Ghosts show objects and pencil drawings a few frames before (gray) and after (accent).", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	uint64_t paths_id = make_id ( "model_paths_toggle" );
	uint64_t ghosts_id = make_id ( "model_ghosts_toggle" );
	math::rect paths_box ( left, y, half, 26.0f );
	math::rect ghosts_box ( left + half + 6.0f, y, half, 26.0f );

	if ( button ( paths_id, paths_box, model_paths_on ? L"Hide paths" : L"Show paths", icons::BRANCH, model_paths_on ) )
		model_motion_paths ( L"toggle", 0.0, 0.0, 0.0, note );

	tip ( paths_id, L"Trace where each moving item goes over the frame range", paths_box );

	if ( button ( ghosts_id, ghosts_box, model_ghost_count > 0 ? L"Hide ghosts" : L"Show ghosts", icons::LAYERS, model_ghost_count > 0 ) )
		model_motion_paths ( L"ghosts", 0.0, model_ghost_count > 0 ? 0.0 : 2.0, 0.0, note );

	tip ( ghosts_id, L"Onion skin for scene objects and grease pencil frames", ghosts_box );
	y += 34.0f;

	if ( model_ghost_count > 0 ) {

		c.text ( base::writer ( ).number ( model_ghost_count ).add ( L" each way, " ).number ( model_ghost_step ).add ( L" frames apart" ).text ( ), render::font::SMALL, math::vec2 ( left, y + 11.0f ), ink ( tone::INK_SOFT ) );

		const int32_t steps [ 4 ] = { 1, 2, 5, 10 };
		float x = right;

		for ( int32_t k = 3; k >= 0; k-- ) {

			wchar_t label [ 8 ] = { };

			base::copy_text ( base::writer ( ).number ( steps [ k ] ).text ( ), label, 8 );

			float chip_w = math::ceil ( chip_width ( label ) );
			uint64_t id = make_id ( "model_ghost_step", k );
			math::rect box ( x - chip_w, y + 1.0f, chip_w, 20.0f );

			c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

			if ( gauge_chip ( id, box, label, model_ghost_step == steps [ k ], true ) )
				model_motion_paths ( L"ghosts", 0.0, model_ghost_count, steps [ k ], note );

			tip ( id, L"Frames between ghosts", box );
			x -= chip_w + 4.0f;

		}

		y += 30.0f;

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}