#include "editor/views/edge_panel/edge_panel.h"
#include "editor/views/scene_inspector/scene_inspector.h"
#include "editor/tools/edge_weights/edge_weights.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "assets/edge_marks/edge_marks.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_edge_panel ( math::rect area, float y, int32_t object ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	const scene_object& owner = *scene_geometry ( item );
	base::writer note;
	base::writer counts;
	const wchar_t* kind_tips [ 2 ] = { L"Crease: subdivision keeps these edges sharper, fully sharp at 1", L"Bevel: a bevel modifier set to weights chamfers only these edges, by width times the weight" };

	if ( !model_edge_value.length )
		set_field_text ( model_edge_value, L"1.00" );

	if ( !model_edge_angle.length )
		set_field_text ( model_edge_angle, L"30" );

	counts.number ( assets::count_edge_marks ( owner.edge_marks, assets::edge_mark_crease ) ).add ( L" crease, " ).number ( assets::count_edge_marks ( owner.edge_marks, assets::edge_mark_bevel ) ).add ( L" bevel edges" );
	y = section ( left, right, y, L"EDGE WEIGHTS", counts.text ( ) );

	float x = left;

	for ( int32_t k = 0; k < 2; k++ ) {

		const wchar_t* label = k ? L"Bevel" : L"Crease";
		float chip_w = math::ceil ( chip_width ( label ) );
		uint64_t id = make_id ( "model_edge_kind", k );
		math::rect box ( x, y, chip_w, edge_panel_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, label, model_edge_kind == k, true ) )
			model_edge_kind = k;

		tip ( id, kind_tips [ k ], box );
		x += chip_w + 4.0f;

	}

	y += edge_panel_chip + 8.0f;

	float column = math::floor ( ( right - left - 8.0f ) * 0.5f );

	c.text ( L"weight", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_SOFT ) );
	c.text ( L"sharper than (degrees)", render::font::TINY, math::vec2 ( left + column + 8.0f, y + 6.0f ), ink ( tone::INK_SOFT ) );
	text_field ( make_id ( "model_edge_value" ), model_edge_value, math::rect ( left, y + 12.0f, column, scene_field_height ), L"0 to 1", 0, render::font::SMALL );
	text_field ( make_id ( "model_edge_angle" ), model_edge_angle, math::rect ( left + column + 8.0f, y + 12.0f, column, scene_field_height ), L"30", 0, render::font::SMALL );
	y += scene_field_height + 20.0f;

	double weight = 1.0;
	double angle = 30.0;

	base::parse_real ( model_edge_value.text, weight );
	base::parse_real ( model_edge_angle.text, angle );

	float third = math::floor ( ( right - left - 8.0f ) / 3.0f );
	const wchar_t* labels [ 3 ] = { L"Sharp edges", L"All edges", L"Clear" };
	const wchar_t* tips [ 3 ] = { L"Give the weight to every edge whose faces meet at more than the angle", L"Give the weight to every edge of the object", L"Remove this kind of weight from every edge" };
	const wchar_t* ops [ 3 ] = { L"sharp", L"all", L"clear" };
	const uint32_t glyphs [ 3 ] = { icons::FILTER, icons::GRID, icons::CLOSE };

	for ( int32_t b = 0; b < 3; b++ ) {

		uint64_t id = make_id ( "model_edge_button", b );
		math::rect box ( left + static_cast < float > ( b ) * ( third + 4.0f ), y, third, 28.0f );

		if ( button ( id, box, labels [ b ], glyphs [ b ], false ) )
			model_edge_marks ( ops [ b ], item.name.get ( ), edge_weight_names [ model_edge_kind ], weight, angle, nullptr, note );

		tip ( id, tips [ b ], box );

	}

	y += 38.0f;

	if ( base::same_text ( model_editing_object.get ( ), item.name.get ( ) ) ) {

		uint64_t id = make_id ( "model_edge_selected" );
		math::rect box ( left, y, right - left, 28.0f );

		if ( button ( id, box, L"Weight the clicked edges", icons::CHECK, true ) )
			model_edge_marks ( L"selected", item.name.get ( ), edge_weight_names [ model_edge_kind ], weight, angle, nullptr, note );

		tip ( id, L"Click edges in the viewport in edge mode (Shift+click adds more), then give them this weight", box );
		y += 38.0f;

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}

void models::editor::draw_edge_marks ( math::rect view ) {

	if ( model_scene_pick.kind != scene_kind::OBJECT || model_scene_pick.index < 0 || model_scene_pick.index >= model_objects.count ( ) )
		return;

	const scene_object& owner = *scene_geometry ( model_objects [ static_cast < size_t > ( model_scene_pick.index ) ] );

	if ( owner.edge_marks.empty ( ) )
		return;

	plugin::painter& c = paint ( );
	scene_matrix world;

	scene_world ( model_scene_pick, world );
	c.push_clip ( view );

	for ( int32_t m = 0; m + assets::edge_mark_stride <= owner.edge_marks.count ( ); m += assets::edge_mark_stride ) {

		const float* e = owner.edge_marks.data ( ) + m;
		math::vec2 ends [ 2 ];
		bool shown = true;

		for ( int32_t s = 0; s < 2; s++ ) {

			float placed [ 3 ];

			matrix_point ( world, e + s * 3, placed );

			float point [ 3 ] = { placed [ 0 ], placed [ 2 ], -placed [ 1 ] };

			shown = shown && stage::project_point ( model_frame, view, point, ends [ s ] );

		}

		if ( !shown )
			continue;

		float crease = e [ assets::edge_mark_crease ];
		float bevel = e [ assets::edge_mark_bevel ];

		if ( crease > 0.0f )
			c.line ( ends [ 0 ], ends [ 1 ], 1.5f, render::color ( 0.85f, 0.25f, 0.75f, 0.25f + 0.5f * crease ) );

		if ( bevel > 0.0f )
			c.line ( ends [ 0 ], ends [ 1 ], crease > 0.0f ? 1.0f : 1.5f, render::color ( 0.2f, 0.7f, 0.85f, 0.25f + 0.5f * bevel ) );

	}

	c.pop_clip ( );

}