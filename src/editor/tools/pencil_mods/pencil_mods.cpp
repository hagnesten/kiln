#include "editor/tools/pencil_mods/pencil_mods.h"
#include "editor/tools/hitbox/hitbox.h"
#include "editor/tools/scene_anim_ops/scene_anim_ops.h"
#include "render/camera/camera.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::editor::pencil_lines ( float frame, base::list < assets::pencil_line >& out ) {

	out.clear ( );

	for ( int32_t s = 0; s < model_strokes.count ( ); s++ ) {

		const pencil_stroke& stroke = model_strokes [ static_cast < size_t > ( s ) ];

		if ( !pencil_shown_at ( s, frame ) || stroke.points.count ( ) < 6 )
			continue;

		assets::pencil_line& line = out.emplace ( );

		line.layer = stroke.layer;
		line.points = stroke.points;
		line.thickness = stroke.thickness;
		line.filled = stroke.filled;
		line.fill_style = stroke.fill_style;
		line.fill_angle = stroke.fill_angle;
		line.fill_picture = stroke.fill_picture;

		for ( int32_t k = 0; k < 3; k++ )
			line.fill_second [ k ] = stroke.fill_second [ k ];

		for ( int32_t k = 0; k < 3; k++ )
			line.color [ k ] = stroke.color [ k ];

	}

	for ( const assets::pencil_mod& mod : model_pencil_mods )
		assets::apply_pencil_mod ( mod, frame, out );

	float matrix [ 16 ];
	float eye_view [ 3 ];
	float eye [ 3 ];

	render::orbit_matrix ( model_camera, 1.0f, 1.0f, 100000.0f, matrix, eye_view );
	view_to_source ( eye_view, eye );

	for ( assets::pencil_line& line : out ) {

		if ( line.push <= 0.0f )
			continue;

		for ( int32_t p = 0; p + 2 < line.points.count ( ); p += 3 ) {

			float* point = line.points.data ( ) + p;
			float away [ 3 ] = { point [ 0 ] - eye [ 0 ], point [ 1 ] - eye [ 1 ], point [ 2 ] - eye [ 2 ] };
			float length = math::sqrt ( away [ 0 ] * away [ 0 ] + away [ 1 ] * away [ 1 ] + away [ 2 ] * away [ 2 ] );

			if ( length < 1e-6f )
				continue;

			for ( int32_t k = 0; k < 3; k++ )
				point [ k ] += away [ k ] / length * line.push;

		}

	}

}

