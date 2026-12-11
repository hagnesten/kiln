#include "editor/views/gizmo/gizmo.h"
#include "editor/shared/model_scene/model_scene.h"
#include "base/utility/utility.h"
#include "base/writer/writer.h"

const plugin::scene_view models::shading_modes [ shading_count ] = { plugin::scene_view::LIT, plugin::scene_view::CLAY, plugin::scene_view::WIREFRAME, plugin::scene_view::ALBEDO, plugin::scene_view::NORMALS, plugin::scene_view::UV };

const wchar_t* const models::shading_labels [ shading_count ] = { L"Lit", L"Clay", L"Wire", L"Albedo", L"Normals", L"UV" };

const wchar_t* const models::shading_tips [ shading_count ] = { L"Lit with the game's materials and shadows", L"Matte clay, for reading the shape while sculpting", L"Wireframe over the surface", L"Base color only, no lighting", L"Surface normals as color", L"UV layout as a checker" };

const uint32_t models::gizmo_colors [ 3 ] = { 0xE5574C, 0x7CBE5A, 0x4F8FE0 };

void models::editor::draw_shading_switch ( math::rect view ) {

	plugin::painter& c = paint ( );
	float widths [ shading_count + 2 ];
	float total = 0.0f;

	for ( int32_t i = 0; i <= shading_count + 1; i++ ) {

		widths [ i ] = math::ceil ( c.measure ( i < shading_count ? shading_labels [ i ] : ( i == shading_count ? realtime_label : traced_label ), render::font::SMALL ) ) + 16.0f;
		total += widths [ i ];

	}

	math::rect strip ( math::round ( view.right ( ) - total - 12.0f ), view.y + 10.0f, total, shading_height );

	c.outline ( strip, shading_height * 0.5f, ink ( tone::PANEL ).fade ( 0.92f ), 1.0f, ink ( tone::LINE ) );

	float x = strip.x;

	for ( int32_t i = 0; i <= shading_count + 1; i++ ) {

		math::rect cell ( x, strip.y, widths [ i ], strip.h );
		uint64_t id = make_id ( "kiln_shading", i );
		plugin::widget& item = state ( id );
		bool fast = i == shading_count;
		bool traced = i >= shading_count;
		bool picked = traced ? model_live_on && model_live_engine == ( fast ? 1 : 0 ) : !model_live_on && model_render_mode == shading_modes [ i ];

		if ( interact ( id, cell, item ) ) {

			base::writer note;

			if ( fast )
				model_realtime ( L"toggle", 0.0, note );
			else if ( traced )
				model_live_trace ( L"toggle", 0.0, note );
			else {

				model_render_mode = shading_modes [ i ];
				model_live_trace ( L"off", 0.0, note );

			}

			redraw ( 2 );

		}

		if ( traced ) {

			if ( picked )
				c.fill ( math::rect ( cell.x + 2.0f, cell.y + 2.0f, cell.w - 4.0f, cell.h - 4.0f ), ( shading_height - 4.0f ) * 0.5f, ink ( tone::ACCENT ) );
			else if ( item.hover > 0.5f )
				c.fill ( math::rect ( cell.x + 2.0f, cell.y + 2.0f, cell.w - 4.0f, cell.h - 4.0f ), ( shading_height - 4.0f ) * 0.5f, ink ( tone::HOVER ) );

			c.text ( fast ? realtime_label : traced_label, render::font::SMALL, cell.center ( ), picked ? ink ( tone::ACCENT_INK ) : ink ( tone::INK_SOFT ), render::align::CENTER );
			tip ( id, fast ? L"Real-time render: soft shadows, light probes, ambient occlusion, reflections and bloom, in a fraction of a second" : L"Path traced live: the viewport keeps refining while you edit, using the render settings and lights", cell );
			x += widths [ i ];

			continue;

		}

		if ( picked )
			c.fill ( math::rect ( cell.x + 2.0f, cell.y + 2.0f, cell.w - 4.0f, cell.h - 4.0f ), ( shading_height - 4.0f ) * 0.5f, ink ( tone::ACCENT ) );
		else if ( item.hover > 0.5f )
			c.fill ( math::rect ( cell.x + 2.0f, cell.y + 2.0f, cell.w - 4.0f, cell.h - 4.0f ), ( shading_height - 4.0f ) * 0.5f, ink ( tone::HOVER ) );

		c.text ( shading_labels [ i ], render::font::SMALL, cell.center ( ), picked ? ink ( tone::ACCENT_INK ) : ink ( tone::INK_SOFT ), render::align::CENTER );
		tip ( id, shading_tips [ i ], cell );
		x += widths [ i ];

	}

}

