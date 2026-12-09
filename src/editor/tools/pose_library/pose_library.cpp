#include "editor/tools/pose_library/pose_library.h"
#include "assets/anim/anim.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::blend_pose_matrix ( const float* from, const float* to, float amount, float* out ) {

	for ( int32_t k = 0; k < 16; k++ )
		out [ k ] = from [ k ] + ( to [ k ] - from [ k ] ) * amount;

	float lengths [ 3 ];

	for ( int32_t c = 0; c < 3; c++ ) {

		float a = math::sqrt ( from [ c * 4 ] * from [ c * 4 ] + from [ c * 4 + 1 ] * from [ c * 4 + 1 ] + from [ c * 4 + 2 ] * from [ c * 4 + 2 ] );
		float b = math::sqrt ( to [ c * 4 ] * to [ c * 4 ] + to [ c * 4 + 1 ] * to [ c * 4 + 1 ] + to [ c * 4 + 2 ] * to [ c * 4 + 2 ] );

		lengths [ c ] = a + ( b - a ) * amount;

	}

	float* x = out;
	float* y = out + 4;
	float* z = out + 8;
	auto unit = [ ] ( float* v ) {

		float length = math::sqrt ( v [ 0 ] * v [ 0 ] + v [ 1 ] * v [ 1 ] + v [ 2 ] * v [ 2 ] );

		if ( length < 1e-12f )
			return false;

		for ( int32_t k = 0; k < 3; k++ )
			v [ k ] /= length;

		return true;

	};

	if ( !unit ( x ) )
		return;

	float along = x [ 0 ] * y [ 0 ] + x [ 1 ] * y [ 1 ] + x [ 2 ] * y [ 2 ];

	for ( int32_t k = 0; k < 3; k++ )
		y [ k ] -= x [ k ] * along;

	if ( !unit ( y ) )
		return;

	float side = z [ 0 ] * ( x [ 1 ] * y [ 2 ] - x [ 2 ] * y [ 1 ] ) + z [ 1 ] * ( x [ 2 ] * y [ 0 ] - x [ 0 ] * y [ 2 ] ) + z [ 2 ] * ( x [ 0 ] * y [ 1 ] - x [ 1 ] * y [ 0 ] );
	float sign = side < 0.0f ? -1.0f : 1.0f;

	z [ 0 ] = ( x [ 1 ] * y [ 2 ] - x [ 2 ] * y [ 1 ] ) * sign;
	z [ 1 ] = ( x [ 2 ] * y [ 0 ] - x [ 0 ] * y [ 2 ] ) * sign;
	z [ 2 ] = ( x [ 0 ] * y [ 1 ] - x [ 1 ] * y [ 0 ] ) * sign;

	for ( int32_t c = 0; c < 3; c++ )
		for ( int32_t k = 0; k < 3; k++ )
			out [ c * 4 + k ] *= lengths [ c ];

}

int32_t models::find_pose ( const base::list < pose_entry >& poses, const wchar_t* name ) {

	for ( int32_t p = 0; name && p < poses.count ( ); p++ )
		if ( !base::compare_folded ( poses [ static_cast < size_t > ( p ) ].name.get ( ), name ) )
			return p;

	return -1;

}

