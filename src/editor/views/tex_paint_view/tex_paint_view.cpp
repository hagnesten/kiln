#include "editor/views/tex_paint_view/tex_paint_view.h"
#include "editor/tools/paint_brush_ops/paint_brush_ops.h"
#include "editor/views/skeleton/skeleton.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::editor::tex_brush_input ( math::rect view, uint64_t viewport_id ) {

	if ( !model_tex_on || key_alt )
		return false;

	auto dab = [ & ] ( ) {

		float point [ 3 ];
		float normal [ 3 ];

		if ( !tex_hit_from_screen ( mouse, view, point, normal ) || model_tex_canvas < 0 || model_tex_canvas >= model_canvases.count ( ) )
			return;

		if ( model_tex_has_last ) {

			float dx = point [ 0 ] - model_tex_last [ 0 ];
			float dy = point [ 1 ] - model_tex_last [ 1 ];
			float dz = point [ 2 ] - model_tex_last [ 2 ];

			if ( math::sqrt ( dx * dx + dy * dy + dz * dz ) < model_tex_brush.radius * brush_spacing )
				return;

		}

		assets::brush_stamp stamp;

		for ( int32_t k = 0; k < 3; k++ ) {

			stamp.center [ k ] = point [ k ];
			stamp.normal [ k ] = normal [ k ];
			stamp.previous [ k ] = model_tex_last [ k ];
			model_tex_last [ k ] = point [ k ];

		}

		stamp.has_previous = model_tex_has_last;
		model_tex_has_last = true;

		if ( tex_dab ( stamp ) > 0 ) {

			model_tex_dabs++;

		}

	};

	if ( press_event && active_id ( ) == viewport_id && view.contains ( mouse ) ) {

		base::writer note;

		if ( !model_tex_bound || ( model_tex_object.empty ( ) && model_tex_revision != model_mesh_revision ) || ( !model_tex_object.empty ( ) && model_tex_object_revision != model_scene_revision ) )
			model_paint_brush ( L"lift", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, note );

		model_tex_painting = true;
		model_tex_has_last = false;
		model_tex_dabs = 0;
		dab ( );
		redraw ( 2 );

		return true;

	}

	if ( !model_tex_painting )
		return false;

	if ( mouse_down ) {

		if ( math::abs ( mouse.x - model_tex_mouse.x ) + math::abs ( mouse.y - model_tex_mouse.y ) >= 1.0f ) {

			model_tex_mouse = mouse;
			dab ( );
			redraw ( 2 );

		}

		return true;

	}

	model_tex_painting = false;
	model_tex_has_last = false;
	model_save_note = base::text ( base::writer ( ).add ( L"Painted a stroke of " ).number ( model_tex_dabs ).add ( L" dabs with " ).add ( assets::brush_mode_names [ static_cast < int32_t > ( model_tex_brush.mode ) ] ).text ( ) );
	redraw ( 2 );

	return true;

}

