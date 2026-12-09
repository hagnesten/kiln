#include "editor/tools/scene_cursor/scene_cursor.h"
#include "editor/tools/transform/transform.h"
#include "editor/tools/scene_anim/scene_anim.h"
#include "render/camera/camera.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::parse_cursor_values ( const wchar_t* text, float* out ) {

	int32_t read = 0;

	for ( const wchar_t* at = text ? text : L""; *at && read < 3; ) {

		wchar_t piece [ 48 ] = { };
		int32_t n = 0;
		double parsed = 0.0;

		while ( *at == L' ' || *at == L',' )
			at++;

		while ( *at && *at != L' ' && *at != L',' && n < 47 )
			piece [ n++ ] = *at++;

		if ( !n )
			break;

		if ( !base::parse_real ( piece, parsed ) )
			return false;

		out [ read++ ] = static_cast < float > ( parsed );

	}

	return read == 3;

}

bool models::editor::selection_source_center ( float* source ) {

	float view [ 3 ];

	if ( model_selection_center ( view ) ) {

		source [ 0 ] = view [ 0 ];
		source [ 1 ] = -view [ 2 ];
		source [ 2 ] = view [ 1 ];

		return true;

	}

	if ( model_scene_pick.kind == scene_kind::NONE || model_scene_pick.index < 0 )
		return false;

	scene_world_point ( model_scene_pick, source );

	return true;

}

