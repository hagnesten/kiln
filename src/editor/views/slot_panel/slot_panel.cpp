#include "editor/views/slot_panel/slot_panel.h"
#include "editor/tools/material_slots/material_slots.h"
#include "editor/views/scene_inspector/scene_inspector.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_slot_panel ( math::rect area, float y, int32_t object ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	const scene_object& owner = *scene_geometry ( item );
	base::writer note;
	base::text name ( item.name.get ( ) );

	if ( model_slot_pick > owner.slots.count ( ) )
		model_slot_pick = 0;

	y = section ( left, right, y, L"MATERIAL SLOTS", base::writer ( ).number ( owner.slots.count ( ) + 1 ).add ( owner.slots.empty ( ) ? L" material" : L" materials" ).text ( ) );

	int32_t remove_at = -1;

	for ( int32_t s = 0; s <= owner.slots.count ( ); s++ ) {

		const float* color = s ? owner.slots [ static_cast < size_t > ( s - 1 ) ].color : item.color;
		math::rect row ( left, y, right - left, slot_row_height );
		uint64_t id = make_id ( "model_slot_row", s );
		plugin::widget& widget = state ( id );

		if ( interact ( id, math::rect ( row.x, row.y, row.w - 28.0f, row.h ), widget ) )
			model_slot_pick = s;

		if ( model_slot_pick == s )
			c.fill ( row, 0.0f, ink ( tone::SELECT ) );
		else if ( widget.hover > 0.5f )
			c.fill ( row, 0.0f, ink ( tone::HOVER ) );

		c.outline ( math::rect ( row.x + 6.0f, row.y + 5.0f, 14.0f, 14.0f ), 3.0f, render::color ( color [ 0 ], color [ 1 ], color [ 2 ], 1.0f ), 1.0f, ink ( tone::LINE_STRONG ) );
		c.text ( s ? owner.slots [ static_cast < size_t > ( s - 1 ) ].name.get ( ) : L"base (the object's color)", render::font::SMALL, math::vec2 ( row.x + 28.0f, row.center ( ).y ), ink ( tone::INK ), render::align::LEFT, row.w - 60.0f );
		tip ( id, L"Pick this slot; the buttons below give it faces", row );

		if ( s && icon_button ( make_id ( "model_slot_remove", s ), math::vec2 ( row.right ( ) - 12.0f, row.center ( ).y ), 20.0f, icons::REMOVE, 10.0f, L"Remove this slot; its faces go back to base" ) )
			remove_at = s;

		y += slot_row_height + 2.0f;

	}

	if ( remove_at > 0 ) {

		base::text gone = owner.slots [ static_cast < size_t > ( remove_at - 1 ) ].name;

		model_material_slots ( L"remove", name.get ( ), gone.get ( ), nullptr, -1.0, -1.0, nullptr, note );
		model_slot_pick = 0;

	}

	y += 4.0f;

	float half = math::floor ( ( right - left - 36.0f ) * 0.5f );
	math::rect name_box ( left, y, half, 24.0f );
	math::rect color_box ( left + half + 6.0f, y, half, 24.0f );

	text_field ( make_id ( "model_slot_name" ), model_slot_name_field, name_box, L"Slot name", icons::TAG, render::font::SMALL );
	text_field ( make_id ( "model_slot_color" ), model_slot_color_field, color_box, L"Color, e07b39", icons::COLOR, render::font::SMALL );

	if ( icon_button ( make_id ( "model_slot_add" ), math::vec2 ( right - 12.0f, y + 12.0f ), 22.0f, icons::ADD, 11.0f, L"Add a slot with this name and color, or recolor the slot of that name" ) && model_slot_name_field.length ) {

		bool exists = find_object_slot ( owner, model_slot_name_field.text ) > 0;

		if ( model_material_slots ( exists ? L"set" : L"add", name.get ( ), model_slot_name_field.text, model_slot_color_field.length ? model_slot_color_field.text : nullptr, -1.0, -1.0, nullptr, note ) && !exists )
			model_slot_pick = owner.slots.count ( );

	}

	y += 32.0f;

	const wchar_t* labels [ 4 ] = { L"Top", L"Sides", L"Bottom", L"All" };
	const wchar_t* rules [ 4 ] = { L"up", L"sides", L"down", L"all" };
	const wchar_t* tips [ 4 ] = { L"Give the picked slot every face that points up", L"Give the picked slot every face that points sideways", L"Give the picked slot every face that points down", L"Give the picked slot every face" };
	float quarter = math::floor ( ( right - left - 12.0f ) / 4.0f );
	base::text picked_name ( model_slot_pick ? owner.slots [ static_cast < size_t > ( model_slot_pick - 1 ) ].name.get ( ) : L"base" );

	for ( int32_t b = 0; b < 4; b++ ) {

		uint64_t id = make_id ( "model_slot_assign", b );
		math::rect box ( left + static_cast < float > ( b ) * ( quarter + 4.0f ), y, quarter, slot_button_height );

		if ( button ( id, box, labels [ b ], 0, false ) )
			model_material_slots ( L"assign", name.get ( ), picked_name.get ( ), nullptr, -1.0, -1.0, rules [ b ], note );

		tip ( id, tips [ b ], box );

	}

	y += slot_button_height + 12.0f;

	if ( base::same_text ( model_editing_object.get ( ), item.name.get ( ) ) ) {

		uint64_t id = make_id ( "model_slot_selected" );
		math::rect box ( left, y - 4.0f, right - left, slot_button_height );

		if ( button ( id, box, L"Give the clicked faces", icons::CHECK, true ) )
			model_material_slots ( L"assign", name.get ( ), picked_name.get ( ), nullptr, -1.0, -1.0, L"selected", note );

		tip ( id, L"Click faces in the viewport in face mode (Shift+click adds more), then give them the picked slot", box );
		y += slot_button_height + 8.0f;

	}

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}