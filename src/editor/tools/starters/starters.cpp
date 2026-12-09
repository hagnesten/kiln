#include "editor/tools/starters/starters.h"
#include "shell/kit/kit.h"
#include "base/strings/strings.h"

const models::model_starter models::model_starters [ model_starter_count ] = {
	{ L"biped", L"sphere", 24.0f,
		L"pelvis root 0 0 36;spine pelvis 0 0 8;chest spine 0 0 9;neck chest 0 0 7;head neck 0 0 4;"
		L"upperarm_L chest 0 7 6;forearm_L upperarm_L 0 3 -10;hand_L forearm_L 0 2 -9;"
		L"upperarm_R chest 0 -7 6;forearm_R upperarm_R 0 -3 -10;hand_R forearm_R 0 -2 -9;"
		L"thigh_L pelvis 0 4 -2;calf_L thigh_L 0 0 -16;foot_L calf_L 0 0 -15;"
		L"thigh_R pelvis 0 -4 -2;calf_R thigh_R 0 0 -16;foot_R calf_R 0 0 -15",
		L"cell 0.5;blend 1.2;smooth 2;"
		L"ellipsoid pelvis 0 0 1 5 7.5 5;capsule spine 0 0 0 chest 0 0 0 5.6 6;ellipsoid chest 0 0 2 5.5 8.5 6;"
		L"capsule neck 0 0 0 head 0 0 0 2.4 2.4;ellipsoid head 0.8 0 4.6 4.8 4.2 5.6;mirror;"
		L"capsule upperarm_L 0 0 0 forearm_L 0 0 0 2.3 2;capsule forearm_L 0 0 0 hand_L 0 0 0 2 1.6;ellipsoid hand_L 0 0.5 -2 1.4 1 2.6;"
		L"capsule thigh_L 0 0 0 calf_L 0 0 0 3.6 2.8;capsule calf_L 0 0 0 foot_L 0 0 0 2.8 1.9;ellipsoid foot_L 2.5 0 -1.5 4.5 1.9 1.4",
		L"modelmaterial set graygrid 0.78 0.7 0.64 0.5 0;scenecamera front 190 -70 60 0 0 36 30;scenecamera side 20 -200 50 0 0 36 30;"
		L"scenelight key 90 -70 110 0 0 38 4 40 1 0.95 0.88",
		L"a human-proportioned character with a skinned body" },
	{ L"quadruped", L"sphere", 24.0f,
		L"pelvis root -10 0 22;spine pelvis 10 0 1;chest spine 10 0 1;neck chest 5 0 5;head neck 4 0 6;ear_L head 0 2.5 3;ear_R head 0 -2.5 3;"
		L"tail_0 pelvis -5 0 2;tail_1 tail_0 -7 0 3;"
		L"shoulder_L chest 0 5 -3;elbow_L shoulder_L 1 0 -9;paw_L elbow_L 0 0 -10;"
		L"shoulder_R chest 0 -5 -3;elbow_R shoulder_R 1 0 -9;paw_R elbow_R 0 0 -10;"
		L"hip_L pelvis 0 5 -2;knee_L hip_L 2 0 -9;hock_L knee_L -3 0 -6;foot_L hock_L 1 0 -4;"
		L"hip_R pelvis 0 -5 -2;knee_R hip_R 2 0 -9;hock_R knee_R -3 0 -6;foot_R hock_R 1 0 -4",
		L"cell 0.45;blend 1.4;smooth 2;"
		L"ellipsoid spine 0 0 0 13 6.5 6;ellipsoid chest 1 0 -1 6 6.5 7;ellipsoid pelvis 0 0 0 6 6 6;"
		L"capsule neck 0 0 0 head 0 0 0 3.6 3;ellipsoid head 2 0 0 5 3.8 3.8;capsule head 4 0 -1.5 head 8.5 0 -2 2.2 1.8;"
		L"capsule tail_0 0 0 0 tail_1 0 0 0 2 1.4;capsule tail_1 0 0 0 tail_1 -6 0 3 1.4 0.4;mirror;"
		L"capsule ear_L 0 0 0 ear_L -0.5 0.8 4 1.5 0.3;"
		L"capsule shoulder_L 0 0 2 elbow_L 0 0 0 3.2 2.2;capsule elbow_L 0 0 0 paw_L 0 0 0 2.1 1.7;ellipsoid paw_L 1 0 -0.5 2.4 1.9 1.4;"
		L"capsule hip_L 0 0 2 knee_L 0 0 0 4 2.5;capsule knee_L 0 0 0 hock_L 0 0 0 2.4 1.8;capsule hock_L 0 0 0 foot_L 0 0 0 1.8 1.6;ellipsoid foot_L 1.2 0 0.4 2.6 1.9 1.4",
		L"modelmaterial set graygrid 0.72 0.58 0.44 0.55 0;scenecamera front 70 -90 40 0 0 18 30;scenecamera side 0 -130 30 0 0 18 30;"
		L"scenelight key 70 -80 90 0 0 18 4 40 1 0.95 0.88",
		L"a four-legged animal with a tail and a skinned body" },
	{ L"scene", L"torus", 32.0f, nullptr, nullptr,
		L"modelmaterial set graygrid 0.95 0.72 0.36 0.25 1;scenecamera front 80 -40 42 0 0 6 30;scenecamera top 40 -30 120 0 0 8 30;"
		L"scenelight key 70 -60 90 0 0 8 4 30 1 0.95 0.88;scenelight rim -80 60 50 0 0 8 2 20 0.6 0.75 1",
		L"a gold torus in a lit scene with two cameras, ready for stills and camera-path video" }
};