bool models::editor::model_pencil_modifier ( const wchar_t* op, const wchar_t* kind, const wchar_t* layer, const wchar_t* values, int32_t index, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";

	auto describe = [ & ] ( int32_t i ) {

		const assets::pencil_mod& mod = model_pencil_mods [ static_cast < size_t > ( i ) ];
		const assets::pencil_mod_info& info = assets::pencil_mod_infos [ static_cast < int32_t > ( mod.kind ) ];

		note.number ( i ).add ( L" " ).add ( info.name ).add ( info.effect ? L" effect" : L"" ).add ( L" on " ).add ( mod.layer.empty ( ) ? L"every layer" : mod.layer.get ( ) ).add ( mod.enabled ? L":" : L" (off):" );

		for ( int32_t v = 0; v < assets::pencil_mod_values; v++ )
			if ( info.values [ v ] [ 0 ] )
				note.add ( L" " ).add ( info.values [ v ] ).add ( L" " ).fixed ( mod.values [ v ], 2 );

	};

	auto changed = [ & ] ( ) {

		model_scene_revision++;
		redraw ( 2 );

	};

	if ( base::same_text ( verb, L"list" ) || base::same_text ( verb, L"kinds" ) ) {

		if ( base::same_text ( verb, L"kinds" ) || model_pencil_mods.empty ( ) ) {

			note.add ( model_pencil_mods.empty ( ) && !base::same_text ( verb, L"kinds" ) ? L"No pencil modifiers yet. Kinds:" : L"Pencil modifier kinds:" );

			for ( int32_t k = 0; k < assets::pencil_mod_count; k++ )
				note.add ( L"\n" ).add ( assets::pencil_mod_infos [ k ].name ).add ( assets::pencil_mod_infos [ k ].effect ? L" (effect): " : L": " ).add ( assets::pencil_mod_infos [ k ].about );

			return true;

		}

		note.add ( L"Pencil modifiers, applied top to bottom:" );

		for ( int32_t i = 0; i < model_pencil_mods.count ( ); i++ ) {

			note.add ( L"\n" );
			describe ( i );

		}

		return true;

	}

	if ( base::same_text ( verb, L"add" ) ) {

		int32_t found = assets::pencil_mod_find ( kind );

		if ( found < 0 ) {

			note.add ( L"Name a kind: smooth, subdivide, simplify, noise, thickness, tint, offset, array, mirror, build, shadow, glow or outline." );

			return false;

		}

		if ( model_pencil_mods.count ( ) >= assets::pencil_mod_limit ) {

			note.add ( L"The pencil holds at most " ).number ( assets::pencil_mod_limit ).add ( L" modifiers." );

			return false;

		}

		assets::pencil_mod& mod = model_pencil_mods.emplace ( );

		mod.kind = static_cast < assets::pencil_mod_kind > ( found );
		mod.layer = base::text ( layer ? layer : L"" );

		for ( int32_t v = 0; v < assets::pencil_mod_values; v++ )
			mod.values [ v ] = assets::pencil_mod_infos [ found ].defaults [ v ];

		if ( values && *values )
			scene_read_numbers ( values, mod.values, assets::pencil_mod_values );

		model_pencil_mod_pick = model_pencil_mods.count ( ) - 1;
		changed ( );
		note.add ( L"Added " );
		describe ( model_pencil_mod_pick );

		return true;

	}

	int32_t at = index >= 0 ? index : model_pencil_mod_pick;

	if ( at < 0 || at >= model_pencil_mods.count ( ) ) {

		note.add ( L"Give the modifier's number from list." );

		return false;

	}

	assets::pencil_mod& mod = model_pencil_mods [ static_cast < size_t > ( at ) ];

	if ( base::same_text ( verb, L"set" ) ) {

		if ( values && *values && scene_read_numbers ( values, mod.values, assets::pencil_mod_values ) < 1 ) {

			note.add ( L"Give values as numbers separated by spaces." );

			return false;

		}

		if ( layer )
			mod.layer = base::text ( layer );

		model_pencil_mod_pick = at;
		changed ( );
		note.add ( L"Set " );
		describe ( at );

		return true;

	}

	if ( base::same_text ( verb, L"on" ) || base::same_text ( verb, L"off" ) || base::same_text ( verb, L"toggle" ) ) {

		mod.enabled = base::same_text ( verb, L"toggle" ) ? !mod.enabled : base::same_text ( verb, L"on" );
		changed ( );
		describe ( at );

		return true;

	}

	if ( base::same_text ( verb, L"up" ) || base::same_text ( verb, L"down" ) ) {

		int32_t other = base::same_text ( verb, L"up" ) ? at - 1 : at + 1;

		if ( other < 0 || other >= model_pencil_mods.count ( ) ) {

			note.add ( L"That modifier is already at the end." );

			return false;

		}

		assets::pencil_mod keep = model_pencil_mods [ static_cast < size_t > ( other ) ];

		model_pencil_mods [ static_cast < size_t > ( other ) ] = model_pencil_mods [ static_cast < size_t > ( at ) ];
		model_pencil_mods [ static_cast < size_t > ( at ) ] = keep;
		model_pencil_mod_pick = other;
		changed ( );
		note.add ( L"Moved it to place " ).number ( other ).add ( L"." );

		return true;

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		note.add ( L"Removed " );
		describe ( at );
		model_pencil_mods.remove_at ( static_cast < size_t > ( at ) );
		model_pencil_mod_pick = base::min ( model_pencil_mod_pick, model_pencil_mods.count ( ) - 1 );
		changed ( );

		return true;

	}

	note.add ( L"Unknown op " ).add ( verb ).add ( L"; use list, kinds, add, set, on, off, toggle, up, down or remove." );

	return false;

}