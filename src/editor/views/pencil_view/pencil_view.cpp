#include "editor/views/pencil_view/pencil_view.h"
#include "editor/tools/pencil/pencil.h"
#include "editor/tools/material_slots/material_slots.h"
#include "render/camera/camera.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::editor::draw_pencil ( math::rect view ) {

	if ( model_strokes.empty ( ) && !model_pencil_drawing )
		return;

	plugin::painter& c = paint ( );
	float matrix [ 16 ];
	float eye [ 3 ];
	float half_sine = 0.0f;
	float half_cosine = 1.0f;

	render::orbit_matrix ( model_camera, view.w / base::max ( view.h, 1.0f ), 1.0f, 100000.0f, matrix, eye );
	math::sin_cos ( model_camera.field * 0.5f, half_sine, half_cosine );

	float per_unit = view.h * half_cosine / base::max ( 2.0f * half_sine, 1e-6f );

	auto draw_one = [ & ] ( const auto& stroke ) {

		math::vec2 previous;
		bool has_previous = false;
		float first [ 3 ] = { stroke.points.count ( ) >= 3 ? stroke.points [ 0 ] : 0.0f, stroke.points.count ( ) >= 3 ? stroke.points [ 2 ] : 0.0f, stroke.points.count ( ) >= 3 ? -stroke.points [ 1 ] : 0.0f };
		float depth = base::max ( math::sqrt ( ( first [ 0 ] - eye [ 0 ] ) * ( first [ 0 ] - eye [ 0 ] ) + ( first [ 1 ] - eye [ 1 ] ) * ( first [ 1 ] - eye [ 1 ] ) + ( first [ 2 ] - eye [ 2 ] ) * ( first [ 2 ] - eye [ 2 ] ) ), 1e-3f );
		float width = base::clamp ( stroke.thickness * per_unit / depth, 1.0f, 64.0f );
		render::color tint ( stroke.color [ 0 ], stroke.color [ 1 ], stroke.color [ 2 ], 1.0f );

		if ( stroke.filled && stroke.points.count ( ) >= 9 ) {

			base::list < math::vec2 > outline;
			float top = 1e30f;
			float bottom = -1e30f;
			float most_left = 1e30f;
			float most_right = -1e30f;
			bool whole = true;
			assets::pencil_line shade;
			const loader::picture* picture = stroke.fill_style == 3 ? pencil_fill_picture ( stroke.fill_picture.get ( ) ) : nullptr;

			shade.fill_style = stroke.fill_style;
			shade.fill_angle = stroke.fill_angle;

			for ( int32_t k = 0; k < 3; k++ ) {

				shade.color [ k ] = stroke.color [ k ];
				shade.fill_second [ k ] = stroke.fill_second [ k ];

			}

			for ( int32_t p = 0; p + 2 < stroke.points.count ( ) && whole; p += 3 ) {

				float point [ 3 ] = { stroke.points [ static_cast < size_t > ( p ) ], stroke.points [ static_cast < size_t > ( p + 2 ) ], -stroke.points [ static_cast < size_t > ( p + 1 ) ] };
				math::vec2 at;

				whole = stage::project_point ( model_frame, view, point, at );
				outline.push ( at );
				top = base::min ( top, at.y );
				bottom = base::max ( bottom, at.y );
				most_left = base::min ( most_left, at.x );
				most_right = base::max ( most_right, at.x );

			}

			float span_w = base::max ( most_right - most_left, 1.0f );
			float span_h = base::max ( bottom - top, 1.0f );
			float shape_top = top;

			top = base::max ( math::floor ( top ), view.y );
			bottom = base::min ( bottom, view.bottom ( ) );

			for ( float row = top; whole && row < bottom; row += 1.0f ) {

				float crossings [ 32 ];
				int32_t found = 0;
				float middle = row + 0.5f;

				for ( int32_t i = 0; i < outline.count ( ) && found < 32; i++ ) {

					math::vec2 a = outline [ static_cast < size_t > ( i ) ];
					math::vec2 b = outline [ static_cast < size_t > ( ( i + 1 ) % outline.count ( ) ) ];

					if ( ( a.y <= middle ) == ( b.y <= middle ) )
						continue;

					crossings [ found++ ] = a.x + ( b.x - a.x ) * ( middle - a.y ) / ( b.y - a.y );

				}

				for ( int32_t i = 1; i < found; i++ )
					for ( int32_t k = i; k > 0 && crossings [ k ] < crossings [ k - 1 ]; k-- ) {

						float swap = crossings [ k ];

						crossings [ k ] = crossings [ k - 1 ];
						crossings [ k - 1 ] = swap;

					}

				for ( int32_t i = 0; i + 1 < found; i += 2 ) {

					if ( shade.fill_style <= 0 ) {

						c.fill ( math::rect ( crossings [ i ], row, crossings [ i + 1 ] - crossings [ i ], 1.0f ), 0.0f, tint );

						continue;

					}

					for ( float from = crossings [ i ], to = 0.0f; from < crossings [ i + 1 ]; from = to ) {

						to = base::min ( math::floor ( from / 3.0f ) * 3.0f + 3.0f, crossings [ i + 1 ] );
						float rgb [ 3 ];

						assets::pencil_fill_shade ( shade, ( ( from + to ) * 0.5f - most_left ) / span_w, 1.0f - ( middle - shape_top ) / span_h, picture, rgb );
						c.fill ( math::rect ( from, row, to - from, 1.0f ), 0.0f, render::color ( rgb [ 0 ], rgb [ 1 ], rgb [ 2 ], 1.0f ) );

					}

				}

			}

		}

		for ( int32_t p = 0; p + 2 < stroke.points.count ( ); p += 3 ) {

			float point [ 3 ] = { stroke.points [ static_cast < size_t > ( p ) ], stroke.points [ static_cast < size_t > ( p + 2 ) ], -stroke.points [ static_cast < size_t > ( p + 1 ) ] };
			math::vec2 at;

			if ( !stage::project_point ( model_frame, view, point, at ) ) {

				has_previous = false;

				continue;

			}

			if ( has_previous )
				c.line ( previous, at, width, tint );

			c.circle ( at, width * 0.5f, tint );
			previous = at;
			has_previous = true;

		}

	};

	c.push_clip ( view );

	base::list < assets::pencil_line > lines;

	pencil_lines ( model_scene_time, lines );

	for ( const assets::pencil_line& line : lines )
		draw_one ( line );

	if ( model_pencil_drawing )
		draw_one ( model_pencil_live );

	c.pop_clip ( );

}