const models::model_starter* models::find_starter ( const wchar_t* kind ) {

	for ( const model_starter& item : model_starters )
		if ( kind && base::same_text ( item.kind, kind ) )
			return &item;

	return nullptr;

}

bool models::editor::model_new_starter ( const wchar_t* kind, const wchar_t* path, base::writer& note ) {

	const model_starter* wanted = find_starter ( kind );

	if ( !wanted ) {

		note.add ( L"Starters:" );

		for ( const model_starter& item : model_starters )
			note.add ( L" " ).add ( item.kind );

		return false;

	}

	base::writer step;
	base::writer place;

	place.add ( L"models/kiln/" ).add ( wanted->kind ).add ( L".vmdl" );

	if ( !model_new_empty ( wanted->shape, wanted->size, path && path [ 0 ] ? path : place.text ( ), nullptr, step ) ) {

		note.add ( step.text ( ) );

		return false;

	}

	model_material_set ( L"clear", pbr_material ( ), step );
	model_scene_camera ( L"clear", scene_camera ( ), step );
	model_scene_light ( L"clear", scene_light ( ), step );
	model_scene_object ( L"clear", scene_object ( ), step );

	wchar_t line [ 512 ] = { };
	int32_t bones = 0;
	int32_t steps = 0;

	auto next_line = [ & ] ( const wchar_t*& at ) {

		int32_t length = 0;

		while ( *at == L';' || *at == L' ' )
			at++;

		while ( *at && *at != L';' && length < 511 )
			line [ length++ ] = *at++;

		line [ length ] = 0;

		return length > 0;

	};

	for ( const wchar_t* at = wanted->bones ? wanted->bones : L""; next_line ( at ); ) {

		plugin::words words = { line };
		wchar_t name [ 128 ] = { };
		wchar_t parent [ 128 ] = { };
		wchar_t part [ 32 ] = { };
		float values [ 3 ] = { };

		words.next ( name, 128 );
		words.next ( parent, 128 );

		for ( int32_t k = 0; k < 3; k++ ) {

			double value = 0.0;

			part [ 0 ] = 0;
			words.next ( part, 32 );
			base::parse_real ( part, value );
			values [ k ] = static_cast < float > ( value );

		}

		base::writer added;

		if ( !model_skeleton_edit ( 1, name, parent, values, 3, added ) ) {

			note.add ( L"Cannot add bone " ).add ( name ).add ( L": " ).add ( added.text ( ) );

			return false;

		}

		bones++;

	}

	base::writer body;

	if ( wanted->body && !model_body ( wanted->body, 0, 0, true, 0.02f, body ) ) {

		note.add ( L"Cannot build the body: " ).add ( body.text ( ) );

		return false;

	}

	for ( const wchar_t* at = wanted->scene ? wanted->scene : L""; next_line ( at ); ) {

		wchar_t* split = line;

		while ( *split && *split != L' ' )
			split++;

		if ( *split )
			*split++ = 0;

		script_word ( line, split );
		steps++;

	}

	model_scene_undo.clear ( );
	model_scene_redo.clear ( );
	model_scene_ref_ready = false;
	note.add ( L"New " ).add ( wanted->kind ).add ( L" at " ).add ( model.path.get ( ) ).add ( L": " ).add ( wanted->about ).add ( L". " ).number ( bones ).add ( L" bones, " ).number ( model_pbr.count ( ) ).add ( L" materials, " ).number ( model_cameras.count ( ) ).add ( L" cameras, " ).number ( model_lights.count ( ) ).add ( L" lights" );

	if ( wanted->body )
		note.add ( L". " ).add ( body.text ( ) );

	return steps > 0;

}