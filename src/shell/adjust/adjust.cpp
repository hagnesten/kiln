#include "shell/adjust/adjust.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "shell/style/icons/icons.h"
#include "editor/core/core.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void shell::app::adjust_record ( int32_t entry, int32_t before, const plugin::mcp_argument* args, int32_t count ) {

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;

	if ( !editor || entry < 0 || entry >= finder.entries.count ( ) )
		return;

	const finder_entry& item = finder.entries [ static_cast < size_t > ( entry ) ];
	int32_t after = editor->model_steps.at;

	if ( after != before + 1 || item.inputs.empty ( ) || base::same_text ( item.name.get ( ), L"model_undo" ) || base::same_text ( item.name.get ( ), L"model_redo" ) ) {

		if ( after != before )
			adjust_entry = -1;

		return;

	}

	adjust_entry = entry;
	adjust_at = after;
	adjust_folded = false;
	adjust_content = 0.0f;

	for ( int32_t k = 0; k < finder_input_room; k++ ) {

		set_field_text ( adjust_values [ k ], L"" );

		for ( int32_t a = 0; k < item.inputs.count ( ) && a < count; a++ )
			if ( base::same_text ( args [ a ].key, item.inputs [ static_cast < size_t > ( k ) ].name.get ( ) ) )
				set_field_text ( adjust_values [ k ], args [ a ].value );

	}

}

bool shell::app::adjust_apply ( ) {

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;

	if ( !editor || adjust_entry < 0 || editor->model_steps.at != adjust_at )
		return false;

	int32_t entry = adjust_entry;
	const finder_entry& item = finder.entries [ static_cast < size_t > ( entry ) ];
	base::list < base::text > names;
	base::list < base::text > values;
	base::list < plugin::mcp_argument > passed;
	base::text reply;

	for ( int32_t k = 0; k < item.inputs.count ( ) && k < finder_input_room; k++ )
		if ( adjust_values [ k ].length ) {

			names.push ( item.inputs [ static_cast < size_t > ( k ) ].name );
			values.push ( base::text ( adjust_values [ k ].text ) );

		}

	for ( int32_t k = 0; k < names.count ( ); k++ )
		passed.push ( plugin::mcp_argument { names [ static_cast < size_t > ( k ) ].get ( ), values [ static_cast < size_t > ( k ) ].get ( ) } );

	call_tool ( finder_entry_of ( "model_undo" ), nullptr, 0, reply );

	return call_tool ( entry, passed.data ( ), passed.count ( ), reply );

}

void shell::app::draw_adjust ( ) {

	models::editor* editor = tool ? static_cast < models::editor* > ( tool ) : nullptr;

	if ( !editor || !editor->model_open || adjust_entry < 0 || adjust_entry >= finder.entries.count ( ) || finder.open || shortcuts_open || assets_open || console.open )
		return;

	if ( editor->model_steps.at != adjust_at ) {

		adjust_entry = -1;

		return;

	}

	const finder_entry& item = finder.entries [ static_cast < size_t > ( adjust_entry ) ];
	int32_t shown = base::min ( item.inputs.count ( ), adjust_shown_room );
	float height = adjust_head + ( adjust_folded ? 0.0f : ( adjust_content > 0.0f ? adjust_content : static_cast < float > ( shown ) * adjust_gap ) + 44.0f );
	math::rect view = editor->model_dock.center.w > adjust_width * 0.5f ? editor->model_dock.center : work_area;
	float lift = view.h > height + 120.0f && editor->model_dock.center.w > adjust_width * 0.5f ? 52.0f : 8.0f;
	math::rect panel ( view.x + 8.0f, view.bottom ( ) - height - lift, base::min ( adjust_width, view.w - 16.0f ), height );
	uint64_t panel_id = make_id ( "adjust_panel" );
	base::writer title;

	interact ( panel_id, panel, state ( panel_id ) );
	canvas.outline ( panel, 6.0f, ink ( plugin::tone::PANEL ), 1.0f, ink ( plugin::tone::LINE_STRONG ) );
	title.add ( L"Adjust " ).add ( item.title.get ( ) );

	math::rect head ( panel.x, panel.y, panel.w, adjust_head );
	uint64_t head_id = make_id ( "adjust_head" );
	plugin::widget& head_item = state ( head_id );

	if ( interact ( head_id, head, head_item ) )
		adjust_folded = !adjust_folded;

	canvas.icon ( adjust_folded ? icons::CHEVRON_RIGHT : icons::CHEVRON_DOWN, math::vec2 ( head.x + 14.0f, head.center ( ).y ), 10.0f, ink ( plugin::tone::INK_SOFT ) );
	canvas.text ( title.text ( ), render::font::UI_STRONG, math::vec2 ( head.x + 28.0f, head.center ( ).y ), ink ( plugin::tone::INK ), render::align::LEFT, head.w - 40.0f );
	tip ( head_id, L"Change the last operation's settings and apply them again: it is undone and redone with the new values", head );

	if ( adjust_folded )
		return;

	float y = head.bottom ( );
	float first = y;
	bool apply = false;

	for ( int32_t k = 0; k < shown; k++ ) {

		const finder_input& input = item.inputs [ static_cast < size_t > ( k ) ];
		bool submitted = false;

		canvas.text ( input.name.get ( ), render::font::SMALL, math::vec2 ( panel.x + 12.0f, y + 8.0f ), ink ( plugin::tone::INK_SOFT ) );

		if ( !input.about.empty ( ) ) {

			math::rect label ( panel.x + 10.0f, y, panel.w - 20.0f, 16.0f );
			uint64_t label_id = make_id ( "adjust_about", k );

			if ( canvas.measure ( input.about.get ( ), render::font::TINY ) <= panel.w - 102.0f )
				canvas.text ( input.about.get ( ), render::font::TINY, math::vec2 ( panel.x + 90.0f, y + 8.0f ), ink ( plugin::tone::INK_FAINT ) );
			else {

				canvas.icon ( icons::INFO, math::vec2 ( panel.right ( ) - 18.0f, y + 8.0f ), 10.0f, ink ( plugin::tone::INK_FAINT ) );
				interact ( label_id, label, state ( label_id ) );
				tip ( label_id, input.about.get ( ), label );

			}

		}

		y += draw_input ( make_id ( "adjust_value", k ), input, adjust_values [ k ], math::rect ( panel.x + 10.0f, y + 16.0f, panel.w - 20.0f, adjust_field ), submitted ) + 24.0f;

		if ( submitted )
			apply = true;

	}

	if ( math::abs ( adjust_content - ( y - first ) ) > 0.5f ) {

		adjust_content = y - first;
		pending = base::max ( pending, 2 );

	}

	if ( button ( make_id ( "adjust_apply" ), math::rect ( panel.right ( ) - 100.0f, y + 6.0f, 90.0f, 28.0f ), L"Apply", icons::REFRESH, true ) )
		apply = true;

	canvas.text ( L"Enter applies", render::font::SMALL, math::vec2 ( panel.x + 12.0f, y + 20.0f ), ink ( plugin::tone::INK_FAINT ) );

	if ( apply )
		adjust_apply ( );

}