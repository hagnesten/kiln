#include "shell/capture/capture.h"
#include "shell/bridge/bridge.h"
#include "shell/app/app.h"
#include "shell/theme/theme.h"
#include "platform/keys/keys.h"
#include "base/files/files.h"
#include "base/utf8/utf8.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

bool shell::script_reader::word ( wchar_t* out, int32_t room ) {

	while ( *cursor == L' ' || *cursor == L';' || *cursor == L'\n' || *cursor == L'\r' || *cursor == L'\t' )
		cursor++;

	if ( !*cursor )
		return false;

	int32_t length = 0;

	while ( *cursor && *cursor != L' ' && *cursor != L';' && *cursor != L'\n' && *cursor != L'\r' && length < room - 1 )
		out [ length++ ] = *cursor++;

	out [ length ] = 0;

	return true;

}

void shell::script_reader::rest ( wchar_t* out, int32_t room ) {

	int32_t length = 0;

	while ( *cursor == L' ' || *cursor == L'\t' )
		cursor++;

	while ( *cursor && *cursor != L';' && *cursor != L'\n' && *cursor != L'\r' && length < room - 1 )
		out [ length++ ] = *cursor++;

	out [ length ] = 0;

}

float shell::script_reader::number ( ) {

	wchar_t token [ 64 ];
	double value = 0.0;

	if ( !word ( token, 64 ) )
		return 0.0f;

	base::parse_real ( token, value );

	return static_cast < float > ( value );

}

uint32_t shell::key_code ( const wchar_t* name, bool& control, bool& shift, bool& alt ) {

	control = false;
	shift = false;
	alt = false;

	while ( true ) {

		if ( base::starts_with ( name, base::text_length ( name ), L"ctrl+" ) ) {

			control = true;
			name += 5;

		} else if ( base::starts_with ( name, base::text_length ( name ), L"shift+" ) ) {

			shift = true;
			name += 6;

		} else if ( base::starts_with ( name, base::text_length ( name ), L"alt+" ) ) {

			alt = true;
			name += 4;

		} else
			break;

	}

	const wchar_t* names [ ] = { L"left", L"right", L"up", L"down", L"escape", L"enter", L"pagedown", L"pageup", L"home", L"end", L"f1", L"f2", L"f3", L"f4", L"f5", L"f6", L"f7", L"f8", L"f9", L"f10", L"f11", L"f12", L"tab", L"back", L"delete", L"space", L"plus", L"minus" };
	const uint32_t codes [ ] = { keys::LEFT, keys::RIGHT, keys::UP, keys::DOWN, keys::ESCAPE, keys::RETURN, keys::NEXT, keys::PRIOR, keys::HOME, keys::END, keys::F1, keys::F2, keys::F3, keys::F4, keys::F5, keys::F6, keys::F7, keys::F8, keys::F9, keys::F10, keys::F11, keys::F12, keys::TAB, keys::BACK, keys::DELETE_KEY, keys::SPACE, keys::OEM_PLUS, keys::OEM_MINUS };

	for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof ( codes ) / sizeof ( codes [ 0 ] ) ); i++ )
		if ( base::same_text ( name, names [ i ] ) )
			return codes [ i ];

	if ( name [ 0 ] && !name [ 1 ] )
		return static_cast < uint32_t > ( name [ 0 ] >= L'a' && name [ 0 ] <= L'z' ? name [ 0 ] - 32 : name [ 0 ] );

	return 0;

}

bool shell::harness_mode ( ) {

	app* runner = new app ( );

	if ( !runner->setup ( nullptr ) ) {

		delete runner;

		return false;

	}

	if ( command_argument ( L"--archive" ) )
		runner->open_archive ( command_argument ( L"--archive" ) );

	bool handled = runner->tool->harness ( );
	const wchar_t* self_path = command_argument ( L"--self-test" );

	if ( handled && self_path && runner->effects )
		append_effects_tests ( *runner, self_path );
	else if ( !handled && runner->effects )
		handled = runner->effects->harness ( );

	runner->shutdown ( );
	delete runner;

	return handled;

}

