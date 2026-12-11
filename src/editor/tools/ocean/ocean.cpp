#include "editor/tools/ocean/ocean.h"
#include "editor/tools/generators/generators.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

void models::ocean_settings_of ( const scene_generator& generator, float seconds, assets::ocean_settings& out ) {

	const float* v = generator.values;

	out = assets::ocean_settings ( );
	out.size = base::max ( v [ 0 ], 1.0f );
	out.grid = assets::ocean_grid_size ( v [ 1 ] );
	out.wind = v [ 2 ];
	out.choppiness = v [ 3 ];
	out.height = v [ 4 ];
	out.seed = static_cast < uint32_t > ( base::max ( v [ 5 ], 0.0f ) );
	out.seconds = seconds;

}

float models::ocean_height_at ( const assets::ocean_settings& settings, float x, float y ) {

	base::list < float > heights;
	base::list < float > shift_x;
	base::list < float > shift_y;

	if ( !assets::ocean_field ( settings, heights, shift_x, shift_y ) )
		return 0.0f;

	int32_t n = settings.grid;
	float fx = ( x / settings.size + 0.5f ) * static_cast < float > ( n );
	float fy = ( y / settings.size + 0.5f ) * static_cast < float > ( n );
	float wrap_x = fx - math::floor ( fx / static_cast < float > ( n ) ) * static_cast < float > ( n );
	float wrap_y = fy - math::floor ( fy / static_cast < float > ( n ) ) * static_cast < float > ( n );
	int32_t i = static_cast < int32_t > ( wrap_x ) % n;
	int32_t j = static_cast < int32_t > ( wrap_y ) % n;
	float tx = wrap_x - math::floor ( wrap_x );
	float ty = wrap_y - math::floor ( wrap_y );
	auto at = [ & ] ( int32_t a, int32_t b ) { return heights [ static_cast < size_t > ( ( b % n ) * n + ( a % n ) ) ]; };
	float low = at ( i, j ) + ( at ( i + 1, j ) - at ( i, j ) ) * tx;
	float high = at ( i, j + 1 ) + ( at ( i + 1, j + 1 ) - at ( i, j + 1 ) ) * tx;

	return low + ( high - low ) * ty;

}

bool models::editor::model_ocean ( const wchar_t* op, const wchar_t* name, const double* settings, double x, double y, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	const wchar_t* fields [ 6 ] = { L"size", L"grid", L"wind", L"choppiness", L"height", L"seed" };

	if ( base::same_text ( verb, L"add" ) ) {

		base::writer made;

		if ( !model_generate ( L"add", name, L"ocean", nullptr, nullptr, nullptr, made ) ) {

			note.add ( made.text ( ) );

			return false;

		}

		if ( !name || !*name ) {

			for ( int32_t k = model_objects.count ( ) - 1; k >= 0; k-- )
				if ( model_objects [ static_cast < size_t > ( k ) ].generator.kind == generator_kind::OCEAN ) {

					name = model_objects [ static_cast < size_t > ( k ) ].name.get ( );

					break;

				}

		}

		verb = L"set";

	}

	scene_ref ref = name && *name ? scene_find ( name ) : scene_ref ( );

	if ( !name || !*name )
		for ( int32_t k = 0; k < model_objects.count ( ) && ref.kind == scene_kind::NONE; k++ )
			if ( model_objects [ static_cast < size_t > ( k ) ].generator.kind == generator_kind::OCEAN )
				ref = scene_ref { scene_kind::OBJECT, k };

	if ( ref.kind != scene_kind::OBJECT || model_objects [ static_cast < size_t > ( ref.index ) ].generator.kind != generator_kind::OCEAN ) {

		note.add ( L"No ocean to work on; add one first (op add)." );

		return false;

	}

	scene_object& sea = model_objects [ static_cast < size_t > ( ref.index ) ];

	if ( base::same_text ( verb, L"set" ) ) {

		for ( int32_t k = 0; k < 6; k++ )
			if ( settings && settings [ k ] > -1e29 )
				sea.generator.values [ k ] = static_cast < float > ( settings [ k ] );

		model_object_caches.clear ( );
		model_scene_revision++;
		redraw ( 2 );

	} else if ( !base::same_text ( verb, L"state" ) && !base::same_text ( verb, L"height" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, add, set or height." );

		return false;

	}

	assets::ocean_settings current;

	ocean_settings_of ( sea.generator, model_scene_time / base::max ( model_scene_fps, 1.0f ), current );

	if ( base::same_text ( verb, L"height" ) ) {

		note.add ( L"Water height at " ).fixed ( x, 2 ).add ( L" " ).fixed ( y, 2 ).add ( L" on frame " ).fixed ( model_scene_time, 0 ).add ( L": " ).fixed ( ocean_height_at ( current, static_cast < float > ( x ), static_cast < float > ( y ) ), 3 ).add ( L" units above the ocean's center" );

		return true;

	}

	note.add ( L"Ocean " ).add ( sea.name.get ( ) ).add ( L":" );

	for ( int32_t k = 0; k < 6; k++ )
		note.add ( L" " ).add ( fields [ k ] ).add ( L" " ).fixed ( sea.generator.values [ k ], k == 1 || k == 5 ? 0 : 2 );

	note.add ( L"; " ).number ( current.grid ).add ( L" x " ).number ( current.grid ).add ( L" cells, moving with the scene time" );

	return true;

}