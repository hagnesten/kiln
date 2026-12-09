#include "editor/views/library_panel/library_panel.h"
#include "editor/views/scene_inspector/scene_inspector.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::editor::draw_library_panel ( math::rect area, float y, int32_t object ) {

	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];

	if ( item.library.empty ( ) )
		return y;

	plugin::painter& c = paint ( );
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	float half = math::floor ( ( right - left - 8.0f ) * 0.5f );
	base::writer note;
	base::writer from;

	const wchar_t* file = item.library.get ( );

	for ( const wchar_t* at = file; *at; at++ )
		if ( *at == L'\\' || *at == L'/' )
			file = at + 1;

	from.add ( item.library_name.get ( ) ? item.library_name.get ( ) : L"" ).add ( L" in " ).add ( file );
	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );
	y += 8.0f;
	c.text ( L"LINKED FROM", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;

	uint64_t path_id = make_id ( "model_library_path" );
	math::rect path_box ( left, y, right - left, 18.0f );

	c.text ( from.text ( ), render::font::SMALL, math::vec2 ( left, y + 9.0f ), ink ( tone::INK_SOFT ) );
	tip ( path_id, item.library.get ( ), path_box );
	y += 24.0f;
	c.paragraph ( L"The mesh, colour, modifiers and settings come from that file each time this project opens. Place and parent it here; make it local to edit the rest.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) );
	y += 50.0f;

	uint64_t reload_id = make_id ( "model_library_reload" );
	uint64_t local_id = make_id ( "model_library_local" );
	math::rect reload_box ( left, y, half, library_button_height );
	math::rect local_box ( left + half + 8.0f, y, half, library_button_height );

	if ( button ( reload_id, reload_box, L"Reload", icons::REFRESH, false ) )
		model_library ( L"reload", nullptr, nullptr, note );

	if ( button ( local_id, local_box, L"Make local", icons::LINK, false ) )
		model_library ( L"local", nullptr, item.name.get ( ), note );

	tip ( reload_id, L"Read the mesh and settings again from the library file", reload_box );
	tip ( local_id, L"Copy the data into this project and stop following the file", local_box );
	y += library_button_height + 10.0f;

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}