void models::editor::draw_view_gizmo ( math::rect view ) {

	plugin::painter& c = paint ( );
	math::vec2 middle ( math::round ( view.right ( ) - gizmo_radius - 22.0f ), math::round ( view.y + 10.0f + shading_height + 14.0f + gizmo_radius ) );
	math::rect hit ( middle.x - gizmo_radius - gizmo_ball, middle.y - gizmo_radius - gizmo_ball, ( gizmo_radius + gizmo_ball ) * 2.0f, ( gizmo_radius + gizmo_ball ) * 2.0f );
	uint64_t id = make_id ( "kiln_gizmo" );
	plugin::widget& item = state ( id );

	interact ( id, hit, item );

	if ( item.hover > 0.5f || ( active_id ( ) == id && mouse_down ) )
		c.circle ( middle, gizmo_radius + gizmo_ball + 2.0f, ink ( tone::HOVER ) );

	const float source_axes [ 3 ] [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	const wchar_t* names [ 3 ] = { L"X", L"Y", L"Z" };
	math::vec2 tips [ 6 ];
	float depth [ 6 ];
	float facing [ 3 ];
	float center [ 3 ] = { model_camera.center [ 0 ], model_camera.center [ 1 ], model_camera.center [ 2 ] };
	math::vec2 origin;

	render::orbit_direction ( model_camera, facing );

	bool ready = stage::project_point ( model_frame, view, center, origin );

	for ( int32_t a = 0; a < 3 && ready; a++ ) {

		float axis [ 3 ] = { source_axes [ a ] [ 0 ], source_axes [ a ] [ 2 ], -source_axes [ a ] [ 1 ] };
		float reach = base::max ( model_camera.distance * 0.05f, 0.001f );

		for ( int32_t side = 0; side < 2; side++ ) {

			float sign = side ? -1.0f : 1.0f;
			float point [ 3 ] = { center [ 0 ] + axis [ 0 ] * reach * sign, center [ 1 ] + axis [ 1 ] * reach * sign, center [ 2 ] + axis [ 2 ] * reach * sign };
			math::vec2 at;
			int32_t slot = a * 2 + side;

			if ( !stage::project_point ( model_frame, view, point, at ) ) {

				tips [ slot ] = middle;
				depth [ slot ] = 0.0f;

				continue;

			}

			float dx = at.x - origin.x;
			float dy = at.y - origin.y;
			float length = math::sqrt ( dx * dx + dy * dy );
			float facing_dot = -( axis [ 0 ] * facing [ 0 ] + axis [ 1 ] * facing [ 1 ] + axis [ 2 ] * facing [ 2 ] ) * sign;
			float scale = length > 1e-4f ? gizmo_radius * math::sqrt ( base::max ( 1.0f - facing_dot * facing_dot, 0.0f ) ) / length : 0.0f;

			tips [ slot ] = math::vec2 ( middle.x + dx * scale, middle.y + dy * scale );
			depth [ slot ] = facing_dot;

		}

	}

	int32_t order [ 6 ] = { 0, 1, 2, 3, 4, 5 };

	for ( int32_t i = 1; i < 6; i++ )
		for ( int32_t j = i; j > 0 && depth [ order [ j - 1 ] ] < depth [ order [ j ] ]; j-- )
			base::swap ( order [ j - 1 ], order [ j ] );

	for ( int32_t i = 0; i < 6 && ready; i++ ) {

		int32_t slot = order [ i ];
		int32_t a = slot / 2;
		bool positive = ( slot & 1 ) == 0;
		render::color tint = render::rgb ( gizmo_colors [ a ] );
		math::vec2 at = tips [ slot ];

		if ( positive ) {

			float dx = at.x - middle.x;
			float dy = at.y - middle.y;
			float length = math::sqrt ( dx * dx + dy * dy );

			if ( length > gizmo_ball )
				c.line ( middle, at, 2.0f, tint.fade ( 0.85f ) );

			c.circle ( at, gizmo_ball, tint );
			c.text ( names [ a ], render::font::SMALL_STRONG, at, render::rgb ( 0x101114 ), render::align::CENTER );

		} else {

			c.circle ( at, gizmo_ball - 1.0f, tint.fade ( 0.35f ) );
			c.ring ( at, gizmo_ball - 1.0f, 1.0f, 0.0f, 6.2832f, tint.fade ( 0.8f ) );

		}

	}

}