void shell::append_effects_tests ( app& runner, const wchar_t* path ) {

	base::list < char > bytes;
	base::list < wchar_t > report;

	files::read ( path, bytes );
	report.fill ( 65536, 0 );
	runner.effects->self_test ( report.data ( ), report.count ( ) );

	if ( !bytes.empty ( ) && bytes [ bytes.count ( ) - 1 ] != '\n' )
		bytes.push ( '\n' );

	for ( const wchar_t* at = report.data ( ); *at; at++ )
		bytes.push ( *at < 128 ? static_cast < char > ( *at ) : '?' );

	files::write ( path, bytes.data ( ), bytes.count ( ) );

}

void shell::write_clips ( const wchar_t* prefix, const wchar_t* name, const base::list < render::text_clip >& clipped ) {

	base::writer path;
	base::writer report;
	const wchar_t* kinds [ 4 ] = { L"", L"trimmed", L"past its pane", L"cut top or bottom" };

	path.add ( prefix ).add ( L"_" ).add ( name ).add ( L"_clips.txt" );

	for ( const render::text_clip& each : clipped )
		report.add ( kinds [ each.why ] ).add ( L"\t" ).fixed ( each.left, 0 ).add ( L" " ).fixed ( each.top, 0 ).add ( L"\tneeds " ).fixed ( each.right - each.left, 0 ).add ( L" has " ).fixed ( each.room, 0 ).add ( L"\t" ).add ( each.words ).add ( L"\n" );

	if ( clipped.empty ( ) ) {

		files::write ( path.text ( ), "", 0 );

		return;

	}

	int32_t length = base::utf8_from_wide ( report.text ( ), -1, nullptr, 0 );
	base::list < char > bytes;

	bytes.resize ( static_cast < size_t > ( base::max ( length, 1 ) ) );
	base::utf8_from_wide ( report.text ( ), -1, bytes.data ( ), length );
	files::write ( path.text ( ), bytes.data ( ), base::max ( length - 1, 0 ) );

}

