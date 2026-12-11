#include "editor/tools/source1_ops/source1_ops.h"
#include "editor/tools/send_game/send_game.h"
#include "editor/shared/disk/disk.h"
#include "assets/vtf_io/vtf_io.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

void models::source1_narrow ( const wchar_t* text, base::list < char >& out ) {

	out.clear ( );

	for ( int32_t i = 0; text && text [ i ] && i < 200; i++ )
		out.push ( text [ i ] < 128 ? static_cast < char > ( text [ i ] ) : '_' );

	out.push ( 0 );

}

void models::source1_wide ( const char* text, base::writer& out ) {

	for ( int32_t i = 0; text && text [ i ]; i++ ) {

		const wchar_t one [ 2 ] = { static_cast < wchar_t > ( text [ i ] ), 0 };

		out.add ( one );

	}

}

bool models::editor::source1_build ( const wchar_t* name_given, assets::studio_model& made, base::writer& stem ) {

	base::list < char > stem_narrow;
	base::list < char > model_name;
	base::list < char > folder;

	if ( !model_open || model_mesh.vertices.empty ( ) )
		return false;

	stem.clear ( );

	if ( name_given && *name_given )
		model_short_name ( name_given, stem );
	else
		model_short_name ( model.path.get ( ), stem );

	assets::studio_stem ( stem.text ( ), stem_narrow );
	stem.clear ( );
	source1_wide ( stem_narrow.data ( ), stem );

	for ( const char* part = "kiln/"; *part; part++ )
		model_name.push ( *part );

	for ( const char* part = "models/kiln/"; *part; part++ )
		folder.push ( *part );

	for ( int32_t i = 0; i < stem_narrow.count ( ) - 1; i++ ) {

		model_name.push ( stem_narrow [ static_cast < size_t > ( i ) ] );
		folder.push ( stem_narrow [ static_cast < size_t > ( i ) ] );

	}

	for ( const char* part = ".mdl"; *part; part++ )
		model_name.push ( *part );

	folder.push ( '/' );
	model_name.push ( 0 );
	folder.push ( 0 );
	assets::studio_from_model ( model_mesh, model_name.data ( ), folder.data ( ), made );

	return !made.meshes.empty ( );

}

