#include "editor/tools/interchange/interchange.h"
#include "editor/tools/gltf_io/gltf_io.h"
#include "assets/dmx_model/dmx_model.h"
#include "assets/fbx_io/fbx_io.h"
#include "assets/fbx_anim/fbx_anim.h"
#include "assets/stl_io/stl_io.h"
#include "assets/ply_io/ply_io.h"
#include "assets/collada_io/collada_io.h"
#include "assets/usd_io/usd_io.h"
#include "assets/usdc_io/usdc_io.h"
#include "assets/obj_io/obj_io.h"
#include "assets/mtl_io/mtl_io.h"
#include "assets/vertex_tints/vertex_tints.h"
#include "render/png/png.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/files/files.h"

int32_t models::snap_positions ( const assets::model_mesh& mesh, base::list < float >& wanted ) {

	int32_t moved = 0;

	for ( int32_t v = 0; v < mesh.vertices.count ( ) && v * 3 + 2 < wanted.count ( ); v++ ) {

		const float* old = mesh.vertices [ static_cast < size_t > ( v ) ].position;
		float* now = wanted.data ( ) + v * 3;
		bool same = true;

		for ( int32_t k = 0; k < 3; k++ )
			same = same && math::abs ( now [ k ] - old [ k ] ) <= interchange_snap * ( 1.0f + math::abs ( old [ k ] ) );

		if ( same )
			for ( int32_t k = 0; k < 3; k++ )
				now [ k ] = old [ k ];
		else
			moved++;

	}

	return moved;

}

int32_t models::editor::model_obj_materials ( const wchar_t* obj_path, base::list < assets::obj_material >& out ) {

	int32_t textures = 0;
	int32_t cut = -1;
	int32_t dot = -1;

	out.clear ( );

	for ( int32_t i = 0; obj_path && obj_path [ i ]; i++ ) {

		if ( obj_path [ i ] == L'\\' || obj_path [ i ] == L'/' )
			cut = i;

		if ( obj_path [ i ] == L'.' )
			dot = i;

	}

	for ( const assets::model_part& part : model_mesh.parts ) {

		if ( !( part.lod_mask & 1u ) || !part.index_count )
			continue;

		const wchar_t* name = part.material.get ( ) && *part.material.get ( ) ? part.material.get ( ) : L"default";

		if ( assets::find_obj_material ( out, name ) >= 0 )
			continue;

		assets::obj_material& made = out.emplace ( );
		const pbr_material* look = nullptr;

		made.name = base::text ( name );

		for ( const pbr_material& candidate : model_pbr )
			if ( !look && candidate.match.get ( ) && *candidate.match.get ( ) && base::contains_folded ( name, candidate.match.get ( ) ) )
				look = &candidate;

		if ( look ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				made.diffuse [ k ] = look->color [ k ];
				made.emission [ k ] = look->emission [ k ];

			}

			made.roughness = look->roughness;
			made.metallic = look->metallic;
			made.opacity = 1.0f - look->transmission;
			made.ior = look->ior;
			made.shininess = 2.0f / base::max ( look->roughness * look->roughness, 1e-3f ) - 2.0f;

			continue;

		}

		assets::texture_image image;
		int32_t mode = 0;

		if ( !obj_path || dot <= cut || !model_material_image ( name, false, image, mode ) || image.width <= 0 || image.height <= 0 || image.rgba.count ( ) < image.width * image.height * 4 )
			continue;

		base::writer file;
		base::writer full;
		base::list < uint8_t > bgra = image.rgba;

		for ( size_t i = 0; i + 3 < bgra.size ( ); i += 4 ) {

			uint8_t red = bgra [ i ];

			bgra [ i ] = bgra [ i + 2 ];
			bgra [ i + 2 ] = red;

		}

		for ( int32_t i = cut + 1; i < dot; i++ )
			file.add ( obj_path [ i ] );

		file.add ( L"_" ).number ( out.count ( ) ).add ( L".png" );

		for ( int32_t i = 0; i <= cut; i++ )
			full.add ( obj_path [ i ] );

		full.add ( file.text ( ) );

		if ( render::write_png ( full.text ( ), bgra.data ( ), image.width, image.height ) ) {

			made.color_map = base::text ( file.text ( ) );
			made.diffuse [ 0 ] = made.diffuse [ 1 ] = made.diffuse [ 2 ] = 1.0f;
			textures++;

		}

	}

	return textures;

}

int32_t models::lod_corner_count ( const assets::model_mesh& mesh ) {

	int32_t corners = 0;

	for ( const assets::model_part& part : mesh.parts )
		if ( ( part.lod_mask & 1 ) && part.index_count )
			corners += static_cast < int32_t > ( part.index_count / 3 * 3 );

	return corners;

}

