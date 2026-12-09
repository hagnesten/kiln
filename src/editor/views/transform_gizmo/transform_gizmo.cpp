#include "editor/views/transform_gizmo/transform_gizmo.h"
#include "editor/views/gizmo/gizmo.h"
#include "assets/select_modes/select_modes.h"
#include "base/math/math.h"
#include "base/writer/writer.h"

const wchar_t* const models::select_mode_tips [ 3 ] = { L"Vertex select: the box picks every vertex inside it", L"Edge select: the box keeps vertices joined by an edge to another picked vertex", L"Face select: the box keeps only whole faces" };

const wchar_t* const models::gizmo_mode_tips [ 3 ] = { L"Move gizmo: drag an axis handle to move the selection along it, Shift snaps to whole units", L"Turn gizmo: drag across an axis handle to turn the selection about that axis, Shift snaps to 15 degrees", L"Scale gizmo: drag an axis handle outward to grow the selection, inward to shrink it, Shift snaps to tenths" };

void models::gizmo_amounts ( int32_t mode, int32_t axis, math::vec2 delta, math::vec2 screen_axis, float pixels_per_unit, bool snap, float* offset, float* rotate, float& scale ) {

	offset [ 0 ] = offset [ 1 ] = offset [ 2 ] = 0.0f;
	rotate [ 0 ] = rotate [ 1 ] = rotate [ 2 ] = 0.0f;
	scale = 1.0f;

	if ( axis < 0 || axis > 2 )
		return;

	float along = delta.x * screen_axis.x + delta.y * screen_axis.y;
	float across = delta.x * -screen_axis.y + delta.y * screen_axis.x;

	if ( mode == 1 ) {

		float units = pixels_per_unit > 0.0f ? along / pixels_per_unit : 0.0f;

		offset [ axis ] = snap ? math::round ( units ) : units;

	} else if ( mode == 2 ) {

		float degrees = across * 0.5f;

		rotate [ axis ] = snap ? math::round ( degrees / 15.0f ) * 15.0f : degrees;

	} else if ( mode == 3 ) {

		float factor = base::max ( 0.05f, 1.0f + along / 100.0f );

		scale = snap ? base::max ( 0.1f, math::round ( factor * 10.0f ) / 10.0f ) : factor;

	}

}

bool models::editor::model_gizmo_axes ( math::rect view, math::vec2& origin, math::vec2* tips, float& reach ) const {

	float center [ 3 ];

	if ( model_gizmo_mode <= 0 || !( model_selection_center ( center ) || const_cast < editor* > ( this )->scene_gizmo_center ( center ) ) || !stage::project_point ( model_frame, view, center, origin ) )
		return false;

	reach = base::max ( model_camera.distance * transform_gizmo_reach, 0.001f );

	for ( int32_t a = 0; a < 3; a++ ) {

		float source [ 3 ] = { a == 0 ? 1.0f : 0.0f, a == 1 ? 1.0f : 0.0f, a == 2 ? 1.0f : 0.0f };
		float axis [ 3 ] = { source [ 0 ], source [ 2 ], -source [ 1 ] };
		float point [ 3 ] = { center [ 0 ] + axis [ 0 ] * reach, center [ 1 ] + axis [ 1 ] * reach, center [ 2 ] + axis [ 2 ] * reach };

		if ( !stage::project_point ( model_frame, view, point, tips [ a ] ) )
			tips [ a ] = origin;

	}

	return true;

}

