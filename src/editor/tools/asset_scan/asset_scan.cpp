#include "editor/tools/asset_scan/asset_scan.h"
#include "editor/tools/project_items/project_items.h"
#include "editor/tools/generators/generators.h"
#include "editor/tools/asset_tags/asset_tags.h"
#include "assets/thumbnail/thumbnail.h"
#include "assets/kv3/kv3.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const wchar_t* const models::asset_kind_names [ asset_kind_count ] = { L"object", L"light", L"camera", L"empty", L"material", L"collection" };

int32_t models::find_asset_kind ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < asset_kind_count; k++ ) {

		base::writer plural;

		plural.add ( asset_kind_names [ k ] ).add ( L"s" );

		if ( !base::compare_folded ( name, asset_kind_names [ k ] ) || !base::compare_folded ( name, plural.text ( ) ) )
			return k;

	}

	return -1;

}

void models::asset_file_name ( const wchar_t* path, base::text& out ) {

	const wchar_t* file = path ? path : L"";

	for ( const wchar_t* at = file; *at; at++ )
		if ( *at == L'\\' || *at == L'/' )
			file = at + 1;

	out = base::text ( file );

}

bool models::editor::scan_assets ( const wchar_t* folder, base::list < asset_entry >& out, base::writer& note ) {

	out.clear ( );

	base::list < platform::folder_entry > entries;

	if ( !folder || !*folder || !platform::list_folder ( folder, entries ) ) {

		note.add ( L"Cannot read the folder " ).add ( folder ? folder : L"" );

		return false;

	}

	int32_t files = 0;

	for ( const platform::folder_entry& entry : entries ) {

		if ( entry.folder || !base::ends_with_folded ( entry.name.get ( ), L".kiln" ) )
			continue;

		base::writer path;
		int32_t length = base::text_length ( folder );

		path.add ( folder );

		if ( length && folder [ length - 1 ] != L'\\' && folder [ length - 1 ] != L'/' )
			path.add ( L"/" );

		path.add ( entry.name.get ( ) );

		assets::kv3_tree tree;

		if ( !read_project_file ( path.text ( ), tree ) )
			continue;

		files++;

		base::list < base::text > collections;
		base::list < int32_t > collection_sizes;
		base::list < base::text > collection_tags;

		auto begin = [ & ] ( asset_kind kind, const wchar_t* name, const scene_links* links ) -> asset_entry& {

			asset_entry& made = out.emplace ( );

			made.file = base::text ( path.text ( ) );
			made.file_name = entry.name;
			made.name = base::text ( name && *name ? name : L"?" );
			made.kind = kind;
			made.linkable = kind != asset_kind::MATERIAL;

			if ( links ) {

				made.tags = links->tags;
				made.collection = links->collection;

				if ( !links->collection.empty ( ) ) {

					int32_t found = -1;

					for ( int32_t c = 0; c < collections.count ( ); c++ )
						if ( base::same_text ( collections [ static_cast < size_t > ( c ) ].get ( ), links->collection.get ( ) ) )
							found = c;

					if ( found < 0 ) {

						found = collections.count ( );
						collections.push ( links->collection );
						collection_sizes.push ( 0 );
						collection_tags.push ( base::text ( ) );

					}

					collection_sizes [ static_cast < size_t > ( found ) ]++;
					tags_join ( collection_tags [ static_cast < size_t > ( found ) ], links->tags.get ( ) );

				}

			}

			return made;

		};

		for ( int32_t o = 0; o < project_list_count ( tree, L"objects" ); o++ ) {

			scene_object object;

			read_project_object ( tree, project_list_item ( tree, L"objects", o ), object );

			asset_entry& made = begin ( asset_kind::OBJECT, object.name.get ( ), &object.links );
			base::writer detail;
			assets::mod_mesh built;
			const base::list < float >* positions = &object.positions;
			const base::list < uint32_t >* triangles = &object.triangles;

			made.linkable = object.library.empty ( );

			for ( int32_t k = 0; k < 3; k++ )
				made.color [ k ] = object.color [ k ];

			if ( !object.library.empty ( ) ) {

				base::text from;

				asset_file_name ( object.library.get ( ), from );
				detail.add ( L"linked from " ).add ( from.get ( ) );

			} else if ( object.generator.kind != generator_kind::NONE ) {

				base::list < float > points = object.generator.points;

				if ( points.empty ( ) && object.generator.kind != generator_kind::TEXT )
					generator_defaults ( object.generator.kind, points );

				if ( build_generated ( object.generator, points, built ) ) {

					positions = &built.positions;
					triangles = &built.triangles;

				}

				detail.add ( generator_infos [ static_cast < int32_t > ( object.generator.kind ) ].name );

			} else
				detail.number ( object.triangles.count ( ) / 3 ).add ( L" triangles" );

			if ( !object.modifiers.empty ( ) )
				detail.add ( L", " ).number ( object.modifiers.count ( ) ).add ( object.modifiers.count ( ) == 1 ? L" modifier" : L" modifiers" );

			made.detail = base::text ( detail.text ( ) );
			assets::mesh_thumbnail ( positions->data ( ), positions->count ( ) / 3, triangles->data ( ), triangles->count ( ), assets::thumbnail_cells, made.shades );

		}

		for ( int32_t l = 0; l < project_list_count ( tree, L"lights" ); l++ ) {

			scene_light light;

			read_project_light ( tree, project_list_item ( tree, L"lights", l ), light );

			asset_entry& made = begin ( asset_kind::LIGHT, light.name.get ( ), &light.links );
			const wchar_t* light_kinds [ 5 ] = { L"area light", L"disk light", L"point light", L"spot light", L"sun" };

			made.detail = base::text ( light_kinds [ base::clamp ( light.kind, 0, 4 ) ] );
			made.linkable = light.library.empty ( );

			for ( int32_t k = 0; k < 3; k++ )
				made.color [ k ] = light.color [ k ];

		}

		for ( int32_t c = 0; c < project_list_count ( tree, L"cameras" ); c++ ) {

			scene_camera camera;

			read_project_camera ( tree, project_list_item ( tree, L"cameras", c ), camera );

			asset_entry& made = begin ( asset_kind::CAMERA, camera.name.get ( ), &camera.links );

			made.detail = base::text ( base::writer ( ).fixed ( camera.field, 0 ).add ( L" degree view" ).text ( ) );
			made.linkable = camera.library.empty ( );

		}

		for ( int32_t e = 0; e < project_list_count ( tree, L"empties" ); e++ ) {

			scene_empty empty;

			read_project_empty ( tree, project_list_item ( tree, L"empties", e ), empty );

			asset_entry& made = begin ( asset_kind::EMPTY, empty.name.get ( ), &empty.links );

			made.detail = base::text ( empty.field.kind != assets::field_kind::NONE ? L"force field" : L"empty" );
			made.linkable = empty.library.empty ( );

		}

		for ( int32_t m = 0; m < project_list_count ( tree, L"materials" ); m++ ) {

			pbr_material material;

			read_project_material ( tree, project_list_item ( tree, L"materials", m ), material );

			asset_entry& made = begin ( asset_kind::MATERIAL, material.match.get ( ), nullptr );
			base::writer detail;

			detail.add ( material.transmission > 0.5f ? L"glass" : material.metallic > 0.5f ? L"metal" : L"material" ).add ( L", roughness " ).fixed ( material.roughness, 2 );
			made.detail = base::text ( detail.text ( ) );
			made.tags = material.tags;

			for ( int32_t k = 0; k < 3; k++ )
				made.color [ k ] = material.color [ k ];

		}

		for ( int32_t c = 0; c < collections.count ( ); c++ ) {

			asset_entry& made = begin ( asset_kind::COLLECTION, collections [ static_cast < size_t > ( c ) ].get ( ), nullptr );
			int32_t size = collection_sizes [ static_cast < size_t > ( c ) ];

			made.detail = base::text ( base::writer ( ).number ( size ).add ( size == 1 ? L" item" : L" items" ).text ( ) );
			made.tags = collection_tags [ static_cast < size_t > ( c ) ];
			made.collection = collections [ static_cast < size_t > ( c ) ];
			made.linkable = true;

		}

	}

	note.number ( out.count ( ) ).add ( out.count ( ) == 1 ? L" asset in " : L" assets in " ).number ( files ).add ( files == 1 ? L" project" : L" projects" );

	return true;

}