bool models::editor::draw_uv_canvas ( math::rect square ) {

	if ( !model_tex_on || model_tex_canvas < 0 || model_tex_canvas >= model_canvases.count ( ) )
		return false;

	assets::paint_canvas& canvas = model_canvases [ static_cast < size_t > ( model_tex_canvas ) ];
	size_t texels = static_cast < size_t > ( canvas.size ) * static_cast < size_t > ( canvas.size );

	if ( canvas.size < 1 || canvas.color.size ( ) != texels * 3 )
		return false;

	plugin::painter& c = paint ( );
	int32_t cells = base::min ( canvas.size, tex_uv_cells );
	float cell = square.w / static_cast < float > ( cells );
	bool masked = canvas.mask.size ( ) == texels;

	for ( int32_t y = 0; y < cells; y++ )
		for ( int32_t x = 0; x < cells; x++ ) {

			size_t at = static_cast < size_t > ( ( y * canvas.size / cells ) * canvas.size + x * canvas.size / cells );
			const float* rgb = canvas.color.data ( ) + at * 3;
			float tint [ 3 ] = { render::linear_to_srgb ( rgb [ 0 ] ), render::linear_to_srgb ( rgb [ 1 ] ), render::linear_to_srgb ( rgb [ 2 ] ) };

			if ( masked && canvas.mask [ at ] < 1.0f ) {

				float shade = ( 1.0f - canvas.mask [ at ] ) * 0.55f;
				const float pink [ 3 ] = { 1.0f, 0.31f, 0.78f };

				for ( int32_t k = 0; k < 3; k++ )
					tint [ k ] += ( pink [ k ] - tint [ k ] ) * shade;

			}

			c.fill ( math::rect ( math::floor ( square.x + static_cast < float > ( x ) * cell ), math::floor ( square.y + static_cast < float > ( y ) * cell ), math::ceil ( cell ) + 0.5f, math::ceil ( cell ) + 0.5f ), 0.0f, render::color ( tint [ 0 ], tint [ 1 ], tint [ 2 ], 1.0f ) );

		}

	bool inside = square.contains ( mouse );

	if ( inside && !mouse_down ) {

		float pixels = model_tex_brush.radius / 64.0f * square.w;

		c.ring ( mouse, base::max ( pixels, 3.0f ), tex_ring_width, 0.0f, 6.2831853f, ink ( tone::INK ).fade ( 0.8f ) );

	}

	if ( press_event && inside ) {

		model_tex_uv_painting = true;
		model_tex_has_last = false;
		model_tex_dabs = 0;

	}

	if ( !model_tex_uv_painting )
		return inside;

	if ( !mouse_down ) {

		model_tex_uv_painting = false;
		model_tex_has_last = false;
		model_save_note = base::text ( base::writer ( ).add ( L"Painted a flat stroke of " ).number ( model_tex_dabs ).add ( L" dabs with " ).add ( assets::brush_mode_names [ static_cast < int32_t > ( model_tex_brush.mode ) ] ).text ( ) );
		model_scene_watch ( model_save_note.get ( ) );

		return true;

	}

	float u = ( mouse.x - square.x ) / square.w;
	float v = ( mouse.y - square.y ) / square.h;
	float moved = model_tex_has_last ? math::sqrt ( ( u - model_tex_last [ 0 ] ) * ( u - model_tex_last [ 0 ] ) + ( v - model_tex_last [ 1 ] ) * ( v - model_tex_last [ 1 ] ) ) * 64.0f : 1e9f;

	if ( moved >= model_tex_brush.radius * brush_spacing ) {

		assets::brush_stamp stamp;

		stamp.uv = true;
		stamp.center [ 0 ] = u;
		stamp.center [ 1 ] = v;
		stamp.previous [ 0 ] = model_tex_last [ 0 ];
		stamp.previous [ 1 ] = model_tex_last [ 1 ];
		stamp.has_previous = model_tex_has_last;
		model_tex_last [ 0 ] = u;
		model_tex_last [ 1 ] = v;
		model_tex_has_last = true;

		if ( tex_dab ( stamp ) > 0 )
			model_tex_dabs++;

	}

	redraw ( 2 );

	return true;

}

void models::editor::draw_tex_ring ( math::rect view ) {

	if ( !model_tex_on || !view.contains ( mouse ) )
		return;

	float point [ 3 ];
	float normal [ 3 ];

	if ( !tex_hit_from_screen ( mouse, view, point, normal ) )
		return;

	float side [ 3 ] = { normal [ 1 ], -normal [ 0 ], 0.0f };
	float length = math::sqrt ( side [ 0 ] * side [ 0 ] + side [ 1 ] * side [ 1 ] );

	if ( length < 1e-4f ) {

		side [ 0 ] = 1.0f;
		side [ 1 ] = 0.0f;
		length = 1.0f;

	}

	float edge [ 3 ] = { point [ 0 ] + side [ 0 ] / length * model_tex_brush.radius, point [ 1 ] + side [ 1 ] / length * model_tex_brush.radius, point [ 2 ] };
	float center_view [ 3 ] = { point [ 0 ], point [ 2 ], -point [ 1 ] };
	float edge_view [ 3 ] = { edge [ 0 ], edge [ 2 ], -edge [ 1 ] };
	math::vec2 middle;
	math::vec2 rim;

	if ( !stage::project_point ( model_frame, view, center_view, middle ) || !stage::project_point ( model_frame, view, edge_view, rim ) )
		return;

	float pixels = base::max ( 3.0f, math::sqrt ( ( rim.x - middle.x ) * ( rim.x - middle.x ) + ( rim.y - middle.y ) * ( rim.y - middle.y ) ) );
	plugin::painter& c = paint ( );

	c.ring ( middle, pixels, tex_ring_width, 0.0f, 6.2831853f, ink ( tone::INK ).fade ( 0.8f ) );
	c.circle ( middle, 1.5f, ink ( tone::ACCENT ) );

}

