#include "editor/tools/edge_weights/edge_weights.h"
#include "editor/tools/modifiers/modifiers.h"
#include "editor/tools/generators/generators.h"
#include "editor/tools/element_pick/element_pick.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "assets/edge_marks/edge_marks.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const wchar_t* const models::edge_weight_names [ 2 ] = { L"crease", L"bevel" };

int32_t models::find_edge_weight_kind ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < 2; k++ )
		if ( !base::compare_folded ( name, edge_weight_names [ k ] ) )
			return k;

	return -1;

}

void models::mesh_edges_over ( const assets::mod_mesh& mesh, float angle, bool every, base::list < float >& ends ) {

	ends.clear ( );

	int32_t count = mesh.positions.count ( ) / 3;
	base::list < int32_t > order;
	base::list < int32_t > weld;

	for ( int32_t v = 0; v < count; v++ )
		order.push ( v );

	auto at = [ & ] ( int32_t v ) { return mesh.positions.data ( ) + static_cast < size_t > ( v ) * 3; };

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		const float* p = at ( a );
		const float* q = at ( b );

		for ( int32_t k = 0; k < 3; k++ )
			if ( p [ k ] != q [ k ] )
				return p [ k ] < q [ k ];

		return a < b;

	} );

	weld.fill ( static_cast < size_t > ( count ), -1 );

	int32_t welds = 0;

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		int32_t v = order [ static_cast < size_t > ( i ) ];
		bool same = i > 0;

		for ( int32_t k = 0; same && k < 3; k++ )
			same = at ( v ) [ k ] == at ( order [ static_cast < size_t > ( i - 1 ) ] ) [ k ];

		welds += same ? 0 : 1;
		weld [ static_cast < size_t > ( v ) ] = welds - 1;

	}

	base::list < uint64_t > keys;
	base::list < int32_t > owners;
	base::list < int32_t > record;
	base::list < float > normals;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		const float* a = at ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t ) ] ) );
		const float* b = at ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t + 1 ) ] ) );
		const float* c = at ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t + 2 ) ] ) );
		float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float w [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float n [ 3 ] = { u [ 1 ] * w [ 2 ] - u [ 2 ] * w [ 1 ], u [ 2 ] * w [ 0 ] - u [ 0 ] * w [ 2 ], u [ 0 ] * w [ 1 ] - u [ 1 ] * w [ 0 ] };
		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			normals.push ( length > 1e-12f ? n [ k ] / length : 0.0f );

		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t p = static_cast < uint64_t > ( weld [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ] );
			uint64_t q = static_cast < uint64_t > ( weld [ mesh.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ] );

			if ( p == q )
				continue;

			keys.push ( p < q ? ( p << 32 ) | q : ( q << 32 ) | p );
			owners.push ( t + k );
			record.push ( record.count ( ) );

		}

	}

	base::sort ( record.data ( ), record.count ( ), [ & ] ( int32_t a, int32_t b ) { return keys [ static_cast < size_t > ( a ) ] < keys [ static_cast < size_t > ( b ) ]; } );

	float limit = math::cos ( math::radians ( base::clamp ( angle, 0.0f, 180.0f ) ) );

	for ( int32_t i = 0; i < record.count ( ); ) {

		int32_t j = i;

		while ( j < record.count ( ) && keys [ static_cast < size_t > ( record [ static_cast < size_t > ( j ) ] ) ] == keys [ static_cast < size_t > ( record [ static_cast < size_t > ( i ) ] ) ] )
			j++;

		int32_t first = owners [ static_cast < size_t > ( record [ static_cast < size_t > ( i ) ] ) ];
		bool wanted = every;

		if ( !wanted && j - i == 2 ) {

			int32_t second = owners [ static_cast < size_t > ( record [ static_cast < size_t > ( i + 1 ) ] ) ];
			const float* n = normals.data ( ) + static_cast < size_t > ( first / 3 ) * 3;
			const float* m = normals.data ( ) + static_cast < size_t > ( second / 3 ) * 3;

			wanted = n [ 0 ] * m [ 0 ] + n [ 1 ] * m [ 1 ] + n [ 2 ] * m [ 2 ] < limit;

		}

		if ( wanted ) {

			int32_t t = first / 3 * 3;
			int32_t k = first % 3;
			const float* a = at ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t + k ) ] ) );
			const float* b = at ( static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ) );

			for ( int32_t c = 0; c < 3; c++ )
				ends.push ( a [ c ] );

			for ( int32_t c = 0; c < 3; c++ )
				ends.push ( b [ c ] );

		}

		i = j;

	}

}

bool models::editor::object_base_mesh ( int32_t object, assets::mod_mesh& out ) {

	out = assets::mod_mesh ( );

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];

	if ( item.generator.kind != generator_kind::NONE )
		return generator_mesh ( object, out, nullptr );

	geometry_mesh ( *scene_geometry ( item ), out );

	return !out.triangles.empty ( );

}

