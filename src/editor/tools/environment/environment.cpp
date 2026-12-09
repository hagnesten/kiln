#include "editor/tools/environment/environment.h"
#include "editor/shared/disk/disk.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::editor::model_sky_stage ( ) {

	if ( model_sky_staged != model_sky_revision ) {

		model_stage.sky_levels.clear ( );

		if ( model_sky.width > 0 )
			assets::hdr_levels ( model_sky, model_stage.sky_levels );

		model_stage.sky_revision++;
		model_sky_staged = model_sky_revision;

	}

	model_stage.sky_look [ 0 ] = model_sky_strength;
	model_stage.sky_look [ 1 ] = math::radians ( model_sky_turn );
	model_stage.sky_look [ 2 ] = model_sky_shown ? 1.0f : 0.0f;
	model_stage.sky_look [ 3 ] = model_sky_studio ? 1.0f : 0.0f;

}

bool models::editor::model_environment ( const wchar_t* op, const wchar_t* path, double strength, double turn, const wchar_t* shown, const wchar_t* studio, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";

	auto describe = [ & ] ( ) {

		if ( model_sky.width <= 0 ) {

			note.add ( L"No environment image: renders light the model with the studio sky and lights. Load an equirectangular .hdr to light it like a real place." );

			return;

		}

		note.add ( L"Environment " ).add ( model_sky_path.get ( ) ).add ( L", " ).number ( model_sky.width ).add ( L"\x00D7" ).number ( model_sky.height ).add ( L", strength " ).fixed ( model_sky_strength, 2 ).add ( L", turned " ).fixed ( model_sky_turn, 1 ).add ( L" degrees" ).add ( model_sky_shown ? L", shown behind the model" : L", lighting only" ).add ( model_sky_studio ? L", with the studio lights" : L", without the studio lights" );

	};

	auto flag = [ & ] ( const wchar_t* text, bool& value ) {

		if ( !text || !*text )
			return;

		value = base::same_text ( text, L"on" ) || base::same_text ( text, L"true" ) || base::same_text ( text, L"1" ) || base::same_text ( text, L"yes" );

	};

	if ( base::same_text ( verb, L"state" ) ) {

		describe ( );

		return true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		model_sky = assets::hdr_image ( );
		model_sky_path = base::text ( );
		model_sky_revision++;
		note.add ( L"Renders use the studio sky again" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"load" ) ) {

		base::list < uint8_t > bytes;
		base::writer native;
		assets::hdr_image loaded;

		if ( !path || !*path ) {

			note.add ( L"Give the path of an equirectangular .hdr (Radiance) image." );

			return false;

		}

		disk::native_path ( path, native );

		if ( !disk::read_bytes_from_disk ( native.text ( ), bytes ) || !assets::read_hdr ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), loaded ) ) {

			note.add ( L"Could not read " ).add ( path ).add ( L" as a Radiance .hdr image." );

			return false;

		}

		model_sky = static_cast < assets::hdr_image&& > ( loaded );
		model_sky_path = base::text ( path );
		model_sky_revision++;

	}

	if ( base::same_text ( verb, L"load" ) || base::same_text ( verb, L"set" ) ) {

		if ( strength > 0.0 )
			model_sky_strength = static_cast < float > ( strength );

		if ( turn != environment_keep )
			model_sky_turn = static_cast < float > ( turn );

		flag ( shown, model_sky_shown );
		flag ( studio, model_sky_studio );
		describe ( );
		redraw ( 2 );

		return true;

	}

	note.add ( L"Environment ops: state, load, set, clear." );

	return false;

}