bool models::editor::model_gizmo_input ( math::rect view, uint64_t viewport_id ) {

	math::vec2 origin;
	math::vec2 tips [ 3 ];
	float reach = 0.0f;

	if ( model_gizmo_axis >= 0 ) {

		if ( mouse_down ) {

			redraw ( 2 );

			return true;

		}

		float offset [ 3 ];
		float rotate [ 3 ];
		float scale = 1.0f;
		base::writer note;

		gizmo_amounts ( model_gizmo_mode, model_gizmo_axis, math::vec2 ( mouse.x - model_gizmo_from.x, mouse.y - model_gizmo_from.y ), model_gizmo_screen_axis, model_gizmo_pixels_per_unit, key_shift, offset, rotate, scale );
		model_gizmo_axis = -1;

		if ( offset [ 0 ] != 0.0f || offset [ 1 ] != 0.0f || offset [ 2 ] != 0.0f || rotate [ 0 ] != 0.0f || rotate [ 1 ] != 0.0f || rotate [ 2 ] != 0.0f || scale != 1.0f ) {

			if ( model_selection.empty ( ) && scene_links_of ( model_scene_pick ) )
				scene_gizmo_apply ( offset, rotate, scale, note );
			else
				model_transform_selection ( offset, rotate, scale, 0.0f, 0.0f, note );

			model_save_note = base::text ( note.text ( ) );

		}

		redraw ( 2 );

		return true;

	}

	if ( !press_event || active_id ( ) != viewport_id || key_control || !view.contains ( mouse ) || !model_gizmo_axes ( view, origin, tips, reach ) )
		return false;

	for ( int32_t a = 0; a < 3; a++ ) {

		float dx = tips [ a ].x - origin.x;
		float dy = tips [ a ].y - origin.y;
		float length = math::sqrt ( dx * dx + dy * dy );

		if ( length < 4.0f )
			continue;

		float ux = dx / length;
		float uy = dy / length;
		float mx = mouse.x - origin.x;
		float my = mouse.y - origin.y;
		float along = mx * ux + my * uy;
		float off = math::abs ( mx * -uy + my * ux );

		if ( along < length * 0.25f || along > length + transform_gizmo_grab * 1.5f || off > transform_gizmo_grab )
			continue;

		model_gizmo_axis = a;
		model_gizmo_from = mouse;
		model_gizmo_screen_axis = math::vec2 ( ux, uy );
		model_gizmo_pixels_per_unit = length / reach;
		redraw ( 2 );

		return true;

	}

	return false;

}

void models::editor::draw_transform_gizmo ( math::rect view ) {

	plugin::painter& c = paint ( );
	math::vec2 origin;
	math::vec2 tips [ 3 ];
	float reach = 0.0f;

	if ( !model_gizmo_axes ( view, origin, tips, reach ) )
		return;

	c.push_clip ( view );

	for ( int32_t a = 0; a < 3; a++ ) {

		render::color tint = render::rgb ( gizmo_colors [ a ] );
		bool live = model_gizmo_axis == a;
		math::vec2 tip = tips [ a ];

		if ( model_gizmo_axis >= 0 && !live )
			tint = tint.fade ( 0.3f );

		c.line ( origin, tip, live ? 3.0f : 2.0f, tint );

		if ( model_gizmo_mode == 1 )
			c.circle ( tip, 5.5f, tint );
		else if ( model_gizmo_mode == 2 )
			c.ring ( tip, 6.0f, 2.0f, 0.0f, 6.2832f, tint );
		else
			c.fill ( math::rect ( tip.x - 5.0f, tip.y - 5.0f, 10.0f, 10.0f ), 1.0f, tint );

	}

	c.circle ( origin, 3.0f, ink ( tone::INK ) );

	if ( model_gizmo_axis >= 0 ) {

		float offset [ 3 ];
		float rotate [ 3 ];
		float scale = 1.0f;
		base::writer label;

		gizmo_amounts ( model_gizmo_mode, model_gizmo_axis, math::vec2 ( mouse.x - model_gizmo_from.x, mouse.y - model_gizmo_from.y ), model_gizmo_screen_axis, model_gizmo_pixels_per_unit, key_shift, offset, rotate, scale );

		if ( model_gizmo_mode == 1 )
			label.fixed ( offset [ model_gizmo_axis ], 2 ).add ( L" units" );
		else if ( model_gizmo_mode == 2 )
			label.fixed ( rotate [ model_gizmo_axis ], 1 ).add ( L" degrees" );
		else
			label.add ( L"x" ).fixed ( scale, 2 );

		c.text ( label.text ( ), render::font::SMALL_STRONG, math::vec2 ( mouse.x + 14.0f, mouse.y - 12.0f ), render::rgb ( gizmo_colors [ model_gizmo_axis ] ) );

	}

	c.pop_clip ( );

}

