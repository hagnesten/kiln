#include "editor/tools/send_game/send_game.h"
#include "editor/tools/save/save.h"
#include "editor/shared/disk/disk.h"
#include "platform/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

const models::game_target models::game_targets [ game_target_count ] = {
	{ L"cs2", L"Counter-Strike 2", send_format::SOURCE2, 1.0f, 0, L"An addon in the CS2 install: the compiled .vmdl_c and any edited clip under game/csgo_addons/<addon>, the ModelDoc source under content/csgo_addons/<addon>." },
	{ L"godot", L"Godot", send_format::GLB, meters_per_unit, 0, L"A .glb in meters under models/kiln of the Godot project (the folder with project.godot); Godot imports it when its window gets focus." },
	{ L"unity", L"Unity", send_format::FBX, 1.0f, 0, L"An .fbx under Assets/Kiln of the Unity project (the folder with Assets and ProjectSettings); its unit scale tells Unity the size, and Unity imports it when its window gets focus." },
	{ L"unreal", L"Unreal Engine", send_format::FBX, 1.0f, 0, L"An .fbx under Content/Kiln of the Unreal project (the folder with the .uproject); with Monitor Content Directories on, the editor offers to import it, otherwise drag it into the Content Browser." },
	{ L"roblox", L"Roblox", send_format::FBX, 1.0f, 20000, L"An .fbx in the folder for Roblox Studio's 3D Importer, checked against Roblox's 20,000-triangle limit for one mesh." },
	{ L"gmod", L"Garry's Mod", send_format::SOURCE1, 1.0f, 0, L"A compiled Source 1 model in the Garry's Mod install (the folder holding garrysmod): .mdl, .vvd and .vtx under garrysmod/models/kiln, a .vmt and .vtf per material under garrysmod/materials." },
	{ L"tf2", L"Team Fortress 2", send_format::SOURCE1, 1.0f, 0, L"A compiled Source 1 model in the Team Fortress 2 install (the folder holding tf): .mdl, .vvd and .vtx under tf/models/kiln, a .vmt and .vtf per material under tf/materials." }
};

int32_t models::game_target_named ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < game_target_count; k++ )
		if ( base::same_text ( name, game_targets [ k ].name ) )
			return k;

	return -1;

}

void models::join_path ( const wchar_t* folder, const wchar_t* tail, base::writer& out ) {

	out.add ( folder ? folder : L"" );

	if ( folder && *folder && !base::ends_with_folded ( folder, L"/" ) && !base::ends_with_folded ( folder, L"\\" ) )
		out.add ( L"/" );

	out.add ( tail ? tail : L"" );

}

bool models::path_is_folder ( const wchar_t* path ) {

	base::writer native;

	disk::native_path ( path, native );

	return platform::is_folder ( native.text ( ) );

}

bool models::path_exists ( const wchar_t* path ) {

	base::writer native;

	disk::native_path ( path, native );

	return platform::exists ( native.text ( ) );

}

bool models::folder_has_suffix ( const wchar_t* folder, const wchar_t* suffix ) {

	base::writer native;
	base::list < platform::folder_entry > entries;

	disk::native_path ( folder, native );

	if ( !platform::list_folder ( native.text ( ), entries ) )
		return false;

	for ( const platform::folder_entry& entry : entries )
		if ( !entry.folder && base::ends_with_folded ( entry.name.get ( ), suffix ) )
			return true;

	return false;

}

bool models::cs2_root_of ( const wchar_t* path, base::writer& out ) {

	const wchar_t* marker = L"/game/csgo";
	int32_t length = path ? base::text_length ( path ) : 0;

	for ( int32_t k = length - 10; k >= 0; k-- ) {

		bool marked = true;

		for ( int32_t i = 0; i < 10 && marked; i++ ) {

			wchar_t have = path [ k + i ] == L'\\' ? L'/' : base::fold_case ( path [ k + i ] );

			marked = have == marker [ i ];

		}

		if ( !marked )
			continue;

		for ( int32_t i = 0; i < k; i++ ) {

			const wchar_t one [ 2 ] = { path [ i ], 0 };

			out.add ( one );

		}

		return true;

	}

	return false;

}

