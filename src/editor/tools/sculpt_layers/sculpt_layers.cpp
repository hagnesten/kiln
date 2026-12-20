#include "editor/tools/sculpt_layers/sculpt_layers.h"
#include "assets/sculpt/sculpt.h"
#include "assets/jpeg_read/jpeg_read.h"
#include "loader/images/images.h"
#include "editor/shared/disk/disk.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::sculpt_switch ( const wchar_t* value, bool current ) {

	if ( !value || !*value || base::same_text ( value, L"toggle" ) )
		return !current;

	return base::same_text ( value, L"on" ) || base::same_text ( value, L"true" ) || base::same_text ( value, L"1" );

}

void models::editor::sculpt_layers_ready ( ) {

	if ( model_sculpt_mask.count ( ) != model_mesh.vertices.count ( ) )
		model_sculpt_mask.fill ( static_cast < size_t > ( model_mesh.vertices.count ( ) ), 0.0f );

	if ( model_sculpt_sets.count ( ) != model_mesh.vertices.count ( ) )
		model_sculpt_sets.fill ( static_cast < size_t > ( model_mesh.vertices.count ( ) ), 0 );

}

bool models::editor::sculpt_alpha_load ( const wchar_t* path, base::writer& note ) {

	base::writer native;
	base::list < uint8_t > bytes;
	loader::picture picture;

	if ( !path || !*path ) {

		note.add ( L"Give a .png or .jpg file for the alpha." );

		return false;

	}

	disk::native_path ( path, native );

	bool read = disk::read_bytes_from_disk ( native.text ( ), bytes ) && !bytes.empty ( );
	bool decoded = read && ( assets::is_jpeg ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ) ) ? assets::decode_jpeg ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), picture ) : loader::decode_png ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), picture ) );

	if ( !decoded || picture.width < 2 || picture.height < 2 || picture.bgra.count ( ) < picture.width * picture.height * 4 ) {

		note.add ( L"Could not read " ).add ( path ).add ( L" as a .png or .jpg picture." );

		return false;

	}

	int32_t width = base::min ( picture.width, sculpt_alpha_size_limit );
	int32_t height = base::min ( picture.height, sculpt_alpha_size_limit );

	model_sculpt_alpha_pixels.clear ( );

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ ) {

			int32_t sx = x * picture.width / width;
			int32_t sy = y * picture.height / height;
			const uint8_t* p = picture.bgra.data ( ) + ( static_cast < size_t > ( sy ) * static_cast < size_t > ( picture.width ) + static_cast < size_t > ( sx ) ) * 4;
			float gray = ( static_cast < float > ( p [ 0 ] ) * 0.0722f + static_cast < float > ( p [ 1 ] ) * 0.7152f + static_cast < float > ( p [ 2 ] ) * 0.2126f ) / 255.0f;

			model_sculpt_alpha_pixels.push ( gray * static_cast < float > ( p [ 3 ] ) / 255.0f );

		}

	model_sculpt_alpha_width = width;
	model_sculpt_alpha_height = height;
	model_sculpt_alpha_path = base::text ( path );
	model_sculpt_alpha = static_cast < int32_t > ( assets::sculpt_alpha::image );
	note.add ( L"The brush alpha is now " ).add ( path ).add ( L" (" ).number ( width ).add ( L"x" ).number ( height ).add ( L"): white sculpts fully, black not at all" );

	return true;

}

void models::editor::sculpt_alpha_settings ( assets::sculpt_settings& settings ) {

	if ( settings.alpha != assets::sculpt_alpha::image )
		return;

	if ( model_sculpt_alpha_pixels.count ( ) != model_sculpt_alpha_width * model_sculpt_alpha_height || model_sculpt_alpha_pixels.empty ( ) ) {

		settings.alpha = assets::sculpt_alpha::none;

		return;

	}

	settings.alpha_pixels = model_sculpt_alpha_pixels.data ( );
	settings.alpha_width = model_sculpt_alpha_width;
	settings.alpha_height = model_sculpt_alpha_height;

}

