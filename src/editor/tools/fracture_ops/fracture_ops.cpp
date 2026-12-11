#include "editor/tools/fracture_ops/fracture_ops.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

bool models::editor::model_fracture ( const wchar_t* name, int32_t pieces, int32_t seed, double gap, bool rigid, base::writer& note ) {

	scene_ref ref = name && *name ? scene_find ( name ) : model_scene_pick;

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Pick a mesh object, or name one, to fracture." );

		return false;

	}

	assets::mod_mesh source = scene_mesh ( ref.index );
	base::list < float > seeds;
	base::list < assets::fracture_piece > made;
	int32_t wanted = base::clamp ( pieces > 0 ? pieces : fracture_default_pieces, 2, assets::fracture_piece_limit );

	if ( source.triangles.count ( ) < 12 ) {

		note.add ( L"That object has no closed mesh to break." );

		return false;

	}

	assets::fracture_seeds ( source, wanted, static_cast < uint32_t > ( base::max ( seed, 0 ) ), seeds );

	if ( !assets::fracture_mesh ( source, seeds, made ) ) {

		note.add ( L"No pieces came out; check that the mesh is closed." );

		return false;

	}

	scene_object original = model_objects [ static_cast < size_t > ( ref.index ) ];
	scene_matrix local;
	float shrink = static_cast < float > ( 1.0 - base::clamp ( gap, 0.0, 0.5 ) );
	float total = 0.0f;
	int32_t open = 0;
	base::writer rigid_note;

	matrix_local ( original.position, original.turn, original.scale, local );

	for ( int32_t p = 0; p < made.count ( ); p++ ) {

		assets::fracture_piece& piece = made [ static_cast < size_t > ( p ) ];
		scene_object part;
		base::writer piece_name;

		piece_name.add ( original.name.get ( ) ).add ( L"_piece_" ).number ( p + 1 );

		for ( int32_t n = 2; scene_find ( piece_name.text ( ) ).kind != scene_kind::NONE && n < 1000; n++ ) {

			piece_name.clear ( );
			piece_name.add ( original.name.get ( ) ).add ( L"_piece_" ).number ( p + 1 ).add ( L"_" ).number ( n );

		}

		for ( int32_t i = 0; i + 2 < piece.mesh.positions.count ( ); i += 3 )
			for ( int32_t k = 0; k < 3; k++ )
				piece.mesh.positions [ static_cast < size_t > ( i + k ) ] = ( piece.mesh.positions [ static_cast < size_t > ( i + k ) ] - piece.center [ k ] ) * shrink;

		part.name = base::text ( piece_name.text ( ) );
		part.path = base::text ( L"fractured" );
		part.turn [ 0 ] = original.turn [ 0 ];
		part.turn [ 1 ] = original.turn [ 1 ];
		part.turn [ 2 ] = original.turn [ 2 ];
		part.scale = original.scale;
		part.roughness = original.roughness;
		part.links.collection = original.links.collection;
		part.links.parent = original.links.parent;

		for ( int32_t k = 0; k < 3; k++ )
			part.color [ k ] = original.color [ k ];

		matrix_point ( local, piece.center, part.position );
		part.positions = static_cast < base::list < float >&& > ( piece.mesh.positions );
		part.normals = static_cast < base::list < float >&& > ( piece.mesh.normals );
		part.uvs = static_cast < base::list < float >&& > ( piece.mesh.uvs );
		part.triangles = static_cast < base::list < uint32_t >&& > ( piece.mesh.triangles );
		total += piece.volume;
		model_objects.push ( static_cast < scene_object&& > ( part ) );

		assets::mod_mesh check;

		check.positions = model_objects.back ( ).positions;
		check.triangles = model_objects.back ( ).triangles;
		open += assets::open_edges ( check ) > 0 ? 1 : 0;

		if ( rigid )
			model_simulate ( L"set", piece_name.text ( ), L"rigid", nullptr, -1, rigid_note );

	}

	model_objects [ static_cast < size_t > ( ref.index ) ].links.hidden = true;
	model_object_caches.clear ( );
	model_scene_revision++;
	model_overlay_pick = -2;

	float whole = assets::mesh_volume ( source, nullptr );

	note.add ( L"Broke " ).add ( original.name.get ( ) ).add ( L" into " ).number ( made.count ( ) ).add ( L" closed pieces holding " ).fixed ( whole != 0.0f ? total / whole * 100.0f : 0.0f, 1 ).add ( L"% of its volume" );

	if ( open )
		note.add ( L"; " ).number ( open ).add ( L" pieces have open edges because the mesh was open" );

	note.add ( rigid ? L"; each is a rigid body, so Simulate > Bake drops them" : L"" ).add ( L"; the original is hidden" );
	redraw ( 2 );

	return true;

}