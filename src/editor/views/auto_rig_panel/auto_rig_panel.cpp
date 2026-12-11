#include "editor/views/auto_rig_panel/auto_rig_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_auto_rig_panel ( math::rect area, float y ) {

	if ( !model_open || model_workspace != rig_workspace )
		return y;

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	base::writer note;
	const wchar_t* bodies [ 3 ] = { L"auto", L"biped", L"quadruped" };
	const wchar_t* labels [ 3 ] = { L"Rig it", L"Human", L"Animal" };
	const wchar_t* tips [ 3 ] = { L"Read the shape as two- or four-legged and rig it", L"Rig as a two-legged character: spine, neck, head, arms and legs", L"Rig as a four-legged animal: spine, neck, head, tail and four legs" };

	c.text ( L"AUTO-RIG", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"One click places a skeleton inside the model, skins it with heat weights and adds controls: an empty for the body and for each hand and foot, with poles that aim the elbows and knees. Move the empties to pose it.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		uint64_t id = make_id ( "model_auto_rig", k );
		math::rect box ( left + static_cast < float > ( k ) * ( third + 6.0f ), y, third, auto_rig_button_height );

		if ( button ( id, box, labels [ k ], k == 0 ? icons::BRANCH : 0, k == 0 ) )
			model_auto_rig ( bodies [ k ], nullptr, 1.0, note );

		tip ( id, tips [ k ], box );

	}

	y += auto_rig_button_height + 6.0f;

	float half = math::floor ( ( right - left - 6.0f ) * 0.5f );
	uint64_t preview_id = make_id ( "model_auto_rig_preview" );
	uint64_t remove_id = make_id ( "model_auto_rig_remove" );
	math::rect preview_box ( left, y, half, auto_rig_button_height );
	math::rect remove_box ( left + half + 6.0f, y, right - left - half - 6.0f, auto_rig_button_height );

	if ( button ( preview_id, preview_box, L"Preview joints", 0, false ) )
		model_auto_rig ( L"state", L"auto", 0.0, note );

	if ( button ( remove_id, remove_box, L"Remove rig", icons::CLOSE, false ) )
		model_auto_rig ( L"remove", nullptr, 0.0, note );

	tip ( preview_id, L"List where the joints would go without changing anything", preview_box );
	tip ( remove_id, L"Remove the auto-rig's bones, controls and constraints", remove_box );
	y += auto_rig_button_height + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}