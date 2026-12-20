#include "editor/views/sculpt_tools/sculpt_tools.h"
#include "assets/sculpt/sculpt.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const wchar_t* const models::sculpt_alpha_tips [ 7 ] = {
	L"A plain round brush",
	L"Breaks the stroke up with soft noise, for skin and stone",
	L"A square stamp with soft edges",
	L"Only the rim of the brush, for rings and craters",
	L"Parallel ridges across the brush",
	L"A grid of small round bumps",
	L"The picture loaded below: white parts sculpt fully, black parts not at all"
};

const wchar_t* const models::sculpt_method_tips [ 5 ] = {
	L"Dabs spread evenly along the stroke",
	L"A dab at every pointer move, so fast strokes leave gaps",
	L"Keeps adding while the button is held, even without moving",
	L"Scripted strokes only: one straight line from the first point to the last",
	L"Scripted strokes only: one dab at the first point, sized by the distance to the last"
};

void models::sculpt_label ( const wchar_t* name, base::writer& out ) {

	for ( const wchar_t* at = name; at && *at; at++ )
		out.add ( at == name && *at >= L'a' && *at <= L'z' ? static_cast < wchar_t > ( *at - L'a' + L'A' ) : ( *at == L'_' ? L' ' : *at ) );

}

void models::editor::draw_sculpt_tools ( math::rect area ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float y = area.y + 10.0f;
	base::writer note;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.bottom ( ) - 1.0f, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.push_clip ( area );
	c.text ( L"Sculpt", render::font::UI_STRONG, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, 80.0f );
	c.text ( L"Drag on the mesh, Shift inverts", render::font::SMALL, math::vec2 ( left + 64.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left - 94.0f );

	if ( icon_button ( make_id ( "model_sculpt_close" ), math::vec2 ( right - 10.0f, y + row_h * 0.5f ), 22.0f, icons::CLOSE, 10.0f, L"Leave sculpt mode" ) ) {

		model_sculpt_on = false;
		redraw ( 2 );
		c.pop_clip ( );

		return;

	}

	y += row_h + 6.0f;

	int32_t columns = 3;
	float gap = 4.0f;
	float width = ( right - left - gap * static_cast < float > ( columns - 1 ) ) / static_cast < float > ( columns );

	for ( int32_t k = 0; k < assets::sculpt_brush_count; k++ ) {

		int32_t row = k / columns;
		int32_t column = k % columns;
		math::rect cell ( left + static_cast < float > ( column ) * ( width + gap ), y + static_cast < float > ( row ) * ( sculpt_brush_button_height + gap ), width, sculpt_brush_button_height );
		base::writer label;

		sculpt_label ( assets::sculpt_brush_names [ k ], label );

		if ( button ( make_id ( "model_sculpt_brush", k ), cell, label.text ( ), 0, model_sculpt_brush == k ) ) {

			model_sculpt_brush = k;
			redraw ( 2 );

		}

		if ( over ( cell ) )
			tip ( make_id ( "model_sculpt_brush_tip", k ), assets::sculpt_brush_abouts [ k ], cell );

	}

	int32_t brush_rows = ( assets::sculpt_brush_count + columns - 1 ) / columns;

	y += ( sculpt_brush_button_height + gap ) * static_cast < float > ( brush_rows ) + 4.0f;
	c.text ( L"Radius in pixels, strength 0 to 1, symmetry", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_SOFT ), render::align::LEFT, right - left );
	y += row_h + 2.0f;

	math::rect radius_area ( left, y, 64.0f, 24.0f );
	math::rect strength_area ( radius_area.right ( ) + 8.0f, y, 64.0f, 24.0f );

	text_field ( make_id ( "model_sculpt_radius" ), model_sculpt_radius_field, radius_area, L"36", icons::ZOOM_IN, render::font::MONO );
	text_field ( make_id ( "model_sculpt_strength" ), model_sculpt_strength_field, strength_area, L"0.5", icons::GAUGE, render::font::MONO );

	const wchar_t* axes [ 3 ] = { L"X", L"Y", L"Z" };
	const wchar_t* axis_tips [ 3 ] = { L"Mirror every dab across the x plane (front and back); combine axes for up to eight copies", L"Mirror every dab across the y plane (left and right)", L"Mirror every dab across the z plane (top and bottom)" };
	float x = strength_area.right ( ) + 12.0f;
	int32_t axes_on = ( model_sculpt_symmetry & 7 ) | ( model_sculpt_mirror >= 0 && model_sculpt_mirror < 3 ? 1 << model_sculpt_mirror : 0 );

	for ( int32_t k = 0; k < 3 && x + 28.0f <= right; k++ ) {

		math::rect cell ( x, y, 28.0f, 24.0f );

		if ( button ( make_id ( "model_sculpt_mirror", k ), cell, axes [ k ], 0, ( axes_on >> k ) & 1 ) ) {

			model_sculpt_symmetry = axes_on ^ ( 1 << k );
			model_sculpt_mirror = -1;
			redraw ( 2 );

		}

		if ( over ( cell ) )
			tip ( make_id ( "model_sculpt_mirror_tip", k ), axis_tips [ k ], cell );

		x += 32.0f;

	}

	y += 32.0f;

	auto chip_row = [ & ] ( const wchar_t* caption, const char* name, const wchar_t* const* labels, const wchar_t* const* tips, int32_t count, int32_t picked ) {

		int32_t hit = -1;

		c.text ( caption, render::font::TINY, math::vec2 ( left, y + sculpt_chip * 0.5f ), ink ( tone::INK_FAINT ) );
		x = left + 52.0f;

		for ( int32_t k = 0; k < count; k++ ) {

			base::writer label;

			sculpt_label ( labels [ k ], label );

			float chip_w = math::ceil ( chip_width ( label.text ( ) ) );
			uint64_t id = make_id ( name, k );
			math::rect box ( x, y, chip_w, sculpt_chip );

			if ( x + chip_w > right && x > left + 52.0f ) {

				x = left + 52.0f;
				y += sculpt_chip + 4.0f;
				box = math::rect ( x, y, chip_w, sculpt_chip );

			}

			c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

			if ( gauge_chip ( id, box, label.text ( ), picked == k, true ) )
				hit = k;

			tip ( id, tips [ k ], box );
			x += chip_w + 4.0f;

		}

		y += sculpt_chip + 6.0f;

		return hit;

	};

	int32_t alpha = chip_row ( L"ALPHA", "model_sculpt_alpha", assets::sculpt_alpha_names, sculpt_alpha_tips, assets::sculpt_alpha_count, model_sculpt_alpha );

	if ( alpha >= 0 )
		model_sculpt_options ( L"alpha", assets::sculpt_alpha_names [ alpha ], note );

	float load_w = 64.0f;
	float field_w = right - left - 52.0f - load_w - 4.0f;
	uint64_t load_id = make_id ( "model_sculpt_alpha_load" );
	math::rect load_box ( left + 52.0f + field_w + 4.0f, y, load_w, sculpt_chip + 2.0f );

	if ( !model_sculpt_alpha_field.length && !model_sculpt_alpha_path.empty ( ) )
		set_field_text ( model_sculpt_alpha_field, model_sculpt_alpha_path.get ( ) );

	model_sculpt_alpha_field.browse = plugin::browse_file;
	model_sculpt_alpha_field.browse_types = L"*.png;*.jpg;*.jpeg";
	c.text ( L"IMAGE", render::font::TINY, math::vec2 ( left, y + sculpt_chip * 0.5f + 1.0f ), ink ( tone::INK_FAINT ) );

	bool entered = text_field ( make_id ( "model_sculpt_alpha_path" ), model_sculpt_alpha_field, math::rect ( left + 52.0f, y, field_w, sculpt_chip + 2.0f ), L"Alpha picture .png or .jpg", icons::FOLDER, render::font::SMALL );

	if ( ( button ( load_id, load_box, L"Load", 0, false ) || entered ) && model_sculpt_alpha_field.length )
		model_sculpt_options ( L"alpha_image", model_sculpt_alpha_field.text, note );

	tip ( load_id, L"Use this picture as the brush alpha: it is laid across the brush, white sculpts fully and black not at all", load_box );
	y += sculpt_chip + 10.0f;

	int32_t method = chip_row ( L"STROKE", "model_sculpt_method", assets::sculpt_method_names, sculpt_method_tips, assets::sculpt_method_count, model_sculpt_method );

	if ( method >= 0 )
		model_sculpt_options ( L"method", assets::sculpt_method_names [ method ], note );

	const wchar_t* toggle_names [ 2 ] = { L"face set only", L"dyntopo" };
	const wchar_t* toggle_tips [ 2 ] = { L"Brushes only change the face set under the pointer; paint sets with the Face set brush", L"While you sculpt, split the edges under the brush that are longer than the detail size and remove sliver edges under a tenth of it, so the stroke works on the new detail" };
	int32_t toggled = chip_row ( L"LIMIT", "model_sculpt_toggle", toggle_names, toggle_tips, 2, -1 );

	if ( toggled == 0 )
		model_sculpt_options ( L"face_set_only", model_sculpt_face_set_only ? L"off" : L"on", note );
	else if ( toggled == 1 )
		model_sculpt_options ( L"dyntopo", model_sculpt_dyntopo ? L"off" : L"on", note );

	float state_x = x + 6.0f;
	base::writer state;

	if ( model_sculpt_dyntopo )
		state.add ( L"detail " ).fixed ( model_sculpt_detail, 2 );
	else
		state.add ( model_sculpt_face_set_only ? L"sets on" : L"sets off" );

	c.text ( state.text ( ), render::font::SMALL, math::vec2 ( state_x, y - sculpt_chip * 0.5f - 6.0f ), ink ( tone::ACCENT ), render::align::LEFT, right - state_x );

	const wchar_t* mask_names [ 5 ] = { L"clear mask", L"invert", L"fill", L"new set", L"clear sets" };
	const wchar_t* mask_ops [ 5 ] = { L"clear", L"invert", L"fill", L"next_set", L"clear_sets" };
	const wchar_t* mask_tips [ 5 ] = { L"Remove the whole mask", L"Masked parts become free and free parts masked", L"Mask everything, then erase where you want to work", L"The Face set brush paints a fresh set from now on", L"Put every vertex back in one face set" };
	int32_t mask = chip_row ( L"MASK", "model_sculpt_mask_op", mask_names, mask_tips, 5, -1 );

	if ( mask >= 0 )
		model_sculpt_mask_op ( mask_ops [ mask ], note );

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	c.pop_clip ( );

}