void models::editor::draw_mode_shelf ( math::rect view ) {

	plugin::painter& c = paint ( );
	float total = mode_cell * 6.0f + mode_gap;
	math::rect strip ( math::round ( view.x + 10.0f ), math::round ( view.bottom ( ) - 10.0f - shading_height ), total, shading_height );

	if ( view.w < total + 40.0f || view.h < shading_height * 4.0f )
		return;

	c.outline ( math::rect ( strip.x, strip.y, mode_cell * 3.0f, strip.h ), shading_height * 0.5f, ink ( tone::PANEL ).fade ( 0.92f ), 1.0f, ink ( tone::LINE ) );
	c.outline ( math::rect ( strip.x + mode_cell * 3.0f + mode_gap, strip.y, mode_cell * 3.0f, strip.h ), shading_height * 0.5f, ink ( tone::PANEL ).fade ( 0.92f ), 1.0f, ink ( tone::LINE ) );

	for ( int32_t k = 0; k < 6; k++ ) {

		bool gizmo = k >= 3;
		int32_t slot = k % 3;
		math::rect cell ( strip.x + mode_cell * static_cast < float > ( k ) + ( gizmo ? mode_gap : 0.0f ), strip.y, mode_cell, strip.h );
		uint64_t id = make_id ( gizmo ? "kiln_gizmo_mode" : "kiln_select_mode", slot );
		plugin::widget& item = state ( id );
		bool picked = gizmo ? model_gizmo_mode == slot + 1 : model_select_mode == slot;

		if ( interact ( id, cell, item ) ) {

			if ( gizmo )
				model_gizmo_mode = model_gizmo_mode == slot + 1 ? 0 : slot + 1;
			else
				model_set_select_mode ( slot );

			redraw ( 2 );

		}

		math::rect pill ( cell.x + 2.0f, cell.y + 2.0f, cell.w - 4.0f, cell.h - 4.0f );

		if ( picked )
			c.fill ( pill, pill.h * 0.5f, ink ( tone::ACCENT ) );
		else if ( item.hover > 0.5f )
			c.fill ( pill, pill.h * 0.5f, ink ( tone::HOVER ) );

		render::color glyph = picked ? ink ( tone::ACCENT_INK ) : ink ( tone::INK_SOFT );
		math::vec2 m = cell.center ( );

		if ( !gizmo && slot == 0 ) {

			c.fill ( math::rect ( m.x - 2.5f, m.y - 2.5f, 5.0f, 5.0f ), 1.0f, glyph );

		} else if ( !gizmo && slot == 1 ) {

			c.line ( math::vec2 ( m.x - 5.0f, m.y + 4.0f ), math::vec2 ( m.x + 5.0f, m.y - 4.0f ), 1.5f, glyph );
			c.fill ( math::rect ( m.x - 7.0f, m.y + 2.0f, 4.0f, 4.0f ), 1.0f, glyph );
			c.fill ( math::rect ( m.x + 3.0f, m.y - 6.0f, 4.0f, 4.0f ), 1.0f, glyph );

		} else if ( !gizmo ) {

			c.line ( math::vec2 ( m.x - 6.0f, m.y + 5.0f ), math::vec2 ( m.x + 6.0f, m.y + 5.0f ), 1.5f, glyph );
			c.line ( math::vec2 ( m.x + 6.0f, m.y + 5.0f ), math::vec2 ( m.x, m.y - 6.0f ), 1.5f, glyph );
			c.line ( math::vec2 ( m.x, m.y - 6.0f ), math::vec2 ( m.x - 6.0f, m.y + 5.0f ), 1.5f, glyph );
			c.circle ( math::vec2 ( m.x, m.y + 1.5f ), 2.0f, glyph );

		} else if ( slot == 0 ) {

			c.line ( math::vec2 ( m.x - 6.0f, m.y ), math::vec2 ( m.x + 6.0f, m.y ), 1.5f, glyph );
			c.line ( math::vec2 ( m.x, m.y - 6.0f ), math::vec2 ( m.x, m.y + 6.0f ), 1.5f, glyph );
			c.circle ( math::vec2 ( m.x + 6.0f, m.y ), 1.8f, glyph );
			c.circle ( math::vec2 ( m.x - 6.0f, m.y ), 1.8f, glyph );
			c.circle ( math::vec2 ( m.x, m.y + 6.0f ), 1.8f, glyph );
			c.circle ( math::vec2 ( m.x, m.y - 6.0f ), 1.8f, glyph );

		} else if ( slot == 1 ) {

			c.ring ( m, 5.5f, 1.5f, 0.6f, 5.6f, glyph );
			c.circle ( math::vec2 ( m.x + 5.5f, m.y - 1.0f ), 1.8f, glyph );

		} else {

			c.line ( math::vec2 ( m.x - 5.0f, m.y + 5.0f ), math::vec2 ( m.x + 4.0f, m.y - 4.0f ), 1.5f, glyph );
			c.fill ( math::rect ( m.x + 2.0f, m.y - 7.0f, 5.0f, 5.0f ), 1.0f, glyph );
			c.fill ( math::rect ( m.x - 7.0f, m.y + 3.0f, 3.0f, 3.0f ), 0.5f, glyph );

		}

		tip ( id, gizmo ? gizmo_mode_tips [ slot ] : select_mode_tips [ slot ], cell );

	}

}