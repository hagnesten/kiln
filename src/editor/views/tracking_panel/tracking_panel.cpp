#include "editor/views/tracking_panel/tracking_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_tracking_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	base::writer note;
	base::writer status;
	const wchar_t* labels [ 6 ] = { L"Load", L"Detect", L"Track", L"Solve", L"Apply", L"Footage" };
	const wchar_t* ops [ 6 ] = { L"load", L"detect", L"track", L"solve", L"apply", L"view" };
	const wchar_t* tips [ 6 ] = { L"Read the numbered PNG sequence that starts at this file", L"Find features to follow on the first frame, away from the masks", L"Follow every feature through the shot, adding new ones as old ones leave", L"Work out where the camera was on every frame from how the features move", L"Put the solved camera in the scene with a key on every frame, and empties at tracked points", L"Show the footage and its features in the viewport, or go back to the scene" };

	if ( model_track.frames == 0 )
		status.add ( L"no footage" );
	else if ( model_track.solved )
		status.number ( model_track.solution.solved ).add ( L" frames solved, " ).fixed ( static_cast < float > ( model_track.solution.error ), 2 ).add ( L" px" );
	else
		status.number ( model_track.frames ).add ( L" frames, " ).number ( model_track.paths.count ( ) ).add ( L" features" );

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( L"CAMERA TRACKING", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	c.text ( status.text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;
	y += c.paragraph ( L"Camera tracking follows features through filmed footage and works out how the real camera moved, so models can be rendered as if they were in the shot. Load a numbered PNG sequence, then Detect, Track, Solve and Apply.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;
	model_track_field.browse = plugin::browse_file;
	model_track_field.browse_types = L"*.png";
	text_field ( make_id ( "model_track_path" ), model_track_field, math::rect ( left, y, right - left, 24.0f ), L"C:\\shots\\plate.0001.png", icons::FOLDER, render::font::SMALL );
	y += 32.0f;

	for ( int32_t k = 0; k < 6; k++ ) {

		uint64_t id = make_id ( "model_track_button", k );
		math::rect box ( left + static_cast < float > ( k % 3 ) * ( third + 6.0f ), y + static_cast < float > ( k / 3 ) * ( tracking_button_height + 6.0f ), third, tracking_button_height );

		if ( button ( id, box, labels [ k ], 0, k == 5 && model_track.view ) )
			model_track_camera ( ops [ k ], k == 0 && model_track_field.length ? model_track_field.text : nullptr, -1.0, note );

		tip ( id, tips [ k ], box );

	}

	y += ( tracking_button_height + 6.0f ) * 2.0f + 4.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}