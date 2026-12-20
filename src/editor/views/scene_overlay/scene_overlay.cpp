#include "editor/views/scene_overlay/scene_overlay.h"
#include "editor/views/viewport/viewport.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/scene/scene.h"
#include "editor/tools/hitbox/hitbox.h"
#include "base/math/math.h"

void models::editor::build_scene_overlay ( ) {

	render::color faint = ink ( tone::INK_SOFT );
	render::color accent = ink ( tone::ACCENT );
	auto line = [ & ] ( const float* a, const float* b, render::color tint ) {

		float va [ 3 ];
		float vb [ 3 ];

		source_to_view ( a, va );
		source_to_view ( b, vb );
		push_overlay_line ( model_lines, va, vb, tint );

	};

	for ( int32_t i = 0; i < model_cameras.count ( ); i++ ) {

		const scene_camera& camera = model_cameras [ static_cast < size_t > ( i ) ];

		if ( !scene_shown ( camera.links ) )
			continue;

		scene_matrix world;
		float eye [ 3 ];
		float target [ 3 ];

		scene_world ( scene_ref { scene_kind::CAMERA, i }, world );
		matrix_point ( world, camera.eye, eye );
		matrix_point ( world, camera.target, target );

		float forward [ 3 ] = { target [ 0 ] - eye [ 0 ], target [ 1 ] - eye [ 1 ], target [ 2 ] - eye [ 2 ] };
		float length = math::sqrt ( forward [ 0 ] * forward [ 0 ] + forward [ 1 ] * forward [ 1 ] + forward [ 2 ] * forward [ 2 ] );

		if ( length < 1e-4f )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			forward [ k ] /= length;

		float up_hint [ 3 ] = { 0.0f, 0.0f, 1.0f };

		if ( math::abs ( forward [ 2 ] ) > 0.95f ) {

			up_hint [ 1 ] = 1.0f;
			up_hint [ 2 ] = 0.0f;

		}

		math::vec3 side = math::normalize ( math::cross ( math::vec3 ( forward [ 0 ], forward [ 1 ], forward [ 2 ] ), math::vec3 ( up_hint [ 0 ], up_hint [ 1 ], up_hint [ 2 ] ) ) );
		math::vec3 up = math::cross ( side, math::vec3 ( forward [ 0 ], forward [ 1 ], forward [ 2 ] ) );
		float depth = base::max ( length * camera_gizmo_share, camera_gizmo_least );
		float half_angle = math::radians ( camera.field ) * 0.5f;
		float half_h = depth * math::sin ( half_angle ) / base::max ( math::cos ( half_angle ), 0.01f );
		float half_w = half_h * 16.0f / 9.0f;
		float corners [ 4 ] [ 3 ];
		bool picked = scene_picked ( scene_ref { scene_kind::CAMERA, i } );
		render::color tint = picked ? accent : faint;

		for ( int32_t c = 0; c < 4; c++ ) {

			float sx = c == 0 || c == 3 ? -half_w : half_w;
			float sy = c < 2 ? half_h : -half_h;

			corners [ c ] [ 0 ] = eye [ 0 ] + forward [ 0 ] * depth + side.x * sx + up.x * sy;
			corners [ c ] [ 1 ] = eye [ 1 ] + forward [ 1 ] * depth + side.y * sx + up.y * sy;
			corners [ c ] [ 2 ] = eye [ 2 ] + forward [ 2 ] * depth + side.z * sx + up.z * sy;

		}

		for ( int32_t c = 0; c < 4; c++ ) {

			line ( eye, corners [ c ], tint );
			line ( corners [ c ], corners [ ( c + 1 ) % 4 ], tint );

		}

		float notch [ 3 ] = { ( corners [ 0 ] [ 0 ] + corners [ 1 ] [ 0 ] ) * 0.5f + up.x * half_h * 0.4f, ( corners [ 0 ] [ 1 ] + corners [ 1 ] [ 1 ] ) * 0.5f + up.y * half_h * 0.4f, ( corners [ 0 ] [ 2 ] + corners [ 1 ] [ 2 ] ) * 0.5f + up.z * half_h * 0.4f };

		line ( corners [ 0 ], notch, tint );
		line ( notch, corners [ 1 ], tint );

		if ( picked )
			line ( eye, target, tint.fade ( 0.6f ) );

	}

	for ( int32_t i = 0; i < model_lights.count ( ); i++ ) {

		const scene_light& light = model_lights [ static_cast < size_t > ( i ) ];

		if ( !scene_shown ( light.links ) )
			continue;

		scene_matrix world;
		float position [ 3 ];
		float target [ 3 ];

		scene_world ( scene_ref { scene_kind::LIGHT, i }, world );
		matrix_point ( world, light.position, position );
		matrix_point ( world, light.target, target );

		float forward [ 3 ] = { target [ 0 ] - position [ 0 ], target [ 1 ] - position [ 1 ], target [ 2 ] - position [ 2 ] };
		float length = math::sqrt ( forward [ 0 ] * forward [ 0 ] + forward [ 1 ] * forward [ 1 ] + forward [ 2 ] * forward [ 2 ] );

		if ( length < 1e-4f )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			forward [ k ] /= length;

		math::vec3 helper = math::abs ( forward [ 2 ] ) > 0.95f ? math::vec3 ( 0.0f, 1.0f, 0.0f ) : math::vec3 ( 0.0f, 0.0f, 1.0f );
		math::vec3 side = math::normalize ( math::cross ( math::vec3 ( forward [ 0 ], forward [ 1 ], forward [ 2 ] ), helper ) );
		math::vec3 up = math::cross ( side, math::vec3 ( forward [ 0 ], forward [ 1 ], forward [ 2 ] ) );
		float half = light.size * 0.5f;
		bool picked = scene_picked ( scene_ref { scene_kind::LIGHT, i } );
		render::color tint = picked ? accent : render::color ( light.color [ 0 ], light.color [ 1 ], light.color [ 2 ], 1.0f );
		float corners [ 4 ] [ 3 ];

		for ( int32_t c = 0; c < 4; c++ ) {

			float sx = c == 0 || c == 3 ? -half : half;
			float sy = c < 2 ? half : -half;

			corners [ c ] [ 0 ] = position [ 0 ] + side.x * sx + up.x * sy;
			corners [ c ] [ 1 ] = position [ 1 ] + side.y * sx + up.y * sy;
			corners [ c ] [ 2 ] = position [ 2 ] + side.z * sx + up.z * sy;

		}

		for ( int32_t c = 0; c < 4; c++ )
			line ( corners [ c ], corners [ ( c + 1 ) % 4 ], tint );

		float reach [ 3 ] = { position [ 0 ] + forward [ 0 ] * base::max ( light.size, length * 0.25f ), position [ 1 ] + forward [ 1 ] * base::max ( light.size, length * 0.25f ), position [ 2 ] + forward [ 2 ] * base::max ( light.size, length * 0.25f ) };

		line ( position, reach, tint );

	}

	for ( int32_t i = 0; i < model_empties.count ( ); i++ ) {

		if ( !scene_shown ( model_empties [ static_cast < size_t > ( i ) ].links ) )
			continue;

		scene_matrix world;
		float origin [ 3 ] = { };
		bool picked = scene_picked ( scene_ref { scene_kind::EMPTY, i } );

		scene_world ( scene_ref { scene_kind::EMPTY, i }, world );
		matrix_point ( world, origin, origin );

		for ( int32_t a = 0; a < 3; a++ ) {

			float axis [ 3 ] = { a == 0 ? empty_gizmo_reach : 0.0f, a == 1 ? empty_gizmo_reach : 0.0f, a == 2 ? empty_gizmo_reach : 0.0f };
			float tip [ 3 ];
			float zero [ 3 ] = { };

			matrix_point ( world, axis, tip );
			matrix_point ( world, zero, zero );
			line ( zero, tip, picked ? accent : faint );

		}

	}

	model_lines_scene = model_scene_revision;

}

