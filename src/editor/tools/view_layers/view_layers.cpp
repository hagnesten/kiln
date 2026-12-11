#include "editor/tools/view_layers/view_layers.h"
#include "editor/tools/library/library.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::view_layer_excludes ( const scene_view_layer& layer, const wchar_t* collection ) {

	if ( !collection || !*collection || layer.excluded.empty ( ) )
		return false;

	for ( const wchar_t* at = layer.excluded.get ( ); *at; ) {

		wchar_t piece [ 128 ] = { };
		int32_t n = 0;

		while ( *at == L'|' )
			at++;

		while ( *at && *at != L'|' && n < 127 )
			piece [ n++ ] = *at++;

		if ( n && base::same_text ( piece, collection ) )
			return true;

	}

	return false;

}

void models::view_layer_set ( scene_view_layer& layer, const wchar_t* collection, bool excluded ) {

	if ( !collection || !*collection || view_layer_excludes ( layer, collection ) == excluded )
		return;

	base::writer kept;

	if ( !layer.excluded.empty ( ) )
		for ( const wchar_t* at = layer.excluded.get ( ); *at; ) {

			wchar_t piece [ 128 ] = { };
			int32_t n = 0;

			while ( *at == L'|' )
				at++;

			while ( *at && *at != L'|' && n < 127 )
				piece [ n++ ] = *at++;

			if ( n && !base::same_text ( piece, collection ) )
				kept.add ( kept.size ( ) ? L"|" : L"" ).add ( piece );

		}

	if ( excluded )
		kept.add ( kept.size ( ) ? L"|" : L"" ).add ( collection );

	layer.excluded = base::text ( kept.text ( ) );

}

void models::view_layer_file ( const wchar_t* path, const wchar_t* layer, base::writer& out ) {

	const wchar_t* dot = nullptr;

	for ( const wchar_t* at = path; *at; at++ ) {

		if ( *at == L'.' )
			dot = at;

		if ( *at == L'\\' || *at == L'/' )
			dot = nullptr;

	}

	out.clear ( );

	for ( const wchar_t* at = path; *at && at != dot; at++ ) {

		wchar_t one [ 2 ] = { *at, 0 };

		out.add ( one );

	}

	out.add ( L"_" ).add ( layer ).add ( dot ? dot : L".png" );

}

bool models::editor::scene_shown ( const scene_links& links ) {

	if ( links.hidden )
		return false;

	if ( model_view_layer_on < 0 || model_view_layer_on >= model_view_layers.count ( ) )
		return true;

	return !view_layer_excludes ( model_view_layers [ static_cast < size_t > ( model_view_layer_on ) ], links.collection.get ( ) );

}

void models::editor::scene_collections ( base::list < base::text >& out ) {

	out.clear ( );

	auto take = [ & ] ( const scene_links& links ) {

		if ( links.collection.empty ( ) )
			return;

		for ( const base::text& known : out )
			if ( base::same_text ( known.get ( ), links.collection.get ( ) ) )
				return;

		out.push ( links.collection );

	};

	for ( const scene_object& item : model_objects )
		take ( item.links );

	for ( const scene_light& item : model_lights )
		take ( item.links );

	for ( const scene_camera& item : model_cameras )
		take ( item.links );

	for ( const scene_empty& item : model_empties )
		take ( item.links );

}

