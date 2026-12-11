#include "editor/tools/curve_text/curve_text.h"
#include "editor/tools/generators/generators.h"
#include "base/strings/strings.h"

bool models::editor::model_curve_text ( const wchar_t* op, const wchar_t* name, const wchar_t* value, const wchar_t* letters, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	scene_ref ref = name && *name ? scene_find ( name ) : model_scene_pick;

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Pick a curve or text object, or name one." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];
	scene_generator& generator = item.generator;
	const wchar_t* given = value ? value : L"";

	auto finish = [ & ] ( ) {

		model_object_caches.clear ( );
		model_scene_revision++;
		redraw ( 2 );

	};

	if ( base::same_text ( verb, L"profile" ) ) {

		if ( generator.kind != generator_kind::CURVE ) {

			note.add ( item.name.get ( ) ).add ( L" is not a curve; profiles shape curves." );

			return false;

		}

		base::list < float > shape;
		scene_ref other = *given ? scene_find ( given ) : scene_ref ( );
		bool known = !*given || base::same_text ( given, L"round" ) || assets::profile_shape ( given, shape ) || ( other.kind == scene_kind::OBJECT && other.index != ref.index && model_objects [ static_cast < size_t > ( other.index ) ].generator.kind == generator_kind::CURVE );

		if ( !known ) {

			note.add ( L"Use round, square, star, diamond, gear or half, or the name of another curve object whose points draw the profile." );

			return false;

		}

		generator.profile = base::text ( base::same_text ( given, L"round" ) ? L"" : given );
		finish ( );
		note.add ( item.name.get ( ) ).add ( L" now sweeps " ).add ( generator.profile.empty ( ) ? L"a round tube" : generator.profile.get ( ) ).add ( L" along its path." );

		return true;

	}

	if ( base::same_text ( verb, L"follow" ) ) {

		if ( generator.kind != generator_kind::TEXT ) {

			note.add ( item.name.get ( ) ).add ( L" is not text; only text follows a curve." );

			return false;

		}

		scene_ref other = *given ? scene_find ( given ) : scene_ref ( );

		if ( *given && ( other.kind != scene_kind::OBJECT || other.index == ref.index || model_objects [ static_cast < size_t > ( other.index ) ].generator.kind != generator_kind::CURVE ) ) {

			note.add ( L"Name a curve object for the text to follow, or nothing to set it straight again." );

			return false;

		}

		generator.follow = base::text ( given );
		finish ( );
		note.add ( item.name.get ( ) ).add ( *given ? L" now runs along " : L" is straight again" ).add ( given ).add ( L"." );

		return true;

	}

	if ( base::same_text ( verb, L"fonts" ) ) {

		if ( generator.kind != generator_kind::TEXT ) {

			note.add ( item.name.get ( ) ).add ( L" is not text." );

			return false;

		}

		const wchar_t* pattern = letters ? letters : L"";
		int32_t length = base::text_length ( pattern );

		if ( length > letter_font_room ) {

			note.add ( L"The letter pattern is longer than Kiln keeps." );

			return false;

		}

		for ( int32_t i = 0; i < length; i++ )
			if ( pattern [ i ] < L'0' || pattern [ i ] > L'9' ) {

				note.add ( L"letters is one digit per letter: 0 is the interface font, 1 to 9 pick from fonts in order." );

				return false;

			}

		generator.fonts = base::text ( given );
		generator.letter_fonts = base::text ( pattern );
		finish ( );

		int32_t loaded = 0;

		for ( int32_t slot = 1; slot <= font_slot_limit; slot++ ) {

			render::typeface* face = text_face ( slot, generator.fonts.get ( ) );

			loaded += face && face != text_face ( 0, nullptr ) ? 1 : 0;

		}

		note.add ( item.name.get ( ) ).add ( L" uses " ).number ( loaded ).add ( loaded == 1 ? L" extra font" : L" extra fonts" ).add ( L" with letter pattern " ).add ( *pattern ? pattern : L"(all interface font)" ).add ( L"." );

		return true;

	}

	if ( !base::same_text ( verb, L"state" ) ) {

		note.add ( L"Unknown op " ).add ( verb ).add ( L"; use state, profile, follow or fonts." );

		return false;

	}

	note.add ( item.name.get ( ) ).add ( L": profile " ).add ( generator.profile.empty ( ) ? L"round" : generator.profile.get ( ) ).add ( L", follows " ).add ( generator.follow.empty ( ) ? L"nothing" : generator.follow.get ( ) ).add ( L", fonts " ).add ( generator.fonts.empty ( ) ? L"interface only" : generator.fonts.get ( ) ).add ( L", letters " ).add ( generator.letter_fonts.empty ( ) ? L"-" : generator.letter_fonts.get ( ) );

	return true;

}