bool models::editor::model_assets ( const wchar_t* folder, const wchar_t* query, const wchar_t* kind, base::writer& note ) {

	base::list < asset_entry > found;
	int32_t wanted = kind && *kind ? find_asset_kind ( kind ) : -1;

	if ( kind && *kind && wanted < 0 ) {

		note.add ( L"Kinds: object, light, camera, empty, material, collection." );

		return false;

	}

	base::writer summary;

	if ( !scan_assets ( folder, found, summary ) ) {

		note.add ( summary.text ( ) );

		return false;

	}

	int32_t shown = 0;

	for ( const asset_entry& entry : found ) {

		if ( wanted >= 0 && static_cast < int32_t > ( entry.kind ) != wanted )
			continue;

		if ( !asset_matches ( entry, query ) )
			continue;

		note.add ( shown ? L"\n" : L"" ).add ( entry.name.get ( ) ).add ( L" (" ).add ( asset_kind_names [ static_cast < int32_t > ( entry.kind ) ] ).add ( L", " ).add ( entry.detail.get ( ) );

		if ( !entry.tags.empty ( ) )
			note.add ( L", tagged " ).add ( entry.tags.get ( ) );

		note.add ( L") in " ).add ( entry.file.get ( ) );
		shown++;

	}

	note.add ( shown ? L"\n" : L"" ).number ( shown ).add ( L" shown of " ).add ( summary.text ( ) ).add ( L". Bring one in with model_library op=append or op=link (op=append_collection or op=link_collection for a collection), path=<file> names=<name>. A query starting with # matches one tag." );

	return true;

}