int32_t models::editor::view_layer_find ( const wchar_t* name ) {

	for ( int32_t i = 0; name && *name && i < model_view_layers.count ( ); i++ )
		if ( base::same_text ( model_view_layers [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	return -1;

}

void models::editor::view_layer_changed ( ) {

	model_object_caches.clear ( );
	model_scene_revision++;
	model_overlay_pick = -2;
	redraw ( 2 );

}

bool models::editor::model_view_layer ( const wchar_t* op, const wchar_t* name, const wchar_t* collections, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	int32_t found = view_layer_find ( name );

	if ( base::same_text ( verb, L"add" ) ) {

		base::writer fresh;

		if ( !name || !*name ) {

			for ( int32_t n = model_view_layers.count ( ) + 1; n < 1000; n++ ) {

				fresh.clear ( );
				fresh.add ( L"layer " ).number ( n );

				if ( view_layer_find ( fresh.text ( ) ) < 0 )
					break;

			}

			name = fresh.text ( );

		}

		if ( base::same_text ( name, L"all" ) ) {

			note.add ( L"Give the new view layer a name (not \"all\")." );

			return false;

		}

		if ( found >= 0 ) {

			note.add ( L"There is already a view layer called " ).add ( name ).add ( L"." );

			return false;

		}

		if ( model_view_layers.count ( ) >= view_layer_limit ) {

			note.add ( L"A project holds at most " ).number ( view_layer_limit ).add ( L" view layers." );

			return false;

		}

		scene_view_layer& layer = model_view_layers.emplace ( );

		layer.name = base::text ( name );

		if ( collections && *collections )
			for ( const wchar_t* at = collections; *at; ) {

				wchar_t piece [ 128 ] = { };
				int32_t n = 0;

				while ( *at == L',' || *at == L'|' || *at == L' ' )
					at++;

				while ( *at && *at != L',' && *at != L'|' && n < 127 )
					piece [ n++ ] = *at++;

				while ( n > 0 && piece [ n - 1 ] == L' ' )
					piece [ --n ] = 0;

				view_layer_set ( layer, piece, true );

			}

		model_view_layer_on = model_view_layers.count ( ) - 1;
		view_layer_changed ( );
		note.add ( L"Added view layer " ).add ( name ).add ( L" and switched to it" ).add ( layer.excluded.empty ( ) ? L"; every collection shows." : L"; hidden collections: " ).add ( layer.excluded.empty ( ) ? L"" : layer.excluded.get ( ) );

		return true;

	}

	if ( base::same_text ( verb, L"use" ) ) {

		if ( !name || !*name || base::same_text ( name, L"all" ) ) {

			model_view_layer_on = -1;
			view_layer_changed ( );
			note.add ( L"No view layer: every collection shows." );

			return true;

		}

		if ( found < 0 ) {

			note.add ( L"There is no view layer called " ).add ( name ).add ( L"." );

			return false;

		}

		model_view_layer_on = found;
		view_layer_changed ( );
		note.add ( L"Switched to view layer " ).add ( name ).add ( L"." );

		return true;

	}

	if ( base::same_text ( verb, L"exclude" ) || base::same_text ( verb, L"include" ) ) {

		int32_t layer = found >= 0 ? found : ( ( !name || !*name ) ? model_view_layer_on : -1 );

		if ( layer < 0 ) {

			note.add ( L"Name a view layer, or switch to one first." );

			return false;

		}

		if ( !collections || !*collections ) {

			note.add ( L"Name the collections to hide or show in this view layer." );

			return false;

		}

		bool hiding = base::same_text ( verb, L"exclude" );
		int32_t changed = 0;

		for ( const wchar_t* at = collections; *at; ) {

			wchar_t piece [ 128 ] = { };
			int32_t n = 0;

			while ( *at == L',' || *at == L'|' || *at == L' ' )
				at++;

			while ( *at && *at != L',' && *at != L'|' && n < 127 )
				piece [ n++ ] = *at++;

			while ( n > 0 && piece [ n - 1 ] == L' ' )
				piece [ --n ] = 0;

			if ( !n )
				continue;

			view_layer_set ( model_view_layers [ static_cast < size_t > ( layer ) ], piece, hiding );
			changed++;

		}

		view_layer_changed ( );
		note.add ( hiding ? L"Hid " : L"Showed " ).number ( changed ).add ( changed == 1 ? L" collection in " : L" collections in " ).add ( model_view_layers [ static_cast < size_t > ( layer ) ].name.get ( ) ).add ( L"." );

		return true;

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		if ( found < 0 ) {

			note.add ( L"There is no view layer called " ).add ( name ? name : L"" ).add ( L"." );

			return false;

		}

		model_view_layers.remove_at ( static_cast < size_t > ( found ) );

		if ( model_view_layer_on == found )
			model_view_layer_on = -1;
		else if ( model_view_layer_on > found )
			model_view_layer_on--;

		view_layer_changed ( );
		note.add ( L"Removed view layer " ).add ( name ).add ( L"." );

		return true;

	}

	if ( !base::same_text ( verb, L"list" ) && !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use list, add, use, exclude, include or remove." );

		return false;

	}

	if ( model_view_layers.empty ( ) ) {

		note.add ( L"No view layers yet; every collection shows. Add one to keep a set of hidden collections you can switch to and render on its own." );

		return true;

	}

	note.number ( model_view_layers.count ( ) ).add ( model_view_layers.count ( ) == 1 ? L" view layer" : L" view layers" ).add ( L", using " ).add ( model_view_layer_on >= 0 ? model_view_layers [ static_cast < size_t > ( model_view_layer_on ) ].name.get ( ) : L"none" ).add ( L":" );

	for ( const scene_view_layer& layer : model_view_layers )
		note.add ( L"\n" ).add ( layer.name.get ( ) ).add ( layer.excluded.empty ( ) ? L": shows everything" : L": hides " ).add ( layer.excluded.empty ( ) ? L"" : layer.excluded.get ( ) );

	return true;

}

bool models::editor::model_render_layers ( const wchar_t* path, const wchar_t* layers, base::writer& note ) {

	if ( model_view_layers.empty ( ) ) {

		note.add ( L"Add a view layer first; each one renders to its own file." );

		return false;

	}

	const wchar_t* output = path && *path ? path : ( model_render_output.length ? model_render_output.text : nullptr );

	if ( !output || !*output ) {

		note.add ( L"Give an output file, such as C:\\renders\\shot.png; each layer adds its name before the extension." );

		return false;

	}

	int32_t before = model_view_layer_on;
	int32_t rendered = 0;
	int32_t wanted = 0;
	studio_request request = model_render_settings;
	base::writer file;
	base::writer files;

	request.queue = false;

	for ( int32_t i = 0; i < model_view_layers.count ( ); i++ ) {

		const scene_view_layer& layer = model_view_layers [ static_cast < size_t > ( i ) ];

		if ( layers && *layers && !library_wanted ( layers, layer.name.get ( ) ) )
			continue;

		base::writer quiet;

		wanted++;
		model_view_layer_on = i;
		view_layer_changed ( );
		view_layer_file ( output, layer.name.get ( ), file );

		if ( model_render ( file.text ( ), request, quiet ) ) {

			rendered++;
			files.add ( L"\n" ).add ( file.text ( ) );

		} else
			files.add ( L"\n" ).add ( layer.name.get ( ) ).add ( L" failed: " ).add ( quiet.text ( ) );

	}

	model_view_layer_on = before;
	view_layer_changed ( );

	if ( !wanted ) {

		note.add ( L"None of those view layers exist." );

		return false;

	}

	note.add ( L"Rendered " ).number ( rendered ).add ( L" of " ).number ( wanted ).add ( wanted == 1 ? L" view layer:" : L" view layers:" ).add ( files.text ( ) );

	return rendered == wanted;

}