bool models::target_project_ok ( int32_t target, const wchar_t* root, base::writer& problem ) {

	base::writer probe;
	base::writer second;

	if ( !root || !*root || !path_is_folder ( root ) ) {

		problem.add ( L"The folder " ).add ( root ? root : L"" ).add ( L" does not exist." );

		return false;

	}

	switch ( game_targets [ target ].format ) {

		case send_format::SOURCE2:
			join_path ( root, L"game/csgo", probe );

			if ( path_is_folder ( probe.text ( ) ) )
				return true;

			problem.add ( root ).add ( L" is not a CS2 install: it has no game/csgo folder." );

			return false;

		default:
			break;

	}

	if ( game_targets [ target ].format == send_format::SOURCE1 ) {

		const wchar_t* mod = base::same_text ( game_targets [ target ].name, L"tf2" ) ? L"tf" : L"garrysmod";

		join_path ( root, mod, probe );

		if ( path_is_folder ( probe.text ( ) ) )
			return true;

		problem.add ( root ).add ( L" is not a " ).add ( game_targets [ target ].title ).add ( L" install: it has no " ).add ( mod ).add ( L" folder." );

		return false;

	}

	if ( base::same_text ( game_targets [ target ].name, L"godot" ) ) {

		join_path ( root, L"project.godot", probe );

		if ( path_exists ( probe.text ( ) ) )
			return true;

		problem.add ( root ).add ( L" is not a Godot project: it has no project.godot." );

		return false;

	}

	if ( base::same_text ( game_targets [ target ].name, L"unity" ) ) {

		join_path ( root, L"Assets", probe );
		join_path ( root, L"ProjectSettings", second );

		if ( path_is_folder ( probe.text ( ) ) && path_is_folder ( second.text ( ) ) )
			return true;

		problem.add ( root ).add ( L" is not a Unity project: it needs Assets and ProjectSettings folders." );

		return false;

	}

	if ( base::same_text ( game_targets [ target ].name, L"unreal" ) ) {

		if ( folder_has_suffix ( root, L".uproject" ) )
			return true;

		problem.add ( root ).add ( L" is not an Unreal project: it has no .uproject file." );

		return false;

	}

	return true;

}