bool models::editor::model_source1 ( const wchar_t* op, const wchar_t* folder, const wchar_t* name, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";
	assets::studio_model made;
	base::writer stem;

	if ( !base::same_text ( verb, L"state" ) && !base::same_text ( verb, L"export" ) ) {

		note.add ( L"Give the op as state or export." );

		return false;

	}

	if ( !source1_build ( name, made, stem ) ) {

		note.add ( L"Open a model with triangles first." );

		return false;

	}

	int32_t vertices = 0;
	int32_t triangles = 0;

	for ( const assets::studio_mesh& mesh : made.meshes ) {

		vertices += mesh.vertices.count ( );
		triangles += mesh.indices.count ( ) / 3;

	}

	base::writer what;

	what.number ( triangles ).add ( L" triangles and " ).number ( vertices ).add ( L" vertices in " ).number ( made.meshes.count ( ) ).add ( made.meshes.count ( ) == 1 ? L" mesh, " : L" meshes, " ).number ( made.bones.count ( ) ).add ( made.bones.count ( ) == 1 ? L" bone (a static prop), " : L" bones, " ).number ( made.materials.count ( ) ).add ( made.materials.count ( ) == 1 ? L" material" : L" materials" );

	if ( base::same_text ( verb, L"state" ) ) {

		note.add ( L"A Source 1 export would write models/kiln/" ).add ( stem.text ( ) ).add ( L".mdl, .vvd and .vtx with " ).add ( what.text ( ) ).add ( L", and a .vmt and .vtf per material under materials/models/kiln/" ).add ( stem.text ( ) ).add ( L"." );

		if ( made.bones.count ( ) > 128 )
			note.add ( L" Source 1 allows 128 bones; this model has more." );

		return true;

	}

	if ( !folder || !*folder ) {

		note.add ( L"Give the game's content folder to write into, like the garrysmod or tf folder." );

		return false;

	}

	if ( made.bones.count ( ) > 128 ) {

		note.add ( L"Source 1 allows 128 bones and this model has " ).number ( made.bones.count ( ) ).add ( L"; remove bones or export it unskinned." );

		return false;

	}

	assets::studio_files files;
	assets::studio_back check;

	assets::studio_write ( made, files );

	if ( !assets::studio_read ( files, check ) || check.triangles.count ( ) != triangles * 3 ) {

		note.add ( L"The compiled model did not read back correctly, so nothing was written." );

		return false;

	}

	base::writer model_base;
	base::writer tail;
	const wchar_t* endings [ 5 ] = { L".mdl", L".vvd", L".dx90.vtx", L".dx80.vtx", L".sw.vtx" };
	int32_t written = 0;

	tail.add ( L"models/kiln/" ).add ( stem.text ( ) );
	join_path ( folder, tail.text ( ), model_base );

	for ( int32_t k = 0; k < 5; k++ ) {

		base::writer path;
		base::writer native;
		const base::list < uint8_t >& bytes = k == 0 ? files.mdl : k == 1 ? files.vvd : files.vtx;

		path.add ( model_base.text ( ) ).add ( endings [ k ] );
		disk::native_path ( path.text ( ), native );
		disk::make_folders ( native.text ( ) );

		if ( files::write ( path.text ( ), reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) )
			written++;

	}

	if ( written != 5 ) {

		note.add ( L"Could not write the model files under " ).add ( model_base.text ( ) ).add ( L". Check the folder." );

		return false;

	}

	int32_t textures = 0;
	int32_t part_at = 0;

	for ( int32_t m = 0; m < made.materials.count ( ); m++ ) {

		base::writer material_name;
		base::writer path;
		base::writer native;
		base::writer text;
		base::list < char > narrow;
		base::list < uint8_t > pixels;
		base::list < uint8_t > image;
		int32_t side = source1_flat_size;
		const assets::paint_canvas* painted = nullptr;

		source1_wide ( made.materials [ static_cast < size_t > ( m ) ].data ( ), material_name );

		for ( const assets::model_part& part : model_mesh.parts ) {

			base::list < char > stem_of;

			assets::studio_stem ( part.material.get ( ), stem_of );

			bool same = stem_of.count ( ) == made.materials [ static_cast < size_t > ( m ) ].count ( );

			for ( int32_t i = 0; same && i < stem_of.count ( ); i++ )
				same = stem_of [ static_cast < size_t > ( i ) ] == made.materials [ static_cast < size_t > ( m ) ] [ static_cast < size_t > ( i ) ];

			if ( !same )
				continue;

			for ( const assets::paint_canvas& canvas : model_canvases )
				if ( !painted && canvas.size > 0 && canvas.material.get ( ) && part.material.get ( ) && base::same_text ( canvas.material.get ( ), part.material.get ( ) ) )
					painted = &canvas;

		}

		if ( painted && painted->color.count ( ) >= painted->size * painted->size * 3 ) {

			int32_t channels = painted->color.count ( ) / ( painted->size * painted->size );
			int32_t step = 1;

			while ( painted->size / step > source1_texture_limit )
				step *= 2;

			side = painted->size / step;

			for ( int32_t y = 0; y < side; y++ )
				for ( int32_t x = 0; x < side; x++ )
					for ( int32_t k = 0; k < 3; k++ ) {

						float value = painted->color [ static_cast < size_t > ( ( y * step * painted->size + x * step ) * channels + k ) ];

						pixels.push ( static_cast < uint8_t > ( base::clamp ( math::pow ( base::clamp ( value, 0.0f, 1.0f ), 1.0f / 2.2f ) * 255.0f + 0.5f, 0.0f, 255.0f ) ) );

					}

			textures++;

		} else
			pixels.fill ( static_cast < size_t > ( side * side * 3 ), 178 );

		assets::write_vtf ( side, side, pixels.data ( ), image );
		tail.clear ( );
		tail.add ( L"materials/models/kiln/" ).add ( stem.text ( ) ).add ( L"/" ).add ( material_name.text ( ) );
		join_path ( folder, tail.text ( ), path );
		disk::native_path ( base::writer ( ).add ( path.text ( ) ).add ( L".vtf" ).text ( ), native );
		disk::make_folders ( native.text ( ) );
		files::write ( base::writer ( ).add ( path.text ( ) ).add ( L".vtf" ).text ( ), reinterpret_cast < const char* > ( image.data ( ) ), image.count ( ) );
		text.add ( L"\"VertexLitGeneric\"\n{\n\t\"$basetexture\" \"models/kiln/" ).add ( stem.text ( ) ).add ( L"/" ).add ( material_name.text ( ) ).add ( L"\"\n}\n" );
		source1_narrow ( text.text ( ), narrow );
		files::write ( base::writer ( ).add ( path.text ( ) ).add ( L".vmt" ).text ( ), narrow.data ( ), narrow.count ( ) - 1 );
		part_at++;

	}

	note.add ( L"Compiled for Source 1: " ).add ( model_base.text ( ) ).add ( L".mdl with its .vvd and .vtx files, " ).add ( what.text ( ) ).add ( L"; " ).number ( part_at ).add ( part_at == 1 ? L" .vmt with a .vtf" : L" .vmt files with .vtf textures" );

	if ( textures )
		note.add ( L" (" ).number ( textures ).add ( L" from painted textures)" );

	note.add ( L". In the game, the model is models/kiln/" ).add ( stem.text ( ) ).add ( L".mdl." );

	return true;

}