bool models::editor::model_pose_library ( const wchar_t* op, const wchar_t* name, double blend, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"Pose library: " ).number ( model_poses.count ( ) ).add ( model_poses.count ( ) == 1 ? L" pose" : L" poses" );

		for ( const pose_entry& pose : model_poses )
			note.add ( L"\n" ).add ( pose.name.get ( ) ).add ( L" (" ).number ( pose.bones.count ( ) ).add ( pose.bones.count ( ) == 1 ? L" bone)" : L" bones)" );

		return true;

	}

	if ( !model_open || model_mesh.bones.empty ( ) ) {

		note.add ( L"Open a model with a skeleton first." );

		return false;

	}

	if ( base::same_text ( verb, L"rest" ) ) {

		model_pick_animation ( -1 );
		model_refresh_display ( );
		note.add ( L"Back to the rest pose." );

		return true;

	}

	int32_t found = find_pose ( model_poses, name );

	if ( base::same_text ( verb, L"save" ) ) {

		if ( !name || !*name ) {

			note.add ( L"Give the pose a name." );

			return false;

		}

		if ( found < 0 && model_poses.count ( ) >= pose_library_limit ) {

			note.add ( L"The pose library is full." );

			return false;

		}

		pose_entry made;
		bool posed = model_posed ( );

		made.name = base::text ( name );

		for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

			const float* world = posed ? model_pose_world.data ( ) + static_cast < size_t > ( b ) * 16 : model_mesh.bones [ static_cast < size_t > ( b ) ].world;

			made.bones.push ( model_mesh.bones [ static_cast < size_t > ( b ) ].name );

			for ( int32_t k = 0; k < 16; k++ )
				made.worlds.push ( world [ k ] );

		}

		if ( found >= 0 )
			model_poses [ static_cast < size_t > ( found ) ] = made;
		else
			model_poses.push ( made );

		note.add ( found >= 0 ? L"Replaced the pose " : L"Saved the pose " ).add ( name ).add ( L" with " ).number ( made.bones.count ( ) ).add ( made.bones.count ( ) == 1 ? L" bone" : L" bones" ).add ( posed ? L"" : L" (the rest pose)" );

		return true;

	}

	if ( found < 0 ) {

		note.add ( L"No pose named " ).add ( name ? name : L"" ).add ( L". Save one first, or list them." );

		return false;

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		model_poses.remove_at ( static_cast < size_t > ( found ) );
		note.add ( L"Removed the pose " ).add ( name );

		return true;

	}

	if ( !base::same_text ( verb, L"apply" ) ) {

		note.add ( L"Pose library ops: list, save, apply, remove, rest." );

		return false;

	}

	const pose_entry& pose = model_poses [ static_cast < size_t > ( found ) ];
	float amount = static_cast < float > ( base::clamp ( blend <= 0.0 ? 1.0 : blend, 0.0, 1.0 ) );
	base::list < float > current;
	int32_t matched = 0;

	if ( model_posed ( ) )
		current = model_pose_world;
	else
		for ( const assets::model_bone& item : model_mesh.bones )
			for ( int32_t k = 0; k < 16; k++ )
				current.push ( item.world [ k ] );

	base::list < float > result = current;

	for ( int32_t i = 0; i < pose.bones.count ( ); i++ ) {

		int32_t bone = model_bone_index ( pose.bones [ static_cast < size_t > ( i ) ].get ( ) );

		if ( bone < 0 || static_cast < size_t > ( i + 1 ) * 16 > static_cast < size_t > ( pose.worlds.count ( ) ) )
			continue;

		blend_pose_matrix ( current.data ( ) + static_cast < size_t > ( bone ) * 16, pose.worlds.data ( ) + static_cast < size_t > ( i ) * 16, amount, result.data ( ) + static_cast < size_t > ( bone ) * 16 );
		matched++;

	}

	if ( !matched ) {

		note.add ( L"None of the pose's bones are in this skeleton." );

		return false;

	}

	model_anim = -1;
	model_game_active = false;
	model_anim_playing = false;
	model_pose_world = static_cast < base::list < float >&& > ( result );
	model_refresh_display ( );
	assets::skin_vertices ( model_display, model_pose_world, model_skinned );
	model_ik_active = true;
	model_skin_pending = true;
	model_overlay_pick = -2;
	redraw ( 2 );
	note.add ( L"Applied " ).add ( pose.name.get ( ) ).add ( L" to " ).number ( matched ).add ( matched == 1 ? L" bone" : L" bones" );

	if ( amount < 1.0f )
		note.add ( L" at " ).number ( static_cast < int32_t > ( amount * 100.0f + 0.5f ) ).add ( L"%" );

	return true;

}