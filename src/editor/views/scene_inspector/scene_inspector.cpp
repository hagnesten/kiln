#include "editor/views/scene_inspector/scene_inspector.h"
#include "editor/views/outliner/outliner.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::vector_text ( const float* values, int32_t count, base::writer& out ) {

	for ( int32_t k = 0; k < count; k++ ) {

		float value = values [ k ];

		if ( k )
			out.add ( L" " );

		out.add ( value < 0.0f ? L"-" : L"" ).fixed ( value < 0.0f ? -value : value, 3 );

	}

}

int32_t models::scene_numbers ( const wchar_t* text, float* out, int32_t room ) {

	int32_t count = 0;

	for ( const wchar_t* at = text ? text : L""; *at && count < room; ) {

		wchar_t piece [ 48 ] = { };
		int32_t n = 0;
		double value = 0.0;

		while ( *at == L' ' || *at == L',' )
			at++;

		while ( *at && *at != L' ' && *at != L',' && n < 47 )
			piece [ n++ ] = *at++;

		if ( n && base::parse_real ( piece, value ) )
			out [ count++ ] = static_cast < float > ( value );

	}

	return count;

}

void models::editor::scene_fields_fill ( ) {

	scene_ref ref = model_scene_pick;
	scene_links* links = scene_links_of ( ref );
	base::writer text [ scene_field_count ];

	if ( !links )
		return;

	text [ static_cast < int32_t > ( scene_field::NAME ) ].add ( scene_name_of ( ref ) );
	text [ static_cast < int32_t > ( scene_field::PARENT ) ].add ( links->parent.get ( ) );
	text [ static_cast < int32_t > ( scene_field::COLLECTION ) ].add ( links->collection.get ( ) );
	text [ static_cast < int32_t > ( scene_field::TAGS ) ].add ( links->tags.get ( ) ? links->tags.get ( ) : L"" );

	if ( ref.kind == scene_kind::OBJECT ) {

		const scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];

		vector_text ( item.position, 3, text [ static_cast < int32_t > ( scene_field::POSITION ) ] );
		vector_text ( item.turn, 3, text [ static_cast < int32_t > ( scene_field::TURN ) ] );
		vector_text ( &item.scale, 1, text [ static_cast < int32_t > ( scene_field::SCALE ) ] );
		vector_text ( item.color, 3, text [ static_cast < int32_t > ( scene_field::COLOR ) ] );
		vector_text ( &item.roughness, 1, text [ static_cast < int32_t > ( scene_field::AMOUNT ) ] );

	} else if ( ref.kind == scene_kind::EMPTY ) {

		const scene_empty& item = model_empties [ static_cast < size_t > ( ref.index ) ];

		vector_text ( item.position, 3, text [ static_cast < int32_t > ( scene_field::POSITION ) ] );
		vector_text ( item.turn, 3, text [ static_cast < int32_t > ( scene_field::TURN ) ] );
		vector_text ( &item.scale, 1, text [ static_cast < int32_t > ( scene_field::SCALE ) ] );

	} else if ( ref.kind == scene_kind::LIGHT ) {

		const scene_light& item = model_lights [ static_cast < size_t > ( ref.index ) ];

		vector_text ( item.position, 3, text [ static_cast < int32_t > ( scene_field::POSITION ) ] );
		vector_text ( item.target, 3, text [ static_cast < int32_t > ( scene_field::TARGET ) ] );
		vector_text ( item.color, 3, text [ static_cast < int32_t > ( scene_field::COLOR ) ] );
		vector_text ( &item.power, 1, text [ static_cast < int32_t > ( scene_field::AMOUNT ) ] );
		vector_text ( &item.size, 1, text [ static_cast < int32_t > ( scene_field::SIZE ) ] );

	} else if ( ref.kind == scene_kind::CAMERA ) {

		const scene_camera& item = model_cameras [ static_cast < size_t > ( ref.index ) ];

		vector_text ( item.eye, 3, text [ static_cast < int32_t > ( scene_field::POSITION ) ] );
		vector_text ( item.target, 3, text [ static_cast < int32_t > ( scene_field::TARGET ) ] );
		vector_text ( &item.field, 1, text [ static_cast < int32_t > ( scene_field::AMOUNT ) ] );

	}

	for ( int32_t k = 0; k < scene_field_count; k++ )
		set_field_text ( model_scene_fields [ k ], text [ k ].text ( ) );

	model_scene_fields_for = ref;
	model_scene_fields_revision = model_scene_revision;

}