float models::editor::draw_tex_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	base::writer note;
	const wchar_t* canvas_name = model_tex_canvas >= 0 && model_tex_canvas < model_canvases.count ( ) ? model_canvases [ static_cast < size_t > ( model_tex_canvas ) ].material.get ( ) : L"";

	y = section ( left, right, y, L"TEXTURE PAINT", canvas_name );
	y += c.paragraph ( model_tex_object.empty ( ) ? L"Drag on the model to paint its texture. The ring shows the brush size on the surface. Alt+drag orbits; turn painting off to pick and select again." : L"Drag on the object to paint its own texture, saved with the project and used in renders. Alt+drag orbits; turn painting off to pick and select again.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	bool object_picked = model_scene_pick.kind == scene_kind::OBJECT && model_scene_pick.index >= 0 && model_scene_pick.index < model_objects.count ( );
	bool painting_pick = object_picked && base::same_text ( model_tex_object.get ( ), model_objects [ static_cast < size_t > ( model_scene_pick.index ) ].name.get ( ) );

	if ( !model_tex_object.empty ( ) || object_picked ) {

		float half = math::floor ( ( right - left - 6.0f ) * 0.5f );
		uint64_t model_id = make_id ( "model_tex_target_model" );
		uint64_t object_id = make_id ( "model_tex_target_object" );
		math::rect model_box ( left, y, half, 26.0f );
		math::rect object_box ( left + half + 6.0f, y, half, 26.0f );

		if ( button ( model_id, model_box, L"Paint the model", icons::LAYERS, model_tex_object.empty ( ) ) && !model_tex_object.empty ( ) )
			model_paint_brush ( L"model", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, note );

		tip ( model_id, L"Paint the model's own texture", model_box );

		if ( object_picked && button ( object_id, object_box, L"Paint the object", icons::PENCIL, painting_pick ) && !painting_pick )
			model_paint_brush ( L"object", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, model_objects [ static_cast < size_t > ( model_scene_pick.index ) ].name.get ( ), note );

		if ( object_picked )
			tip ( object_id, L"Paint the picked scene object's own texture; it needs UVs (Edit mesh, then the UV menu)", object_box );

		y += 34.0f;

	}

	float x = left;

	for ( int32_t m = 0; m < assets::brush_mode_count; m++ ) {

		const wchar_t* name = assets::brush_mode_names [ m ];
		float chip_w = math::ceil ( chip_width ( name ) );

		if ( x + chip_w > right ) {

			x = left;
			y += 26.0f;

		}

		uint64_t id = make_id ( "model_tex_mode", m );
		math::rect box ( x, y, chip_w, 22.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, name, static_cast < int32_t > ( model_tex_brush.mode ) == m, true ) )
			model_paint_brush ( L"set", name, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, note );

		tip ( id, assets::brush_mode_about [ m ], box );
		x += chip_w + 4.0f;

	}

	y += 30.0f;

	const wchar_t* captions [ 5 ] = { L"color", L"radius", L"strength", L"hardness", L"clone x y" };
	const wchar_t* hints [ 5 ] = { L"cc3319", L"1.5", L"0.6", L"0.4", L"64 0" };

	if ( !model_tex_fields [ 1 ].length ) {

		base::writer hex;
		const wchar_t* digits = L"0123456789abcdef";

		for ( float value : model_tex_brush.color ) {

			int32_t byte = base::clamp ( math::round_int ( render::linear_to_srgb ( value ) * 255.0f ), 0, 255 );
			wchar_t pair [ 3 ] = { digits [ byte >> 4 ], digits [ byte & 15 ], 0 };

			hex.add ( pair );

		}

		set_field_text ( model_tex_fields [ 0 ], hex.text ( ) );

		set_field_text ( model_tex_fields [ 1 ], base::writer ( ).fixed ( model_tex_brush.radius, 2 ).text ( ) );
		set_field_text ( model_tex_fields [ 2 ], base::writer ( ).fixed ( model_tex_brush.strength, 2 ).text ( ) );
		set_field_text ( model_tex_fields [ 3 ], base::writer ( ).fixed ( model_tex_brush.hardness, 2 ).text ( ) );
		set_field_text ( model_tex_fields [ 4 ], base::writer ( ).number ( model_tex_brush.clone [ 0 ] ).add ( L" " ).number ( model_tex_brush.clone [ 1 ] ).text ( ) );

	}

	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	bool entered = false;

	for ( int32_t f = 0; f < 5; f++ ) {

		float fx = left + static_cast < float > ( f % 3 ) * ( third + 6.0f );
		float fy = y + static_cast < float > ( f / 3 ) * 44.0f;

		c.text ( captions [ f ], render::font::TINY, math::vec2 ( fx, fy + 6.0f ), ink ( tone::INK_SOFT ) );
		entered = text_field ( make_id ( "model_tex_field", f ), model_tex_fields [ f ], math::rect ( fx, fy + 12.0f, third, 24.0f ), hints [ f ], 0, render::font::SMALL ) || entered;

	}

	math::rect swatch ( left + ( third + 6.0f ) * 2.0f, y + 44.0f + 12.0f, third, 24.0f );

	c.fill ( swatch, metric::radius, render::color ( render::linear_to_srgb ( model_tex_brush.color [ 0 ] ), render::linear_to_srgb ( model_tex_brush.color [ 1 ] ), render::linear_to_srgb ( model_tex_brush.color [ 2 ] ), 1.0f ) );
	c.outline ( swatch, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

	if ( entered ) {

		double values [ 3 ] = { -1.0, -1.0, -1.0 };

		for ( int32_t f = 1; f < 4; f++ )
			if ( model_tex_fields [ f ].length )
				base::parse_real ( model_tex_fields [ f ].text, values [ f - 1 ] );

		plugin::field kept [ 5 ];

		for ( int32_t f = 0; f < 5; f++ )
			kept [ f ] = model_tex_fields [ f ];

		model_paint_brush ( L"set", nullptr, model_tex_fields [ 0 ].length ? model_tex_fields [ 0 ].text : nullptr, values [ 0 ], values [ 1 ], values [ 2 ], model_tex_fields [ 4 ].length ? model_tex_fields [ 4 ].text : nullptr, nullptr, note );

		for ( int32_t f = 0; f < 5; f++ )
			model_tex_fields [ f ] = kept [ f ];

	}

	y += 94.0f;

	float third_w = math::floor ( ( right - left - 12.0f ) / 3.0f );
	const wchar_t* extra_labels [ 3 ] = { L"Paint flat", L"Clear stencil", L"Invert stencil" };
	const wchar_t* extra_tips [ 3 ] = { L"Show the UV pane under the viewport, where the texture lies flat and drags paint on it directly", L"Take the stencil away so every texel takes paint", L"Swap protected and open texels" };

	for ( int32_t b = 0; b < 3; b++ ) {

		uint64_t id = make_id ( "model_tex_extra", b );
		math::rect box ( left + static_cast < float > ( b ) * ( third_w + 6.0f ), y, third_w, 26.0f );

		if ( button ( id, box, extra_labels [ b ], 0, false ) ) {

			if ( b == 0 ) {

				model_uv_mesh = 0;
				model_uv_call = 0;
				model_uv_revision = -1;
				note.add ( L"Drag in the UV pane to paint the texture flat" );

			} else
				model_paint_brush ( b == 1 ? L"stencil_clear" : L"stencil_invert", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, note );

		}

		tip ( id, extra_tips [ b ], box );

	}

	y += 34.0f;
	float stencil_w = right - left - 116.0f;
	uint64_t stencil_id = make_id ( "model_tex_stencil_image" );

	model_tex_stencil_field.browse = plugin::browse_file;
	model_tex_stencil_field.browse_types = L"*.png;*.jpg;*.tga;*.bmp";
	text_field ( make_id ( "model_tex_stencil_path" ), model_tex_stencil_field, math::rect ( left, y, stencil_w, 26.0f ), L"Stencil image .png", icons::FOLDER, render::font::SMALL );

	if ( button ( stencil_id, math::rect ( left + stencil_w + 4.0f, y, 112.0f, 26.0f ), L"Stencil image", 0, false ) && model_tex_stencil_field.length )
		model_paint_brush ( L"stencil_image", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, model_tex_stencil_field.text, note );

	tip ( stencil_id, L"Use a picture as the stencil: its white parts take paint and its black parts are protected", math::rect ( left + stencil_w + 4.0f, y, 112.0f, 26.0f ) );
	y += 34.0f;
	y = draw_paint_layer_panel ( y, left, right ) + 4.0f;

	if ( button ( make_id ( "model_tex_off" ), math::rect ( left, y, right - left, 26.0f ), L"Stop painting", icons::CLOSE, false ) )
		model_paint_brush ( L"off", nullptr, nullptr, 0.0, -1.0, -1.0, nullptr, nullptr, note );

	y += 34.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}