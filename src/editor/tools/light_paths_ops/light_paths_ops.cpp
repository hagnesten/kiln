#include "editor/tools/light_paths_ops/light_paths_ops.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* models::editor::light_kind_label ( int32_t light ) const {

	int32_t kind = light >= 0 && light < model_lights.count ( ) ? model_lights [ static_cast < size_t > ( light ) ].kind : 0;

	switch ( kind ) {

		case 1: return L"Point light, used by renders with scene lights.";
		case 2: return L"Spot light, used by renders with scene lights.";
		case 3: return L"Sun light, used by renders with scene lights.";
		case 4: return L"Disk light, used by renders with scene lights.";
		default: return L"Area light, used by renders with scene lights.";

	}

}

bool models::editor::model_light_link ( const wchar_t* op, const wchar_t* light, const wchar_t* objects, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	scene_ref ref = light && *light ? scene_find ( light ) : model_scene_pick;
	int32_t found = ref.kind == scene_kind::LIGHT ? ref.index : -1;

	if ( found < 0 || found >= model_lights.count ( ) ) {

		note.add ( L"Pick a scene light, or name one." );

		return false;

	}

	scene_light& item = model_lights [ static_cast < size_t > ( found ) ];

	while ( objects && ( *objects == L' ' || *objects == L',' ) )
		objects++;

	if ( base::same_text ( verb, L"only" ) || base::same_text ( verb, L"except" ) ) {

		if ( !objects || !*objects ) {

			note.add ( L"Name the objects, separated by commas; model and floor stand for the open model and the studio floor." );

			return false;

		}

		for ( const wchar_t* at = objects; *at; ) {

			wchar_t piece [ 128 ] = { };
			int32_t n = 0;

			while ( *at == L',' || *at == L' ' || *at == L'|' )
				at++;

			while ( *at && *at != L',' && *at != L'|' && n < 127 )
				piece [ n++ ] = *at++;

			while ( n > 0 && piece [ n - 1 ] == L' ' )
				piece [ --n ] = 0;

			if ( n && !base::same_text ( piece, L"model" ) && !base::same_text ( piece, L"floor" ) && scene_find ( piece ).kind != scene_kind::OBJECT ) {

				note.add ( L"There is no object called " ).add ( piece ).add ( L"." );

				return false;

			}

		}

		item.linked = base::text ( objects );
		item.exclude = base::same_text ( verb, L"except" );
		model_scene_revision++;

	} else if ( base::same_text ( verb, L"clear" ) ) {

		item.linked = base::text ( );
		item.exclude = false;
		model_scene_revision++;

	} else if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, only, except or clear." );

		return false;

	}

	note.add ( item.name.get ( ) );

	if ( item.linked.empty ( ) )
		note.add ( L" lights everything." );
	else
		note.add ( item.exclude ? L" lights everything except " : L" lights only " ).add ( item.linked.get ( ) ).add ( L"." );

	return true;

}

bool models::editor::model_holdout ( const wchar_t* op, const wchar_t* name, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	scene_ref ref = name && *name ? scene_find ( name ) : model_scene_pick;

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Pick a mesh object, or name one." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];

	if ( base::same_text ( verb, L"holdout" ) || base::same_text ( verb, L"catcher" ) || base::same_text ( verb, L"normal" ) ) {

		item.holdout = base::same_text ( verb, L"holdout" );
		item.catcher = base::same_text ( verb, L"catcher" );
		model_scene_revision++;

	} else if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, holdout, catcher or normal." );

		return false;

	}

	note.add ( item.name.get ( ) ).add ( item.holdout ? L" is a holdout: renders cut a see-through hole where it is, and it still hides what is behind it." : item.catcher ? L" is a shadow catcher: renders show only the shadows that fall on it, over the background or see-through in transparent PNGs." : L" renders normally." );

	return true;

}

bool models::editor::model_light_paths ( const wchar_t* op, const wchar_t* value, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	bool given = value && *value;
	bool on = given && ( base::same_text ( value, L"on" ) || base::same_text ( value, L"true" ) || base::same_text ( value, L"1" ) );

	if ( base::same_text ( verb, L"caustics" ) )
		model_render_settings.caustics = given ? on : !model_render_settings.caustics;
	else if ( base::same_text ( verb, L"transparent" ) )
		model_render_settings.transparent = given ? on : !model_render_settings.transparent;
	else if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, caustics or transparent." );

		return false;

	}

	int32_t linked = 0;
	int32_t holdouts = 0;
	int32_t catchers = 0;

	for ( const scene_light& light : model_lights )
		linked += light.linked.empty ( ) ? 0 : 1;

	for ( const scene_object& object : model_objects ) {

		holdouts += object.holdout ? 1 : 0;
		catchers += object.catcher ? 1 : 0;

	}

	note.add ( L"Caustics " ).add ( model_render_settings.caustics ? L"on" : L"off" ).add ( L", transparent background " ).add ( model_render_settings.transparent ? L"on" : L"off" ).add ( L"; " ).number ( linked ).add ( L" linked lights, " ).number ( holdouts ).add ( L" holdouts, " ).number ( catchers ).add ( L" shadow catchers." );

	return true;

}