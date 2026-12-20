#include "editor/tools/library/library.h"
#include "editor/tools/project_items/project_items.h"
#include "editor/tools/generators/generators.h"
#include "assets/kv3/kv3.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::library_wanted ( const wchar_t* names, const wchar_t* name ) {

	if ( !names || !*names )
		return true;

	for ( const wchar_t* at = names; *at; ) {

		wchar_t piece [ 128 ] = { };
		int32_t n = 0;

		while ( *at == L' ' || *at == L',' )
			at++;

		while ( *at && *at != L',' && n < 127 )
			piece [ n++ ] = *at++;

		while ( n > 0 && piece [ n - 1 ] == L' ' )
			piece [ --n ] = 0;

		if ( n && name && base::same_text ( piece, name ) )
			return true;

	}

	return false;

}

const wchar_t* const models::override_group_names [ override_group_count ] = { L"color", L"materials", L"modifiers", L"simulation", L"shapes" };

int32_t models::override_groups_from ( const wchar_t* names, bool& known ) {

	int32_t groups = 0;

	known = true;

	if ( !names || !*names )
		return 0;

	if ( base::same_text ( names, L"all" ) )
		return ( 1 << override_group_count ) - 1;

	for ( const wchar_t* at = names; *at; ) {

		wchar_t piece [ 64 ] = { };
		int32_t n = 0;

		while ( *at == L' ' || *at == L',' || *at == L'|' )
			at++;

		while ( *at && *at != L',' && *at != L'|' && *at != L' ' && n < 63 )
			piece [ n++ ] = *at++;

		if ( !n )
			continue;

		bool matched = false;

		for ( int32_t g = 0; g < override_group_count; g++ )
			if ( base::same_text ( piece, override_group_names [ g ] ) ) {

				groups |= 1 << g;
				matched = true;

			}

		known = known && matched;

	}

	return groups;

}

void models::library_take_data ( const scene_object& from, scene_object& into ) {

	if ( !( into.overrides & 1 ) ) {

		into.color [ 0 ] = from.color [ 0 ];
		into.color [ 1 ] = from.color [ 1 ];
		into.color [ 2 ] = from.color [ 2 ];
		into.roughness = from.roughness;

	}

	into.positions = from.positions;
	into.normals = from.normals;
	into.uvs = from.uvs;
	into.triangles = from.triangles;
	into.source = from.source;
	into.generator = from.generator;
	into.edge_marks = from.edge_marks;

	if ( !( into.overrides & 2 ) ) {

		into.slots = from.slots;
		into.face_slots = from.face_slots;

	}

	if ( !( into.overrides & 4 ) )
		into.modifiers = from.modifiers;

	if ( !( into.overrides & 8 ) )
		into.sim = from.sim;

	if ( !( into.overrides & 16 ) )
		into.shapes = from.shapes;

}

