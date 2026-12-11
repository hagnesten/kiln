#include "editor/tools/motion_paths/motion_paths.h"
#include "editor/views/viewport/viewport.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/hitbox/hitbox.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::ghost_frames ( float current, int32_t count, int32_t step, int32_t first, int32_t last, base::list < float >& out ) {

	out.clear ( );

	for ( int32_t k = 1; k <= count && step > 0; k++ )
		for ( int32_t side = -1; side <= 1; side += 2 ) {

			float frame = current + static_cast < float > ( side * k * step );

			if ( frame >= static_cast < float > ( first ) && frame <= static_cast < float > ( last ) )
				out.push ( frame );

		}

}

void models::box_corners ( const base::list < float >& positions, float* low, float* high ) {

	for ( int32_t k = 0; k < 3; k++ ) {

		low [ k ] = positions.empty ( ) ? -0.5f : 1e30f;
		high [ k ] = positions.empty ( ) ? 0.5f : -1e30f;

	}

	for ( int32_t i = 0; i + 2 < positions.count ( ); i += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], positions [ static_cast < size_t > ( i + k ) ] );
			high [ k ] = base::max ( high [ k ], positions [ static_cast < size_t > ( i + k ) ] );

		}

}

void models::editor::model_motion_cache ( ) {

	uint64_t key = 1469598103934665603ull;
	auto mix = [ & ] ( uint64_t value ) { key = ( key ^ value ) * 1099511628211ull; };

	mix ( static_cast < uint64_t > ( model_key_revision ) );
	mix ( static_cast < uint64_t > ( model_constraint_revision ) );
	mix ( static_cast < uint64_t > ( model_scene_start ) );
	mix ( static_cast < uint64_t > ( model_scene_end ) );
	mix ( static_cast < uint64_t > ( model_paths_every ) );
	mix ( static_cast < uint64_t > ( model_objects.count ( ) + model_lights.count ( ) * 256 + model_cameras.count ( ) * 65536 + model_empties.count ( ) * 16777216 ) );
	mix ( static_cast < uint64_t > ( model_channels.count ( ) ) );
	mix ( static_cast < uint64_t > ( model_strips.count ( ) ) );

	if ( key == model_path_key && model_path_samples > 0 )
		return;

	model_path_key = key;
	model_path_points.clear ( );
	model_path_items.clear ( );
	model_path_samples = 0;

	base::list < scene_ref > candidates;

	for ( int32_t i = 0; i < model_objects.count ( ); i++ )
		if ( !model_objects [ static_cast < size_t > ( i ) ].links.hidden )
			candidates.push ( scene_ref { scene_kind::OBJECT, i } );

	for ( int32_t i = 0; i < model_empties.count ( ); i++ )
		if ( !model_empties [ static_cast < size_t > ( i ) ].links.hidden )
			candidates.push ( scene_ref { scene_kind::EMPTY, i } );

	for ( int32_t i = 0; i < model_lights.count ( ); i++ )
		if ( !model_lights [ static_cast < size_t > ( i ) ].links.hidden )
			candidates.push ( scene_ref { scene_kind::LIGHT, i } );

	for ( int32_t i = 0; i < model_cameras.count ( ); i++ )
		if ( !model_cameras [ static_cast < size_t > ( i ) ].links.hidden )
			candidates.push ( scene_ref { scene_kind::CAMERA, i } );

	int32_t every = base::max ( model_paths_every, 1 );
	int32_t samples = base::min ( ( model_scene_end - model_scene_start ) / every + 1, motion_sample_limit );

	if ( candidates.empty ( ) || samples < 2 )
		return;

	float keep = model_scene_time;
	base::list < float > sampled;

	sampled.fill ( static_cast < size_t > ( candidates.count ( ) * samples * 3 ), 0.0f );

	for ( int32_t s = 0; s < samples; s++ ) {

		scene_evaluate ( static_cast < float > ( model_scene_start + s * every ) );

		for ( int32_t c = 0; c < candidates.count ( ); c++ ) {

			float source [ 3 ];

			scene_world_point ( candidates [ static_cast < size_t > ( c ) ], source );
			source_to_view ( source, sampled.data ( ) + ( c * samples + s ) * 3 );

		}

	}

	scene_evaluate ( keep );

	for ( int32_t c = 0; c < candidates.count ( ); c++ ) {

		const float* first = sampled.data ( ) + c * samples * 3;
		bool moves = false;

		for ( int32_t s = 1; s < samples && !moves; s++ )
			for ( int32_t k = 0; k < 3; k++ )
				moves = moves || math::abs ( first [ s * 3 + k ] - first [ k ] ) > 1e-4f;

		if ( !moves )
			continue;

		model_path_items.push ( candidates [ static_cast < size_t > ( c ) ] );

		for ( int32_t i = 0; i < samples * 3; i++ )
			model_path_points.push ( first [ i ] );

	}

	model_path_samples = samples;

}

