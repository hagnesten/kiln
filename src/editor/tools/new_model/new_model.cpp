#include "editor/tools/new_model/new_model.h"
#include "editor/tools/importer/importer.h"
#include "assets/mesh_import/mesh_import.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

bool models::open_built_model ( editor& owner, const assets::build_model& built, base::text& problem ) {

	assets::editable_doc doc;
	base::list < uint8_t > bytes;

	if ( !assets::build_model_doc ( built, doc, problem ) )
		return false;

	if ( !assets::save_editable_doc ( doc, bytes ) ) {

		problem = base::text ( L"the new model could not be written" );

		return false;

	}

	base::writer path;

	path.add ( built.path.get ( ) ).add ( L"_c" );

	if ( !owner.open_model_bytes ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), path.text ( ) ) ) {

		problem = base::text ( L"the new model does not load" );

		return false;

	}

	return true;

}

bool models::editor::model_new_empty ( const wchar_t* shape, float size, const wchar_t* path, const wchar_t* material, base::writer& note ) {

	assets::build_model built;
	base::text problem;

	built.path = base::text ( path && path [ 0 ] ? path : new_model_path );

	if ( !assets::build_shape ( shape, size, material && material [ 0 ] ? material : nullptr, built.parts.emplace ( ) ) ) {

		note.add ( L"Cannot start a model: the shape must be box, sphere, cylinder or plane." );

		return false;

	}

	if ( !open_built_model ( *this, built, problem ) ) {

		note.add ( L"Cannot start a model: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( L"New " ).add ( shape && shape [ 0 ] ? shape : L"box" ).add ( L" model at " ).add ( built.path.get ( ) ).add ( L": " ).number ( built.parts [ 0 ].positions.count ( ) / 3 ).add ( L" vertices, " ).number ( built.parts [ 0 ].triangles.count ( ) / 3 ).add ( L" triangles, written as a .vmdl_c by Kiln without a game template" );

	return true;

}

bool models::editor::model_import_new ( const wchar_t* file, const wchar_t* path, const wchar_t* material, base::writer& note ) {

	assets::import_mesh source;
	assets::build_model built;
	base::text problem;

	if ( !file || !file [ 0 ] || !read_import_file ( file, source, problem ) ) {

		note.add ( L"Cannot import: " ).add ( problem.get ( ) ? problem.get ( ) : L"no file" );

		return false;

	}

	built.path = base::text ( path && path [ 0 ] ? path : new_model_path );

	assets::build_part& part = built.parts.emplace ( );
	int32_t count = source.positions.count ( ) / 3;

	part.material = base::text ( material && material [ 0 ] ? material : assets::build_default_material );
	part.positions = source.positions;
	part.triangles = source.triangles;

	if ( source.uvs.count ( ) == count * 2 )
		part.uvs = source.uvs;
	else
		part.uvs.fill ( static_cast < size_t > ( count ) * 2, 0.0f );

	if ( source.normals.count ( ) == count * 3 )
		part.normals = source.normals;
	else
		assets::build_normals ( part );

	if ( !open_built_model ( *this, built, problem ) ) {

		note.add ( L"Cannot import: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( L"Imported " ).add ( file ).add ( L" as a new model at " ).add ( built.path.get ( ) ).add ( L": " ).number ( count ).add ( L" vertices, " ).number ( part.triangles.count ( ) / 3 ).add ( L" triangles" );

	return true;

}