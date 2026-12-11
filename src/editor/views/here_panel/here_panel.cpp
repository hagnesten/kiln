#include "editor/views/here_panel/here_panel.h"
#include "base/writer/writer.h"

float models::editor::draw_here_panel ( math::rect area, float y ) {

	plugin::painter& c = paint ( );
	float row_h = metric::list_row;
	float left = area.x + 12.0f;
	float right = area.right ( ) - 12.0f;
	int32_t place = model_here_place ( );
	math::rect header ( area.x + 4.0f, y, area.w - 8.0f, row_h );
	uint64_t header_id = make_id ( "model_here_header" );
	plugin::widget& header_state = state ( header_id );

	if ( interact ( header_id, header, header_state ) ) {

		model_here_open = !model_here_open;
		redraw ( 2 );

	}

	if ( header_state.hover > 0.5f )
		c.fill ( header, metric::radius, ink ( tone::HOVER ) );

	c.icon ( icons::INFO, math::vec2 ( left + 6.0f, y + row_h * 0.5f ), 11.0f, ink ( tone::ACCENT ) );
	c.text ( L"What can I do here?", render::font::SMALL_STRONG, math::vec2 ( left + 20.0f, y + row_h * 0.5f ), ink ( tone::INK_SOFT ) );
	c.icon ( model_here_open ? icons::CHEVRON_UP : icons::CHEVRON_DOWN, math::vec2 ( right - 6.0f, y + row_h * 0.5f ), 10.0f, ink ( tone::INK_FAINT ) );
	c.text ( here_entries [ place ].title, render::font::SMALL, math::vec2 ( right - 20.0f, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT, base::max ( right - left - 170.0f, 40.0f ) );
	y += row_h + 2.0f;

	if ( model_here_open ) {

		base::list < int32_t > actions;

		y += c.paragraph ( here_entries [ place ].explain, render::font::SMALL, math::vec2 ( left, y + 2.0f ), right - left, ink ( tone::INK_SOFT ) ) + 8.0f;
		here_actions ( place, actions );

		for ( int32_t k = 0; k < actions.count ( ); k++ ) {

			int32_t action = actions [ static_cast < size_t > ( k ) ];
			math::rect line ( area.x + 4.0f, y, area.w - 8.0f, row_h );
			uint64_t id = make_id ( "model_here_row", k );
			plugin::widget& row = state ( id );
			base::writer keys;
			const shell::key_chord* chord = model_key_bindings ? model_key_bindings + action * 2 : &shell::key_actions [ action ].first;

			if ( interact ( id, line, row ) )
				model_here_request = action;

			if ( row.hover > 0.5f )
				c.fill ( line, metric::radius, ink ( tone::HOVER ) );

			shell::chord_text ( *chord, keys );
			c.text ( shell::key_actions [ action ].label, render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK ), render::align::LEFT, right - left - ( keys.size ( ) ? here_shortcut_width : 0.0f ) );

			if ( keys.size ( ) )
				c.text ( keys.text ( ), render::font::SMALL, math::vec2 ( right, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::RIGHT );

			y += row_h;

		}

		base::writer footer;

		here_finder_keys ( model_key_bindings, footer );
		footer.add ( L" finds every other command." );
		c.text ( footer.text ( ), render::font::SMALL, math::vec2 ( left, y + row_h * 0.5f ), ink ( tone::INK_FAINT ), render::align::LEFT, right - left );
		y += row_h + 4.0f;

	}

	c.fill ( math::rect ( left, y, right - left, 1.0f ), 0.0f, ink ( tone::LINE ) );

	return y + 10.0f;

}