#include "editor/views/node_view/node_view.h"
#include "editor/views/skeleton/skeleton.h"
#include "editor/tools/shader_ops/shader_ops.h"
#include "editor/tools/geometry_ops/geometry_ops.h"
#include "assets/shader_nodes/shader_nodes.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::editor::draw_node_view ( math::rect area ) {

	const assets::node_kind_info* kinds = nullptr;
	int32_t kind_count = 0;
	assets::node_graph& graph = *node_view_graph ( kinds, kind_count );
	plugin::painter& c = paint ( );
	base::writer note;
	float left = area.x + 10.0f;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	c.push_clip ( area );
	c.text ( model_node_target == 2 ? L"GEOMETRY" : model_node_target == 1 ? L"SHADER" : L"COMPOSITOR", render::font::TINY, math::vec2 ( left, area.y + node_view_header * 0.5f ), ink ( tone::INK_FAINT ) );

	float x = left + 86.0f;
	float row_y = area.y + 6.0f;
	float limit = area.right ( ) - 40.0f;

	for ( int32_t k = 0; k < kind_count; k++ ) {

		if ( !kinds [ k ].output )
			continue;

		const wchar_t* name = kinds [ k ].name;
		float chip_w = math::ceil ( chip_width ( name ) );

		if ( x + chip_w > limit ) {

			x = left + 86.0f;
			row_y += node_view_header - 8.0f;

		}

		uint64_t id = make_id ( "node_add", k );
		math::rect box ( x, row_y, chip_w, node_view_header - 12.0f );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, name, false, true ) )
			node_view_op ( L"add", name, -1, -1, 0, 40.0 - model_node_pan [ 0 ] + static_cast < double > ( graph.nodes.count ( ) % 5 ) * 24.0, 40.0 - model_node_pan [ 1 ] + static_cast < double > ( graph.nodes.count ( ) % 5 ) * 18.0, note );

		tip ( id, base::writer ( ).add ( L"Add a " ).add ( name ).add ( L" node: " ).add ( kinds [ k ].about ).text ( ), box );
		x += chip_w + 4.0f;

	}

	uint64_t close_id = make_id ( "node_view_close" );

	if ( icon_button ( close_id, math::vec2 ( area.right ( ) - 18.0f, area.y + node_view_header * 0.5f ), 22.0f, icons::CLOSE, 10.0f, model_node_target == 2 ? L"Close the geometry nodes" : model_node_target == 1 ? L"Close the shader editor" : L"Close the compositor" ) )
		model_node_view_open = false;

	float header = row_y - area.y + node_view_header - 6.0f;
	float side_width = base::min ( node_view_side, area.w * 0.4f );
	math::rect canvas ( area.x, area.y + header, area.w - side_width, area.h - header );
	math::rect side ( canvas.right ( ), canvas.y, side_width, canvas.h );

	c.fill ( canvas, 0.0f, ink ( tone::SUNKEN ) );

	float shift_x = model_node_pan [ 0 ] - math::floor ( model_node_pan [ 0 ] / 24.0f ) * 24.0f;
	float shift_y = model_node_pan [ 1 ] - math::floor ( model_node_pan [ 1 ] / 24.0f ) * 24.0f;

	for ( float gx = canvas.x + math::floor ( shift_x ); gx < canvas.right ( ); gx += 24.0f )
		c.fill ( math::rect ( gx, canvas.y, 1.0f, canvas.h ), 0.0f, ink ( tone::LINE ).fade ( 0.35f ) );

	for ( float gy = canvas.y + math::floor ( shift_y ); gy < canvas.bottom ( ); gy += 24.0f )
		c.fill ( math::rect ( canvas.x, gy, canvas.w, 1.0f ), 0.0f, ink ( tone::LINE ).fade ( 0.35f ) );

	auto box_of = [ & ] ( int32_t n ) {

		const assets::graph_node& item = graph.nodes [ static_cast < size_t > ( n ) ];
		const assets::node_kind_info& info = kinds [ item.kind ];
		float height = node_title_height + static_cast < float > ( base::max ( info.inputs, 1 ) ) * node_socket_step + 8.0f;

		return math::rect ( math::round ( canvas.x + model_node_pan [ 0 ] + item.x ), math::round ( canvas.y + model_node_pan [ 1 ] + item.y ), node_box_width, height );

	};

	auto input_at = [ & ] ( int32_t n, int32_t s ) {

		math::rect box = box_of ( n );

		return math::vec2 ( box.x, box.y + node_title_height + static_cast < float > ( s ) * node_socket_step + node_socket_step * 0.5f );

	};

	auto output_at = [ & ] ( int32_t n ) {

		math::rect box = box_of ( n );

		return math::vec2 ( box.right ( ), box.y + node_title_height + node_socket_step * 0.5f );

	};

	auto curve = [ & ] ( math::vec2 a, math::vec2 b, render::color tint ) {

		float reach = base::max ( math::abs ( b.x - a.x ) * 0.5f, 30.0f );
		math::vec2 previous = a;

		for ( int32_t step = 1; step <= 16; step++ ) {

			float t = static_cast < float > ( step ) / 16.0f;
			float u = 1.0f - t;
			math::vec2 p ( u * u * u * a.x + 3.0f * u * u * t * ( a.x + reach ) + 3.0f * u * t * t * ( b.x - reach ) + t * t * t * b.x, u * u * u * a.y + 3.0f * u * u * t * a.y + 3.0f * u * t * t * b.y + t * t * t * b.y );

			c.line ( previous, p, 2.0f, tint );
			previous = p;

		}

	};

	c.push_clip ( canvas );

	for ( const assets::graph_link& link : graph.links )
		if ( link.from >= 0 && link.to >= 0 && link.from < graph.nodes.count ( ) && link.to < graph.nodes.count ( ) )
			curve ( output_at ( link.from ), input_at ( link.to, link.socket ), ink ( tone::INK_SOFT ) );

	bool pressing = press_event && over ( canvas );
	int32_t hit_node = -1;
	int32_t hit_output = -1;
	int32_t hit_input_node = -1;
	int32_t hit_input = -1;
	bool hit_title = false;

	for ( int32_t n = 0; n < graph.nodes.count ( ); n++ ) {

		const assets::graph_node& item = graph.nodes [ static_cast < size_t > ( n ) ];
		const assets::node_kind_info& info = kinds [ item.kind ];
		math::rect box = box_of ( n );
		bool picked = model_node_pick == n;

		c.outline ( box, metric::radius, ink ( tone::PANEL ), picked ? 2.0f : 1.0f, picked ? ink ( tone::ACCENT ) : ink ( tone::LINE_STRONG ) );
		c.fill ( math::rect ( box.x + 1.0f, box.y + 1.0f, box.w - 2.0f, node_title_height - 1.0f ), metric::radius, !info.output ? ink ( tone::ACCENT_SOFT ) : ink ( tone::RAISED ) );
		c.text ( info.name, render::font::SMALL_STRONG, math::vec2 ( box.x + 8.0f, box.y + node_title_height * 0.5f ), ink ( tone::INK ), render::align::LEFT, box.w - 16.0f );

		for ( int32_t s = 0; s < info.inputs; s++ ) {

			math::vec2 at = input_at ( n, s );

			c.circle ( at, 5.0f, assets::graph_source ( graph, n, s ) >= 0 ? ink ( tone::ACCENT ) : ink ( tone::INK_FAINT ) );
			c.text ( info.sockets [ s ] ? info.sockets [ s ] : L"input", render::font::TINY, math::vec2 ( at.x + 10.0f, at.y ), ink ( tone::INK_SOFT ) );

			if ( math::abs ( mouse.x - at.x ) < node_socket_grab && math::abs ( mouse.y - at.y ) < node_socket_grab ) {

				hit_input_node = n;
				hit_input = s;

			}

		}

		if ( info.output ) {

			math::vec2 at = output_at ( n );

			c.circle ( at, 5.0f, ink ( tone::ACCENT ) );

			if ( math::abs ( mouse.x - at.x ) < node_socket_grab && math::abs ( mouse.y - at.y ) < node_socket_grab )
				hit_output = n;

		}

		if ( box.contains ( mouse ) ) {

			hit_node = n;
			hit_title = mouse.y < box.y + node_title_height;

		}

	}

	if ( model_link_from >= 0 && model_link_from < graph.nodes.count ( ) )
		curve ( output_at ( model_link_from ), mouse, ink ( tone::ACCENT ) );

	c.pop_clip ( );

	if ( pressing ) {

		if ( hit_output >= 0 )
			model_link_from = hit_output;
		else if ( hit_input_node >= 0 && assets::graph_source ( graph, hit_input_node, hit_input ) >= 0 )
			node_view_op ( L"unlink", nullptr, -1, hit_input_node, hit_input, 0.0, 0.0, note );
		else if ( hit_node >= 0 ) {

			model_node_pick = hit_node;

			if ( hit_title ) {

				model_node_drag = hit_node;
				model_node_grab = math::vec2 ( mouse.x - box_of ( hit_node ).x, mouse.y - box_of ( hit_node ).y );

			}

		} else {

			model_node_drag = -2;
			model_node_grab = mouse;

		}

	} else if ( mouse_down ) {

		if ( model_node_drag >= 0 && model_node_drag < graph.nodes.count ( ) ) {

			assets::graph_node& item = graph.nodes [ static_cast < size_t > ( model_node_drag ) ];

			item.x = mouse.x - model_node_grab.x - canvas.x - model_node_pan [ 0 ];
			item.y = mouse.y - model_node_grab.y - canvas.y - model_node_pan [ 1 ];
			redraw ( 2 );

		} else if ( model_node_drag == -2 ) {

			model_node_pan [ 0 ] += mouse.x - model_node_grab.x;
			model_node_pan [ 1 ] += mouse.y - model_node_grab.y;
			model_node_grab = mouse;
			redraw ( 2 );

		} else if ( model_link_from >= 0 )
			redraw ( 2 );

	} else {

		if ( model_link_from >= 0 && hit_input_node >= 0 )
			node_view_op ( L"link", nullptr, model_link_from, hit_input_node, hit_input, 0.0, 0.0, note );

		model_link_from = -1;
		model_node_drag = -1;

	}

	c.fill ( side, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( side.x, side.y, 1.0f, side.h ), 0.0f, ink ( tone::LINE ) );

	uint64_t side_id = make_id ( "node_side_scroll" );

	scroll_region ( side_id, side );
	node_side_scroll.target = base::max ( node_side_scroll.target - take_wheel ( side_id ) * 40.0f, 0.0f );
	node_side_scroll.offset += ( node_side_scroll.target - node_side_scroll.offset ) * 0.35f;
	c.push_clip ( side );

	float sx = side.x + 12.0f;
	float sy = side.y + 10.0f - node_side_scroll.offset;
	float sw = side.w - 24.0f;

	if ( ( model_node_pick < 0 || model_node_pick >= graph.nodes.count ( ) ) && model_node_target == 2 ) {

		c.text ( model_objects [ static_cast < size_t > ( model_geo_object ) ].name.get ( ), render::font::UI_STRONG, math::vec2 ( sx, sy + 8.0f ), ink ( tone::INK ), render::align::LEFT, sw );
		sy += 20.0f;
		sy += c.paragraph ( L"Nodes build this object's mesh: the object node is its own mesh, and the output is what it becomes before its modifiers. Field nodes (position, normal, index, random, noise field, field math) give a value for every point, read by set position and delete where. Start from an example:", render::font::SMALL, math::vec2 ( sx, sy ), sw, ink ( tone::INK_SOFT ) ) + 8.0f;

		float px = sx;

		for ( int32_t p = 0; p < geo_preset_count; p++ ) {

			float chip_w = math::ceil ( chip_width ( geo_presets [ p ] ) );

			if ( px + chip_w > sx + sw && px > sx ) {

				px = sx;
				sy += 26.0f;

			}
			uint64_t id = make_id ( "geo_preset", p );
			math::rect box ( px, sy, chip_w, 22.0f );

			c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

			if ( gauge_chip ( id, box, geo_presets [ p ], false, true ) )
				model_geometry_nodes ( L"preset", nullptr, geo_presets [ p ], -1, -1, 0, nullptr, 0.0, 0.0, note );

			tip ( id, base::writer ( ).add ( L"Replace these nodes with the " ).add ( geo_presets [ p ] ).add ( L" example" ).text ( ), box );
			px += chip_w + 4.0f;

		}

		sy += 32.0f;

		if ( button ( make_id ( "geo_apply" ), math::rect ( sx, sy, sw, 26.0f ), L"Apply to the mesh", icons::CHECK, false ) )
			model_geometry_nodes ( L"apply", nullptr, nullptr, -1, -1, 0, nullptr, 0.0, 0.0, note );

		sy += 30.0f;

	} else if ( ( model_node_pick < 0 || model_node_pick >= graph.nodes.count ( ) ) && model_node_target == 1 ) {

		c.text ( model_pbr [ static_cast < size_t > ( model_shader_material ) ].match.get ( ), render::font::UI_STRONG, math::vec2 ( sx, sy + 8.0f ), ink ( tone::INK ), render::align::LEFT, sw );
		sy += 20.0f;
		sy += c.paragraph ( L"Nodes feed the output's color, roughness, metallic, emission and normal at every point the renderer hits. Start from an example:", render::font::SMALL, math::vec2 ( sx, sy ), sw, ink ( tone::INK_SOFT ) ) + 8.0f;

		float px = sx;

		for ( int32_t p = 0; p < shader_preset_count; p++ ) {

			float chip_w = math::ceil ( chip_width ( shader_presets [ p ] ) );

			if ( px + chip_w > sx + sw ) {

				px = sx;
				sy += 26.0f;

			}

			uint64_t id = make_id ( "shader_preset", p );
			math::rect box ( px, sy, chip_w, 22.0f );

			c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

			if ( gauge_chip ( id, box, shader_presets [ p ], false, true ) )
				model_shader_op ( L"preset", nullptr, shader_presets [ p ], -1, -1, 0, nullptr, 0.0, 0.0, note );

			tip ( id, base::writer ( ).add ( L"Replace these nodes with the " ).add ( shader_presets [ p ] ).add ( L" example" ).text ( ), box );
			px += chip_w + 4.0f;

		}

	} else if ( model_node_pick < 0 || model_node_pick >= graph.nodes.count ( ) ) {

		sy += c.paragraph ( L"Drag from a node's right dot to another node's left dot to link them. Click a linked left dot to unlink. Drag a title to move a node, drag the grid to pan. Pick a node to set its values here.", render::font::SMALL, math::vec2 ( sx, sy ), sw, ink ( tone::INK_SOFT ) ) + 14.0f;

		c.text ( L"SAVED FRAMES", render::font::TINY, math::vec2 ( sx, sy + 6.0f ), ink ( tone::INK_FAINT ) );
		sy += 16.0f;
		sy += c.paragraph ( L"Run these nodes over a folder of rendered .png, .jpg or .exr frames.", render::font::SMALL, math::vec2 ( sx, sy ), sw, ink ( tone::INK_SOFT ) ) + 6.0f;

		const wchar_t* frame_captions [ 2 ] = { L"frames", L"save into" };
		const wchar_t* frame_hints [ 2 ] = { L"A folder", L"composited" };
		plugin::field* frame_fields [ 2 ] = { &model_comp_from_field, &model_comp_to_field };

		for ( int32_t f = 0; f < 2; f++ ) {

			frame_fields [ f ]->browse = plugin::browse_folder;
			c.text ( frame_captions [ f ], render::font::TINY, math::vec2 ( sx, sy + 6.0f ), ink ( tone::INK_SOFT ) );
			text_field ( make_id ( "comp_frames_field", f ), *frame_fields [ f ], math::rect ( sx, sy + 12.0f, sw, 24.0f ), frame_hints [ f ], icons::FOLDER, render::font::SMALL );
			sy += 42.0f;

		}

		uint64_t run_id = make_id ( "comp_frames_run" );
		math::rect run_box ( sx, sy + 2.0f, sw, 26.0f );

		if ( button ( run_id, run_box, L"Composite the frames", icons::CHECK, false ) )
			model_compositor_sequence ( model_comp_from_field.text, model_comp_to_field.length ? model_comp_to_field.text : nullptr, note );

		tip ( run_id, L"Every frame goes through these nodes, with its _albedo.png pass when it has one, and is saved under the same name", run_box );
		sy += 32.0f;

	} else {

		assets::graph_node& item = graph.nodes [ static_cast < size_t > ( model_node_pick ) ];
		const assets::node_kind_info& info = kinds [ item.kind ];

		if ( model_node_fields_for != model_node_pick ) {

			for ( int32_t f = 0; f < assets::node_value_count; f++ )
				set_field_text ( model_node_fields [ f ], base::writer ( ).fixed ( item.values [ f ], 2 ).text ( ) );

			model_node_fields_for = model_node_pick;

		}

		c.text ( info.name, render::font::UI_STRONG, math::vec2 ( sx, sy + 8.0f ), ink ( tone::INK ) );
		sy += 20.0f;
		sy += c.paragraph ( info.about, render::font::SMALL, math::vec2 ( sx, sy ), sw, ink ( tone::INK_SOFT ) ) + 8.0f;

		for ( int32_t f = 0; f < assets::node_value_count && info.fields [ f ]; f++ ) {

			c.text ( info.fields [ f ], render::font::SMALL, math::vec2 ( sx, sy + 12.0f ), ink ( tone::INK_SOFT ) );

			if ( text_field ( make_id ( "node_field", f ), model_node_fields [ f ], math::rect ( sx + 80.0f, sy, sw - 80.0f, 24.0f ), L"0", 0, render::font::SMALL ) ) {

				double parsed = 0.0;

				if ( base::parse_real ( model_node_fields [ f ].text, parsed ) )
					item.values [ f ] = static_cast < float > ( parsed );

				redraw ( 2 );

			}

			sy += 30.0f;

		}

		if ( model_node_target == 1 && item.kind == static_cast < int32_t > ( assets::shader_kind::IMAGE ) && model_shader_material >= 0 && model_shader_material < model_pbr.count ( ) ) {

			base::list < base::text > held_paths;
			int32_t slot = base::clamp ( static_cast < int32_t > ( item.values [ 1 ] + 0.5f ), 0, assets::shader_picture_limit - 1 );

			assets::split_pictures ( model_pbr [ static_cast < size_t > ( model_shader_material ) ].picture.get ( ), held_paths );

			const wchar_t* held = slot < held_paths.count ( ) && held_paths [ static_cast < size_t > ( slot ) ].get ( ) ? held_paths [ static_cast < size_t > ( slot ) ].get ( ) : L"";
			const wchar_t* leaf = held;

			for ( const wchar_t* at = held; *at; at++ )
				if ( *at == L'/' || *at == L'\\' )
					leaf = at + 1;

			c.text ( base::writer ( ).add ( L"picture " ).number ( slot ).add ( L" of " ).number ( held_paths.count ( ) ).text ( ), render::font::SMALL, math::vec2 ( sx, sy + 8.0f ), ink ( tone::INK_SOFT ) );
			sy += 18.0f;
			model_shader_picture.browse = plugin::browse_file;
			model_shader_picture.browse_types = L"*.png;*.jpg;*.jpeg";

			if ( text_field ( make_id ( "node_picture" ), model_shader_picture, math::rect ( sx, sy, sw, 24.0f ), *leaf ? leaf : L"A .png or .jpg file", icons::FOLDER, render::font::SMALL ) && model_shader_picture.length ) {

				model_shader_op ( L"image", nullptr, nullptr, model_node_pick, -1, 0, model_shader_picture.text, 0.0, 0.0, note );
				set_field_text ( model_shader_picture, L"" );

			}

			sy += 30.0f;

		}

		if ( info.output && button ( make_id ( "node_remove" ), math::rect ( sx, sy + 4.0f, sw, 26.0f ), L"Remove node", icons::REMOVE, false ) )
			node_view_op ( L"remove", nullptr, model_node_pick, -1, 0, 0.0, 0.0, note );

		sy += 36.0f;

	}

	node_side_scroll.target = base::min ( node_side_scroll.target, base::max ( sy + node_side_scroll.offset - side.bottom ( ) + 12.0f, 0.0f ) );
	c.pop_clip ( );
	c.pop_clip ( );

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

}