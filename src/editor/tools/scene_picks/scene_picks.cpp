#include "editor/tools/scene_picks/scene_picks.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::same_scene_ref ( scene_ref a, scene_ref b ) {

	return a.kind == b.kind && a.index == b.index;

}

bool models::editor::scene_picked ( scene_ref ref ) {

	if ( ref.kind == scene_kind::NONE )
		return false;

	if ( same_scene_ref ( model_scene_pick, ref ) )
		return true;

	for ( const scene_ref& other : model_scene_more )
		if ( same_scene_ref ( other, ref ) )
			return true;

	return false;

}

void models::editor::scene_pick_clear ( ) {

	model_scene_pick = scene_ref ( );
	model_scene_more.clear ( );
	model_overlay_pick = -2;
	redraw ( 2 );

}

void models::editor::scene_pick_set ( scene_ref ref, bool add ) {

	if ( !scene_links_of ( ref ) ) {

		if ( !add )
			scene_pick_clear ( );

		return;

	}

	outline_pick = -1;
	model_overlay_pick = -2;
	redraw ( 2 );

	if ( !add || !scene_links_of ( model_scene_pick ) ) {

		model_scene_pick = ref;
		model_scene_more.clear ( );

		return;

	}

	if ( same_scene_ref ( model_scene_pick, ref ) ) {

		if ( model_scene_more.empty ( ) )
			model_scene_pick = scene_ref ( );
		else {

			model_scene_pick = model_scene_more [ static_cast < size_t > ( model_scene_more.count ( ) - 1 ) ];
			model_scene_more.pop ( );

		}

		return;

	}

	for ( int32_t k = 0; k < model_scene_more.count ( ); k++ )
		if ( same_scene_ref ( model_scene_more [ static_cast < size_t > ( k ) ], ref ) ) {

			model_scene_more [ static_cast < size_t > ( k ) ] = model_scene_pick;
			model_scene_pick = ref;

			return;

		}

	model_scene_more.push ( model_scene_pick );
	model_scene_pick = ref;

}

void models::editor::scene_picks ( base::list < scene_ref >& out ) {

	out.clear ( );

	if ( scene_links_of ( model_scene_pick ) )
		out.push ( model_scene_pick );

	for ( const scene_ref& other : model_scene_more ) {

		bool repeated = !scene_links_of ( other );

		for ( const scene_ref& kept : out )
			repeated = repeated || same_scene_ref ( kept, other );

		if ( !repeated )
			out.push ( other );

	}

}

float models::editor::scene_objects_ray ( const float* origin, const float* direction, int32_t& object ) {

	float best = 1e30f;

	object = -1;

	for ( int32_t o = 0; o < model_objects.count ( ); o++ ) {

		const scene_object& item = model_objects [ static_cast < size_t > ( o ) ];

		if ( !scene_shown ( item.links ) )
			continue;

		const assets::mod_mesh& mesh = scene_mesh ( o );
		scene_matrix world;
		base::list < float > placed;
		int32_t count = mesh.positions.count ( ) / 3;

		scene_world ( scene_ref { scene_kind::OBJECT, o }, world );

		for ( int32_t v = 0; v < count; v++ ) {

			float point [ 3 ];

			matrix_point ( world, mesh.positions.data ( ) + static_cast < size_t > ( v ) * 3, point );
			placed.push ( point [ 0 ] );
			placed.push ( point [ 2 ] );
			placed.push ( -point [ 1 ] );

		}

		for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

			uint32_t a = mesh.triangles [ static_cast < size_t > ( t ) ];
			uint32_t b = mesh.triangles [ static_cast < size_t > ( t + 1 ) ];
			uint32_t c = mesh.triangles [ static_cast < size_t > ( t + 2 ) ];

			if ( a >= static_cast < uint32_t > ( count ) || b >= static_cast < uint32_t > ( count ) || c >= static_cast < uint32_t > ( count ) )
				continue;

			float hit = math::ray_triangle ( origin, direction, placed.data ( ) + a * 3, placed.data ( ) + b * 3, placed.data ( ) + c * 3 );

			if ( hit > 0.0f && hit < best ) {

				best = hit;
				object = o;

			}

		}

	}

	return object >= 0 ? best : -1.0f;

}

