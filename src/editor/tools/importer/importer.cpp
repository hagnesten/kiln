#include "editor/tools/importer/importer.h"
#include "editor/tools/skeleton/skeleton.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/stl_io/stl_io.h"
#include "assets/ply_io/ply_io.h"
#include "assets/collada_io/collada_io.h"
#include "assets/usd_io/usd_io.h"
#include "assets/usdc_io/usdc_io.h"
#include "base/files/files.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::read_import_file ( const wchar_t* path, assets::import_mesh& out, base::text& problem ) {

	base::list < char > bytes;

	if ( !path || !files::read_limited ( path, bytes, import_file_limit ) || bytes.empty ( ) ) {

		problem = base::text ( L"the file could not be read" );

		return false;

	}

	const uint8_t* data = reinterpret_cast < const uint8_t* > ( bytes.data ( ) );
	uint64_t size = static_cast < uint64_t > ( bytes.count ( ) );

	if ( base::ends_with_folded ( path, L".glb" ) ) {

		assets::gltf_scene scene;

		if ( !assets::read_glb ( data, size, scene, problem ) )
			return false;

		if ( !assets::import_from_gltf ( scene, out ) ) {

			problem = base::text ( L"the .glb has no triangles" );

			return false;

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".fbx" ) ) {

		assets::fbx_document document;

		if ( !assets::read_fbx ( data, size, document, problem ) )
			return false;

		if ( !assets::import_from_fbx ( document, out ) ) {

			problem = base::text ( L"the .fbx has no mesh with polygons" );

			return false;

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".obj" ) ) {

		assets::obj_scene scene;

		if ( !assets::read_obj ( data, size, scene ) || !assets::import_from_obj ( scene, out ) ) {

			problem = base::text ( L"not a readable .obj with faces" );

			return false;

		}

		if ( scene.library.get ( ) && *scene.library.get ( ) ) {

			base::writer library;
			base::list < char > text;
			int32_t cut = -1;

			for ( int32_t i = 0; path [ i ]; i++ )
				if ( path [ i ] == L'\\' || path [ i ] == L'/' )
					cut = i;

			for ( int32_t i = 0; i <= cut; i++ )
				library.add ( path [ i ] );

			library.add ( scene.library.get ( ) );

			if ( files::read_limited ( library.text ( ), text, import_file_limit ) )
				assets::read_mtl ( reinterpret_cast < const uint8_t* > ( text.data ( ) ), static_cast < uint64_t > ( text.count ( ) ), out.materials );

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".smd" ) ) {

		assets::smd_scene scene;

		if ( !assets::read_smd ( data, size, scene ) || !assets::import_from_smd ( scene, out ) ) {

			problem = base::text ( L"not a readable .smd with triangles" );

			return false;

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".dmx" ) ) {

		assets::dmx_document dmx;

		if ( !assets::read_dmx ( data, size, dmx, problem ) )
			return false;

		if ( !assets::import_from_dmx ( dmx, out ) ) {

			problem = base::text ( L"the .dmx has no mesh with faces" );

			return false;

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".stl" ) ) {

		if ( !assets::read_stl ( data, size, out ) ) {

			problem = base::text ( L"not a readable .stl with triangles" );

			return false;

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".ply" ) ) {

		if ( !assets::read_ply ( data, size, out ) ) {

			problem = base::text ( L"not a readable .ply with faces" );

			return false;

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".dae" ) ) {

		if ( !assets::read_collada ( data, size, out ) ) {

			problem = base::text ( L"not a readable Collada .dae with triangles or polygons" );

			return false;

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".usdz" ) )
		return assets::read_usdz ( data, size, out, problem );

	if ( base::ends_with_folded ( path, L".usdc" ) || ( base::ends_with_folded ( path, L".usd" ) && assets::crate_is ( data, size ) ) )
		return assets::read_usdc ( data, size, out, problem );

	if ( base::ends_with_folded ( path, L".usda" ) || base::ends_with_folded ( path, L".usd" ) ) {

		if ( !assets::read_usda ( data, size, out ) ) {

			problem = base::text ( L"not a readable USD text file with a Mesh" );

			return false;

		}

		return true;

	}

	if ( base::ends_with_folded ( path, L".abc" ) ) {

		assets::abc_scene scene;

		if ( !assets::read_abc ( data, size, scene, problem ) )
			return false;

		if ( !assets::abc_to_import ( scene, out ) ) {

			problem = base::text ( L"the Alembic file has no polygon mesh with faces" );

			return false;

		}

		return true;

	}

	problem = base::text ( L"use a .glb, .fbx, .obj, .smd, .dmx, .stl, .ply, .dae, .usda, .usdc, .usdz or .abc file" );

	return false;

}