void models::model_short_name ( const wchar_t* game_path, base::writer& out ) {

	const wchar_t* start = game_path ? game_path : L"";

	for ( const wchar_t* at = start; *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			start = at + 1;

	for ( const wchar_t* at = start; *at && *at != L'.'; at++ ) {

		const wchar_t one [ 2 ] = { *at, 0 };

		out.add ( one );

	}

	if ( !out.size ( ) )
		out.add ( L"model" );

}

bool models::editor::model_send_to_game ( const wchar_t* target_name, const wchar_t* root_given, const wchar_t* addon_given, base::long_writer& note ) {

	int32_t target = game_target_named ( target_name && *target_name ? target_name : L"cs2" );

	if ( target < 0 ) {

		note.add ( L"No game named " ).add ( target_name ).add ( L"; use " );

		for ( int32_t k = 0; k < game_target_count; k++ )
			note.add ( k ? L", " : L"" ).add ( game_targets [ k ].name );

		note.add ( L"." );

		return false;

	}

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	const game_target& game = game_targets [ target ];
	base::writer root;

	model_send_target = target;

	if ( root_given && *root_given )
		set_field_text ( model_send_fields [ 0 ], root_given );

	if ( addon_given && *addon_given )
		set_field_text ( model_send_fields [ 1 ], addon_given );

	base::writer problem;

	if ( root_given && *root_given )
		root.add ( root_given );
	else if ( game.format == send_format::SOURCE2 && archive_service ( ) && archive_service ( )->archive ( ) )
		cs2_root_of ( archive_service ( )->archive ( )->name.get ( ), root );

	if ( !root.size ( ) ) {

		note.add ( game.format == send_format::SOURCE2 ? L"Give the CS2 install folder (the one holding game/csgo) as folder, or open the game's pak01_dir.vpk so Kiln can find it." : L"Give the project folder to send into." );

		return false;

	}

	if ( !target_project_ok ( target, root.text ( ), problem ) ) {

		note.add ( problem.text ( ) );

		return false;

	}

	base::writer name;
	int32_t triangles = 0;

	model_short_name ( model.path.get ( ), name );

	for ( const assets::model_part& part : model_mesh.parts )
		if ( part.lod_mask & 1 )
			triangles += part.index_count / 3;

	if ( game.format == send_format::SOURCE2 ) {

		const wchar_t* addon = addon_given && *addon_given ? addon_given : L"kiln";
		base::writer tail;
		base::writer game_folder;
		base::writer content_folder;
		base::writer model_path;
		base::writer source_note;
		assets::editable_compare compared;

		tail.add ( L"game/csgo_addons/" ).add ( addon );
		join_path ( root.text ( ), tail.text ( ), game_folder );
		tail.clear ( );
		tail.add ( L"content/csgo_addons/" ).add ( addon );
		join_path ( root.text ( ), tail.text ( ), content_folder );

		if ( !model_output_path ( game_folder.text ( ), model.path.get ( ), model_path ) || !save_model_to ( model, model_path.text ( ) ) || !verify_saved_model ( model, model_path.text ( ), compared ) ) {

			note.add ( L"The compiled model could not be written into " ).add ( game_folder.text ( ) ).add ( L"." );

			return false;

		}

		int32_t written = 1;
		bool clip_changed = false;

		for ( const assets::editable_block& block : model_game_doc.blocks )
			clip_changed = clip_changed || block.changed;

		if ( model_game_active && clip_changed ) {

			base::writer clip_path;

			if ( model_output_path ( game_folder.text ( ), model_game_path.get ( ), clip_path ) && save_model_to ( model_game_doc, clip_path.text ( ) ) )
				written++;

		}

		bool source = model_export_vmdl ( content_folder.text ( ), source_note );
		base::list < base::text > missing;

		for ( const assets::model_part& part : model_mesh.parts ) {

			const wchar_t* material = part.material.get ( );
			bool seen = !material || !*material;

			for ( const base::text& known : missing )
				seen = seen || base::same_text ( known.get ( ), material );

			if ( seen )
				continue;

			base::writer compiled;
			base::writer in_addon;

			compiled.add ( archive_relative ( material ) ? archive_relative ( material ) : material ).add ( L"_c" );
			join_path ( game_folder.text ( ), compiled.text ( ), in_addon );

			bool found = path_exists ( in_addon.text ( ) ) || ( archive_service ( ) && archive_service ( )->find ( compiled.text ( ) ) >= 0 );

			if ( !found )
				missing.push ( base::text ( material ) );

		}

		note.add ( L"Sent to " ).add ( game.title ).add ( L" addon " ).add ( addon ).add ( L": " ).add ( model_path.text ( ) ).add ( written > 1 ? L" and its edited clip" : L"" ).add ( L", reloaded identically" );
		note.add ( source ? L"; ModelDoc source under " : L"; the ModelDoc source could not be written to " ).add ( content_folder.text ( ) ).add ( L"." );

		if ( !missing.empty ( ) ) {

			note.add ( L" Not in the game or the addon yet: " );

			for ( int32_t k = 0; k < missing.count ( ); k++ )
				note.add ( k ? L", " : L"" ).add ( missing [ static_cast < size_t > ( k ) ].get ( ) );

			note.add ( L"; compile them in the Workshop Tools or pick game materials." );

		}

		note.add ( L" Start CS2 with -tools -addon " ).add ( addon ).add ( L" to load it." );

		return source;

	}

	if ( game.format == send_format::SOURCE1 ) {

		base::writer mod_folder;
		base::writer compiled;

		join_path ( root.text ( ), base::same_text ( game.name, L"tf2" ) ? L"tf" : L"garrysmod", mod_folder );

		if ( !model_source1 ( L"export", mod_folder.text ( ), nullptr, compiled ) ) {

			note.add ( compiled.text ( ) );

			return false;

		}

		note.add ( L"Sent to " ).add ( game.title ).add ( L". " ).add ( compiled.text ( ) );

		return true;

	}

	base::writer tail;
	base::writer out_path;
	base::writer export_note;
	const wchar_t* extension = game.format == send_format::GLB ? L".glb" : L".fbx";

	if ( base::same_text ( game.name, L"godot" ) )
		tail.add ( L"models/kiln/" );
	else if ( base::same_text ( game.name, L"unity" ) )
		tail.add ( L"Assets/Kiln/" );
	else if ( base::same_text ( game.name, L"unreal" ) )
		tail.add ( L"Content/Kiln/" );

	tail.add ( name.text ( ) ).add ( extension );
	join_path ( root.text ( ), tail.text ( ), out_path );

	base::writer native;

	disk::native_path ( out_path.text ( ), native );
	disk::make_folders ( native.text ( ) );

	bool ok = game.format == send_format::GLB ? model_export_gltf ( out_path.text ( ), export_note, game.unit_scale ) : model_export_file ( out_path.text ( ), export_note );

	if ( !ok ) {

		note.add ( L"The file could not be written: " ).add ( export_note.text ( ) );

		return false;

	}

	note.add ( L"Sent to " ).add ( game.title ).add ( L": " ).add ( out_path.text ( ) ).add ( L", " ).number ( triangles ).add ( L" triangles" );
	note.add ( game.unit_scale != 1.0f ? L", in meters. " : L". " ).add ( game.explain );

	if ( game.triangle_limit > 0 && triangles > game.triangle_limit )
		note.add ( L" Over the limit by " ).number ( triangles - game.triangle_limit ).add ( L" triangles: decimate it (model_decimate) before importing." );

	return true;

}