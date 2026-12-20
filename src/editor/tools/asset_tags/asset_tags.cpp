#include "editor/tools/asset_tags/asset_tags.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::next_tag ( const wchar_t*& at, wchar_t* out ) {

	int32_t n = 0;

	out [ 0 ] = 0;

	while ( *at == L',' || *at == L' ' || *at == L';' || *at == L'#' )
		at++;

	while ( *at && *at != L',' && *at != L';' && n < asset_tag_length - 1 )
		out [ n++ ] = *at++;

	while ( *at && *at != L',' && *at != L';' )
		at++;

	while ( n > 0 && out [ n - 1 ] == L' ' )
		n--;

	out [ n ] = 0;

	return n > 0;

}

bool models::tag_listed ( const wchar_t* tags, const wchar_t* tag ) {

	wchar_t piece [ asset_tag_length ];
	wchar_t wanted [ asset_tag_length ];
	const wchar_t* look = tag ? tag : L"";

	if ( !next_tag ( look, wanted ) )
		return false;

	for ( const wchar_t* at = tags ? tags : L""; *at; )
		if ( next_tag ( at, piece ) && !base::compare_folded ( piece, wanted ) )
			return true;

	return false;

}

void models::tags_join ( base::text& tags, const wchar_t* adding ) {

	base::writer joined;
	wchar_t piece [ asset_tag_length ];

	joined.add ( tags.get ( ) ? tags.get ( ) : L"" );

	for ( const wchar_t* at = adding ? adding : L""; *at; ) {

		if ( !next_tag ( at, piece ) || tag_listed ( joined.text ( ), piece ) )
			continue;

		joined.add ( joined.size ( ) ? L", " : L"" ).add ( piece );

	}

	tags = base::text ( joined.text ( ) );

}

void models::tags_drop ( base::text& tags, const wchar_t* dropping ) {

	base::writer kept;
	wchar_t piece [ asset_tag_length ];

	for ( const wchar_t* at = tags.get ( ) ? tags.get ( ) : L""; *at; ) {

		if ( !next_tag ( at, piece ) || tag_listed ( dropping, piece ) )
			continue;

		kept.add ( kept.size ( ) ? L", " : L"" ).add ( piece );

	}

	tags = base::text ( kept.text ( ) );

}

bool models::asset_matches ( const asset_entry& entry, const wchar_t* query ) {

	if ( !query || !*query )
		return true;

	if ( query [ 0 ] == L'#' )
		return tag_listed ( entry.tags.get ( ), query + 1 );

	return base::contains_folded ( entry.name.get ( ), query ) || base::contains_folded ( entry.file_name.get ( ), query ) || base::contains_folded ( entry.detail.get ( ), query ) || base::contains_folded ( entry.tags.get ( ) ? entry.tags.get ( ) : L"", query );

}

bool models::editor::model_asset_tags ( const wchar_t* op, const wchar_t* name, const wchar_t* tags, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	base::text* held = nullptr;
	const wchar_t* label = nullptr;
	scene_ref ref = name && *name ? scene_find ( name ) : model_scene_pick;

	if ( ref.kind == scene_kind::OBJECT ) {

		held = &model_objects [ static_cast < size_t > ( ref.index ) ].links.tags;
		label = model_objects [ static_cast < size_t > ( ref.index ) ].name.get ( );

	} else if ( ref.kind == scene_kind::LIGHT ) {

		held = &model_lights [ static_cast < size_t > ( ref.index ) ].links.tags;
		label = model_lights [ static_cast < size_t > ( ref.index ) ].name.get ( );

	} else if ( ref.kind == scene_kind::CAMERA ) {

		held = &model_cameras [ static_cast < size_t > ( ref.index ) ].links.tags;
		label = model_cameras [ static_cast < size_t > ( ref.index ) ].name.get ( );

	} else if ( ref.kind == scene_kind::EMPTY ) {

		held = &model_empties [ static_cast < size_t > ( ref.index ) ].links.tags;
		label = model_empties [ static_cast < size_t > ( ref.index ) ].name.get ( );

	}

	for ( pbr_material& material : model_pbr )
		if ( !held && name && *name && material.match.get ( ) && base::same_text ( material.match.get ( ), name ) ) {

			held = &material.tags;
			label = material.match.get ( );

		}

	if ( base::same_text ( verb, L"list" ) && !held ) {

		base::text every;

		for ( const scene_object& object : model_objects )
			tags_join ( every, object.links.tags.get ( ) );

		for ( const scene_light& light : model_lights )
			tags_join ( every, light.links.tags.get ( ) );

		for ( const scene_camera& camera : model_cameras )
			tags_join ( every, camera.links.tags.get ( ) );

		for ( const scene_empty& empty : model_empties )
			tags_join ( every, empty.links.tags.get ( ) );

		for ( const pbr_material& material : model_pbr )
			tags_join ( every, material.tags.get ( ) );

		note.add ( every.empty ( ) ? L"No tags in this project yet" : L"Tags in this project: " ).add ( every.get ( ) ? every.get ( ) : L"" );

		return true;

	}

	if ( !held ) {

		note.add ( L"Name an object, light, camera, empty or material, or pick one." );

		return false;

	}

	if ( base::same_text ( verb, L"add" ) || base::same_text ( verb, L"set" ) ) {

		wchar_t first [ asset_tag_length ];
		const wchar_t* look = tags ? tags : L"";

		if ( !next_tag ( look, first ) ) {

			note.add ( L"Give tags separated by commas." );

			return false;

		}

		if ( base::same_text ( verb, L"set" ) )
			*held = base::text ( );

		tags_join ( *held, tags );

	} else if ( base::same_text ( verb, L"remove" ) )
		tags_drop ( *held, tags );
	else if ( base::same_text ( verb, L"clear" ) )
		*held = base::text ( );
	else if ( !base::same_text ( verb, L"list" ) ) {

		note.add ( L"Tag ops: list, add, remove, set, clear." );

		return false;

	}

	if ( !base::same_text ( verb, L"list" ) ) {

		model_scene_revision++;
		redraw ( 2 );

	}

	note.add ( label ).add ( held->empty ( ) ? L" has no tags" : L" is tagged " ).add ( held->get ( ) ? held->get ( ) : L"" );

	return true;

}