bool models::editor::cursor_from_screen ( math::vec2 at, math::rect view, float* source ) {

	if ( view.w < 1.0f || view.h < 1.0f )
		return false;

	float eye [ 3 ] = { };
	float matrix [ 16 ] = { };
	int32_t best = -1;
	float best_distance = cursor_pick_pixels;

	render::orbit_matrix ( model_camera, view.w / view.h, 1.0f, 100000.0f, matrix, eye );

	for ( int32_t v = 0; model_open && v < model_mesh.vertices.count ( ); v++ ) {

		const assets::model_vertex& vertex = model_mesh.vertices [ static_cast < size_t > ( v ) ];
		math::vec2 screen;

		if ( !stage::project_point ( model_frame, view, vertex.position, screen ) )
			continue;

		float facing = ( eye [ 0 ] - vertex.position [ 0 ] ) * vertex.normal [ 0 ] + ( eye [ 1 ] - vertex.position [ 1 ] ) * vertex.normal [ 1 ] + ( eye [ 2 ] - vertex.position [ 2 ] ) * vertex.normal [ 2 ];
		float d = math::sqrt ( ( screen.x - at.x ) * ( screen.x - at.x ) + ( screen.y - at.y ) * ( screen.y - at.y ) );

		if ( facing > 0.0f && d < best_distance ) {

			best_distance = d;
			best = v;

		}

	}

	if ( best >= 0 ) {

		const float* p = model_mesh.vertices [ static_cast < size_t > ( best ) ].position;

		source [ 0 ] = p [ 0 ];
		source [ 1 ] = -p [ 2 ];
		source [ 2 ] = p [ 1 ];

		return true;

	}

	float forward [ 3 ] = { model_camera.center [ 0 ] - eye [ 0 ], model_camera.center [ 1 ] - eye [ 1 ], model_camera.center [ 2 ] - eye [ 2 ] };
	float length = math::sqrt ( forward [ 0 ] * forward [ 0 ] + forward [ 1 ] * forward [ 1 ] + forward [ 2 ] * forward [ 2 ] );

	if ( length < 1e-9f )
		return false;

	for ( float& value : forward )
		value /= length;

	float right [ 3 ] = { forward [ 2 ], 0.0f, -forward [ 0 ] };
	float right_length = math::sqrt ( right [ 0 ] * right [ 0 ] + right [ 2 ] * right [ 2 ] );

	if ( right_length < 1e-9f )
		return false;

	right [ 0 ] /= right_length;
	right [ 2 ] /= right_length;

	float up [ 3 ] = { forward [ 1 ] * right [ 2 ] - forward [ 2 ] * right [ 1 ], forward [ 2 ] * right [ 0 ] - forward [ 0 ] * right [ 2 ], forward [ 0 ] * right [ 1 ] - forward [ 1 ] * right [ 0 ] };
	float half_sine = 0.0f;
	float half_cosine = 1.0f;

	math::sin_cos ( model_camera.field * 0.5f, half_sine, half_cosine );

	float tangent = half_cosine > 0.0f ? half_sine / half_cosine : 1.0f;
	float across = ( ( at.x - view.x ) / view.w * 2.0f - 1.0f ) * tangent * view.w / view.h;
	float rise = ( 1.0f - ( at.y - view.y ) / view.h * 2.0f ) * tangent;
	float chosen [ 3 ] = { };
	float chosen_error = 1e30f;

	for ( int32_t option = 0; option < 4; option++ ) {

		float side = option & 1 ? -1.0f : 1.0f;
		float lift = option & 2 ? -1.0f : 1.0f;
		float ray [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			ray [ k ] = forward [ k ] + right [ k ] * across * side + up [ k ] * rise * lift;

		if ( math::abs ( ray [ 1 ] ) < 1e-6f )
			continue;

		float t = -eye [ 1 ] / ray [ 1 ];

		if ( t <= 0.0f )
			continue;

		float hit [ 3 ] = { eye [ 0 ] + ray [ 0 ] * t, 0.0f, eye [ 2 ] + ray [ 2 ] * t };
		math::vec2 back;

		if ( !stage::project_point ( model_frame, view, hit, back ) )
			continue;

		float error = math::abs ( back.x - at.x ) + math::abs ( back.y - at.y );

		if ( error < chosen_error ) {

			chosen_error = error;

			for ( int32_t k = 0; k < 3; k++ )
				chosen [ k ] = hit [ k ];

		}

	}

	if ( chosen_error > 4.0f )
		return false;

	source [ 0 ] = chosen [ 0 ];
	source [ 1 ] = -chosen [ 2 ];
	source [ 2 ] = 0.0f;

	return true;

}

bool models::editor::model_cursor ( const wchar_t* op, const wchar_t* values, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"get";
	float* cursor = model_cursor_point;

	auto report = [ & ] ( const wchar_t* lead ) {

		note.add ( lead ).fixed ( cursor [ 0 ], 3 ).add ( L" " ).fixed ( cursor [ 1 ], 3 ).add ( L" " ).fixed ( cursor [ 2 ], 3 );

	};

	if ( base::same_text ( verb, L"get" ) ) {

		report ( L"The 3D cursor is at " );

		return true;

	}

	if ( base::same_text ( verb, L"set" ) ) {

		float wanted [ 3 ];

		if ( !parse_cursor_values ( values, wanted ) ) {

			note.add ( L"Give three numbers: x y z." );

			return false;

		}

		for ( int32_t k = 0; k < 3; k++ )
			cursor [ k ] = wanted [ k ];

		redraw ( 2 );
		report ( L"Moved the 3D cursor to " );

		return true;

	}

	if ( base::same_text ( verb, L"origin" ) ) {

		cursor [ 0 ] = cursor [ 1 ] = cursor [ 2 ] = 0.0f;
		redraw ( 2 );
		report ( L"Moved the 3D cursor to " );

		return true;

	}

	if ( base::same_text ( verb, L"selection" ) ) {

		float center [ 3 ];

		if ( !selection_source_center ( center ) ) {

			note.add ( L"Select vertices or pick a scene item first." );

			return false;

		}

		for ( int32_t k = 0; k < 3; k++ )
			cursor [ k ] = center [ k ];

		redraw ( 2 );
		report ( L"Moved the 3D cursor to the selection at " );

		return true;

	}

	if ( base::same_text ( verb, L"show" ) || base::same_text ( verb, L"hide" ) ) {

		model_cursor_shown = base::same_text ( verb, L"show" );
		redraw ( 2 );
		note.add ( model_cursor_shown ? L"The 3D cursor shows in the viewport." : L"The 3D cursor is hidden; it still works as a pivot." );

		return true;

	}

	if ( !base::same_text ( verb, L"bring" ) ) {

		note.add ( L"Cursor ops: get, set, origin, selection, bring, show, hide." );

		return false;

	}

	float center [ 3 ];

	if ( !selection_source_center ( center ) ) {

		note.add ( L"Select vertices or pick a scene item first." );

		return false;

	}

	float delta [ 3 ] = { cursor [ 0 ] - center [ 0 ], cursor [ 1 ] - center [ 1 ], cursor [ 2 ] - center [ 2 ] };

	if ( !model_selection.empty ( ) ) {

		if ( !model_refresh_spans ( ) ) {

			note.add ( L"Select vertices first." );

			return false;

		}

		transform_settings settings;
		doc_history::doc_step step;
		transform_totals totals;

		for ( int32_t k = 0; k < 3; k++ )
			settings.offset [ k ] = delta [ k ];

		if ( !transform_vertices_doc ( model, model_spans, model_selection, settings, &step, totals ) ) {

			note.add ( L"Nothing moved." );

			return false;

		}

		step.label = base::text ( L"Selection to cursor" );
		model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
		model_rebuild ( );
		redraw ( 2 );
		note.add ( L"Moved " ).number ( totals.moved ).add ( L" vertices to the 3D cursor" );

		return true;

	}

	float no_turn [ 3 ] = { };

	return scene_gizmo_apply ( delta, no_turn, 1.0f, note );

}