bool models::editor::scene_hit ( math::vec2 at, math::rect view, scene_ref& out ) {

	float origin [ 3 ];
	float direction [ 3 ];

	out = scene_ref ( );

	if ( !screen_ray ( at, view, origin, direction ) )
		return false;

	float best = 1e30f;
	int32_t object = -1;
	float object_hit = scene_objects_ray ( origin, direction, object );

	if ( object >= 0 ) {

		best = object_hit;
		out = scene_ref { scene_kind::OBJECT, object };

	}

	for ( int32_t part = 0; model_open && model_editing_object.empty ( ) && part < model_mesh.parts.count ( ); part++ ) {

		const assets::model_part& piece = model_mesh.parts [ static_cast < size_t > ( part ) ];

		if ( !( piece.lod_mask & 1u ) )
			continue;

		for ( uint32_t i = piece.first_index; i + 2 < piece.first_index + piece.index_count && i + 2 < static_cast < uint32_t > ( model_mesh.indices.count ( ) ); i += 3 ) {

			uint32_t a = model_mesh.indices [ i ];
			uint32_t b = model_mesh.indices [ i + 1 ];
			uint32_t c = model_mesh.indices [ i + 2 ];

			if ( a >= static_cast < uint32_t > ( model_mesh.vertices.count ( ) ) || b >= static_cast < uint32_t > ( model_mesh.vertices.count ( ) ) || c >= static_cast < uint32_t > ( model_mesh.vertices.count ( ) ) )
				continue;

			float hit = math::ray_triangle ( origin, direction, model_mesh.vertices [ a ].position, model_mesh.vertices [ b ].position, model_mesh.vertices [ c ].position );

			if ( hit > 0.0f && hit < best ) {

				best = hit;
				out = scene_ref ( );

			}

		}

	}

	float reach = direction [ 0 ] * direction [ 0 ] + direction [ 1 ] * direction [ 1 ] + direction [ 2 ] * direction [ 2 ];

	for ( int32_t kind = 2; kind <= 4 && reach > 1e-12f; kind++ ) {

		int32_t total = kind == 2 ? model_cameras.count ( ) : kind == 3 ? model_lights.count ( ) : model_empties.count ( );

		for ( int32_t i = 0; i < total; i++ ) {

			scene_ref ref { static_cast < scene_kind > ( kind ), i };
			scene_links* links = scene_links_of ( ref );

			if ( !links || !scene_shown ( *links ) )
				continue;

			float source [ 3 ];

			scene_world_point ( ref, source );

			float point [ 3 ] = { source [ 0 ], source [ 2 ], -source [ 1 ] };
			math::vec2 screen;

			if ( !stage::project_point ( model_frame, view, point, screen ) )
				continue;

			float apart = math::sqrt ( ( screen.x - at.x ) * ( screen.x - at.x ) + ( screen.y - at.y ) * ( screen.y - at.y ) );
			float depth = ( ( point [ 0 ] - origin [ 0 ] ) * direction [ 0 ] + ( point [ 1 ] - origin [ 1 ] ) * direction [ 1 ] + ( point [ 2 ] - origin [ 2 ] ) * direction [ 2 ] ) / reach;

			if ( apart <= scene_pick_pixels && depth > 0.0f && depth < best ) {

				best = depth;
				out = ref;

			}

		}

	}

	return out.kind != scene_kind::NONE;

}

bool models::editor::scene_pivot_point ( float* source ) {

	base::list < scene_ref > picks;

	scene_picks ( picks );

	if ( picks.empty ( ) )
		return false;

	if ( model_gizmo_pivot == 3 ) {

		for ( int32_t k = 0; k < 3; k++ )
			source [ k ] = model_cursor_point [ k ];

		return true;

	}

	if ( model_gizmo_pivot == 2 && picks.count ( ) > 1 ) {

		source [ 0 ] = source [ 1 ] = source [ 2 ] = 0.0f;

		return true;

	}

	if ( model_gizmo_pivot == 4 || picks.count ( ) == 1 ) {

		scene_world_point ( picks [ 0 ], source );

		return true;

	}

	float sum [ 3 ] = { };
	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( const scene_ref& ref : picks ) {

		float point [ 3 ];

		scene_world_point ( ref, point );

		for ( int32_t k = 0; k < 3; k++ ) {

			sum [ k ] += point [ k ];
			low [ k ] = base::min ( low [ k ], point [ k ] );
			high [ k ] = base::max ( high [ k ], point [ k ] );

		}

	}

	for ( int32_t k = 0; k < 3; k++ )
		source [ k ] = model_gizmo_pivot == 1 ? ( low [ k ] + high [ k ] ) * 0.5f : sum [ k ] / static_cast < float > ( picks.count ( ) );

	return true;

}

bool models::editor::viewport_click ( math::vec2 at, math::rect view, bool add, base::writer& note ) {

	if ( !model_editing_object.empty ( ) )
		return element_click ( at, view, add, note );

	scene_ref hit;

	if ( scene_hit ( at, view, hit ) ) {

		scene_pick_set ( hit, add );

		base::list < scene_ref > picks;

		scene_picks ( picks );

		if ( scene_picked ( hit ) )
			note.add ( L"Picked " ).add ( scene_name_of ( hit ) );
		else
			note.add ( L"Let go of " ).add ( scene_name_of ( hit ) );

		if ( picks.count ( ) > 1 )
			note.add ( L"; " ).number ( picks.count ( ) ).add ( L" items picked" );

		return true;

	}

	if ( add || !scene_links_of ( model_scene_pick ) )
		return false;

	scene_pick_clear ( );
	note.add ( L"Nothing picked" );

	return true;

}

