#include "editor/tools/auto_rig_ops/auto_rig_ops.h"
#include "editor/tools/skeleton/skeleton.h"
#include "editor/tools/weights/weights.h"
#include "assets/mesh_import/mesh_import.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::editor::auto_rig_plan ( const wchar_t* body, assets::rig_plan& plan, base::writer& note ) {

	base::list < float > points;

	if ( !model_open || model_mesh.vertices.empty ( ) ) {

		note.add ( L"Open a model to rig." );

		return false;

	}

	points.resize ( static_cast < size_t > ( model_mesh.vertices.count ( ) ) * 3 );

	for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ )
		assets::view_to_source ( model_mesh.vertices [ static_cast < size_t > ( v ) ].position, points.data ( ) + static_cast < size_t > ( v ) * 3 );

	assets::rig_body kind = assets::rig_body::BIPED;

	if ( !body || !*body || base::same_text ( body, L"auto" ) )
		assets::rig_guess_body ( points, kind );
	else if ( base::same_text ( body, L"quadruped" ) || base::same_text ( body, L"animal" ) )
		kind = assets::rig_body::QUADRUPED;
	else if ( !base::same_text ( body, L"biped" ) && !base::same_text ( body, L"human" ) ) {

		note.add ( L"Give the body as biped, quadruped or auto." );

		return false;

	}

	float low [ 3 ];
	float high [ 3 ];
	bool swapped = false;

	assets::rig_bounds ( points, low, high );

	if ( kind == assets::rig_body::QUADRUPED && high [ 1 ] - low [ 1 ] > high [ 0 ] - low [ 0 ] ) {

		swapped = true;

		for ( int32_t i = 0; i + 2 < points.count ( ); i += 3 ) {

			float keep = points [ static_cast < size_t > ( i ) ];

			points [ static_cast < size_t > ( i ) ] = points [ static_cast < size_t > ( i + 1 ) ];
			points [ static_cast < size_t > ( i + 1 ) ] = keep;

		}

	}

	bool made = kind == assets::rig_body::QUADRUPED ? assets::plan_quadruped ( points, plan ) : assets::plan_biped ( points, plan );

	if ( !made ) {

		note.add ( L"The model is too small or flat to place joints in." );

		return false;

	}

	if ( swapped ) {

		for ( assets::rig_joint& joint : plan.joints ) {

			float keep = joint.position [ 0 ];

			joint.position [ 0 ] = joint.position [ 1 ];
			joint.position [ 1 ] = keep;

		}

		for ( assets::rig_limb& limb : plan.limbs ) {

			float keep = limb.pole [ 0 ];

			limb.pole [ 0 ] = limb.pole [ 1 ];
			limb.pole [ 1 ] = keep;

		}

	}

	return true;

}