bool models::editor::pencil_input ( math::rect view, uint64_t viewport_id ) {

	if ( !model_pencil_on || key_alt )
		return false;

	if ( model_pencil_erasing ) {

		float point [ 3 ];

		if ( !mouse_down || active_id ( ) != viewport_id || !view.contains ( mouse ) )
			return mouse_down && active_id ( ) == viewport_id;

		if ( pencil_point_from_screen ( mouse, view, point ) && pencil_erase_at ( point, model_pencil_thickness * 4.0f ) )
			model_save_note = base::text ( base::writer ( ).add ( L"Rubbed out part of the drawing; " ).number ( model_strokes.count ( ) ).add ( L" strokes are left" ).text ( ) );

		return true;

	}

	if ( press_event && active_id ( ) == viewport_id && view.contains ( mouse ) ) {

		float point [ 3 ];

		model_pencil_live = pencil_stroke ( );
		model_pencil_live.layer = model_pencil_layer;
		model_pencil_live.thickness = model_pencil_thickness;

		for ( int32_t k = 0; k < 3; k++ )
			model_pencil_live.color [ k ] = model_pencil_color [ k ];

		if ( pencil_point_from_screen ( mouse, view, point ) )
			for ( float value : point )
				model_pencil_live.points.push ( value );

		model_pencil_drawing = true;
		model_pencil_last = mouse;
		redraw ( 2 );

		return true;

	}

	if ( !model_pencil_drawing )
		return false;

	if ( mouse_down ) {

		float moved = math::abs ( mouse.x - model_pencil_last.x ) + math::abs ( mouse.y - model_pencil_last.y );
		float point [ 3 ];

		if ( moved >= pencil_spacing && model_pencil_live.points.count ( ) / 3 < pencil_point_limit && pencil_point_from_screen ( mouse, view, point ) ) {

			for ( float value : point )
				model_pencil_live.points.push ( value );

			model_pencil_last = mouse;
			redraw ( 2 );

		}

		return true;

	}

	model_pencil_drawing = false;

	if ( model_pencil_live.points.count ( ) >= 6 && model_strokes.count ( ) < pencil_stroke_limit ) {

		model_pencil_live.frame = model_pencil_keyed ? static_cast < int32_t > ( math::floor ( model_scene_time + 0.5f ) ) : -1;
		model_pencil_live.filled = model_pencil_fill;
		model_pencil_live.fill_style = model_pencil_fill_style;
		model_pencil_live.fill_angle = model_pencil_fill_angle;
		model_pencil_live.fill_picture = model_pencil_fill_picture;

		for ( int32_t k = 0; k < 3; k++ )
			model_pencil_live.fill_second [ k ] = model_pencil_fill_second [ k ];

		model_strokes.push ( model_pencil_live );
		model_scene_revision++;
		model_save_note = base::text ( base::writer ( ).add ( L"Drew a stroke of " ).number ( model_pencil_live.points.count ( ) / 3 ).add ( L" points on " ).add ( model_pencil_live.layer.get ( ) ).text ( ) );

	}

	redraw ( 2 );

	return true;

}