bool models::editor::scene_gizmo_center ( float* view ) {

	scene_links* links = scene_links_of ( model_scene_pick );
	float source [ 3 ] = { };

	if ( !links || links->hidden || !model_selection.empty ( ) || !scene_pivot_point ( source ) )
		return false;

	source_to_view ( source, view );

	return true;

}

bool models::editor::scene_gizmo_apply ( const float* offset, const float* rotate, float scale, base::writer& note ) {

	base::list < scene_ref > picks;
	base::list < scene_ref > moved;
	float pivot [ 3 ] = { };

	scene_picks ( picks );

	if ( picks.empty ( ) )
		return false;

	bool shared = model_gizmo_pivot == 3 || ( picks.count ( ) > 1 && model_gizmo_pivot != 4 );

	if ( shared )
		scene_pivot_point ( pivot );

	auto under_picked = [ & ] ( scene_ref ref ) {

		scene_links* links = scene_links_of ( ref );

		for ( int32_t depth = 0; links && !links->parent.empty ( ) && depth < scene_depth_limit; depth++ ) {

			scene_ref parent = scene_find ( links->parent.get ( ) );

			if ( scene_picked ( parent ) )
				return true;

			links = scene_links_of ( parent );

		}

		return false;

	};

	auto orbit = [ & ] ( float* point, const float* center ) {

		float relative [ 3 ];
		float turned [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			relative [ k ] = ( point [ k ] - center [ k ] ) * scale;

		turn_scene_point ( rotate, relative, turned );

		for ( int32_t k = 0; k < 3; k++ )
			point [ k ] = center [ k ] + turned [ k ];

	};

	for ( const scene_ref& ref : picks ) {

		scene_links* links = scene_links_of ( ref );

		if ( links->locked ) {

			note.add ( scene_name_of ( ref ) ).add ( L" is locked. " );

			continue;

		}

		if ( under_picked ( ref ) )
			continue;

		bool free = links->parent.empty ( );

		if ( ref.kind == scene_kind::OBJECT || ref.kind == scene_kind::EMPTY ) {

			float* position = ref.kind == scene_kind::OBJECT ? model_objects [ static_cast < size_t > ( ref.index ) ].position : model_empties [ static_cast < size_t > ( ref.index ) ].position;
			float* turn = ref.kind == scene_kind::OBJECT ? model_objects [ static_cast < size_t > ( ref.index ) ].turn : model_empties [ static_cast < size_t > ( ref.index ) ].turn;
			float* size = ref.kind == scene_kind::OBJECT ? &model_objects [ static_cast < size_t > ( ref.index ) ].scale : &model_empties [ static_cast < size_t > ( ref.index ) ].scale;

			if ( shared && free )
				orbit ( position, pivot );

			for ( int32_t k = 0; k < 3; k++ ) {

				position [ k ] += offset [ k ];
				turn [ k ] += rotate [ k ];

			}

			*size = base::max ( *size * scale, 0.001f );

		} else {

			float* place = ref.kind == scene_kind::LIGHT ? model_lights [ static_cast < size_t > ( ref.index ) ].position : model_cameras [ static_cast < size_t > ( ref.index ) ].eye;
			float* target = ref.kind == scene_kind::LIGHT ? model_lights [ static_cast < size_t > ( ref.index ) ].target : model_cameras [ static_cast < size_t > ( ref.index ) ].target;
			float own [ 3 ] = { place [ 0 ], place [ 1 ], place [ 2 ] };
			float keep = scale;

			scale = 1.0f;

			if ( shared && free ) {

				orbit ( place, pivot );
				orbit ( target, pivot );

			} else
				orbit ( target, own );

			scale = keep;

			for ( int32_t k = 0; k < 3; k++ ) {

				place [ k ] += offset [ k ];
				target [ k ] += offset [ k ];

			}

		}

		moved.push ( ref );

	}

	if ( moved.empty ( ) )
		return false;

	model_scene_revision++;
	model_overlay_pick = -2;

	if ( moved.count ( ) == 1 )
		note.add ( L"Moved " ).add ( scene_name_of ( moved [ 0 ] ) );
	else
		note.add ( L"Moved " ).number ( moved.count ( ) ).add ( L" items about " ).add ( model_gizmo_pivot == 4 ? L"each origin" : model_gizmo_pivot == 3 ? L"the cursor" : model_gizmo_pivot == 2 ? L"the origin" : model_gizmo_pivot == 1 ? L"their bounds" : L"their middle" );

	redraw ( 2 );

	return true;

}