int32_t models::editor::resolve_linked ( base::writer& note ) {

	int32_t resolved = 0;
	int32_t missing = 0;

	for ( scene_object& object : model_objects ) {

		if ( object.library.empty ( ) )
			continue;

		assets::kv3_tree tree;
		bool found = false;

		if ( read_project_file ( object.library.get ( ), tree ) ) {

			for ( int32_t o = 0; !found && o < project_list_count ( tree, L"objects" ); o++ ) {

				int32_t item = project_list_item ( tree, L"objects", o );
				const wchar_t* name = assets::tree_string ( tree, item, L"name" );

				if ( !name || !base::same_text ( name, object.library_name.get ( ) ? object.library_name.get ( ) : L"" ) )
					continue;

				scene_object source;

				read_project_object ( tree, item, source );

				if ( !source.library.empty ( ) ) {

					note.add ( object.name.get ( ) ).add ( L": " ).add ( object.library_name.get ( ) ).add ( L" is itself linked in that file; open it and make it local first.\n" );

					break;

				}

				library_take_data ( source, object );
				found = true;

			}

		}

		if ( found )
			resolved++;
		else {

			missing++;
			note.add ( object.name.get ( ) ).add ( L" could not be read from " ).add ( object.library.get ( ) ).add ( L"\n" );

		}

	}

	auto refresh = [ & ] ( const base::text& library, const base::text& library_name, const wchar_t* name, const wchar_t* group, auto take ) {

		if ( library.empty ( ) )
			return;

		assets::kv3_tree tree;
		int32_t item = read_project_file ( library.get ( ), tree ) ? library_find ( tree, group, library_name.get ( ) ) : -1;

		if ( item >= 0 && take ( tree, item ) ) {

			resolved++;

			return;

		}

		missing++;
		note.add ( name ).add ( L" could not be read from " ).add ( library.get ( ) ).add ( L"\n" );

	};

	for ( scene_light& light : model_lights )
		refresh ( light.library, light.library_name, light.name.get ( ), L"lights", [ & ] ( const assets::kv3_tree& tree, int32_t item ) {

			scene_light source;

			read_project_light ( tree, item, source );

			if ( !source.library.empty ( ) )
				return false;

			library_take_light ( source, light );

			return true;

		} );

	for ( scene_camera& camera : model_cameras )
		refresh ( camera.library, camera.library_name, camera.name.get ( ), L"cameras", [ & ] ( const assets::kv3_tree& tree, int32_t item ) {

			scene_camera source;

			read_project_camera ( tree, item, source );

			if ( !source.library.empty ( ) )
				return false;

			camera.field = source.field;

			return true;

		} );

	for ( scene_empty& empty : model_empties )
		refresh ( empty.library, empty.library_name, empty.name.get ( ), L"empties", [ & ] ( const assets::kv3_tree& tree, int32_t item ) {

			scene_empty source;

			read_project_empty ( tree, item, source );

			if ( !source.library.empty ( ) )
				return false;

			empty.field = source.field;

			return true;

		} );

	if ( resolved || missing )
		model_scene_revision++;

	return resolved;

}

int32_t models::library_find ( const assets::kv3_tree& tree, const wchar_t* group, const wchar_t* name ) {

	for ( int32_t i = 0; i < project_list_count ( tree, group ); i++ ) {

		int32_t item = project_list_item ( tree, group, i );
		const wchar_t* held = assets::tree_string ( tree, item, L"name" );

		if ( held && base::same_text ( held, name ? name : L"" ) )
			return item;

	}

	return -1;

}

void models::library_take_light ( const scene_light& from, scene_light& into ) {

	for ( int32_t k = 0; k < 3; k++ )
		into.color [ k ] = from.color [ k ];

	into.power = from.power;
	into.size = from.size;
	into.kind = from.kind;
	into.cone = from.cone;
	into.blend = from.blend;

}

int32_t models::editor::linked_count ( ) const {

	int32_t linked = 0;

	for ( const scene_object& object : model_objects )
		linked += object.library.empty ( ) ? 0 : 1;

	for ( const scene_light& light : model_lights )
		linked += light.library.empty ( ) ? 0 : 1;

	for ( const scene_camera& camera : model_cameras )
		linked += camera.library.empty ( ) ? 0 : 1;

	for ( const scene_empty& empty : model_empties )
		linked += empty.library.empty ( ) ? 0 : 1;

	return linked;

}

bool models::editor::model_library_override ( const wchar_t* op, const wchar_t* name, const wchar_t* parts, base::writer& note ) {

	const wchar_t* target = name && *name ? name : ( model_scene_pick.kind == scene_kind::OBJECT ? model_objects [ static_cast < size_t > ( model_scene_pick.index ) ].name.get ( ) : nullptr );
	bool clearing = op && base::same_text ( op, L"clear" );

	if ( op && *op && !clearing && !base::same_text ( op, L"override" ) ) {

		note.add ( L"Unknown op " ).add ( op ).add ( L"; use override or clear." );

		return false;

	}

	return model_library ( clearing ? L"clear_override" : L"override", parts, target, note );

}

