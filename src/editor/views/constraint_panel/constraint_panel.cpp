#include "editor/views/constraint_panel/constraint_panel.h"
#include "editor/tools/bone_constraints/bone_constraints.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_bone_constraints ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	base::writer note;
	const assets::outline_item& picked = model_outline [ static_cast < size_t > ( outline_pick ) ];
	base::text bone ( picked.name.get ( ) );
	int32_t mine = 0;

	for ( const bone_constraint& item : model_bone_constraints )
		mine += base::same_text ( item.bone.get ( ), bone.get ( ) ) ? 1 : 0;

	y = section ( left, right, y, L"CONSTRAINTS", base::writer ( ).number ( mine ).add ( L" on this bone" ).text ( ) );

	float x = left;

	for ( int32_t k = 0; k < bone_constraint_kind_count; k++ ) {

		float chip_w = math::ceil ( chip_width ( bone_constraint_names [ k ] ) );

		if ( x + chip_w > right ) {

			x = left;
			y += constraint_chip + 4.0f;

		}

		uint64_t id = make_id ( "model_constraint_kind", k );
		math::rect box ( x, y, chip_w, constraint_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, bone_constraint_names [ k ], model_constraint_kind_pick == k, true ) )
			model_constraint_kind_pick = k;

		tip ( id, bone_constraint_about [ k ], box );
		x += chip_w + 4.0f;

	}

	y += constraint_chip + 8.0f;

	bool ik = model_constraint_kind_pick == static_cast < int32_t > ( bone_constraint_kind::IK );
	bool angled = model_constraint_kind_pick == static_cast < int32_t > ( bone_constraint_kind::LIMIT_ROTATION );
	bool boxed = model_constraint_kind_pick == static_cast < int32_t > ( bone_constraint_kind::LIMIT_LOCATION ) || angled;
	float half = math::floor ( ( right - left - 36.0f ) * 0.5f );
	bool spline = model_constraint_kind_pick == static_cast < int32_t > ( bone_constraint_kind::SPLINE_IK );
	math::rect target_box ( left, y, ik || spline ? half : right - left - 30.0f, 24.0f );

	text_field ( make_id ( "model_constraint_target" ), model_constraint_target_field, target_box, angled ? L"45, or per axis: -30 30 0 0 -90 10" : boxed ? L"min x y z max x y z" : spline ? L"Curve object" : L"Target bone or scene item", icons::LINK, render::font::SMALL );

	if ( ik || spline )
		text_field ( make_id ( "model_constraint_pole" ), model_constraint_pole_field, math::rect ( target_box.right ( ) + 6.0f, y, half, 24.0f ), spline ? L"Bones stretch twist: 3 1 0 90" : L"Pole (optional)", icons::LOCATION, render::font::SMALL );

	if ( icon_button ( make_id ( "model_constraint_add" ), math::vec2 ( right - 12.0f, y + 12.0f ), 22.0f, icons::ADD, 11.0f, L"Add this constraint to the picked bone" ) ) {

		const wchar_t* kind = bone_constraint_names [ model_constraint_kind_pick ];

		if ( spline )
			model_bone_constraint ( L"add", bone.get ( ), kind, model_constraint_target_field.text, nullptr, 1.0, model_constraint_pole_field.text, -1, note );
		else if ( boxed )
			model_bone_constraint ( L"add", bone.get ( ), kind, nullptr, nullptr, 1.0, model_constraint_target_field.text, -1, note );
		else
			model_bone_constraint ( L"add", bone.get ( ), kind, model_constraint_target_field.text, ik ? model_constraint_pole_field.text : nullptr, 1.0, nullptr, -1, note );

	}

	y += 32.0f;

	int32_t remove_at = -1;
	int32_t toggle_at = -1;

	for ( int32_t i = 0; i < model_bone_constraints.count ( ); i++ ) {

		const bone_constraint& item = model_bone_constraints [ static_cast < size_t > ( i ) ];

		if ( !base::same_text ( item.bone.get ( ), bone.get ( ) ) )
			continue;

		math::rect row ( left, y, right - left, constraint_row );
		base::writer label;

		label.add ( bone_constraint_names [ static_cast < int32_t > ( item.kind ) ] );

		if ( !item.target.empty ( ) )
			label.add ( L"  " ).add ( item.target.get ( ) );

		if ( !item.pole.empty ( ) )
			label.add ( L", pole " ).add ( item.pole.get ( ) );

		if ( item.kind == bone_constraint_kind::LIMIT_ROTATION && item.axes )
			label.add ( L"  x " ).fixed ( item.values [ 0 ], 0 ).add ( L".." ).fixed ( item.values [ 1 ], 0 ).add ( L" y " ).fixed ( item.values [ 2 ], 0 ).add ( L".." ).fixed ( item.values [ 3 ], 0 ).add ( L" z " ).fixed ( item.values [ 4 ], 0 ).add ( L".." ).fixed ( item.values [ 5 ], 0 );
		else if ( item.kind == bone_constraint_kind::LIMIT_ROTATION )
			label.add ( L"  " ).fixed ( item.values [ 0 ], 0 ).add ( L" degrees" );
		else if ( item.kind == bone_constraint_kind::SPLINE_IK ) {

			if ( item.values [ 1 ] >= 0.5f )
				label.add ( L", stretch" );

			if ( item.values [ 2 ] != 0.0f )
				label.add ( L", twist " ).fixed ( item.values [ 2 ], 0 ).add ( L".." ).fixed ( item.values [ 3 ], 0 );
			else if ( item.values [ 3 ] != 0.0f )
				label.add ( L", twist " ).fixed ( item.values [ 3 ], 0 );

		}

		c.fill ( row, 0.0f, ink ( tone::SUNKEN ).fade ( 0.5f ) );
		c.text ( label.text ( ), render::font::SMALL, math::vec2 ( row.x + 8.0f, row.center ( ).y ), item.enabled ? ink ( tone::INK ) : ink ( tone::INK_FAINT ), render::align::LEFT, row.w - 70.0f );

		if ( icon_button ( make_id ( "model_constraint_toggle", i ), math::vec2 ( row.right ( ) - 40.0f, row.center ( ).y ), 22.0f, item.enabled ? icons::VIEW : icons::CLOSE, 11.0f, item.enabled ? L"Turn this constraint off" : L"Turn this constraint on" ) )
			toggle_at = i;

		if ( icon_button ( make_id ( "model_constraint_remove", i ), math::vec2 ( row.right ( ) - 12.0f, row.center ( ).y ), 22.0f, icons::REMOVE, 11.0f, L"Remove this constraint" ) )
			remove_at = i;

		y += constraint_row + 2.0f;

	}

	if ( toggle_at >= 0 )
		model_bone_constraint ( model_bone_constraints [ static_cast < size_t > ( toggle_at ) ].enabled ? L"disable" : L"enable", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, toggle_at, note );

	if ( remove_at >= 0 )
		model_bone_constraint ( L"remove", nullptr, nullptr, nullptr, nullptr, -1.0, nullptr, remove_at, note );

	if ( !mine ) {

		c.text ( L"Pick a kind, name a target and add.", render::font::SMALL, math::vec2 ( left, y + 8.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
		y += 22.0f;

	}

	y += 8.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}