void models::editor::scene_fields_apply ( int32_t which, base::writer& note ) {

	scene_ref ref = model_scene_pick;
	const wchar_t* name = scene_name_of ( ref );
	base::text own ( name );
	float numbers [ 4 ] [ 3 ] = { };
	scene_field field = static_cast < scene_field > ( which );

	if ( field == scene_field::NAME ) {

		model_scene_node ( L"rename", own.get ( ), model_scene_fields [ which ].text, note );

		return;

	}

	if ( field == scene_field::PARENT ) {

		model_scene_node ( model_scene_fields [ which ].length ? L"parent" : L"unparent", own.get ( ), model_scene_fields [ which ].text, note );

		return;

	}

	if ( field == scene_field::COLLECTION ) {

		model_scene_node ( L"collection", own.get ( ), model_scene_fields [ which ].text, note );

		return;

	}

	if ( field == scene_field::TAGS ) {

		model_asset_tags ( model_scene_fields [ which ].length ? L"set" : L"clear", own.get ( ), model_scene_fields [ which ].text, note );

		return;

	}

	scene_numbers ( model_scene_fields [ static_cast < int32_t > ( scene_field::POSITION ) ].text, numbers [ 0 ], 3 );
	scene_numbers ( model_scene_fields [ static_cast < int32_t > ( scene_field::TURN ) ].text, numbers [ 1 ], 3 );
	scene_numbers ( model_scene_fields [ static_cast < int32_t > ( scene_field::TARGET ) ].text, numbers [ 2 ], 3 );
	scene_numbers ( model_scene_fields [ static_cast < int32_t > ( scene_field::COLOR ) ].text, numbers [ 3 ], 3 );

	float scale = 1.0f;
	float amount = 0.0f;
	float size = 10.0f;

	scene_numbers ( model_scene_fields [ static_cast < int32_t > ( scene_field::SCALE ) ].text, &scale, 1 );
	scene_numbers ( model_scene_fields [ static_cast < int32_t > ( scene_field::AMOUNT ) ].text, &amount, 1 );
	scene_numbers ( model_scene_fields [ static_cast < int32_t > ( scene_field::SIZE ) ].text, &size, 1 );

	if ( ref.kind == scene_kind::OBJECT ) {

		scene_object value;

		value.name = own;

		for ( int32_t k = 0; k < 3; k++ ) {

			value.position [ k ] = numbers [ 0 ] [ k ];
			value.turn [ k ] = numbers [ 1 ] [ k ];
			value.color [ k ] = numbers [ 3 ] [ k ];

		}

		value.scale = scale > 0.0f ? scale : 1.0f;
		value.roughness = amount;
		model_scene_object ( L"move", value, note );

	} else if ( ref.kind == scene_kind::EMPTY ) {

		base::writer place;

		vector_text ( numbers [ 0 ], 3, place );
		place.add ( L" " );
		vector_text ( numbers [ 1 ], 3, place );
		place.add ( L" " );
		vector_text ( &scale, 1, place );
		model_scene_node ( L"place", own.get ( ), place.text ( ), note );

	} else if ( ref.kind == scene_kind::LIGHT ) {

		scene_light value = model_lights [ static_cast < size_t > ( ref.index ) ];

		for ( int32_t k = 0; k < 3; k++ ) {

			value.position [ k ] = numbers [ 0 ] [ k ];
			value.target [ k ] = numbers [ 2 ] [ k ];
			value.color [ k ] = numbers [ 3 ] [ k ];

		}

		value.power = amount;
		value.size = size;
		model_scene_light ( L"add", value, note );

	} else if ( ref.kind == scene_kind::CAMERA ) {

		scene_camera value = model_cameras [ static_cast < size_t > ( ref.index ) ];

		for ( int32_t k = 0; k < 3; k++ ) {

			value.eye [ k ] = numbers [ 0 ] [ k ];
			value.target [ k ] = numbers [ 2 ] [ k ];

		}

		value.field = amount;
		model_scene_camera ( L"add", value, note );

	}

	model_scene_revision++;

}

