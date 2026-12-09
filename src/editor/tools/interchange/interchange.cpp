#include "editor/tools/interchange/interchange.h"
#include "editor/tools/gltf_io/gltf_io.h"
#include "assets/dmx_model/dmx_model.h"
#include "assets/fbx_io/fbx_io.h"
#include "assets/stl_io/stl_io.h"
#include "assets/ply_io/ply_io.h"
#include "assets/collada_io/collada_io.h"
#include "assets/usd_io/usd_io.h"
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

	if ( path && base::ends_with_folded ( path, L".glb" ) )
		return model_export_gltf ( path, note );

	bool obj = path && base::ends_with_folded ( path, L".obj" );
	bool smd = path && base::ends_with_folded ( path, L".smd" );
	bool dmx = path && base::ends_with_folded ( path, L".dmx" );
	bool fbx = path && base::ends_with_folded ( path, L".fbx" );
	bool stl = path && base::ends_with_folded ( path, L".stl" );
	bool ply = path && base::ends_with_folded ( path, L".ply" );
	bool dae = path && base::ends_with_folded ( path, L".dae" );
	bool usd = path && ( base::ends_with_folded ( path, L".usda" ) || base::ends_with_folded ( path, L".usd" ) );

	if ( model_mesh.vertices.empty ( ) || ( !obj && !smd && !dmx && !fbx && !stl && !ply && !dae && !usd ) ) {

		note.add ( L"Open a model and give a .glb, .fbx, .obj, .smd, .dmx, .stl, .ply, .dae or .usda path." );

		return false;

	}

	if ( stl || ply || dae || usd ) {

		base::list < uint8_t > bytes;

		if ( stl )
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

		note.add ( L"Exported " ).add ( path ).add ( stl ? L" as binary STL, z up: " : ply ? L" as binary PLY, y up: " : dae ? L" as Collada 1.4.1, y up, inches: " : L" as USD text, y up, inches: " ).number ( lod_corner_count ( model_mesh ) / 3 ).add ( L" triangles" );

		return true;

	}

	if ( fbx ) {

		assets::fbx_document document;
		base::list < uint8_t > bytes;

		assets::model_to_fbx ( model_mesh, model_game_path.get ( ), document );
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

	} else if ( obj )
		assets::write_obj ( model_mesh, model.path.get ( ), text );
	else
		assets::write_smd ( model_mesh, text );

	if ( !files::write ( path, text.data ( ), text.count ( ) ) ) {

		note.add ( L"Could not write " ).add ( path ).add ( L". Check that the folder exists." );

		return false;

	}

	note.add ( L"Exported " ).add ( path ).add ( L": " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( lod_corner_count ( model_mesh ) / 3 ).add ( L" triangles" );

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