bool models::editor::model_library ( const wchar_t* op, const wchar_t* path, const wchar_t* names, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"reload" ) ) {

		int32_t linked = linked_count ( );
		int32_t resolved = resolve_linked ( note );

		note.add ( L"Reloaded " ).number ( resolved ).add ( L" of " ).number ( linked ).add ( L" linked items" );

		return resolved == linked;

	}

	if ( base::same_text ( verb, L"override" ) || base::same_text ( verb, L"clear_override" ) ) {

		bool adding = base::same_text ( verb, L"override" );
		bool known = true;
		int32_t groups = path && *path ? override_groups_from ( path, known ) : ( adding ? 0 : ( 1 << override_group_count ) - 1 );

		if ( !known || ( adding && !groups ) ) {

			note.add ( L"Give the parts to override: color, materials, modifiers, simulation, shapes or all." );

			return false;

		}

		int32_t changed = 0;
		const wchar_t* first = nullptr;

		for ( scene_object& object : model_objects ) {

			if ( object.library.empty ( ) || !names || !library_wanted ( names, object.name.get ( ) ) )
				continue;

			object.overrides = adding ? ( object.overrides | groups ) : ( object.overrides & ~groups );
			first = first ? first : object.name.get ( );
			changed++;

		}

		if ( !changed ) {

			note.add ( L"Name a linked object to override." );

			return false;

		}

		if ( !adding ) {

			base::writer quiet;

			resolve_linked ( quiet );

		}

		model_object_caches.clear ( );
		model_scene_revision++;
		note.add ( adding ? L"Overrode " : L"Cleared the override of " );

		for ( int32_t g = 0, listed = 0; g < override_group_count; g++ )
			if ( groups & ( 1 << g ) )
				note.add ( listed++ ? L", " : L"" ).add ( override_group_names [ g ] );

		note.add ( L" on " ).add ( changed == 1 ? first : L"" );

		if ( changed > 1 )
			note.number ( changed ).add ( L" objects" );

		note.add ( adding ? L"; those stay as edited here while the rest still follows the library file." : L"; they follow the library file again." );

		return true;

	}

	if ( base::same_text ( verb, L"local" ) ) {

		int32_t made = 0;

		for ( scene_object& object : model_objects ) {

			if ( object.library.empty ( ) || !names || !library_wanted ( names, object.name.get ( ) ) )
				continue;

			object.library = base::text ( );
			object.library_name = base::text ( );
			object.overrides = 0;
			object.path = base::text ( L"appended" );
			made++;

		}

		auto unlink = [ & ] ( base::text& library, base::text& library_name, const wchar_t* name ) {

			if ( library.empty ( ) || !names || !library_wanted ( names, name ) )
				return;

			library = base::text ( );
			library_name = base::text ( );
			made++;

		};

		for ( scene_light& light : model_lights )
			unlink ( light.library, light.library_name, light.name.get ( ) );

		for ( scene_camera& camera : model_cameras )
			unlink ( camera.library, camera.library_name, camera.name.get ( ) );

		for ( scene_empty& empty : model_empties )
			unlink ( empty.library, empty.library_name, empty.name.get ( ) );

		if ( made )
			model_scene_revision++;

		note.add ( made ? L"Made " : L"Name a linked item to make local" ).add ( made ? L"" : L"." );

		if ( made )
			note.number ( made ).add ( made == 1 ? L" item local; it is saved in this project now" : L" items local; they are saved in this project now" );

		return made > 0;

	}

	bool listing = base::same_text ( verb, L"list" );
	bool whole = base::same_text ( verb, L"append_collection" ) || base::same_text ( verb, L"link_collection" );
	bool appending = base::same_text ( verb, L"append" ) || base::same_text ( verb, L"append_collection" );
	bool linking = base::same_text ( verb, L"link" ) || base::same_text ( verb, L"link_collection" );

	if ( !listing && !appending && !linking ) {

		note.add ( L"Library ops: list, append, link, append_collection, link_collection, reload, local, override, clear_override." );

		return false;

	}

	auto chosen = [ & ] ( const wchar_t* name, const scene_links& links ) {

		if ( whole )
			return !links.collection.empty ( ) && library_wanted ( names, links.collection.get ( ) );

		return library_wanted ( names, name );

	};

	assets::kv3_tree tree;

	if ( !read_project_file ( path, tree ) ) {

		note.add ( L"Not a Kiln project: " ).add ( path ? path : L"" );

		return false;

	}

	const wchar_t* groups [ 5 ] = { L"objects", L"lights", L"cameras", L"empties", L"materials" };

	if ( listing ) {

		note.add ( path );

		for ( const wchar_t* group : groups ) {

			int32_t count = project_list_count ( tree, group );

			note.add ( L"\n" ).add ( group ).add ( L" (" ).number ( count ).add ( L")" ).add ( count ? L":" : L"" );

			for ( int32_t i = 0; i < count; i++ ) {

				int32_t item = project_list_item ( tree, group, i );
				const wchar_t* name = assets::tree_string ( tree, item, base::same_text ( group, L"materials" ) ? L"match" : L"name" );
				const wchar_t* tags = assets::tree_string ( tree, item, L"tags" );

				note.add ( i ? L", " : L" " ).add ( name ? name : L"?" );

				if ( tags && *tags )
					note.add ( L" [" ).add ( tags ).add ( L"]" );

				if ( base::same_text ( group, L"objects" ) ) {

					scene_object peek;

					read_project_object ( tree, item, peek );

					if ( !peek.library.empty ( ) )
						note.add ( L" (linked)" );
					else if ( peek.generator.kind != generator_kind::NONE )
						note.add ( L" (" ).add ( generator_infos [ static_cast < int32_t > ( peek.generator.kind ) ].name ).add ( L")" );
					else
						note.add ( L" (" ).number ( peek.triangles.count ( ) / 3 ).add ( L" triangles)" );

				}

			}

		}

		base::list < base::text > collections;

		for ( int32_t g = 0; g < 4; g++ )
			for ( int32_t i = 0; i < project_list_count ( tree, groups [ g ] ); i++ ) {

				const wchar_t* group = assets::tree_string ( tree, project_list_item ( tree, groups [ g ], i ), L"collection" );
				bool known = !group || !*group;

				for ( const base::text& held : collections )
					known = known || base::same_text ( held.get ( ), group );

				if ( !known )
					collections.push ( base::text ( group ) );

			}

		note.add ( L"\ncollections (" ).number ( collections.count ( ) ).add ( L")" ).add ( collections.empty ( ) ? L"" : L":" );

		for ( int32_t i = 0; i < collections.count ( ); i++ )
			note.add ( i ? L", " : L" " ).add ( collections [ static_cast < size_t > ( i ) ].get ( ) );

		return true;

	}

	base::list < base::text > old_names;
	base::list < base::text > new_names;
	base::writer fresh;

	auto free_name = [ & ] ( const wchar_t* wanted ) {

		fresh.clear ( );
		fresh.add ( wanted && *wanted ? wanted : L"item" );

		for ( int32_t n = 2; scene_find ( fresh.text ( ) ).kind != scene_kind::NONE && n < 10000; n++ ) {

			fresh.clear ( );
			fresh.add ( wanted && *wanted ? wanted : L"item" ).add ( L"_" ).number ( n );

		}

		old_names.push ( base::text ( wanted ? wanted : L"" ) );
		new_names.push ( base::text ( fresh.text ( ) ) );

		return base::text ( fresh.text ( ) );

	};

	int32_t added = 0;

	for ( int32_t o = 0; o < project_list_count ( tree, L"objects" ); o++ ) {

		int32_t item = project_list_item ( tree, L"objects", o );
		scene_object made;

		read_project_object ( tree, item, made );

		if ( !chosen ( made.name.get ( ), made.links ) )
			continue;

		if ( linking ) {

			if ( !made.library.empty ( ) ) {

				note.add ( made.name.get ( ) ).add ( L" is linked in that file too; link it from its own file.\n" );

				continue;

			}

			made.library = base::text ( path );
			made.library_name = made.name;
			made.path = base::text ( L"linked" );

		} else if ( made.library.empty ( ) )
			made.path = base::text ( L"appended" );

		made.name = free_name ( made.name.get ( ) );
		model_objects.push ( static_cast < scene_object&& > ( made ) );
		added++;

	}

	auto mark = [ & ] ( base::text& library, base::text& library_name, const base::text& name ) {

		if ( !library.empty ( ) ) {

			if ( linking ) {

				note.add ( name.get ( ) ).add ( L" is linked in that file too; link it from its own file.\n" );

				return false;

			}

			return true;

		}

		if ( linking ) {

			library = base::text ( path );
			library_name = name;

		}

		return true;

	};

	for ( int32_t l = 0; l < project_list_count ( tree, L"lights" ); l++ ) {

		scene_light made;

		read_project_light ( tree, project_list_item ( tree, L"lights", l ), made );

		if ( !chosen ( made.name.get ( ), made.links ) || !mark ( made.library, made.library_name, made.name ) )
			continue;

		made.name = free_name ( made.name.get ( ) );
		model_lights.push ( made );
		added++;

	}

	for ( int32_t c = 0; c < project_list_count ( tree, L"cameras" ); c++ ) {

		scene_camera made;

		read_project_camera ( tree, project_list_item ( tree, L"cameras", c ), made );

		if ( !chosen ( made.name.get ( ), made.links ) || !mark ( made.library, made.library_name, made.name ) )
			continue;

		made.name = free_name ( made.name.get ( ) );
		model_cameras.push ( made );
		added++;

	}

	for ( int32_t e = 0; e < project_list_count ( tree, L"empties" ); e++ ) {

		scene_empty made;

		read_project_empty ( tree, project_list_item ( tree, L"empties", e ), made );

		if ( !chosen ( made.name.get ( ), made.links ) || !mark ( made.library, made.library_name, made.name ) )
			continue;

		made.name = free_name ( made.name.get ( ) );
		model_empties.push ( made );
		added++;

	}

	if ( appending && !whole ) {

		for ( int32_t m = 0; m < project_list_count ( tree, L"materials" ); m++ ) {

			pbr_material made;
			bool replaced = false;

			read_project_material ( tree, project_list_item ( tree, L"materials", m ), made );

			if ( !library_wanted ( names, made.match.get ( ) ) )
				continue;

			for ( pbr_material& existing : model_pbr )
				if ( !replaced && base::same_text ( existing.match.get ( ) ? existing.match.get ( ) : L"", made.match.get ( ) ? made.match.get ( ) : L"" ) ) {

					existing = made;
					replaced = true;

				}

			if ( !replaced )
				model_pbr.push ( made );

			added++;

		}

	}

	auto relink = [ & ] ( scene_links& links ) {

		if ( links.parent.empty ( ) )
			return;

		for ( int32_t i = 0; i < old_names.count ( ); i++ )
			if ( base::same_text ( links.parent.get ( ), old_names [ static_cast < size_t > ( i ) ].get ( ) ) ) {

				links.parent = new_names [ static_cast < size_t > ( i ) ];

				return;

			}

		if ( scene_find ( links.parent.get ( ) ).kind == scene_kind::NONE )
			links.parent = base::text ( );

	};

	for ( int32_t i = 0; i < new_names.count ( ); i++ ) {

		scene_ref ref = scene_find ( new_names [ static_cast < size_t > ( i ) ].get ( ) );

		if ( ref.kind == scene_kind::OBJECT )
			relink ( model_objects [ static_cast < size_t > ( ref.index ) ].links );
		else if ( ref.kind == scene_kind::LIGHT )
			relink ( model_lights [ static_cast < size_t > ( ref.index ) ].links );
		else if ( ref.kind == scene_kind::CAMERA )
			relink ( model_cameras [ static_cast < size_t > ( ref.index ) ].links );
		else if ( ref.kind == scene_kind::EMPTY )
			relink ( model_empties [ static_cast < size_t > ( ref.index ) ].links );

	}

	if ( linking )
		resolve_linked ( note );

	model_scene_revision++;
	note.add ( appending ? L"Appended " : L"Linked " ).number ( added ).add ( added == 1 ? L" item from " : L" items from " ).add ( path );

	if ( whole )
		note.add ( L", the collection " ).add ( names && *names ? names : L"(every one)" );

	for ( int32_t i = 0; i < old_names.count ( ); i++ )
		if ( !base::same_text ( old_names [ static_cast < size_t > ( i ) ].get ( ), new_names [ static_cast < size_t > ( i ) ].get ( ) ) )
			note.add ( L"\n" ).add ( old_names [ static_cast < size_t > ( i ) ].get ( ) ).add ( L" is named " ).add ( new_names [ static_cast < size_t > ( i ) ].get ( ) ).add ( L" here" );

	return added > 0;

}