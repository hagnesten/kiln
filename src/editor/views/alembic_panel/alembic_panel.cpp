#include "editor/views/alembic_panel/alembic_panel.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

float models::editor::draw_alembic_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float third = math::floor ( ( right - left - 12.0f ) / 3.0f );
	base::writer note;
	const wchar_t* labels [ 3 ] = { L"Export", L"Import", L"Preview" };
	const wchar_t* ops [ 3 ] = { L"export", L"import", L"state" };
	const wchar_t* tips [ 3 ] = { L"Write the model, the scene objects with their animation and the cameras to the .abc file", L"Bring the file's meshes and cameras into the scene; moving meshes play back as point caches", L"Say what an export would hold without writing anything" };

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( L"ALEMBIC", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"Alembic .abc files carry meshes, cameras and baked animation between apps as a point cache: every frame's vertex positions, exactly as they were simulated or animated.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_SOFT ) ) + 6.0f;
	model_alembic_field.browse = plugin::browse_save;
	model_alembic_field.browse_types = L"*.abc";
	text_field ( make_id ( "model_alembic_path" ), model_alembic_field, math::rect ( left, y, right - left, 24.0f ), L"C:\\shots\\scene.abc", icons::FOLDER, render::font::SMALL );
	y += 32.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		uint64_t id = make_id ( "model_alembic_button", k );
		math::rect box ( left + static_cast < float > ( k ) * ( third + 6.0f ), y, third, alembic_button_height );

		if ( button ( id, box, labels [ k ], k == 0 ? icons::EXPORT : ( k == 1 ? icons::FOLDER : 0 ), false ) )
			model_alembic ( ops [ k ], model_alembic_field.length ? model_alembic_field.text : nullptr, 0, note );

		tip ( id, tips [ k ], box );

	}

	y += alembic_button_height + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}