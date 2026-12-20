#include "editor/views/transform_gizmo/transform_gizmo.h"
#include "editor/views/gizmo/gizmo.h"
#include "editor/tools/transform/transform.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"
#include "assets/select_modes/select_modes.h"
#include "base/math/math.h"
#include "base/writer/writer.h"

const wchar_t* const models::select_mode_tips [ 3 ] = { L"Vertex select: the box picks every vertex inside it", L"Edge select: the box keeps vertices joined by an edge to another picked vertex", L"Face select: the box keeps only whole faces" };

const wchar_t* const models::gizmo_mode_tips [ 3 ] = { L"Move gizmo: drag an axis handle to move the selection along it, Shift snaps to whole units", L"Turn gizmo: drag across an axis handle to turn the selection about that axis, Shift snaps to 15 degrees", L"Scale gizmo: drag an axis handle outward to grow the selection, inward to shrink it, Shift snaps to tenths" };

const wchar_t* const models::gizmo_space_names [ 2 ] = { L"Global", L"Local" };

const wchar_t* const models::gizmo_pivot_names [ gizmo_pivot_count ] = { L"Median", L"Bounds", L"Origin", L"Cursor", L"Each" };

void models::editor::model_gizmo_frame ( float* axes ) {

	for ( int32_t k = 0; k < 9; k++ )
		axes [ k ] = k % 4 == 0 ? 1.0f : 0.0f;

	if ( model_gizmo_space != 1 )
		return;

	if ( !model_selection.empty ( ) ) {

		float normal [ 3 ] = { };
		int32_t used = 0;

		for ( int32_t v : model_selection ) {

			if ( v < 0 || v >= model_mesh.vertices.count ( ) )
				continue;

			const float* n = model_mesh.vertices [ static_cast < size_t > ( v ) ].normal;

			used++;

			normal [ 0 ] += n [ 0 ];
			normal [ 1 ] -= n [ 2 ];
			normal [ 2 ] += n [ 1 ];

		}

		float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

		if ( length < 1e-6f || length < 0.2f * static_cast < float > ( used ) )
			return;

		float z [ 3 ] = { normal [ 0 ] / length, normal [ 1 ] / length, normal [ 2 ] / length };
		float helper [ 3 ] = { math::abs ( z [ 2 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f, math::abs ( z [ 2 ] ) < 0.9f ? 1.0f : 0.0f };
		float x [ 3 ] = { helper [ 1 ] * z [ 2 ] - helper [ 2 ] * z [ 1 ], helper [ 2 ] * z [ 0 ] - helper [ 0 ] * z [ 2 ], helper [ 0 ] * z [ 1 ] - helper [ 1 ] * z [ 0 ] };
		float x_length = math::sqrt ( x [ 0 ] * x [ 0 ] + x [ 1 ] * x [ 1 ] + x [ 2 ] * x [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			x [ k ] /= base::max ( x_length, 1e-9f );

		float y [ 3 ] = { z [ 1 ] * x [ 2 ] - z [ 2 ] * x [ 1 ], z [ 2 ] * x [ 0 ] - z [ 0 ] * x [ 2 ], z [ 0 ] * x [ 1 ] - z [ 1 ] * x [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ ) {

			axes [ k ] = x [ k ];
			axes [ 3 + k ] = y [ k ];
			axes [ 6 + k ] = z [ k ];

		}

		return;

	}

	if ( model_scene_pick.kind != scene_kind::OBJECT && model_scene_pick.kind != scene_kind::EMPTY )
		return;

	scene_matrix world;

	scene_world ( model_scene_pick, world );

	for ( int32_t c = 0; c < 3; c++ ) {

		float length = math::sqrt ( world.m [ c ] * world.m [ c ] + world.m [ 4 + c ] * world.m [ 4 + c ] + world.m [ 8 + c ] * world.m [ 8 + c ] );

		for ( int32_t r = 0; r < 3; r++ )
			axes [ c * 3 + r ] = world.m [ r * 4 + c ] / base::max ( length, 1e-9f );

	}

}

bool models::editor::model_gizmo_pivot_point ( float* source ) {

	if ( model_gizmo_pivot == 3 ) {

		for ( int32_t k = 0; k < 3; k++ )
			source [ k ] = model_cursor_point [ k ];

		return true;

	}

	if ( model_selection.empty ( ) || model_gizmo_pivot == 0 )
		return false;

	if ( model_gizmo_pivot == 2 ) {

		source [ 0 ] = source [ 1 ] = source [ 2 ] = 0.0f;

		return true;

	}

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t v : model_selection ) {

		if ( v < 0 || v >= model_mesh.vertices.count ( ) )
			continue;

		const float* p = model_mesh.vertices [ static_cast < size_t > ( v ) ].position;
		float s [ 3 ] = { p [ 0 ], -p [ 2 ], p [ 1 ] };

		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], s [ k ] );
			high [ k ] = base::max ( high [ k ], s [ k ] );

		}

	}

	if ( low [ 0 ] > high [ 0 ] )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		source [ k ] = ( low [ k ] + high [ k ] ) * 0.5f;

	return true;

}

bool models::editor::model_gizmo_apply ( int32_t axis, float amount, base::writer& note ) {

	if ( axis < 0 || axis > 2 || model_gizmo_mode < 1 ) {

		note.add ( L"Turn the gizmo on and pick an axis: 0 x, 1 y, 2 z." );

		return false;

	}

	float axes [ 9 ];
	float offset [ 3 ] = { };
	float rotate [ 3 ] = { };
	float scale = model_gizmo_mode == 3 ? amount : 1.0f;

	model_gizmo_frame ( axes );

	if ( model_gizmo_mode == 1 )
		for ( int32_t k = 0; k < 3; k++ )
			offset [ k ] = axes [ axis * 3 + k ] * amount;

	if ( model_selection.empty ( ) && scene_links_of ( model_scene_pick ) ) {

		if ( model_gizmo_mode == 2 )
			rotate [ axis ] = amount;

		return scene_gizmo_apply ( offset, rotate, scale, note );

	}

	if ( model_selection.empty ( ) || !model_refresh_spans ( ) ) {

		note.add ( L"Select vertices first." );

		return false;

	}

	transform_settings settings;

	for ( int32_t k = 0; k < 3; k++ ) {

		settings.offset [ k ] = offset [ k ];
		settings.axis [ k ] = axes [ axis * 3 + k ];

	}

	settings.scale = base::max ( scale, 0.0001f );
	settings.use_axis = model_gizmo_mode == 2;
	settings.degrees = model_gizmo_mode == 2 ? amount : 0.0f;
	settings.use_pivot = model_gizmo_pivot_point ( settings.pivot );

	base::list < float > each;
	int32_t islands = 0;

	if ( model_gizmo_pivot == 4 ) {

		islands = selection_pivots ( model_mesh, model_selection, each );

		if ( each.count ( ) == model_mesh.vertices.count ( ) * 3 )
			settings.pivots = each.data ( );

	}

	doc_history::doc_step step;
	transform_totals totals;

	if ( !transform_vertices_doc ( model, model_spans, model_selection, settings, &step, totals ) ) {

		note.add ( L"Nothing moved." );

		return false;

	}

	const wchar_t* verbs [ 4 ] = { L"", L"Move", L"Turn", L"Scale" };

	note.add ( verbs [ model_gizmo_mode ] ).add ( L" " ).number ( totals.moved ).add ( L" vertices along " ).add ( gizmo_space_names [ model_gizmo_space ] ).add ( L" " ).add ( axis == 0 ? L"x" : axis == 1 ? L"y" : L"z" ).add ( L" by " ).fixed ( amount, 3 ).add ( L" about the " ).add ( gizmo_pivot_names [ model_gizmo_pivot ] ).add ( L" pivot" );

	if ( settings.pivots )
		note.add ( L", each of " ).number ( islands ).add ( islands == 1 ? L" connected piece about its own middle" : L" connected pieces about its own middle" );

	step.label = base::text ( base::writer ( ).add ( verbs [ model_gizmo_mode ] ).add ( L" " ).number ( totals.moved ).add ( L" vertices" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );
	redraw ( 2 );

	return true;

}

bool models::editor::model_gizmo_options ( const wchar_t* space, const wchar_t* pivot, double step, base::writer& note ) {

	bool ok = true;

	auto same = [ ] ( const wchar_t* a, const wchar_t* b ) { return base::text_length ( a ) == base::text_length ( b ) && base::ends_with_folded ( a, b ); };

	if ( space && *space ) {

		int32_t found = -1;

		for ( int32_t k = 0; k < 2; k++ )
			if ( same ( space, gizmo_space_names [ k ] ) )
				found = k;

		ok = ok && found >= 0;

		if ( found >= 0 )
			model_gizmo_space = found;

	}

	if ( pivot && *pivot ) {

		int32_t found = -1;

		for ( int32_t k = 0; k < gizmo_pivot_count; k++ )
			if ( same ( pivot, gizmo_pivot_names [ k ] ) )
				found = k;

		ok = ok && found >= 0;

		if ( found >= 0 )
			model_gizmo_pivot = found;

	}

	if ( step > 0.0 )
		model_gizmo_step = static_cast < float > ( step );

	note.add ( L"Gizmo axes " ).add ( gizmo_space_names [ model_gizmo_space ] ).add ( L", pivot " ).add ( gizmo_pivot_names [ model_gizmo_pivot ] ).add ( L", Shift snaps moves to " ).fixed ( model_gizmo_step, 2 ).add ( L" units" );

	if ( !ok )
		note.add ( L". Axes are global or local; pivots are median, bounds, origin, cursor or each." );

	redraw ( 2 );

	return ok;

}

bool models::editor::model_gizmo_type ( uint32_t code ) {

	if ( model_gizmo_axis < 0 )
		return false;

	wchar_t value = 0;

	if ( code >= '0' && code <= '9' )
		value = static_cast < wchar_t > ( code );
	else if ( code >= keys::NUMPAD0 && code <= keys::NUMPAD9 )
		value = static_cast < wchar_t > ( L'0' + ( code - keys::NUMPAD0 ) );
	else if ( code == keys::OEM_MINUS )
		value = L'-';
	else if ( code == keys::OEM_PERIOD )
		value = L'.';
	else if ( code == keys::BACK ) {

		if ( model_gizmo_typed_length > 0 )
			model_gizmo_typed [ --model_gizmo_typed_length ] = 0;

		redraw ( 2 );

		return true;

	} else
		return false;

	if ( model_gizmo_typed_length < 22 ) {

		model_gizmo_typed [ model_gizmo_typed_length++ ] = value;
		model_gizmo_typed [ model_gizmo_typed_length ] = 0;

	}

	redraw ( 2 );

	return true;

}

void models::gizmo_amounts ( int32_t mode, int32_t axis, math::vec2 delta, math::vec2 screen_axis, float pixels_per_unit, float step, float* offset, float* rotate, float& scale ) {

	bool snap = step > 0.0f;

	offset [ 0 ] = offset [ 1 ] = offset [ 2 ] = 0.0f;
	rotate [ 0 ] = rotate [ 1 ] = rotate [ 2 ] = 0.0f;
	scale = 1.0f;

	if ( axis < 0 || axis > 2 )
		return;

	float along = delta.x * screen_axis.x + delta.y * screen_axis.y;
	float across = delta.x * -screen_axis.y + delta.y * screen_axis.x;

	if ( mode == 1 ) {

		float units = pixels_per_unit > 0.0f ? along / pixels_per_unit : 0.0f;

		offset [ axis ] = snap ? math::round ( units / step ) * step : units;

	} else if ( mode == 2 ) {

		float degrees = across * 0.5f;

		rotate [ axis ] = snap ? math::round ( degrees / 15.0f ) * 15.0f : degrees;

	} else if ( mode == 3 ) {

		float factor = base::max ( 0.05f, 1.0f + along / 100.0f );

		scale = snap ? base::max ( 0.1f, math::round ( factor * 10.0f ) / 10.0f ) : factor;

	}

}

float models::gizmo_drag_amount ( int32_t mode, int32_t axis, const float* offset, const float* rotate, float scale ) {

	return mode == 1 ? offset [ axis ] : mode == 2 ? rotate [ axis ] : scale;

}

bool models::editor::model_gizmo_axes ( math::rect view, math::vec2& origin, math::vec2* tips, float& reach ) const {

	float center [ 3 ];
	float pivot [ 3 ];
	float axes [ 9 ];
	editor* self = const_cast < editor* > ( this );

	if ( model_gizmo_mode <= 0 || !( model_selection_center ( center ) || self->scene_gizmo_center ( center ) ) )
		return false;

	if ( self->model_gizmo_pivot_point ( pivot ) ) {

		center [ 0 ] = pivot [ 0 ];
		center [ 1 ] = pivot [ 2 ];
		center [ 2 ] = -pivot [ 1 ];

	}

	if ( !stage::project_point ( model_frame, view, center, origin ) )
		return false;

	self->model_gizmo_frame ( axes );
	reach = base::max ( model_camera.distance * transform_gizmo_reach, 0.001f );

	for ( int32_t a = 0; a < 3; a++ ) {

		const float* source = axes + a * 3;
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
		int32_t axis = model_gizmo_axis;

		gizmo_amounts ( model_gizmo_mode, axis, math::vec2 ( mouse.x - model_gizmo_from.x, mouse.y - model_gizmo_from.y ), model_gizmo_screen_axis, model_gizmo_pixels_per_unit, key_shift ? model_gizmo_step : 0.0f, offset, rotate, scale );

		float amount = gizmo_drag_amount ( model_gizmo_mode, axis, offset, rotate, scale );
		double typed = 0.0;

		if ( model_gizmo_typed_length && base::parse_real ( model_gizmo_typed, typed ) )
			amount = static_cast < float > ( typed );

		model_gizmo_axis = -1;
		model_gizmo_typed_length = 0;
		model_gizmo_typed [ 0 ] = 0;

		if ( amount != ( model_gizmo_mode == 3 ? 1.0f : 0.0f ) ) {

			model_gizmo_apply ( axis, amount, note );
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

		gizmo_amounts ( model_gizmo_mode, model_gizmo_axis, math::vec2 ( mouse.x - model_gizmo_from.x, mouse.y - model_gizmo_from.y ), model_gizmo_screen_axis, model_gizmo_pixels_per_unit, key_shift ? model_gizmo_step : 0.0f, offset, rotate, scale );

		if ( model_gizmo_typed_length )
			label.add ( model_gizmo_typed ).add ( model_gizmo_mode == 1 ? L" units, typed" : model_gizmo_mode == 2 ? L" degrees, typed" : L" times, typed" );
		else if ( model_gizmo_mode == 1 )
			label.fixed ( offset [ model_gizmo_axis ], 2 ).add ( L" units, type a number for exact" );
		else if ( model_gizmo_mode == 2 )
			label.fixed ( rotate [ model_gizmo_axis ], 1 ).add ( L" degrees, type a number for exact" );
		else
			label.add ( L"x" ).fixed ( scale, 2 ).add ( L", type a number for exact" );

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

	if ( model_gizmo_mode > 0 )
		draw_gizmo_options ( math::rect ( strip.x, strip.y - gizmo_option_chip - 8.0f, view.right ( ) - strip.x - 10.0f, gizmo_option_chip ) );

}

void models::editor::draw_gizmo_options ( math::rect area ) {

	plugin::painter& c = paint ( );
	float x = area.x;
	base::writer note;
	const wchar_t* space_tips [ 2 ] = { L"Handles follow the world axes", L"Handles follow the selection's normal, or the picked object's own turn" };
	const wchar_t* pivot_tips [ gizmo_pivot_count ] = { L"Turn and scale about the average of the selected vertices or picked scene items", L"Turn and scale about the middle of the selection's bounding box", L"Turn and scale about the model's origin", L"Turn and scale about the 3D cursor; Alt+click in the viewport places it", L"Turn and scale each picked scene item about its own origin, and each connected piece of the selection about its own middle" };
	const wchar_t* steps [ 3 ] = { L"0.1", L"1", L"10" };
	const float step_values [ 3 ] = { 0.1f, 1.0f, 10.0f };

	auto chip_at = [ & ] ( const char* name, int32_t index, const wchar_t* label, bool picked, const wchar_t* about ) {

		float chip_w = math::ceil ( chip_width ( label ) );
		uint64_t id = make_id ( name, index );
		math::rect box ( x, area.y, chip_w, area.h );

		c.outline ( box, metric::radius, ink ( tone::PANEL ).fade ( 0.92f ), 1.0f, ink ( tone::LINE ) );

		bool hit = gauge_chip ( id, box, label, picked, true );

		tip ( id, about, box );
		x += chip_w + 4.0f;

		return hit;

	};

	for ( int32_t k = 0; k < 2; k++ )
		if ( chip_at ( "kiln_gizmo_space", k, gizmo_space_names [ k ], model_gizmo_space == k, space_tips [ k ] ) )
			model_gizmo_options ( gizmo_space_names [ k ], nullptr, 0.0, note );

	x += 8.0f;

	for ( int32_t k = 0; k < gizmo_pivot_count; k++ )
		if ( chip_at ( "kiln_gizmo_pivot", k, gizmo_pivot_names [ k ], model_gizmo_pivot == k, pivot_tips [ k ] ) )
			model_gizmo_options ( nullptr, gizmo_pivot_names [ k ], 0.0, note );

	x += 8.0f;

	for ( int32_t k = 0; k < 3; k++ )
		if ( chip_at ( "kiln_gizmo_step", k, steps [ k ], model_gizmo_step == step_values [ k ], L"Shift while dragging snaps moves to this many units" ) )
			model_gizmo_options ( nullptr, nullptr, step_values [ k ], note );

	if ( x + 200.0f < area.right ( ) )
		c.text ( L"Drag a handle, then type a number for an exact amount", render::font::SMALL, math::vec2 ( x + 6.0f, area.center ( ).y ), ink ( tone::INK_FAINT ) );

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

}