bool models::editor::model_scene_pick_op ( const wchar_t* op, const wchar_t* names, const wchar_t* at, bool add, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	base::list < scene_ref > picks;

	auto report = [ & ] ( ) {

		scene_picks ( picks );

		if ( picks.empty ( ) ) {

			note.add ( L"Nothing in the scene is picked." );

			return;

		}

		note.number ( picks.count ( ) ).add ( picks.count ( ) == 1 ? L" item picked: " : L" items picked: " );

		for ( int32_t k = 0; k < picks.count ( ); k++ )
			note.add ( k ? L", " : L"" ).add ( scene_name_of ( picks [ static_cast < size_t > ( k ) ] ) );

		note.add ( L" (" ).add ( scene_name_of ( picks [ 0 ] ) ).add ( L" is the active one)" );

	};

	if ( base::same_text ( verb, L"list" ) ) {

		report ( );

		return true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		scene_pick_clear ( );
		report ( );

		return true;

	}

	if ( base::same_text ( verb, L"click" ) ) {

		float spot [ 2 ] = { 0.5f, 0.5f };
		int32_t read = 0;

		for ( const wchar_t* cursor = at ? at : L""; *cursor && read < 2; ) {

			wchar_t piece [ 32 ] = { };
			int32_t n = 0;
			double value = 0.0;

			while ( *cursor == L' ' || *cursor == L',' )
				cursor++;

			while ( *cursor && *cursor != L' ' && *cursor != L',' && n < 31 )
				piece [ n++ ] = *cursor++;

			if ( !n || !base::parse_real ( piece, value ) )
				break;

			spot [ read++ ] = static_cast < float > ( value );

		}

		if ( read != 2 || spot [ 0 ] < 0.0f || spot [ 0 ] > 1.0f || spot [ 1 ] < 0.0f || spot [ 1 ] > 1.0f ) {

			note.add ( L"Give at as two fractions of the viewport from 0 to 1: across and down, such as 0.5 0.5 for the middle." );

			return false;

		}

		math::rect view = model_view_last.w >= 1.0f && model_view_last.h >= 1.0f ? model_view_last : math::rect ( 0.0f, 0.0f, scene_view_default_w, scene_view_default_h );

		stage::prepare_frame ( model_camera, view, 1.0f, model_frame );

		if ( !viewport_click ( math::vec2 ( view.x + view.w * spot [ 0 ], view.y + view.h * spot [ 1 ] ), view, add, note ) )
			note.add ( L"Nothing there to pick." );

		if ( model_editing_object.empty ( ) ) {

			note.add ( L" " );
			report ( );

		}

		return true;

	}

	bool setting = base::same_text ( verb, L"set" );
	bool adding = base::same_text ( verb, L"add" );
	bool removing = base::same_text ( verb, L"remove" );

	if ( !setting && !adding && !removing ) {

		note.add ( L"Scene pick ops: list, set, add, remove, clear, click." );

		return false;

	}

	base::list < scene_ref > named;

	for ( const wchar_t* cursor = names ? names : L""; *cursor; ) {

		wchar_t piece [ 128 ] = { };
		int32_t n = 0;

		while ( *cursor == L',' || *cursor == L' ' )
			cursor++;

		while ( *cursor && *cursor != L',' && n < 127 )
			piece [ n++ ] = *cursor++;

		while ( n > 0 && piece [ n - 1 ] == L' ' )
			piece [ --n ] = 0;

		if ( !n )
			continue;

		scene_ref ref = scene_find ( piece );

		if ( ref.kind == scene_kind::NONE ) {

			note.add ( L"No scene item named " ).add ( piece ).add ( L"." );

			return false;

		}

		named.push ( ref );

	}

	if ( named.empty ( ) ) {

		note.add ( L"Give names, separated by commas." );

		return false;

	}

	if ( setting )
		scene_pick_clear ( );

	for ( const scene_ref& ref : named ) {

		if ( removing ) {

			if ( scene_picked ( ref ) && !same_scene_ref ( model_scene_pick, ref ) )
				scene_pick_set ( ref, true );

			if ( scene_picked ( ref ) )
				scene_pick_set ( ref, true );

			continue;

		}

		if ( scene_picked ( ref ) && !same_scene_ref ( model_scene_pick, ref ) )
			scene_pick_set ( ref, true );
		else if ( !scene_picked ( ref ) )
			scene_pick_set ( ref, true );

	}

	report ( );

	return true;

}