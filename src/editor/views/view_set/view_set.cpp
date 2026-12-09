#include "editor/views/view_set/view_set.h"
#include "base/strings/strings.h"

const wchar_t* const models::view_toggle_names [ view_toggle_count ] = { L"grid", L"bones", L"hitboxes", L"physics" };

bool models::editor::model_view_set ( const wchar_t* name, const wchar_t* value, base::writer& note ) {

	bool* toggles [ view_toggle_count ] = { &model_show_grid, &model_show_bones, &model_show_hitboxes, &model_show_physics };
	int32_t found = -1;

	for ( int32_t i = 0; name && i < view_toggle_count; i++ )
		if ( base::same_text ( name, view_toggle_names [ i ] ) )
			found = i;

	if ( found < 0 && name && *name ) {

		note.add ( L"View overlays:" );

		for ( const wchar_t* item : view_toggle_names )
			note.add ( L" " ).add ( item );

		return false;

	}

	if ( found >= 0 ) {

		bool on = !value || !*value || base::same_text ( value, L"on" ) || base::same_text ( value, L"true" ) || base::same_text ( value, L"1" );

		if ( value && base::same_text ( value, L"toggle" ) )
			on = !*toggles [ found ];

		*toggles [ found ] = on;
		model_overlay_pick = -2;
		redraw ( 2 );

	}

	for ( int32_t i = 0; i < view_toggle_count; i++ )
		note.add ( i ? L", " : L"Overlays: " ).add ( view_toggle_names [ i ] ).add ( *toggles [ i ] ? L" on" : L" off" );

	return true;

}