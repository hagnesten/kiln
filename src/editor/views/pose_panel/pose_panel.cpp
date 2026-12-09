#include "editor/views/pose_panel/pose_panel.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_pose_library ( float y, float left, float right ) {

	plugin::painter& c = paint ( );
	base::writer note;
	base::writer count;
	double blend = 1.0;

	if ( !model_pose_blend_field.length )
		set_field_text ( model_pose_blend_field, L"1.00" );

	base::parse_real ( model_pose_blend_field.text, blend );
	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( L"POSE LIBRARY", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	count.number ( model_poses.count ( ) ).add ( model_poses.count ( ) == 1 ? L" pose" : L" poses" ).add ( model_posed ( ) ? L", posed" : L", at rest" );
	c.text ( count.text ( ), render::font::TINY, math::vec2 ( right, y + 6.0f ), ink ( tone::INK_FAINT ), render::align::RIGHT );
	y += 16.0f;

	float blend_w = 64.0f;
	math::rect name_box ( left, y, right - left - blend_w - 38.0f, 24.0f );
	math::rect blend_box ( name_box.right ( ) + 6.0f, y, blend_w, 24.0f );

	bool entered = text_field ( make_id ( "model_pose_name" ), model_pose_name_field, name_box, L"Pose name", icons::TAG, render::font::SMALL );

	text_field ( make_id ( "model_pose_blend" ), model_pose_blend_field, blend_box, L"blend", 0, render::font::SMALL );
	tip ( make_id ( "model_pose_blend" ), L"How much of a pose Apply mixes in: 1 replaces, 0.5 goes halfway from the current pose", blend_box );

	if ( ( icon_button ( make_id ( "model_pose_save" ), math::vec2 ( right - 12.0f, y + 12.0f ), 22.0f, icons::ADD, 11.0f, L"Save the current pose (or the rest pose) under this name" ) || entered ) && model_pose_name_field.length )
		model_pose_library ( L"save", model_pose_name_field.text, 1.0, note );

	y += 32.0f;

	int32_t remove_at = -1;

	for ( int32_t p = 0; p < model_poses.count ( ) && p < pose_rows_shown; p++ ) {

		const pose_entry& pose = model_poses [ static_cast < size_t > ( p ) ];
		math::rect row ( left, y, right - left, pose_row_height );
		uint64_t apply_id = make_id ( "model_pose_apply", p );
		uint64_t remove_id = make_id ( "model_pose_remove", p );

		if ( p % 2 )
			c.fill ( row, 0.0f, ink ( tone::SUNKEN ).fade ( 0.5f ) );

		c.icon ( icons::PERSON, math::vec2 ( row.x + 10.0f, row.center ( ).y ), 12.0f, ink ( tone::INK_SOFT ) );
		c.text ( pose.name.get ( ), render::font::SMALL, math::vec2 ( row.x + 24.0f, row.center ( ).y ), ink ( tone::INK ), render::align::LEFT, row.w - 90.0f );

		if ( icon_button ( apply_id, math::vec2 ( row.right ( ) - 40.0f, row.center ( ).y ), 22.0f, icons::CHECK, 11.0f, L"Apply this pose, mixed by the blend amount" ) )
			model_pose_library ( L"apply", pose.name.get ( ), blend, note );

		if ( icon_button ( remove_id, math::vec2 ( row.right ( ) - 12.0f, row.center ( ).y ), 22.0f, icons::REMOVE, 11.0f, L"Remove this pose from the library" ) )
			remove_at = p;

		y += pose_row_height;

	}

	if ( remove_at >= 0 ) {

		base::text name = model_poses [ static_cast < size_t > ( remove_at ) ].name;

		model_pose_library ( L"remove", name.get ( ), 1.0, note );

	}

	if ( model_poses.count ( ) > pose_rows_shown )
		c.text ( base::writer ( ).add ( L"and " ).number ( model_poses.count ( ) - pose_rows_shown ).add ( L" more; list them in the finder" ).text ( ), render::font::TINY, math::vec2 ( left, y + 8.0f ), ink ( tone::INK_FAINT ) );

	if ( model_poses.count ( ) > pose_rows_shown )
		y += 18.0f;

	if ( model_poses.empty ( ) ) {

		c.text ( L"Pose the skeleton (IK, aim or a clip), name it above and save.", render::font::SMALL, math::vec2 ( left, y + 8.0f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
		y += 22.0f;

	}

	if ( button ( make_id ( "model_pose_rest" ), math::rect ( left, y + 4.0f, right - left, 28.0f ), L"Back to the rest pose", icons::UNDO, false ) )
		model_pose_library ( L"rest", nullptr, 1.0, note );

	y += 40.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}