float models::editor::draw_scene_inspector ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	scene_ref ref = model_scene_pick;
	scene_links* links = scene_links_of ( ref );

	if ( !links )
		return y;

	bool editing_field = false;

	for ( const plugin::field& value : model_scene_fields )
		editing_field = editing_field || focused ( value );

	if ( model_scene_fields_for.kind != ref.kind || model_scene_fields_for.index != ref.index || ( model_scene_fields_revision != model_scene_revision && !editing_field ) )
		scene_fields_fill ( );

	c.icon ( scene_glyph ( ref.kind ), math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::INK_SOFT ) );
	c.text ( scene_name_of ( ref ), render::font::UI_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - 20.0f );
	y += row_h;
	c.text ( ref.kind == scene_kind::OBJECT ? L"Mesh object. Enter in a field applies it." : ref.kind == scene_kind::CAMERA ? L"Camera. Renders can look through it." : ref.kind == scene_kind::LIGHT ? light_kind_label ( ref.index ) :L"Empty: a point other items can follow.", render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
	y += row_h + 4.0f;

	const wchar_t* labels [ scene_field_count ] = { L"name", L"parent", L"collection", ref.kind == scene_kind::CAMERA ? L"eye" : L"position", L"turn", L"scale", L"target", L"color", ref.kind == scene_kind::LIGHT ? L"power" : ref.kind == scene_kind::CAMERA ? L"field" : L"roughness", L"size", L"tags" };
	const wchar_t* hints [ scene_field_count ] = { L"unique name", L"item to follow, empty for none", L"group name", L"x y z", L"degrees about x y z", L"1 is the file's size", L"x y z it faces", L"r g b from 0 to 1", ref.kind == scene_kind::CAMERA ? L"degrees" : L"a number", L"edge length", L"words for the asset browser, with commas" };
	bool shown [ scene_field_count ] = { true, true, true, true, ref.kind == scene_kind::OBJECT || ref.kind == scene_kind::EMPTY, ref.kind == scene_kind::OBJECT || ref.kind == scene_kind::EMPTY, ref.kind == scene_kind::LIGHT || ref.kind == scene_kind::CAMERA, ref.kind == scene_kind::OBJECT || ref.kind == scene_kind::LIGHT, ref.kind != scene_kind::EMPTY, ref.kind == scene_kind::LIGHT, true };

	for ( int32_t k = 0; k < scene_field_count; k++ ) {

		if ( !shown [ k ] )
			continue;

		c.text ( labels [ k ], render::font::SMALL, math::vec2 ( left, y + scene_field_height * 0.5f ), ink ( tone::INK_SOFT ) );

		if ( text_field ( make_id ( "model_scene_field", k ), model_scene_fields [ k ], math::rect ( left + scene_label_width, y, right - left - scene_label_width, scene_field_height ), hints [ k ], 0, render::font::SMALL ) ) {

			base::writer note;

			scene_fields_apply ( k, note );
			model_save_note = base::text ( note.text ( ) );
			scene_fields_fill ( );

		}

		y += scene_field_height + 6.0f;

	}

	y += 6.0f;

	float bw = math::floor ( ( right - left - 8.0f ) / 3.0f );
	base::writer note;
	base::writer fresh;

	for ( int32_t n = 1; n < 1000; n++ ) {

		fresh.clear ( );
		fresh.add ( scene_name_of ( ref ) ).add ( L"_" ).number ( n );

		if ( scene_find ( fresh.text ( ) ).kind == scene_kind::NONE )
			break;

	}

	if ( ( ref.kind == scene_kind::OBJECT || ref.kind == scene_kind::EMPTY ) && button ( make_id ( "model_scene_duplicate" ), math::rect ( left, y, bw, 28.0f ), L"Duplicate", icons::LAYERS, false ) )
		model_scene_node ( L"duplicate", scene_name_of ( ref ), fresh.text ( ), note );

	if ( ref.kind == scene_kind::OBJECT && button ( make_id ( "model_scene_instance" ), math::rect ( left + bw + 4.0f, y, bw, 28.0f ), L"Instance", icons::LINK, false ) )
		model_scene_node ( L"instance", scene_name_of ( ref ), fresh.text ( ), note );

	if ( ref.kind == scene_kind::CAMERA && button ( make_id ( "model_scene_look" ), math::rect ( left, y, bw * 2.0f + 4.0f, 28.0f ), L"Look through", icons::VIDEO, false ) )
		model_scene_node ( L"look", scene_name_of ( ref ), nullptr, note );

	if ( button ( make_id ( "model_scene_remove" ), math::rect ( left + ( bw + 4.0f ) * 2.0f, y, bw, 28.0f ), L"Remove", icons::CLOSE, false ) )
		model_scene_node ( L"remove", scene_name_of ( ref ), nullptr, note );

	y += 36.0f;

	if ( ref.kind == scene_kind::OBJECT && model_scene_pick.kind == scene_kind::OBJECT ) {

		float half = math::floor ( ( right - left - 8.0f ) * 0.5f );
		math::rect edit_box ( left, y, half, 28.0f );

		if ( button ( make_id ( "model_scene_edit_mesh" ), edit_box, L"Edit mesh", icons::PENCIL, true ) )
			model_edit_object ( L"begin", scene_name_of ( ref ), note );

		tip ( make_id ( "model_scene_edit_mesh" ), L"Edit this object's own mesh with every model tool; Done puts it back", edit_box );

		if ( button ( make_id ( "model_scene_join" ), math::rect ( left + half + 8.0f, y, half, 28.0f ), L"Join into model", icons::ADD, false ) )
			model_scene_node ( L"join", scene_name_of ( ref ), L"0 0", note );

		tip ( make_id ( "model_scene_join" ), L"Join this object into the model's first draw call", math::rect ( left + half + 8.0f, y, half, 28.0f ) );
		y += 36.0f;

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	if ( model_scene_pick.kind == scene_kind::OBJECT && model_scene_pick.index >= 0 && model_scene_pick.index < model_objects.count ( ) ) {

		y = draw_library_panel ( area, y, model_scene_pick.index );

		if ( model_objects [ static_cast < size_t > ( model_scene_pick.index ) ].library.empty ( ) ) {

			y = draw_generator_panel ( area, y, model_scene_pick.index );
			y = draw_curve_text_panel ( area, y, model_scene_pick.index );
			y = draw_slot_panel ( area, y, model_scene_pick.index );
			y = draw_edge_panel ( area, y, model_scene_pick.index );
			y = draw_modifier_panel ( area, y, model_scene_pick.index );

			math::rect geo_box ( area.x + 12.0f, y + 4.0f, area.w - 24.0f, 26.0f );

			if ( button ( make_id ( "model_scene_geometry" ), geo_box, L"Geometry nodes", icons::LAYERS, false ) ) {

				base::writer geo_note;

				model_geometry_nodes ( L"show", scene_name_of ( model_scene_pick ), nullptr, -1, -1, 0, nullptr, 0.0, 0.0, geo_note );
				model_save_note = base::text ( geo_note.text ( ) );

			}

			tip ( make_id ( "model_scene_geometry" ), L"Build this object's mesh from nodes: scatter, instance, noise, subdivide and more, before its modifiers", geo_box );
			y += 38.0f;
			y = draw_shape_panel ( area, y, model_scene_pick.index );
			y = draw_sim_panel ( area, y, model_scene_pick );
			y = draw_cloth_panel ( area, y, model_scene_pick.index );
			y = draw_hair_panel ( area, y, model_scene_pick.index );
			y = draw_fracture_panel ( area, y, model_scene_pick.index );
			y = draw_dynamic_paint_panel ( area, y, model_scene_pick.index );
			y = draw_retopo_panel ( area, y, model_scene_pick.index );

		}

		y = draw_holdout_panel ( area, y, model_scene_pick.index );
		y = draw_view_layer_panel ( area, y, model_scene_pick.index );

	} else if ( model_scene_pick.kind == scene_kind::EMPTY && model_scene_pick.index >= 0 && model_scene_pick.index < model_empties.count ( ) )
		y = draw_sim_panel ( area, y, model_scene_pick );
	else if ( model_scene_pick.kind == scene_kind::LIGHT && model_scene_pick.index >= 0 && model_scene_pick.index < model_lights.count ( ) )
		y = draw_light_link_panel ( area, y, model_scene_pick.index );

	return y;

}