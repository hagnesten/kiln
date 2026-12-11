#include "editor/tools/new_model/new_model.h"
#include "editor/tools/importer/importer.h"
#include "assets/mesh_import/mesh_import.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"
#include "base/files/files.h"
#include "assets/gltf_anim/gltf_anim.h"
#include "assets/anim_import/anim_import.h"
#include "assets/fbx_anim/fbx_anim.h"

int32_t models::split_import_parts ( const assets::import_mesh& source, assets::build_model& built, bool rigged ) {

	if ( built.parts.count ( ) != 1 )
		return 0;

	assets::build_part whole = static_cast < assets::build_part&& > ( built.parts [ 0 ] );
	int32_t count = whole.positions.count ( ) / 3;
	int32_t groups = source.material_names.count ( ) + 1;
	bool weighted = whole.joints.count ( ) == count * 4 && whole.weights.count ( ) == count * 4;

	built.parts.clear ( );

	for ( int32_t g = 0; g < groups; g++ ) {

		base::list < int32_t > remap;
		assets::build_part made;

		remap.fill ( static_cast < size_t > ( count ), -1 );

		for ( int32_t t = 0; t < source.triangle_materials.count ( ); t++ ) {

			int32_t group = source.triangle_materials [ static_cast < size_t > ( t ) ];

			if ( ( group < 0 ? groups - 1 : group ) != g )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t from = whole.triangles [ static_cast < size_t > ( t * 3 + k ) ];

				if ( remap [ from ] < 0 ) {

					remap [ from ] = made.positions.count ( ) / 3;

					for ( int32_t c = 0; c < 3; c++ ) {

						made.positions.push ( whole.positions [ static_cast < size_t > ( from ) * 3 + static_cast < size_t > ( c ) ] );
						made.normals.push ( whole.normals [ static_cast < size_t > ( from ) * 3 + static_cast < size_t > ( c ) ] );

					}

					for ( int32_t c = 0; c < 2; c++ )
						made.uvs.push ( whole.uvs [ static_cast < size_t > ( from ) * 2 + static_cast < size_t > ( c ) ] );

					for ( int32_t c = 0; weighted && c < 4; c++ ) {

						made.joints.push ( whole.joints [ static_cast < size_t > ( from ) * 4 + static_cast < size_t > ( c ) ] );
						made.weights.push ( whole.weights [ static_cast < size_t > ( from ) * 4 + static_cast < size_t > ( c ) ] );

					}

				}

				made.triangles.push ( static_cast < uint32_t > ( remap [ from ] ) );

			}

		}

		if ( made.triangles.empty ( ) )
			continue;

		base::writer name;

		if ( g < source.material_names.count ( ) )
			name.add ( imported_material_folder ).add ( source.material_names [ static_cast < size_t > ( g ) ].get ( ) ).add ( L".vmat" );
		else
			name.add ( whole.material.get ( ) );

		made.material = base::text ( name.text ( ) );
		built.parts.push ( static_cast < assets::build_part&& > ( made ) );

	}

	if ( !rigged || !weighted )
		assets::bind_to_root ( built );

	return built.parts.count ( );

}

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

