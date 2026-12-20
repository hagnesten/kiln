#include "editor/tools/element_pick/element_pick.h"
#include "editor/tools/selection/selection.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "assets/select_modes/select_modes.h"
#include "base/sort/sort.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

int32_t models::selected_edges ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, const scene_matrix& into, base::list < float >& ends ) {

	base::list < uint8_t > marked;
	base::list < uint64_t > seen;
	int32_t total = mesh.vertices.count ( );

	ends.clear ( );
	marked.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t v : selection )
		if ( v >= 0 && v < total )
			marked [ static_cast < size_t > ( v ) ] = 1;

	for ( int32_t i = 0; i + 2 < mesh.indices.count ( ); i += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = mesh.indices [ static_cast < size_t > ( i + k ) ];
			uint32_t b = mesh.indices [ static_cast < size_t > ( i + ( k + 1 ) % 3 ) ];

			if ( a >= static_cast < uint32_t > ( total ) || b >= static_cast < uint32_t > ( total ) || !marked [ a ] || !marked [ b ] )
				continue;

			seen.push ( a < b ? ( static_cast < uint64_t > ( a ) << 32 ) | b : ( static_cast < uint64_t > ( b ) << 32 ) | a );

		}

	base::sort ( seen.data ( ), seen.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t edges = 0;

	for ( int32_t s = 0; s < seen.count ( ); s++ ) {

		if ( s && seen [ static_cast < size_t > ( s ) ] == seen [ static_cast < size_t > ( s - 1 ) ] )
			continue;

		uint32_t corners [ 2 ] = { static_cast < uint32_t > ( seen [ static_cast < size_t > ( s ) ] >> 32 ), static_cast < uint32_t > ( seen [ static_cast < size_t > ( s ) ] & 0xFFFFFFFFull ) };

		for ( uint32_t corner : corners ) {

			const float* p = mesh.vertices [ corner ].position;
			float source [ 3 ] = { p [ 0 ], -p [ 2 ], p [ 1 ] };
			float local [ 3 ];

			matrix_point ( into, source, local );

			for ( float value : local )
				ends.push ( value );

		}

		edges++;

	}

	return edges;

}

int32_t models::selected_faces ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, const scene_matrix& into, base::list < float >& centers ) {

	base::list < uint8_t > marked;
	int32_t total = mesh.vertices.count ( );
	int32_t faces = 0;

	centers.clear ( );
	marked.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t v : selection )
		if ( v >= 0 && v < total )
			marked [ static_cast < size_t > ( v ) ] = 1;

	for ( int32_t i = 0; i + 2 < mesh.indices.count ( ); i += 3 ) {

		float sum [ 3 ] = { };
		bool all = true;

		for ( int32_t k = 0; k < 3 && all; k++ ) {

			uint32_t corner = mesh.indices [ static_cast < size_t > ( i + k ) ];

			all = corner < static_cast < uint32_t > ( total ) && marked [ corner ];

			if ( !all )
				break;

			const float* p = mesh.vertices [ corner ].position;

			sum [ 0 ] += p [ 0 ] / 3.0f;
			sum [ 1 ] -= p [ 2 ] / 3.0f;
			sum [ 2 ] += p [ 1 ] / 3.0f;

		}

		if ( !all )
			continue;

		float local [ 3 ];

		matrix_point ( into, sum, local );

		for ( float value : local )
			centers.push ( value );

		faces++;

	}

	return faces;

}