bool models::smd_positions ( const assets::model_mesh& mesh, const assets::smd_scene& scene, base::list < float >& out ) {

	if ( scene.corners.count ( ) != lod_corner_count ( mesh ) )
		return false;

	out.clear ( );

	for ( const assets::model_vertex& vertex : mesh.vertices )
		for ( int32_t k = 0; k < 3; k++ )
			out.push ( vertex.position [ k ] );

	int32_t at = 0;

	for ( const assets::model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1 ) || !part.index_count )
			continue;

		for ( uint32_t k = 0; k < part.index_count / 3 * 3; k++, at++ ) {

			uint32_t vertex = mesh.indices [ static_cast < size_t > ( part.first_index + k ) ];

			assets::smd_to_view ( scene.corners [ static_cast < size_t > ( at ) ].position, out.data ( ) + vertex * 3 );

		}

	}

	return true;

}

bool models::editor::model_export_file ( const wchar_t* path, base::writer& note ) {

	assets::apply_vertex_tints ( model_tints, model_mesh );

	if ( path && base::ends_with_folded ( path, L".glb" ) )
		return model_export_gltf ( path, note );

	if ( path && base::ends_with_folded ( path, L".abc" ) )
		return model_alembic ( L"export", path, 0, note );

	bool obj = path && base::ends_with_folded ( path, L".obj" );
	bool smd = path && base::ends_with_folded ( path, L".smd" );
	bool dmx = path && base::ends_with_folded ( path, L".dmx" );
	bool fbx = path && base::ends_with_folded ( path, L".fbx" );
	bool stl = path && base::ends_with_folded ( path, L".stl" );
	bool ply = path && base::ends_with_folded ( path, L".ply" );
	bool dae = path && base::ends_with_folded ( path, L".dae" );
	bool usd = path && ( base::ends_with_folded ( path, L".usda" ) || base::ends_with_folded ( path, L".usd" ) );
	bool usdc = path && base::ends_with_folded ( path, L".usdc" );

	if ( model_mesh.vertices.empty ( ) || ( !obj && !smd && !dmx && !fbx && !stl && !ply && !dae && !usd && !usdc ) ) {

		note.add ( L"Open a model and give a .glb, .fbx, .obj, .smd, .dmx, .stl, .ply, .dae, .usda, .usdc or .abc path." );

		return false;

	}

	if ( stl || ply || dae || usd || usdc ) {

		base::list < uint8_t > bytes;

		if ( usdc )
			assets::write_usdc ( model_mesh, bytes );
		else if ( stl )
			assets::write_stl ( model_mesh, bytes );
		else if ( ply )
			assets::write_ply ( model_mesh, bytes );
		else if ( dae )
			assets::write_collada ( model_mesh, bytes );
		else
			assets::write_usda ( model_mesh, bytes );

		if ( !files::write ( path, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) ) {

			note.add ( L"Could not write " ).add ( path ).add ( L". Check that the folder exists." );

			return false;

		}

		note.add ( L"Exported " ).add ( path ).add ( stl ? L" as binary STL, z up: " : ply ? L" as binary PLY, y up: " : dae ? L" as Collada 1.4.1, y up, inches: " : usdc ? L" as binary USD (crate 0.8), y up, inches: " : L" as USD text, y up, inches: " ).number ( lod_corner_count ( model_mesh ) / 3 ).add ( L" triangles" );

		return true;

	}

	if ( fbx ) {

		assets::fbx_document document;
		base::list < uint8_t > bytes;

		assets::model_to_fbx ( model_mesh, model_game_path.get ( ), document );

		base::list < assets::bone_pose > clip_poses;
		int32_t clip_frames = 0;
		float clip_fps = 30.0f;

		if ( model_clip_locals ( clip_poses, clip_frames, clip_fps ) )
			assets::fbx_write_animation ( model_mesh, clip_poses, clip_frames, clip_fps, L"Take", document );

		assets::write_fbx ( document, bytes );

		if ( !files::write ( path, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) ) ) {

			note.add ( L"Could not write " ).add ( path ).add ( L". Check that the folder exists." );

			return false;

		}

		note.add ( L"Exported " ).add ( path ).add ( L" as binary FBX 7.4: " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( lod_corner_count ( model_mesh ) / 3 ).add ( L" triangles" );

		return true;

	}

	base::list < char > text;

	if ( dmx ) {

		assets::dmx_document document;

		assets::model_to_dmx ( model_mesh, document );
		assets::write_dmx_text ( document, text );
		smd = true;

	}

	base::list < assets::obj_material > obj_materials;
	base::writer mtl_path;
	base::writer mtl_name;
	int32_t obj_textures = 0;

	if ( obj ) {

		int32_t cut = -1;
		int32_t dot = -1;

		for ( int32_t i = 0; path [ i ]; i++ ) {

			if ( path [ i ] == L'\\' || path [ i ] == L'/' )
				cut = i;

			if ( path [ i ] == L'.' )
				dot = i;

		}

		for ( int32_t i = 0; i < dot; i++ )
			mtl_path.add ( path [ i ] );

		mtl_path.add ( L".mtl" );

		for ( int32_t i = cut + 1; i < dot; i++ )
			mtl_name.add ( path [ i ] );

		mtl_name.add ( L".mtl" );
		obj_textures = model_obj_materials ( path, obj_materials );
		assets::write_obj ( model_mesh, model.path.get ( ), text, mtl_name.text ( ) );

	} else if ( !dmx )
		assets::write_smd ( model_mesh, text );

	if ( !files::write ( path, text.data ( ), text.count ( ) ) ) {

		note.add ( L"Could not write " ).add ( path ).add ( L". Check that the folder exists." );

		return false;

	}

	if ( obj ) {

		base::list < char > mtl;

		assets::write_mtl ( obj_materials, mtl );
		files::write ( mtl_path.text ( ), mtl.data ( ), mtl.count ( ) );

	}

	note.add ( L"Exported " ).add ( path ).add ( L": " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( lod_corner_count ( model_mesh ) / 3 ).add ( L" triangles" );

	if ( obj )
		note.add ( L", " ).number ( obj_materials.count ( ) ).add ( L" materials in " ).add ( mtl_name.text ( ) ).add ( obj_textures ? L" with " : L"" ).add ( obj_textures ? base::writer ( ).number ( obj_textures ).add ( L" textures" ).text ( ) : L"" );

	if ( smd )
		note.add ( L", " ).number ( model_mesh.bones.count ( ) ).add ( L" bones" );

	return true;

}

bool models::editor::model_import_file ( const wchar_t* path, base::writer& note ) {

	if ( path && base::ends_with_folded ( path, L".glb" ) )
		return model_import_gltf ( path, note );

	bool obj = path && base::ends_with_folded ( path, L".obj" );
	base::list < char > bytes;
	base::list < float > wanted;

	if ( !path || !files::read ( path, bytes ) ) {

		note.add ( L"The file could not be read." );

		return false;

	}

	if ( obj ) {

		assets::obj_scene scene;

		if ( !assets::read_obj ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), scene ) ) {

			note.add ( L"Not a readable .obj." );

			return false;

		}

		if ( scene.positions.count ( ) / 3 != model_mesh.vertices.count ( ) ) {

			note.add ( L"The .obj has " ).number ( scene.positions.count ( ) / 3 ).add ( L" vertices and the model has " ).number ( model_mesh.vertices.count ( ) ).add ( L"; importing into an existing model needs the same vertices, as exported." );

			return false;

		}

		wanted = static_cast < base::list < float >&& > ( scene.positions );

	}
	else if ( base::ends_with_folded ( path, L".smd" ) ) {

		assets::smd_scene scene;

		if ( !assets::read_smd ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( bytes.count ( ) ), scene ) ) {

			note.add ( L"Not a readable .smd." );

			return false;

		}

		if ( !smd_positions ( model_mesh, scene, wanted ) ) {

			note.add ( L"The .smd has " ).number ( scene.corners.count ( ) / 3 ).add ( L" triangles and the model has " ).number ( lod_corner_count ( model_mesh ) / 3 ).add ( L"; importing into an existing model needs the same triangles, as exported." );

			return false;

		}

	}
	else {

		note.add ( L"Give a .glb, .obj or .smd file." );

		return false;

	}

	if ( !snap_positions ( model_mesh, wanted ) ) {

		note.add ( L"The file matches the model; no vertex moved." );

		return true;

	}

	if ( !model_refresh_spans ( ) ) {

		note.add ( L"This model's mesh cannot be edited." );

		return false;

	}

	doc_history::doc_step step;
	int32_t moved = 0;

	if ( !set_vertex_positions_doc ( model, model_spans, wanted.data ( ), wanted.count ( ) / 3, &step, moved ) || moved == 0 ) {

		note.add ( L"The file matches the model; no vertex moved." );

		return moved == 0;

	}

	note.add ( L"Imported " ).add ( path ).add ( L": " ).number ( moved ).add ( L" vertices moved" );
	step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}