bool shell::capture_mode ( ) {

	const wchar_t* prefix = command_argument ( L"--capture" );

	if ( !prefix )
		return false;

	float width = 1440.0f;
	float height = 900.0f;
	float scale = 1.0f;
	const wchar_t* scale_text = command_argument ( L"--scale" );
	const wchar_t* script = command_argument ( L"--script" );
	const wchar_t* script_path = command_argument ( L"--script-file" );
	base::list < char > script_file;
	base::list < wchar_t > script_wide;

	double scale_value = 1.0;

	if ( scale_text && base::parse_real ( scale_text, scale_value ) )
		scale = static_cast < float > ( scale_value );

	if ( script_path && files::read ( script_path, script_file ) ) {

		script_file.push ( 0 );

		int32_t length = base::wide_from_utf8 ( script_file.data ( ), -1, nullptr, 0 );

		script_wide.resize ( static_cast < size_t > ( base::max ( length, 1 ) ) );
		script_wide [ 0 ] = 0;
		base::wide_from_utf8 ( script_file.data ( ), -1, script_wide.data ( ), length );
		script = script_wide.data ( );

	}

	render::gpu* gpu = new render::gpu ( );

	if ( !gpu->setup ( ) )
		return true;

	app* runner = new app ( );

	runner->fixed_step = true;

	if ( !runner->setup ( gpu ) )
		return true;

	runner->resize ( static_cast < int32_t > ( width * scale ), static_cast < int32_t > ( height * scale ), scale );
	gpu->audit_text = true;
	runner->canvas.audit = true;
	runner->canvas.audit_right = width * scale;
	runner->canvas.audit_bottom = height * scale;

	double clock = 0.0;

	auto step = [ & ] ( int32_t frames ) {

		for ( int32_t i = 0; i < frames; i++ ) {

			clock += 1.0 / 60.0;
			runner->frame ( clock );
			runner->take_request ( );

		}

	};

	step ( 10 );

	script_reader reader;
	wchar_t command [ 600 ];

	reader.cursor = script ? script : L"shot main";

	while ( reader.word ( command, 600 ) ) {

		if ( base::same_text ( command, L"wait" ) )
			step ( base::max ( static_cast < int32_t > ( reader.number ( ) * 60.0f + 0.5f ), 1 ) );
		else if ( base::same_text ( command, L"frames" ) )
			step ( static_cast < int32_t > ( reader.number ( ) ) );
		else if ( base::same_text ( command, L"open" ) ) {

			wchar_t path [ 600 ];

			reader.word ( path, 600 );

			for ( int32_t i = 0; path [ i ]; i++ )
				if ( path [ i ] == L'|' )
					path [ i ] = L' ';

			runner->open_path ( path );
			step ( 2 );

		} else if ( base::same_text ( command, L"theme" ) ) {

			wchar_t name [ 32 ];

			reader.word ( name, 32 );
			runner->set_light ( base::same_text ( name, L"light" ) );
			step ( 1 );

		} else if ( base::same_text ( command, L"move" ) ) {

			float x = reader.number ( );
			float y = reader.number ( );

			runner->mouse_move ( x * scale, y * scale );
			step ( 1 );

		} else if ( base::same_text ( command, L"click" ) ) {

			float x = reader.number ( );
			float y = reader.number ( );

			runner->mouse_move ( x * scale, y * scale );
			step ( 2 );
			runner->mouse_button ( 0, true );
			step ( 1 );
			runner->mouse_button ( 0, false );
			step ( 1 );

		} else if ( base::same_text ( command, L"down" ) ) {

			runner->mouse_button ( 0, true );
			step ( 1 );

		} else if ( base::same_text ( command, L"up" ) ) {

			runner->mouse_button ( 0, false );
			step ( 1 );

		} else if ( base::same_text ( command, L"leave" ) ) {

			runner->mouse_leave ( );
			step ( 1 );

		} else if ( base::same_text ( command, L"wheel" ) ) {

			runner->mouse_wheel ( reader.number ( ) );
			step ( 1 );

		} else if ( base::same_text ( command, L"key" ) || base::same_text ( command, L"hold" ) ) {

			wchar_t name [ 64 ];
			bool control = false;
			bool shift = false;
			bool alt = false;
			bool held = base::same_text ( command, L"hold" );

			reader.word ( name, 64 );

			uint32_t code = key_code ( name, control, shift, alt );
			int32_t frames = held ? static_cast < int32_t > ( reader.number ( ) ) : 1;

			if ( code ) {

				runner->key ( code, control, shift, alt );
				step ( base::max ( frames, 1 ) );
				runner->key_release ( code );

			}

			step ( 1 );

		} else if ( base::same_text ( command, L"type" ) ) {

			wchar_t text [ 256 ];

			reader.word ( text, 256 );

			for ( int32_t i = 0; text [ i ]; i++ ) {

				runner->character ( text [ i ] == L'_' ? L' ' : text [ i ] );
				step ( 2 );

			}

		} else if ( base::same_text ( command, L"size" ) ) {

			width = reader.number ( );
			height = reader.number ( );
			runner->resize ( static_cast < int32_t > ( width * scale ), static_cast < int32_t > ( height * scale ), scale );
			runner->canvas.audit_right = width * scale;
			runner->canvas.audit_bottom = height * scale;
			step ( 2 );

		} else if ( base::same_text ( command, L"cursor" ) ) {

			wchar_t name [ 64 ];
			base::writer line;
			const char* shapes [ ] = { "arrow", "text", "hand", "size-we", "size-ns", "move" };
			int32_t shape = base::clamp ( static_cast < int32_t > ( runner->wanted_cursor ), 0, 5 );

			reader.word ( name, 64 );
			line.add ( prefix ).add ( L"_" ).add ( name ).add ( L"_cursor.txt" );
			files::write ( line.text ( ), shapes [ shape ], base::text_length ( shapes [ shape ] ) );

		} else if ( base::same_text ( command, L"shot" ) ) {

			wchar_t name [ 64 ];
			base::writer line;

			reader.word ( name, 64 );
			line.add ( prefix ).add ( L"_" ).add ( name ).add ( L".png" );
			gpu->save ( gpu->chrome, line.text ( ), runner->ink ( plugin::tone::BASE ), runner->width, runner->height );
			write_clips ( prefix, name, runner->canvas.clipped );

		} else {

			wchar_t rest [ 600 ];

			reader.rest ( rest, 600 );

			if ( runner->text_command ( command, rest ) )
				step ( 3 );

		}

	}

	runner->shutdown ( );

	return true;

}