int32_t models::match_faces ( const assets::mod_mesh& mesh, const base::list < float >& centers, base::list < int32_t >& faces ) {

	int32_t count = mesh.triangles.count ( ) / 3;
	int32_t points = mesh.positions.count ( ) / 3;
	base::list < float > own;
	base::list < int32_t > order;
	base::list < uint8_t > taken;
	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	faces.clear ( );

	for ( int32_t f = 0; f < count; f++ ) {

		float sum [ 3 ] = { };
		bool valid = true;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t corner = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];

			valid = valid && corner < static_cast < uint32_t > ( points );

			for ( int32_t c = 0; valid && c < 3; c++ ) {

				float value = mesh.positions [ static_cast < size_t > ( corner ) * 3 + static_cast < size_t > ( c ) ];

				sum [ c ] += value / 3.0f;
				low [ c ] = base::min ( low [ c ], value );
				high [ c ] = base::max ( high [ c ], value );

			}

		}

		for ( float value : sum )
			own.push ( valid ? value : 1e30f );

		order.push ( f );

	}

	float extent = 0.0f;

	for ( int32_t c = 0; c < 3; c++ )
		extent = base::max ( extent, high [ c ] - low [ c ] );

	float reach = base::max ( extent * element_match_share, 1e-4f );

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) { return own [ static_cast < size_t > ( a ) * 3 ] < own [ static_cast < size_t > ( b ) * 3 ]; } );
	taken.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t q = 0; q + 2 < centers.count ( ); q += 3 ) {

		const float* want = centers.data ( ) + q;
		int32_t lo = 0;
		int32_t hi = order.count ( );

		while ( lo < hi ) {

			int32_t middle = ( lo + hi ) / 2;

			if ( own [ static_cast < size_t > ( order [ static_cast < size_t > ( middle ) ] ) * 3 ] < want [ 0 ] - reach )
				lo = middle + 1;
			else
				hi = middle;

		}

		int32_t best = -1;
		float best_distance = reach * reach;

		for ( int32_t i = lo; i < order.count ( ); i++ ) {

			int32_t f = order [ static_cast < size_t > ( i ) ];
			const float* have = own.data ( ) + static_cast < size_t > ( f ) * 3;

			if ( have [ 0 ] > want [ 0 ] + reach )
				break;

			float d = ( have [ 0 ] - want [ 0 ] ) * ( have [ 0 ] - want [ 0 ] ) + ( have [ 1 ] - want [ 1 ] ) * ( have [ 1 ] - want [ 1 ] ) + ( have [ 2 ] - want [ 2 ] ) * ( have [ 2 ] - want [ 2 ] );

			if ( d <= best_distance ) {

				best_distance = d;
				best = f;

			}

		}

		if ( best >= 0 && !taken [ static_cast < size_t > ( best ) ] ) {

			taken [ static_cast < size_t > ( best ) ] = 1;
			faces.push ( best );

		}

	}

	return faces.count ( );

}

bool models::editor::editing_world_inverse ( scene_matrix& out ) {

	if ( model_editing_object.empty ( ) )
		return false;

	return matrix_invert ( model_editing_world, out );

}

