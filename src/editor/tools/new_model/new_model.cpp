#include "editor/tools/new_model/new_model.h"
#include "editor/tools/importer/importer.h"
#include "assets/mesh_import/mesh_import.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

bool models::import_skeleton ( const assets::import_mesh& source, assets::build_model& built, assets::build_part& part ) {

	int32_t bones = source.bone_names.count ( );
	int32_t count = source.positions.count ( ) / 3;

	if ( !bones || bones > assets::build_bone_limit || source.bone_parents.count ( ) != bones || source.joints.count ( ) != count * 4 || source.weights.count ( ) != count * 4 ) {

		assets::bind_to_root ( built );

		return false;

	}

	base::list < int32_t > order;
	base::list < int32_t > placed;

	placed.fill ( static_cast < size_t > ( bones ), -1 );

	for ( int32_t pass = 0; pass < bones && order.count ( ) < bones; pass++ )
		for ( int32_t b = 0; b < bones; b++ ) {

			int32_t parent = source.bone_parents [ static_cast < size_t > ( b ) ];

			if ( placed [ static_cast < size_t > ( b ) ] >= 0 || ( parent >= 0 && parent < bones && placed [ static_cast < size_t > ( parent ) ] < 0 ) )
				continue;

			placed [ static_cast < size_t > ( b ) ] = order.count ( );
			order.push ( b );

		}

	if ( order.count ( ) != bones ) {

		assets::bind_to_root ( built );

		return false;

	}

	built.bones.clear ( );

	for ( int32_t i = 0; i < bones; i++ ) {

		int32_t b = order [ static_cast < size_t > ( i ) ];
		int32_t parent = source.bone_parents [ static_cast < size_t > ( b ) ];
		assets::build_bone& made = built.bones.emplace ( );

		made.name = source.bone_names [ static_cast < size_t > ( b ) ];
		made.parent = parent >= 0 && parent < bones ? placed [ static_cast < size_t > ( parent ) ] : -1;

		for ( int32_t k = 0; k < 3; k++ ) {

			float world = source.bone_positions.count ( ) == bones * 3 ? source.bone_positions [ static_cast < size_t > ( b ) * 3 + static_cast < size_t > ( k ) ] : 0.0f;
			float parent_world = parent >= 0 && parent < bones && source.bone_positions.count ( ) == bones * 3 ? source.bone_positions [ static_cast < size_t > ( parent ) * 3 + static_cast < size_t > ( k ) ] : 0.0f;

			made.position [ k ] = world - parent_world;

		}

	}

	part.joints.fill ( static_cast < size_t > ( count ) * 4, 0 );
	part.weights.fill ( static_cast < size_t > ( count ) * 4, 0.0f );

	for ( int32_t i = 0; i < count * 4; i++ ) {

		int32_t joint = source.joints [ static_cast < size_t > ( i ) ];

		part.joints [ static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( joint >= 0 && joint < bones ? placed [ static_cast < size_t > ( joint ) ] : 0 );
		part.weights [ static_cast < size_t > ( i ) ] = source.weights [ static_cast < size_t > ( i ) ];

	}

	return true;

}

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

	assets::bind_to_root ( built );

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

	bool rigged = import_skeleton ( source, built, part );

	if ( !open_built_model ( *this, built, problem ) ) {

		note.add ( L"Cannot import: " ).add ( problem.get ( ) );

		return false;

	}

	note.add ( L"Imported " ).add ( file ).add ( L" as a new model at " ).add ( built.path.get ( ) ).add ( L": " ).number ( count ).add ( L" vertices, " ).number ( part.triangles.count ( ) / 3 ).add ( L" triangles, " ).number ( built.bones.count ( ) ).add ( rigged ? L" bones from the file" : L" root bone" );

	return true;

}