void models::editor::build_motion_overlay ( ) {

	if ( !model_paths_on && model_ghost_count <= 0 )
		return;

	render::color soft = ink ( tone::INK_SOFT );
	render::color accent = ink ( tone::ACCENT );
	render::color faint = ink ( tone::INK_FAINT );
	int32_t every = base::max ( model_paths_every, 1 );

	if ( model_paths_on ) {

		model_motion_cache ( );

		for ( int32_t item = 0; item < model_path_items.count ( ); item++ ) {

			const float* points = model_path_points.data ( ) + item * model_path_samples * 3;
			const scene_ref& ref = model_path_items [ static_cast < size_t > ( item ) ];
			bool picked = ref.kind == model_scene_pick.kind && ref.index == model_scene_pick.index;
			base::text owner = base::text ( scene_name_of ( ref ) );

			for ( int32_t s = 1; s < model_path_samples; s++ )
				push_overlay_line ( model_lines, points + ( s - 1 ) * 3, points + s * 3, picked ? accent : soft );

			for ( int32_t s = 0; s < model_path_samples; s++ ) {

				float frame = static_cast < float > ( model_scene_start + s * every );
				bool keyed = false;

				for ( const scene_channel& channel : model_channels )
					if ( base::same_text ( channel.owner.get ( ), owner.get ( ) ) )
						for ( const assets::curve_key& key : channel.curve.keys )
							keyed = keyed || math::abs ( key.frame - frame ) < 0.5f * static_cast < float > ( every );

				float size = motion_tick_size * ( keyed ? 2.0f : 0.6f );
				const float* at = points + s * 3;
				float a [ 3 ] = { at [ 0 ] - size, at [ 1 ], at [ 2 ] };
				float b [ 3 ] = { at [ 0 ] + size, at [ 1 ], at [ 2 ] };
				float c [ 3 ] = { at [ 0 ], at [ 1 ] - size, at [ 2 ] };
				float d [ 3 ] = { at [ 0 ], at [ 1 ] + size, at [ 2 ] };

				push_overlay_line ( model_lines, a, b, keyed ? accent : faint );
				push_overlay_line ( model_lines, c, d, keyed ? accent : faint );

			}

		}

	}

	if ( model_ghost_count <= 0 )
		return;

	base::list < float > frames;
	float keep = model_scene_time;

	ghost_frames ( keep, base::min ( model_ghost_count, ghost_count_limit ), model_ghost_step, model_scene_start, model_scene_end, frames );

	for ( float frame : frames ) {

		render::color tint = frame < keep ? soft : accent;

		for ( int32_t s = 0; s < model_strokes.count ( ); s++ ) {

			const pencil_stroke& stroke = model_strokes [ static_cast < size_t > ( s ) ];

			if ( stroke.frame < 0 || !pencil_shown_at ( s, frame ) || pencil_shown_at ( s, keep ) )
				continue;

			for ( int32_t p = 3; p + 2 < stroke.points.count ( ); p += 3 ) {

				float a [ 3 ];
				float b [ 3 ];

				source_to_view ( stroke.points.data ( ) + p - 3, a );
				source_to_view ( stroke.points.data ( ) + p, b );
				push_overlay_line ( model_lines, a, b, tint );

			}

		}

	}

	if ( !scene_animated ( ) )
		return;

	base::list < float > ghosts;

	for ( float frame : frames ) {

		scene_evaluate ( frame );

		for ( int32_t i = 0; i < model_objects.count ( ); i++ ) {

			const scene_object& object = model_objects [ static_cast < size_t > ( i ) ];

			if ( object.links.hidden )
				continue;

			scene_matrix world;
			float low [ 3 ];
			float high [ 3 ];

			scene_world ( scene_ref { scene_kind::OBJECT, i }, world );
			box_corners ( object.positions, low, high );
			ghosts.push ( frame );

			for ( int32_t corner = 0; corner < 8; corner++ ) {

				float local [ 3 ] = { corner & 1 ? high [ 0 ] : low [ 0 ], corner & 2 ? high [ 1 ] : low [ 1 ], corner & 4 ? high [ 2 ] : low [ 2 ] };
				float source [ 3 ];
				float view [ 3 ];

				matrix_point ( world, local, source );
				source_to_view ( source, view );

				for ( int32_t k = 0; k < 3; k++ )
					ghosts.push ( view [ k ] );

			}

		}

	}

	scene_evaluate ( keep );

	const int32_t edges [ 12 ] [ 2 ] = { { 0, 1 }, { 2, 3 }, { 4, 5 }, { 6, 7 }, { 0, 2 }, { 1, 3 }, { 4, 6 }, { 5, 7 }, { 0, 4 }, { 1, 5 }, { 2, 6 }, { 3, 7 } };

	for ( int32_t g = 0; g + 25 <= ghosts.count ( ); g += 25 ) {

		render::color tint = ghosts [ static_cast < size_t > ( g ) ] < keep ? soft : accent;
		const float* corners = ghosts.data ( ) + g + 1;

		for ( const int32_t* edge : edges )
			push_overlay_line ( model_lines, corners + edge [ 0 ] * 3, corners + edge [ 1 ] * 3, tint );

	}

}

