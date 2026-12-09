#include "editor/tools/native_clip/native_clip.h"
#include "editor/tools/game_clips/game_clips.h"
#include "editor/tools/save/save.h"
#include "editor/shared/disk/disk.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/strings/strings.h"

void models::native_clip_paths ( const wchar_t* model_path, base::writer& skeleton, base::writer& clip ) {

	const wchar_t* stem = model_path && *model_path ? model_path : L"untitled.vmdl";

	for ( const wchar_t* at = stem; *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			stem = at + 1;

	base::writer name;

	for ( const wchar_t* at = stem; *at && *at != L'.'; at++ ) {

		const wchar_t one [ 2 ] = { *at, 0 };

		name.add ( one );

	}

	if ( !name.size ( ) )
		name.add ( L"untitled" );

	skeleton.add ( L"animation/skeletons/kiln/" ).add ( name.text ( ) ).add ( L".vnmskel" );
	clip.add ( L"animation/anims/kiln/" ).add ( name.text ( ) ).add ( L"/new_clip.vnmclip" );

}

bool models::editor::model_nm_skeleton ( const wchar_t* path, assets::nm_skeleton& out ) {

	if ( model_native_skeleton_set && path && base::same_text ( path, model_native_skeleton.id.get ( ) ) ) {

		out = model_native_skeleton;

		return true;

	}

	services::archive_access* archive = archive_service ( );
	base::list < uint8_t > bytes;

	return archive && path && read_archive_file ( *archive, path, bytes ) && assets::load_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), out );

}

bool models::editor::model_write_native_skeleton ( const wchar_t* folder, base::writer& note ) {

	if ( !model_native_skeleton_set || !model_game_active || model_game_part < 0 || !base::same_text ( model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ].skeleton.get ( ), model_native_skeleton.id.get ( ) ) )
		return true;

	base::writer path;
	base::list < uint8_t > bytes;
	assets::nm_skeleton reloaded;

	if ( !model_output_path ( folder, model_native_skeleton.id.get ( ), path ) || !assets::save_editable_doc ( model_native_skeleton_doc, bytes ) || !disk::write_bytes ( path.text ( ), bytes ) || !assets::load_nm_skeleton ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), reloaded ) || reloaded.bones.count ( ) != model_native_skeleton.bones.count ( ) ) {

		note.add ( L" The clip's skeleton could not be written." );

		return false;

	}

	note.add ( L", with its skeleton at " ).add ( path.text ( ) );

	return true;

}

bool models::editor::model_new_native_clip ( int32_t frames, float fps, base::writer& note ) {

	int32_t count = assets::skeleton_bone_count ( model );

	if ( !model_open || count <= 0 || frames < 2 || frames > 100000 || !( fps > 0.0f ) ) {

		note.add ( L"Open a model with at least one bone and give at least 2 frames." );

		return false;

	}

	base::writer skeleton_id;
	base::writer clip_path;
	assets::nm_skeleton skeleton;
	base::text problem;

	native_clip_paths ( model.path.get ( ), skeleton_id, clip_path );
	skeleton.id = base::text ( skeleton_id.text ( ) );

	for ( int32_t b = 0; b < count; b++ ) {

		assets::bone_transform local;
		assets::nm_transform& value = skeleton.reference.emplace ( );
		const wchar_t* name = assets::skeleton_bone_name ( model, b );

		assets::read_bone_local ( model, b, local );

		for ( int32_t k = 0; k < 3; k++ )
			value.translation [ k ] = local.position [ k ];

		for ( int32_t k = 0; k < 4; k++ )
			value.rotation [ k ] = local.rotation [ k ];

		value.scale = local.scale;
		skeleton.bones.push ( base::text ( name ? name : L"" ) );
		skeleton.parents.push ( assets::skeleton_parent ( model, b ) );

	}

	assets::editable_doc skeleton_doc;
	assets::editable_doc clip_doc;
	base::list < assets::nm_transform > poses;
	base::list < uint8_t > bytes;
	assets::nm_clip clip;

	for ( int32_t f = 0; f < frames; f++ )
		for ( const assets::nm_transform& value : skeleton.reference )
			poses.push ( value );

	if ( !assets::build_nm_skeleton_doc ( skeleton, skeleton_doc, problem ) || !assets::build_nm_clip_doc ( skeleton.id.get ( ), count, poses, frames, fps, clip_doc, problem ) || !assets::save_editable_doc ( clip_doc, bytes ) || !assets::load_nm_clip ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), clip ) || clip.parts.empty ( ) ) {

		note.add ( L"The new clip could not be built: " ).add ( problem.get ( ) ? problem.get ( ) : L"it does not load again" );

		return false;

	}

	base::list < int32_t > map;

	map_skeleton_bones ( skeleton, model_mesh, map );
	model_pick_animation ( -1 );
	model_native_skeleton = static_cast < assets::nm_skeleton&& > ( skeleton );
	model_native_skeleton_doc = static_cast < assets::editable_doc&& > ( skeleton_doc );
	model_native_skeleton_set = true;
	assets::load_editable_doc ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), model_game_doc );
	model_game_clip = static_cast < assets::nm_clip&& > ( clip );
	model_game_part = 0;
	model_game_map = static_cast < base::list < int32_t >&& > ( map );
	model_game_path = base::text ( clip_path.text ( ) );
	model_game_active = true;
	model_keys.clear ( );
	model_key_base_set = false;
	model_anim_playing = false;
	model_anim_time = 0.0;
	model_anim_clock = 0.0;
	model_anim_frame = -1;
	model_pose_world.clear ( );
	redraw ( 2 );
	note.add ( L"New clip " ).add ( model_game_path.get ( ) ).add ( L" on its own skeleton " ).add ( model_native_skeleton.id.get ( ) ).add ( L": " ).number ( frames ).add ( L" frames at " ).fixed ( fps, 1 ).add ( L" fps for " ).number ( count ).add ( L" bones, written by Kiln with no template; key bones with model_key and save with model_clip_save" );

	return true;

}