bool models::editor::model_auto_rig ( const wchar_t* op, const wchar_t* body, double controls, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	assets::rig_plan plan;

	if ( base::same_text ( verb, L"remove" ) ) {

		assets::rig_plan biped;
		assets::rig_plan quadruped;
		base::list < float > dot;
		int32_t removed = 0;

		dot.push ( 0.0f );
		dot.push ( 0.0f );
		dot.push ( 0.0f );
		dot.push ( 0.0f );
		dot.push ( 0.0f );
		dot.push ( 10.0f );
		dot.push ( 1.0f );
		dot.push ( 1.0f );
		dot.push ( 5.0f );
		assets::plan_biped ( dot, biped );
		assets::plan_quadruped ( dot, quadruped );

		const assets::rig_plan* plans [ 2 ] = { &biped, &quadruped };
		int32_t undone = 0;

		if ( model_rig_after >= 0 && model_steps.at == model_rig_after && model_rig_before >= 0 && model_rig_before < model_rig_after ) {

			while ( model_steps.at > model_rig_before && model_undo ( ) )
				undone++;

		}

		model_rig_before = -1;
		model_rig_after = -1;

		for ( const assets::rig_plan* each : plans ) {

			for ( const assets::rig_limb& limb : each->limbs ) {

				base::writer control;
				base::writer quiet;

				control.add ( L"ctl_" ).add ( limb.end.get ( ) );
				model_bone_constraint ( L"clear", limb.end.get ( ), nullptr, nullptr, nullptr, -1.0, nullptr, -1, quiet );

				if ( scene_find ( control.text ( ) ).kind != scene_kind::NONE )
					model_scene_node ( L"remove", control.text ( ), nullptr, quiet );

				if ( scene_find ( limb.pole_name.get ( ) ).kind != scene_kind::NONE )
					model_scene_node ( L"remove", limb.pole_name.get ( ), nullptr, quiet );

			}

			for ( int32_t j = each->joints.count ( ) - 1; j >= 0; j-- ) {

				base::writer quiet;
				const wchar_t* name = each->joints [ static_cast < size_t > ( j ) ].name.get ( );

				if ( model_bone_index ( name ) >= 0 && model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::REMOVE ), name, nullptr, nullptr, 0, quiet ) )
					removed++;

			}

		}

		base::writer quiet;

		if ( scene_find ( L"ctl_body" ).kind != scene_kind::NONE )
			model_scene_node ( L"remove", L"ctl_body", nullptr, quiet );

		if ( undone )
			note.add ( L"Took the auto-rig back off: " ).number ( undone ).add ( L" steps undone, its controls and constraints removed." );
		else if ( removed )
			note.add ( L"Removed " ).number ( removed ).add ( L" unskinned rig bones and the controls; bones that still move vertices stay, so use undo to take the whole rig back." );
		else
			note.add ( L"There is no auto-rig to remove." );

		return undone > 0 || removed > 0;

	}

	if ( !auto_rig_plan ( base::same_text ( verb, L"state" ) || base::same_text ( verb, L"preview" ) ? body : ( base::same_text ( verb, L"build" ) ? body : verb ), plan, note ) )
		return false;

	const wchar_t* kind = plan.body == assets::rig_body::QUADRUPED ? L"four-legged" : L"two-legged";

	if ( base::same_text ( verb, L"state" ) || base::same_text ( verb, L"preview" ) ) {

		int32_t present = 0;

		for ( const assets::rig_joint& joint : plan.joints )
			present += model_bone_index ( joint.name.get ( ) ) >= 0 ? 1 : 0;

		note.add ( L"The model reads as " ).add ( kind ).add ( L", " ).fixed ( plan.height, 1 ).add ( L" units tall; an auto-rig would place " ).number ( plan.joints.count ( ) ).add ( L" joints and " ).number ( plan.limbs.count ( ) ).add ( L" IK limbs" );

		if ( present )
			note.add ( L"; " ).number ( present ).add ( L" of those bones are already there." );
		else
			note.add ( L"." );

		for ( const assets::rig_joint& joint : plan.joints )
			note.add ( L"\n" ).add ( joint.name.get ( ) ).add ( L" " ).fixed ( joint.position [ 0 ], 1 ).add ( L" " ).fixed ( joint.position [ 1 ], 1 ).add ( L" " ).fixed ( joint.position [ 2 ], 1 );

		return true;

	}

	for ( const assets::rig_joint& joint : plan.joints )
		if ( joint.deform && model_bone_index ( joint.name.get ( ) ) >= 0 ) {

			note.add ( L"The model already has a " ).add ( joint.name.get ( ) ).add ( L" bone; remove the old rig first (auto-rig remove)." );

			return false;

		}

	base::text root_name ( model_mesh.bones.empty ( ) ? L"" : model_mesh.bones [ 0 ].name.get ( ) );
	float root_at [ 3 ] = { };

	if ( !model_mesh.bones.empty ( ) )
		assets::view_to_source ( model_mesh.bones [ 0 ].world + 12, root_at );

	int32_t added = 0;

	model_rig_before = model_steps.at;

	for ( const assets::rig_joint& joint : plan.joints ) {

		if ( !joint.deform )
			continue;

		const float* parent_at = joint.parent >= 0 ? plan.joints [ static_cast < size_t > ( joint.parent ) ].position : root_at;
		const wchar_t* parent = joint.parent >= 0 ? plan.joints [ static_cast < size_t > ( joint.parent ) ].name.get ( ) : root_name.get ( );
		float local [ 3 ] = { joint.position [ 0 ] - parent_at [ 0 ], joint.position [ 1 ] - parent_at [ 1 ], joint.position [ 2 ] - parent_at [ 2 ] };
		base::writer quiet;

		if ( !model_skeleton_edit ( static_cast < int32_t > ( skeleton_op::ADD ), joint.name.get ( ), parent ? parent : L"", local, 3, quiet ) ) {

			note.add ( L"Could not add the bone " ).add ( joint.name.get ( ) ).add ( L": " ).add ( quiet.text ( ) );

			return false;

		}

		added++;

	}

	base::list < int32_t > kept = model_selection;
	base::writer weight_note;

	model_selection.clear ( );

	for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ )
		model_selection.push ( v );

	int32_t weighted = model_weight_op ( static_cast < int32_t > ( weight_op::HEAT ), -1, 1.0f, -1, weight_note );

	model_selection = kept;
	model_rig_after = model_steps.at;
	note.add ( L"Rigged the model as " ).add ( kind ).add ( L" with " ).number ( added ).add ( L" bones and heat weights on " ).number ( weighted ).add ( L" vertices" );

	if ( controls != 0.0 ) {

		int32_t made = 0;
		base::writer quiet;
		base::writer where;
		int32_t pelvis = assets::rig_find ( plan, L"pelvis" );

		auto empty_at = [ & ] ( const wchar_t* name, const float* at ) {

			base::writer place;

			place.fixed ( at [ 0 ], 3 ).add ( L" " ).fixed ( at [ 1 ], 3 ).add ( L" " ).fixed ( at [ 2 ], 3 );

			if ( scene_find ( name ).kind == scene_kind::NONE && model_scene_node ( L"empty", name, place.text ( ), quiet ) ) {

				model_scene_node ( L"collection", name, rig_controls_collection, quiet );
				made++;

			} else
				model_scene_node ( L"place", name, place.text ( ), quiet );

		};

		if ( pelvis >= 0 ) {

			empty_at ( L"ctl_body", plan.joints [ static_cast < size_t > ( pelvis ) ].position );
			model_bone_constraint ( L"add", L"pelvis", L"copy_location", L"ctl_body", nullptr, 1.0, nullptr, -1, quiet );

		}

		for ( const assets::rig_limb& limb : plan.limbs ) {

			int32_t end = assets::rig_find ( plan, limb.end.get ( ) );
			base::writer control;

			if ( end < 0 )
				continue;

			control.add ( L"ctl_" ).add ( limb.end.get ( ) );
			empty_at ( control.text ( ), plan.joints [ static_cast < size_t > ( end ) ].position );
			empty_at ( limb.pole_name.get ( ), limb.pole );
			model_bone_constraint ( L"add", limb.end.get ( ), L"ik", control.text ( ), limb.pole_name.get ( ), 1.0, nullptr, -1, quiet );

		}

		note.add ( L"; " ).number ( made ).add ( L" control empties in the rig_controls collection drive the body and " ).number ( plan.limbs.count ( ) ).add ( L" IK limbs, each with a pole for its knee or elbow" );

	}

	note.add ( L"." );
	model_scene_revision++;
	redraw ( 2 );

	return true;

}