bool models::editor::model_sculpt_options ( const wchar_t* key, const wchar_t* value, base::writer& note ) {

	const wchar_t* name = key ? key : L"";
	double number = 0.0;
	bool numeric = value && base::parse_real ( value, number );

	if ( base::same_text ( name, L"brush" ) ) {

		int32_t found = assets::parse_sculpt_name ( value, assets::sculpt_brush_names, assets::sculpt_brush_count );

		if ( found < 0 ) {

			note.add ( L"Unknown brush." );

			return false;

		}

		model_sculpt_brush = found;

	} else if ( base::same_text ( name, L"alpha" ) ) {

		int32_t found = assets::parse_sculpt_name ( value, assets::sculpt_alpha_names, assets::sculpt_alpha_count );

		if ( found < 0 ) {

			note.add ( L"Alphas: none, noise, square, ring, stripes, dots, image (load one with alpha_image)." );

			return false;

		}

		if ( found == static_cast < int32_t > ( assets::sculpt_alpha::image ) && model_sculpt_alpha_pixels.empty ( ) ) {

			note.add ( L"Load a picture first: alpha_image with a .png or .jpg file." );

			return false;

		}

		model_sculpt_alpha = found;

	} else if ( base::same_text ( name, L"alpha_image" ) ) {

		if ( !sculpt_alpha_load ( value, note ) )
			return false;

		note.add ( L". " );

	} else if ( base::same_text ( name, L"method" ) ) {

		int32_t found = assets::parse_sculpt_name ( value, assets::sculpt_method_names, assets::sculpt_method_count );

		if ( found < 0 ) {

			note.add ( L"Stroke methods: space, dots, airbrush, line, anchored." );

			return false;

		}

		model_sculpt_method = found;

	} else if ( base::same_text ( name, L"symmetry" ) ) {

		int32_t axes = 0;

		for ( const wchar_t* at = value ? value : L""; *at; at++ )
			axes |= *at == L'x' || *at == L'X' ? 1 : *at == L'y' || *at == L'Y' ? 2 : *at == L'z' || *at == L'Z' ? 4 : 0;

		model_sculpt_symmetry = axes;
		model_sculpt_mirror = -1;

	} else if ( base::same_text ( name, L"face_set_only" ) )
		model_sculpt_face_set_only = sculpt_switch ( value, model_sculpt_face_set_only );
	else if ( base::same_text ( name, L"face_set" ) && numeric )
		model_sculpt_face_set_value = base::max ( static_cast < int32_t > ( number ), 1 );
	else if ( base::same_text ( name, L"dyntopo" ) )
		model_sculpt_dyntopo = sculpt_switch ( value, model_sculpt_dyntopo );
	else if ( base::same_text ( name, L"detail" ) && numeric )
		model_sculpt_detail = base::max ( static_cast < float > ( number ), sculpt_detail_least );
	else {

		note.add ( L"Sculpt options: brush, alpha, alpha_image (a .png or .jpg path), method, symmetry (like xz), face_set_only, face_set, dyntopo, detail." );

		return false;

	}

	base::writer axes;

	for ( int32_t k = 0; k < 3; k++ )
		if ( ( model_sculpt_symmetry >> k ) & 1 || model_sculpt_mirror == k )
			axes.add ( k == 0 ? L"x" : k == 1 ? L"y" : L"z" );

	note.add ( L"Sculpt: " ).add ( assets::sculpt_brush_names [ model_sculpt_brush ] ).add ( L" brush, " ).add ( assets::sculpt_alpha_names [ model_sculpt_alpha ] ).add ( L" alpha, " ).add ( assets::sculpt_method_names [ model_sculpt_method ] ).add ( L" stroke, symmetry " ).add ( axes.size ( ) ? axes.text ( ) : L"none" ).add ( model_sculpt_face_set_only ? L", face set only" : L"" ).add ( L", face set " ).number ( model_sculpt_face_set_value );

	if ( model_sculpt_dyntopo )
		note.add ( L", dyntopo at " ).fixed ( model_sculpt_detail, 2 ).add ( L" units" );

	redraw ( 2 );

	return true;

}

bool models::editor::model_sculpt_mask_op ( const wchar_t* op, base::writer& note ) {

	sculpt_layers_ready ( );

	const wchar_t* verb = op ? op : L"";
	int32_t masked = 0;

	if ( base::same_text ( verb, L"clear" ) )
		model_sculpt_mask.fill ( model_sculpt_mask.size ( ), 0.0f );
	else if ( base::same_text ( verb, L"fill" ) )
		model_sculpt_mask.fill ( model_sculpt_mask.size ( ), 1.0f );
	else if ( base::same_text ( verb, L"invert" ) ) {

		for ( float& value : model_sculpt_mask )
			value = 1.0f - value;

	} else if ( base::same_text ( verb, L"selection" ) ) {

		model_sculpt_mask.fill ( model_sculpt_mask.size ( ), 0.0f );

		for ( int32_t v : model_selection )
			if ( v >= 0 && v < model_sculpt_mask.count ( ) )
				model_sculpt_mask [ static_cast < size_t > ( v ) ] = 1.0f;

	} else if ( base::same_text ( verb, L"next_set" ) ) {

		int32_t highest = 0;

		for ( int32_t set : model_sculpt_sets )
			highest = base::max ( highest, set );

		model_sculpt_face_set_value = highest + 1;
		model_sculpt_brush = static_cast < int32_t > ( assets::sculpt_brush::face_set );
		note.add ( L"The Face set brush now paints set " ).number ( model_sculpt_face_set_value );
		redraw ( 2 );

		return true;

	} else if ( base::same_text ( verb, L"clear_sets" ) )
		model_sculpt_sets.fill ( model_sculpt_sets.size ( ), 0 );
	else {

		note.add ( L"Mask ops: clear, fill, invert, selection, next_set, clear_sets." );

		return false;

	}

	for ( float value : model_sculpt_mask )
		masked += value > 0.5f ? 1 : 0;

	note.add ( L"Mask covers " ).number ( masked ).add ( L" of " ).number ( model_sculpt_mask.count ( ) ).add ( L" vertices" );
	redraw ( 2 );

	return true;

}