bool models::editor::import_glb_clip ( const wchar_t* file, base::writer& note ) {

	base::list < char > bytes;
	assets::key_motion motion;
	base::text problem;
	base::writer quiet;
	float fps = 30.0f;

	if ( !files::read ( file, bytes ) )
		return false;

	const uint8_t* data = reinterpret_cast < const uint8_t* > ( bytes.data ( ) );
	uint64_t size = static_cast < uint64_t > ( bytes.count ( ) );
	bool read = false;

	if ( base::ends_with_folded ( file, L".fbx" ) ) {

		assets::fbx_document document;

		read = assets::read_fbx ( data, size, document, problem ) && assets::read_fbx_motion ( document, 1.0f / fps, motion, problem );

	} else
		read = assets::read_glb_motion ( data, size, 0, 1.0f / fps, motion, problem );

	if ( !read || motion.frames < 2 )
		return false;

	if ( !model_new_native_clip ( motion.frames, fps, quiet ) || model_game_clip.parts.empty ( ) || !model_native_skeleton_set )
		return false;

	assets::nm_clip_data& part = model_game_clip.parts [ 0 ];
	assets::nm_clip_data made;
	int32_t block = assets::editable_doc_block ( model_game_doc, "DATA" );

	if ( block < 0 || assets::motion_to_clip ( motion.names, motion.poses, motion.frames, model_native_skeleton, part, made ) <= 0 )
		return false;

	made.node = part.node;
	part = static_cast < assets::nm_clip_data&& > ( made );
	assets::store_nm_part ( model_game_doc.blocks [ static_cast < size_t > ( block ) ].tree, part );
	model_game_doc.blocks [ static_cast < size_t > ( block ) ].changed = true;
	model_anim_frame = -1;

	return note.size ( ) >= 0;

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
	int32_t triangles = part.triangles.count ( ) / 3;
	int32_t split = 0;

	if ( ( !material || !material [ 0 ] ) && source.material_names.count ( ) > 0 && source.triangle_materials.count ( ) == triangles )
		split = split_import_parts ( source, built, rigged );

	if ( !open_built_model ( *this, built, problem ) ) {

		note.add ( L"Cannot import: " ).add ( problem.get ( ) );

		return false;

	}

	int32_t applied = 0;

	for ( const assets::build_part& made : built.parts ) {

		const wchar_t* name = made.material.get ( );
		const wchar_t* short_name = name;

		for ( const wchar_t* at = name; at && *at; at++ )
			if ( *at == L'/' )
				short_name = at + 1;

		base::writer bare;

		for ( const wchar_t* at = short_name; at && *at && *at != L'.'; at++ )
			bare.add ( *at );

		int32_t found = assets::find_obj_material ( source.materials, bare.text ( ) );

		if ( found < 0 )
			continue;

		const assets::obj_material& from = source.materials [ static_cast < size_t > ( found ) ];
		pbr_material value;
		base::writer unused;

		value.match = base::text ( name );

		for ( int32_t k = 0; k < 3; k++ ) {

			value.color [ k ] = from.diffuse [ k ];
			value.emission [ k ] = from.emission [ k ];

		}

		value.roughness = assets::mtl_roughness ( from );
		value.metallic = from.metallic >= 0.0f ? from.metallic : 0.0f;
		value.transmission = from.opacity < 1.0f ? 1.0f - from.opacity : 0.0f;
		value.ior = from.ior;
		model_material_set ( L"set", value, unused );
		applied++;

	}

	if ( source.colors.count ( ) == count * 4 ) {

		model_tints.clear ( );

		for ( int32_t v = 0; v < count; v++ ) {

			const float* p = source.positions.data ( ) + static_cast < size_t > ( v ) * 3;
			float view [ 3 ] = { p [ 0 ], p [ 2 ], -p [ 1 ] };

			for ( int32_t k = 0; k < 3; k++ )
				model_tints.push ( view [ k ] );

			for ( int32_t k = 0; k < 4; k++ )
				model_tints.push ( source.colors [ static_cast < size_t > ( v ) * 4 + static_cast < size_t > ( k ) ] );

		}

		model_tints_revision++;

	}

	note.add ( L"Imported " ).add ( file ).add ( L" as a new model at " ).add ( built.path.get ( ) ).add ( L": " ).number ( count ).add ( L" vertices, " ).number ( triangles ).add ( L" triangles, " ).number ( built.bones.count ( ) ).add ( rigged ? L" bones from the file" : L" root bone" );

	if ( rigged && ( base::ends_with_folded ( file, L".glb" ) || base::ends_with_folded ( file, L".fbx" ) ) && import_glb_clip ( file, note ) )
		note.add ( L", its first animation as a clip" );

	if ( split > 1 )
		note.add ( L", " ).number ( split ).add ( L" materials" );

	if ( applied )
		note.add ( L", " ).number ( applied ).add ( L" with values from the .mtl" );

	if ( source.colors.count ( ) == count * 4 )
		note.add ( L", vertex colors" );

	return true;

}