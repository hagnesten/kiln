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
	c.paragraph ( L"The mesh, color, modifiers and settings come from that file each time this project opens. Place and parent it here, override parts below, or make it local to edit everything.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) );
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
	y += library_button_height + 12.0f;

	c.text ( L"OVERRIDES", render::font::TINY, math::vec2 ( left, y + 6.0f ), ink ( tone::INK_FAINT ) );
	y += 16.0f;
	y += c.paragraph ( L"An overridden part stays as you edit it here while the rest keeps following the file.", render::font::SMALL, math::vec2 ( left, y ), right - left, ink ( tone::INK_FAINT ) ) + 6.0f;

	float x = left;

	for ( int32_t g = 0; g < override_group_count; g++ ) {

		float chip_w = math::ceil ( chip_width ( override_group_names [ g ] ) );
		uint64_t id = make_id ( "model_library_override", g );
		bool on = ( item.overrides & ( 1 << g ) ) != 0;

		if ( x + chip_w > right && x > left ) {

			x = left;
			y += library_chip + 4.0f;

		}

		math::rect box ( x, y, chip_w, library_chip );

		c.outline ( box, metric::radius, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE ) );

		if ( gauge_chip ( id, box, override_group_names [ g ], on, true ) )
			model_library ( on ? L"clear_override" : L"override", override_group_names [ g ], item.name.get ( ), note );

		x += chip_w + 4.0f;

	}

	y += library_chip + 10.0f;

	if ( item.overrides & 4 )
		y = draw_modifier_panel ( area, y, object );

	if ( item.overrides & 2 )
		y = draw_slot_panel ( area, y, object );

	if ( note.size ( ) )
		model_save_note = base::text ( note.text ( ) );

	return y;

}