float models::editor::draw_pencil_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;
	int32_t shown = 0;

	for ( int32_t s = 0; s < model_strokes.count ( ); s++ )
		shown += pencil_shown ( s ) ? 1 : 0;

	if ( !model_pencil_layer_field.length )
		set_field_text ( model_pencil_layer_field, model_pencil_layer.get ( ) );

	if ( !model_pencil_thickness_field.length )
		set_field_text ( model_pencil_thickness_field, base::writer ( ).fixed ( model_pencil_thickness, 2 ).text ( ) );

	y = section ( left, right, y, L"GREASE PENCIL", base::writer ( ).number ( shown ).add ( L" of " ).number ( model_strokes.count ( ) ).add ( L" strokes shown" ).text ( ) );
	y += c.paragraph ( L"Drag in the viewport to draw on a sheet through the 3D cursor, facing you. Alt+click moves the cursor; turn drawing off to orbit.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	const wchar_t* captions [ 3 ] = { L"layer", L"color", L"thickness" };
	plugin::field* fields [ 3 ] = { &model_pencil_layer_field, &model_pencil_color_field, &model_pencil_thickness_field };
	const wchar_t* hints [ 3 ] = { L"Lines", L"1a1a1e", L"0.40" };
	bool entered = false;

	for ( int32_t f = 0; f < 3; f++ ) {

		float fx = left + static_cast < float > ( f ) * ( third + 6.0f );

		c.text ( captions [ f ], render::font::TINY, math::vec2 ( fx, y + 6.0f ), ink ( tone::INK_SOFT ) );
		entered = text_field ( make_id ( "model_pencil_field", f ), *fields [ f ], math::rect ( fx, y + 12.0f, third, 24.0f ), hints [ f ], 0, render::font::SMALL ) || entered;

	}

	if ( entered ) {

		double thickness = 0.0;

		base::parse_real ( model_pencil_thickness_field.text, thickness );
		model_pencil ( L"set", nullptr, model_pencil_layer_field.text, model_pencil_color_field.length ? model_pencil_color_field.text : nullptr, thickness, -1, note );

	}

	y += 44.0f;

	float x = left;
	const wchar_t* chips [ 2 ] = { L"Every frame", L"Key to this frame" };
	const wchar_t* chip_tips [ 2 ] = { L"New strokes show on every frame", L"New strokes belong to the current frame and show until the layer's next drawn frame" };

	for ( int32_t k = 0; k < 2; k++ ) {

		float chip_w = math::ceil ( chip_width ( chips [ k ] ) );
		uint64_t id = make_id ( "model_pencil_keyed", k );
		math::rect box ( x, y, chip_w, 22.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, chips [ k ], model_pencil_keyed == ( k == 1 ), true ) )
			model_pencil ( k ? L"keyed" : L"unkeyed", nullptr, nullptr, nullptr, 0.0, -1, note );

		tip ( id, chip_tips [ k ], box );
		x += chip_w + 4.0f;

	}

	y += 26.0f;
	x = left;

	const wchar_t* modes [ 3 ] = { L"Fill shapes", L"Eraser", L"On surface" };
	const wchar_t* mode_tips [ 3 ] = { L"New strokes close into shapes filled with their color", L"Drag over strokes in the viewport to rub parts of them out; the radius is four times the thickness", L"Strokes land on the model or a scene object where the pointer is over one, lifted by half their thickness" };

	for ( int32_t k = 0; k < 3; k++ ) {

		float chip_w = math::ceil ( chip_width ( modes [ k ] ) );
		uint64_t id = make_id ( "model_pencil_mode", k );
		math::rect box ( x, y, chip_w, 22.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, modes [ k ], k == 2 ? model_pencil_surface : k ? model_pencil_erasing : model_pencil_fill, true ) )
			model_pencil ( k == 2 ? L"surface" : k ? L"eraser" : L"fill", nullptr, nullptr, nullptr, 0.0, -1, note );

		tip ( id, mode_tips [ k ], box );
		x += chip_w + 4.0f;

	}

	y += 26.0f;
	x = left;

	const wchar_t* fill_tips [ assets::pencil_fill_style_count ] = { L"Fill shapes with the stroke color", L"Blend in a straight line from the stroke color to the second color, turned by the angle", L"Blend from the middle of the shape out to the second color", L"Fill shapes with the picture below" };
	const wchar_t* fill_chips [ assets::pencil_fill_style_count ] = { L"Flat", L"Linear", L"Radial", L"Picture" };

	c.text ( L"FILL", render::font::TINY, math::vec2 ( x, y + 11.0f ), ink ( tone::INK_SOFT ) );
	x += 34.0f;

	for ( int32_t k = 0; k < assets::pencil_fill_style_count; k++ ) {

		float chip_w = math::ceil ( chip_width ( fill_chips [ k ] ) );
		uint64_t id = make_id ( "model_pencil_fill_style", k );
		math::rect box ( x, y, chip_w, 22.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, fill_chips [ k ], model_pencil_fill && model_pencil_fill_style == k, true ) )
			pencil_fill_op ( assets::pencil_fill_style_names [ k ], nullptr, k == 3 && model_pencil_picture_field.length ? model_pencil_picture_field.text : nullptr, -1, note );

		tip ( id, fill_tips [ k ], box );
		x += chip_w + 4.0f;

	}

	y += 26.0f;

	if ( !model_pencil_picture_field.length && !model_pencil_fill_picture.empty ( ) )
		set_field_text ( model_pencil_picture_field, model_pencil_fill_picture.get ( ) );

	model_pencil_picture_field.browse = plugin::browse_file;
	model_pencil_picture_field.browse_types = L"*.png;*.jpg;*.jpeg";

	const wchar_t* fill_captions [ 2 ] = { L"second color", L"angle" };
	plugin::field* fill_fields [ 2 ] = { &model_pencil_second_field, &model_pencil_angle_field };
	const wchar_t* fill_hints [ 2 ] = { L"ffffff", L"0" };
	bool fill_entered = false;
	float picture_x = left + 2.0f * ( third + 6.0f );

	for ( int32_t f = 0; f < 2; f++ ) {

		float fx = left + static_cast < float > ( f ) * ( third + 6.0f );

		c.text ( fill_captions [ f ], render::font::TINY, math::vec2 ( fx, y + 6.0f ), ink ( tone::INK_SOFT ) );
		fill_entered = text_field ( make_id ( "model_pencil_fill_field", f ), *fill_fields [ f ], math::rect ( fx, y + 12.0f, third, 24.0f ), fill_hints [ f ], 0, render::font::SMALL ) || fill_entered;

	}

	c.text ( L"picture", render::font::TINY, math::vec2 ( picture_x, y + 6.0f ), ink ( tone::INK_SOFT ) );

	bool picture_entered = text_field ( make_id ( "model_pencil_picture" ), model_pencil_picture_field, math::rect ( picture_x, y + 12.0f, right - picture_x, 24.0f ), L".png or .jpg", icons::FOLDER, render::font::SMALL );

	if ( fill_entered && model_pencil_fill_style > 0 )
		pencil_fill_op ( assets::pencil_fill_style_names [ model_pencil_fill_style ], model_pencil_second_field.length ? model_pencil_second_field.text : nullptr, model_pencil_fill_style == 1 && model_pencil_angle_field.length ? model_pencil_angle_field.text : nullptr, -1, note );

	if ( picture_entered && model_pencil_picture_field.length )
		pencil_fill_op ( L"picture", nullptr, model_pencil_picture_field.text, -1, note );

	y += 46.0f;

	const wchar_t* labels [ 3 ] = { L"Clear layer", L"To mesh", L"Stop" };
	const wchar_t* tips [ 3 ] = { L"Erase every stroke on this layer", L"Make a scene object from the strokes shown now", L"Stop drawing so dragging orbits again" };
	const uint32_t glyphs [ 3 ] = { icons::CLOSE, icons::LAYERS, icons::CHECK };

	for ( int32_t b = 0; b < 3; b++ ) {

		uint64_t id = make_id ( "model_pencil_button", b );
		math::rect box ( left + static_cast < float > ( b ) * ( third + 6.0f ), y, third, 28.0f );

		if ( button ( id, box, labels [ b ], glyphs [ b ], b == 2 ) ) {

			if ( b == 0 )
				model_pencil ( L"clear", nullptr, model_pencil_layer.get ( ), nullptr, 0.0, -1, note );
			else if ( b == 1 )
				model_pencil ( L"convert", nullptr, nullptr, nullptr, 0.0, -1, note );
			else
				model_pencil ( L"off", nullptr, nullptr, nullptr, 0.0, -1, note );

		}

		tip ( id, tips [ b ], box );

	}

	y += 40.0f;
	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}