int32_t models::map_import_bones ( assets::editable_doc& doc, const assets::import_mesh& mesh, base::list < int32_t >& out, int32_t& added ) {

	out.clear ( );
	added = 0;

	int32_t mapped = 0;

	for ( int32_t b = 0; b < mesh.bone_names.count ( ); b++ ) {

		const wchar_t* name = mesh.bone_names [ static_cast < size_t > ( b ) ].get ( );
		int32_t found = name && name [ 0 ] ? assets::skeleton_bone_index ( doc, name ) : -1;

		if ( found < 0 && name && name [ 0 ] && assets::skeleton_bone_count ( doc ) > 0 ) {

			int32_t parent = b < mesh.bone_parents.count ( ) ? mesh.bone_parents [ static_cast < size_t > ( b ) ] : -1;
			int32_t parent_bone = parent >= 0 && parent < out.count ( ) ? out [ static_cast < size_t > ( parent ) ] : -1;
			const wchar_t* parent_name = parent_bone >= 0 ? assets::skeleton_bone_name ( doc, parent_bone ) : L"";
			assets::bone_transform local;
			float world [ 3 ] = { };

			for ( int32_t k = 0; k < 3 && b * 3 + k < mesh.bone_positions.count ( ); k++ )
				world [ k ] = mesh.bone_positions [ static_cast < size_t > ( b * 3 + k ) ];

			float matrix [ 12 ] = { };
			float inverse [ 12 ] = { };

			if ( parent_bone >= 0 && assets::bone_world ( doc, parent_bone, matrix ) && assets::matrix_invert ( matrix, inverse ) ) {

				for ( int32_t i = 0; i < 3; i++ )
					local.position [ i ] = inverse [ i * 4 ] * world [ 0 ] + inverse [ i * 4 + 1 ] * world [ 1 ] + inverse [ i * 4 + 2 ] * world [ 2 ] + inverse [ i * 4 + 3 ];

			} else
				for ( int32_t i = 0; i < 3; i++ )
					local.position [ i ] = world [ i ];

			if ( assets::add_bone ( doc, name, parent_name, local ) ) {

				found = assets::skeleton_bone_index ( doc, name );
				added += found >= 0 ? 1 : 0;

			}

		}

		mapped += found >= 0 ? 1 : 0;
		out.push ( found );

	}

	return mapped;

}

bool models::import_mesh_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const assets::import_mesh& source, bool skeleton, assets::import_result& result, int32_t& bones_added, base::text& problem ) {

	bones_added = 0;

	base::list < assets::topology_call > calls;

	if ( !assets::read_topology_calls ( doc, mesh, calls ) || call < 0 || call >= calls.count ( ) ) {

		problem = base::text ( L"there is no such mesh and draw call" );

		return false;

	}

	base::list < int32_t > bone_map;

	if ( skeleton )
		map_import_bones ( doc, source, bone_map, bones_added );
	else
		for ( const base::text& name : source.bone_names )
			bone_map.push ( name.get ( ) && name.get ( ) [ 0 ] ? assets::skeleton_bone_index ( doc, name.get ( ) ) : -1 );

	if ( !assets::read_topology_calls ( doc, mesh, calls ) || call >= calls.count ( ) ) {

		problem = base::text ( L"the draw call is gone after adding bones" );

		return false;

	}

	return assets::apply_import ( doc, calls [ static_cast < size_t > ( call ) ], source, bone_map, result, problem );

}

bool models::editor::model_import_mesh ( const wchar_t* path, int32_t mesh, int32_t call, bool skeleton, base::writer& note ) {

	if ( model.blocks.empty ( ) ) {

		note.add ( L"No model is open." );

		return false;

	}

	assets::import_mesh source;
	base::text problem;

	if ( !read_import_file ( path, source, problem ) ) {

		note.add ( L"Import failed: " ).add ( problem.get ( ) );

		return false;

	}

	return model_import_source ( source, mesh, call, skeleton, note );

}

bool models::editor::model_import_source ( const assets::import_mesh& source, int32_t mesh, int32_t call, bool skeleton, base::writer& note ) {

	if ( model.blocks.empty ( ) ) {

		note.add ( L"No model is open." );

		return false;

	}

	base::text problem;
	assets::editable_doc before = model;
	base::list < bool > was;

	for ( assets::editable_block& block : model.blocks ) {

		was.push ( block.changed );
		block.changed = false;

	}

	assets::import_result result;
	int32_t bones_added = 0;
	bool ok = import_mesh_doc ( model, base::max ( mesh, 0 ), base::max ( call, 0 ), source, skeleton, result, bones_added, problem );
	base::list < bool > touched;

	for ( const assets::editable_block& block : model.blocks )
		touched.push ( block.changed );

	doc_history::doc_step step;

	if ( !ok || !snapshot_step ( before, model, touched, step ) ) {

		model = static_cast < assets::editable_doc&& > ( before );
		note.add ( L"Import failed: " ).add ( problem.get ( ) && *problem.get ( ) ? problem.get ( ) : L"nothing changed" );

		return false;

	}

	for ( int32_t b = 0; b < model.blocks.count ( ); b++ )
		model.blocks [ static_cast < size_t > ( b ) ].changed = was [ static_cast < size_t > ( b ) ] || touched [ static_cast < size_t > ( b ) ];

	note.add ( L"Imported " ).number ( result.vertices ).add ( L" vertices and " ).number ( result.triangles ).add ( L" triangles into mesh " ).number ( base::max ( mesh, 0 ) ).add ( L" draw call " ).number ( base::max ( call, 0 ) );

	if ( result.skinned )
		note.add ( L", " ).number ( result.skinned ).add ( L" skinned" );

	if ( result.unbound )
		note.add ( L", " ).number ( result.unbound ).add ( L" without a known bone" );

	if ( bones_added )
		note.add ( L", " ).number ( bones_added ).add ( L" bones added" );

	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_selection.clear ( );
	model_rebuild ( );

	return true;

}