bool models::editor::model_edge_marks ( const wchar_t* op, const wchar_t* name, const wchar_t* kind, double value, double angle, const wchar_t* edges, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	scene_ref ref = scene_find ( name );

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Give a scene object name." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];
	scene_object& owner = const_cast < scene_object& > ( *scene_geometry ( item ) );

	if ( !item.library.empty ( ) ) {

		note.add ( item.name.get ( ) ).add ( L" is linked; make it local before marking its edges." );

		return false;

	}

	int32_t picked = kind && *kind ? find_edge_weight_kind ( kind ) : -1;
	int32_t slot = picked == 1 ? assets::edge_mark_bevel : assets::edge_mark_crease;

	if ( kind && *kind && picked < 0 ) {

		note.add ( L"Weights are crease or bevel." );

		return false;

	}

	auto summary = [ & ] ( ) {

		note.add ( item.name.get ( ) ).add ( L" has " ).number ( assets::count_edge_marks ( owner.edge_marks, assets::edge_mark_crease ) ).add ( L" crease and " ).number ( assets::count_edge_marks ( owner.edge_marks, assets::edge_mark_bevel ) ).add ( L" bevel edges" );

	};

	if ( base::same_text ( verb, L"list" ) ) {

		summary ( );

		for ( int32_t m = 0; m + assets::edge_mark_stride <= owner.edge_marks.count ( ) && m < assets::edge_mark_stride * 40; m += assets::edge_mark_stride ) {

			const float* e = owner.edge_marks.data ( ) + m;

			note.add ( L"\n" ).fixed ( e [ 0 ], 2 ).add ( L" " ).fixed ( e [ 1 ], 2 ).add ( L" " ).fixed ( e [ 2 ], 2 ).add ( L" to " ).fixed ( e [ 3 ], 2 ).add ( L" " ).fixed ( e [ 4 ], 2 ).add ( L" " ).fixed ( e [ 5 ], 2 ).add ( L": crease " ).fixed ( e [ 6 ], 2 ).add ( L", bevel " ).fixed ( e [ 7 ], 2 );

		}

		return true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		if ( picked < 0 )
			owner.edge_marks.clear ( );
		else
			for ( int32_t m = owner.edge_marks.count ( ) - assets::edge_mark_stride; m >= 0; m -= assets::edge_mark_stride ) {

				const float* e = owner.edge_marks.data ( ) + m;

				assets::set_edge_mark ( owner.edge_marks, e, e + 3, slot, 0.0f );

			}

		model_scene_revision++;
		summary ( );

		return true;

	}

	bool sharp = base::same_text ( verb, L"sharp" );
	bool every = base::same_text ( verb, L"all" );
	bool listed = base::same_text ( verb, L"edges" );
	bool chosen = base::same_text ( verb, L"selected" );

	if ( !sharp && !every && !listed && !chosen ) {

		note.add ( L"Edge weight ops: list, sharp, all, edges, selected, clear." );

		return false;

	}

	base::list < float > ends;

	if ( chosen ) {

		scene_matrix into;

		if ( !base::same_text ( model_editing_object.get ( ), item.name.get ( ) ) || !editing_world_inverse ( into ) ) {

			note.add ( L"Open " ).add ( item.name.get ( ) ).add ( L" for editing (Edit mesh), click its edges in edge mode, then give them the weight." );

			return false;

		}

		if ( !selected_edges ( model_mesh, model_selection, into, ends ) ) {

			note.add ( L"No edges are selected: click edges in the viewport in edge mode, Shift+click for more." );

			return false;

		}

	} else if ( listed ) {

		for ( const wchar_t* at = edges ? edges : L""; *at; ) {

			wchar_t piece [ 48 ] = { };
			int32_t n = 0;
			double parsed = 0.0;

			while ( *at == L' ' || *at == L',' || *at == L';' )
				at++;

			while ( *at && *at != L' ' && *at != L',' && *at != L';' && n < 47 )
				piece [ n++ ] = *at++;

			if ( n && base::parse_real ( piece, parsed ) )
				ends.push ( static_cast < float > ( parsed ) );

		}

		if ( ends.empty ( ) || ends.count ( ) % 6 ) {

			note.add ( L"Give edges as six numbers each: ax ay az bx by bz, in the object's own space." );

			return false;

		}

	} else {

		assets::mod_mesh base_mesh;

		if ( !object_base_mesh ( ref.index, base_mesh ) ) {

			note.add ( item.name.get ( ) ).add ( L" has no triangles to mark." );

			return false;

		}

		mesh_edges_over ( base_mesh, static_cast < float > ( angle > 0.0 ? angle : 30.0 ), every, ends );

	}

	float weight = static_cast < float > ( base::clamp ( value, 0.0, 1.0 ) );

	for ( int32_t e = 0; e + 5 < ends.count ( ); e += 6 )
		assets::set_edge_mark ( owner.edge_marks, ends.data ( ) + e, ends.data ( ) + e + 3, slot, weight );

	model_scene_revision++;
	note.add ( L"Set " ).add ( edge_weight_names [ picked < 0 ? 0 : picked ] ).add ( L" " ).fixed ( weight, 2 ).add ( L" on " ).number ( ends.count ( ) / 6 ).add ( L" edges. " );
	summary ( );

	return true;

}