bool models::editor::element_click ( math::vec2 at, math::rect view, bool add, base::writer& note ) {

	float origin [ 3 ];
	float direction [ 3 ];

	if ( !model_open || !screen_ray ( at, view, origin, direction ) )
		return false;

	int32_t total = model_mesh.vertices.count ( );
	int32_t hit_first = -1;
	float best = 1e30f;

	for ( const assets::model_part& part : model_mesh.parts ) {

		if ( !( part.lod_mask & 1u ) )
			continue;

		for ( uint32_t i = part.first_index; i + 2 < part.first_index + part.index_count && i + 2 < static_cast < uint32_t > ( model_mesh.indices.count ( ) ); i += 3 ) {

			uint32_t a = model_mesh.indices [ i ];
			uint32_t b = model_mesh.indices [ i + 1 ];
			uint32_t c = model_mesh.indices [ i + 2 ];

			if ( a >= static_cast < uint32_t > ( total ) || b >= static_cast < uint32_t > ( total ) || c >= static_cast < uint32_t > ( total ) )
				continue;

			float t = math::ray_triangle ( origin, direction, model_mesh.vertices [ a ].position, model_mesh.vertices [ b ].position, model_mesh.vertices [ c ].position );

			if ( t > 0.0f && t < best ) {

				best = t;
				hit_first = static_cast < int32_t > ( i );

			}

		}

	}

	base::list < int32_t > picked;
	const wchar_t* what = model_select_mode == assets::select_face ? L"face" : model_select_mode == assets::select_edge ? L"edge" : L"vertex";

	if ( hit_first >= 0 ) {

		uint32_t corners [ 3 ] = { model_mesh.indices [ static_cast < size_t > ( hit_first ) ], model_mesh.indices [ static_cast < size_t > ( hit_first + 1 ) ], model_mesh.indices [ static_cast < size_t > ( hit_first + 2 ) ] };
		math::vec2 screen [ 3 ];
		bool shown = true;

		for ( int32_t k = 0; k < 3; k++ )
			shown = stage::project_point ( model_frame, view, model_mesh.vertices [ corners [ k ] ].position, screen [ k ] ) && shown;

		if ( model_select_mode == assets::select_face || !shown ) {

			for ( uint32_t corner : corners )
				picked.push ( static_cast < int32_t > ( corner ) );

		} else if ( model_select_mode == assets::select_edge ) {

			int32_t side = 0;
			float nearest = 1e30f;

			for ( int32_t k = 0; k < 3; k++ ) {

				float d = math::segment_distance ( at, screen [ k ], screen [ ( k + 1 ) % 3 ] );

				if ( d < nearest ) {

					nearest = d;
					side = k;

				}

			}

			picked.push ( static_cast < int32_t > ( corners [ side ] ) );
			picked.push ( static_cast < int32_t > ( corners [ ( side + 1 ) % 3 ] ) );

		} else {

			int32_t closest = 0;
			float nearest = 1e30f;

			for ( int32_t k = 0; k < 3; k++ ) {

				float d = math::sqrt ( ( screen [ k ].x - at.x ) * ( screen [ k ].x - at.x ) + ( screen [ k ].y - at.y ) * ( screen [ k ].y - at.y ) );

				if ( d < nearest ) {

					nearest = d;
					closest = k;

				}

			}

			picked.push ( static_cast < int32_t > ( corners [ closest ] ) );

		}

	} else if ( model_select_mode == assets::select_vertex ) {

		int32_t closest = -1;
		float nearest = element_pick_pixels;

		for ( int32_t v = 0; v < total; v++ ) {

			math::vec2 screen;

			if ( !stage::project_point ( model_frame, view, model_mesh.vertices [ static_cast < size_t > ( v ) ].position, screen ) )
				continue;

			float d = math::sqrt ( ( screen.x - at.x ) * ( screen.x - at.x ) + ( screen.y - at.y ) * ( screen.y - at.y ) );

			if ( d < nearest ) {

				nearest = d;
				closest = v;

			}

		}

		if ( closest >= 0 )
			picked.push ( closest );

	}

	if ( picked.empty ( ) ) {

		if ( add || model_selection.empty ( ) )
			return false;

		model_selection.clear ( );
		note.add ( L"Nothing under the pointer; the selection is cleared" );
		redraw ( 2 );

		return true;

	}

	int32_t chosen = picked.count ( );

	for ( int32_t k = 0; k < chosen; k++ ) {

		const float* p = model_mesh.vertices [ static_cast < size_t > ( picked [ static_cast < size_t > ( k ) ] ) ].position;

		for ( int32_t v = 0; v < total; v++ ) {

			const float* q = model_mesh.vertices [ static_cast < size_t > ( v ) ].position;

			if ( v != picked [ static_cast < size_t > ( k ) ] && p [ 0 ] == q [ 0 ] && p [ 1 ] == q [ 1 ] && p [ 2 ] == q [ 2 ] )
				picked.push ( v );

		}

	}

	sort_unique ( picked );
	assets::filter_selection ( model_mesh.indices.data ( ), model_mesh.indices.count ( ), model_mesh.vertices.count ( ), model_select_mode, picked );

	bool all_in = add && !picked.empty ( );

	for ( int32_t v : picked ) {

		bool found = false;

		for ( int32_t s : model_selection )
			found = found || s == v;

		all_in = all_in && found;

	}

	if ( all_in ) {

		base::list < int32_t > kept;

		for ( int32_t s : model_selection ) {

			bool dropped = false;

			for ( int32_t v : picked )
				dropped = dropped || s == v;

			if ( !dropped )
				kept.push ( s );

		}

		model_selection = kept;
		note.add ( L"Let go of a " ).add ( what );

	} else {

		if ( !add )
			model_selection.clear ( );

		for ( int32_t v : picked )
			model_selection.push ( v );

		note.add ( add ? L"Added a " : L"Picked a " ).add ( what );

	}

	assets::filter_selection ( model_mesh.indices.data ( ), model_mesh.indices.count ( ), model_mesh.vertices.count ( ), model_select_mode, model_selection );
	sort_unique ( model_selection );
	note.add ( L" of " ).add ( model_editing_object.empty ( ) ? L"the model" : model_editing_object.get ( ) ).add ( L"; " ).number ( model_selection.count ( ) ).add ( L" vertices selected" );
	redraw ( 2 );

	return true;

}