bool models::editor::model_motion_paths ( const wchar_t* op, double every, double count, double step, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";

	if ( base::same_text ( verb, L"on" ) || base::same_text ( verb, L"off" ) || base::same_text ( verb, L"toggle" ) )
		model_paths_on = base::same_text ( verb, L"toggle" ) ? !model_paths_on : base::same_text ( verb, L"on" );
	else if ( base::same_text ( verb, L"ghosts" ) ) {

		model_ghost_count = static_cast < int32_t > ( base::clamp ( count, 0.0, static_cast < double > ( ghost_count_limit ) ) );

		if ( step >= 1.0 )
			model_ghost_step = static_cast < int32_t > ( step );

	} else if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, on, off, toggle or ghosts." );

		return false;

	}

	if ( every >= 1.0 )
		model_paths_every = static_cast < int32_t > ( every );

	model_path_key = 0;
	model_overlay_pick = -2;

	if ( model_paths_on )
		model_motion_cache ( );

	note.add ( L"Motion paths " ).add ( model_paths_on ? L"on" : L"off" );

	if ( model_paths_on )
		note.add ( L": " ).number ( model_path_items.count ( ) ).add ( model_path_items.count ( ) == 1 ? L" moving item, " : L" moving items, " ).number ( model_path_samples ).add ( L" samples every " ).number ( model_paths_every ).add ( model_paths_every == 1 ? L" frame" : L" frames" );

	note.add ( L"; onion ghosts " );

	if ( model_ghost_count > 0 )
		note.number ( model_ghost_count ).add ( L" each way, " ).number ( model_ghost_step ).add ( L" frames apart, for objects and pencil frames" );
	else
		note.add ( L"off" );

	redraw ( 2 );

	return true;

}