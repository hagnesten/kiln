#include "editor/tools/pencil_fills/pencil_fills.h"
#include "editor/tools/material_slots/material_slots.h"
#include "assets/jpeg_read/jpeg_read.h"
#include "editor/shared/disk/disk.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::load_pencil_picture ( const wchar_t* path, loader::picture& out ) {

	base::writer native;
	base::list < uint8_t > bytes;

	out = loader::picture ( );

	if ( !path || !*path )
		return false;

	disk::native_path ( path, native );

	if ( !disk::read_bytes_from_disk ( native.text ( ), bytes ) || bytes.empty ( ) )
		return false;

	uint64_t size = static_cast < uint64_t > ( bytes.count ( ) );
	bool decoded = assets::is_jpeg ( bytes.data ( ), size ) ? assets::decode_jpeg ( bytes.data ( ), size, out ) : loader::decode_png ( bytes.data ( ), size, out );

	return decoded && out.width > 0 && out.height > 0 && out.bgra.count ( ) >= out.width * out.height * 4;

}

const loader::picture* models::editor::pencil_fill_picture ( const wchar_t* path ) {

	if ( !path || !*path )
		return nullptr;

	if ( !model_pencil_picture_read || !base::same_text ( model_pencil_picture_path.get ( ), path ) ) {

		model_pencil_picture_path = base::text ( path );
		model_pencil_picture_read = true;

		if ( !load_pencil_picture ( path, model_pencil_picture ) )
			model_pencil_picture = loader::picture ( );

	}

	return model_pencil_picture.width > 0 ? &model_pencil_picture : nullptr;

}

bool models::editor::pencil_fill_op ( const wchar_t* style, const wchar_t* color, const wchar_t* value, int32_t index, base::writer& note ) {

	int32_t found = assets::find_pencil_fill_style ( style );

	if ( found < 0 ) {

		note.add ( L"Fill styles: flat, linear, radial, picture." );

		return false;

	}

	if ( index >= model_strokes.count ( ) ) {

		note.add ( L"Give the stroke's number from list, or -1 for new strokes." );

		return false;

	}

	float second [ 3 ] = { };
	bool has_second = color && *color;

	if ( has_second && !parse_slot_color ( color, second ) ) {

		note.add ( L"Colors are r g b from 0 to 1, or hex like 1a1a1e." );

		return false;

	}

	double angle = 0.0;
	bool has_angle = found == 1 && value && *value && base::parse_real ( value, angle );

	if ( found == 3 ) {

		const wchar_t* path = value && *value ? value : index >= 0 ? model_strokes [ static_cast < size_t > ( index ) ].fill_picture.get ( ) : model_pencil_fill_picture.get ( );

		if ( !path || !*path ) {

			note.add ( L"Give a .png or .jpg picture for the fill." );

			return false;

		}

		model_pencil_picture_read = false;

		if ( !pencil_fill_picture ( path ) ) {

			note.add ( L"Could not read " ).add ( path ).add ( L" as a .png or .jpg picture." );

			return false;

		}

	}

	auto apply = [ & ] ( int32_t& to_style, float* to_second, float& to_angle, base::text& to_picture ) {

		to_style = found;

		if ( has_second )
			for ( int32_t k = 0; k < 3; k++ )
				to_second [ k ] = second [ k ];

		if ( has_angle )
			to_angle = static_cast < float > ( angle );

		if ( found == 3 && value && *value )
			to_picture = base::text ( value );

	};

	const wchar_t* about [ assets::pencil_fill_style_count ] = { L"its color", L"a straight blend to the second color", L"a blend from the middle out to the second color", L"a picture" };

	if ( index >= 0 ) {

		pencil_stroke& stroke = model_strokes [ static_cast < size_t > ( index ) ];

		apply ( stroke.fill_style, stroke.fill_second, stroke.fill_angle, stroke.fill_picture );
		stroke.filled = true;
		model_scene_revision++;
		note.add ( L"Stroke " ).number ( index ).add ( L" is filled with " ).add ( about [ found ] );

	} else {

		apply ( model_pencil_fill_style, model_pencil_fill_second, model_pencil_fill_angle, model_pencil_fill_picture );
		model_pencil_fill = true;
		note.add ( L"New strokes close into shapes filled with " ).add ( about [ found ] );

	}

	if ( found == 1 )
		note.add ( L" at " ).fixed ( index >= 0 ? model_strokes [ static_cast < size_t > ( index ) ].fill_angle : model_pencil_fill_angle, 1 ).add ( L" degrees" );

	redraw ( 2 );

	return true;

}