#include "assets/mesh_coarsen/mesh_coarsen.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void assets::coarsen_fans ( const base::list < uint32_t >& triangles, int32_t vertex_count, coarsen_fan& out ) {

	int32_t face_count = triangles.count ( ) / 3;

	out.first.clear ( );
	out.faces.clear ( );
	out.first.fill ( static_cast < size_t > ( vertex_count + 1 ), 0 );

	for ( int32_t i = 0; i < face_count * 3; i++ )
		if ( triangles [ static_cast < size_t > ( i ) ] < static_cast < uint32_t > ( vertex_count ) )
			out.first [ static_cast < size_t > ( triangles [ static_cast < size_t > ( i ) ] ) + 1 ]++;

	for ( int32_t v = 0; v < vertex_count; v++ )
		out.first [ static_cast < size_t > ( v ) + 1 ] += out.first [ static_cast < size_t > ( v ) ];

	base::list < int32_t > cursor = out.first;

	out.faces.fill ( static_cast < size_t > ( out.first [ static_cast < size_t > ( vertex_count ) ] ), 0 );

	for ( int32_t i = 0; i < face_count * 3; i++ ) {

		uint32_t v = triangles [ static_cast < size_t > ( i ) ];

		if ( v < static_cast < uint32_t > ( vertex_count ) )
			out.faces [ static_cast < size_t > ( cursor [ v ]++ ) ] = i / 3;

	}

}

bool assets::coarsen_allowed ( const topology_mesh& mesh, const base::list < uint32_t >& triangles, const coarsen_fan& fan, uint32_t keep, uint32_t gone ) {

	int32_t shared_faces = 0;
	int32_t open_edges = 0;
	uint32_t opposite [ 4 ] = { };
	const float* to = mesh.positions.data ( ) + static_cast < size_t > ( keep ) * 3;

	for ( int32_t i = fan.first [ gone ]; i < fan.first [ gone + 1 ]; i++ ) {

		const uint32_t* corner = triangles.data ( ) + static_cast < size_t > ( fan.faces [ static_cast < size_t > ( i ) ] ) * 3;
		bool has_keep = corner [ 0 ] == keep || corner [ 1 ] == keep || corner [ 2 ] == keep;

		if ( has_keep ) {

			if ( shared_faces >= 2 )
				return false;

			for ( int32_t k = 0; k < 3; k++ )
				if ( corner [ k ] != keep && corner [ k ] != gone )
					opposite [ shared_faces ] = corner [ k ];

			shared_faces++;

			continue;

		}

		float before [ 3 ] [ 3 ];
		float after [ 3 ] [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t axis = 0; axis < 3; axis++ ) {

				before [ k ] [ axis ] = mesh.positions [ static_cast < size_t > ( corner [ k ] ) * 3 + axis ];
				after [ k ] [ axis ] = corner [ k ] == gone ? to [ axis ] : before [ k ] [ axis ];

			}

		float was [ 3 ];
		float now [ 3 ];

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			float ( *p ) [ 3 ] = pass ? after : before;
			float* n = pass ? now : was;
			float e1 [ 3 ] = { p [ 1 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 1 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 1 ] [ 2 ] - p [ 0 ] [ 2 ] };
			float e2 [ 3 ] = { p [ 2 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 2 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 2 ] [ 2 ] - p [ 0 ] [ 2 ] };

			n [ 0 ] = e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ];
			n [ 1 ] = e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ];
			n [ 2 ] = e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ];

		}

		float was_length = math::sqrt ( was [ 0 ] * was [ 0 ] + was [ 1 ] * was [ 1 ] + was [ 2 ] * was [ 2 ] );
		float now_length = math::sqrt ( now [ 0 ] * now [ 0 ] + now [ 1 ] * now [ 1 ] + now [ 2 ] * now [ 2 ] );

		if ( now_length < 1e-12f || now_length < was_length * 0.05f )
			return false;

		if ( was [ 0 ] * now [ 0 ] + was [ 1 ] * now [ 1 ] + was [ 2 ] * now [ 2 ] < coarsen_turn_limit * was_length * now_length )
			return false;

	}

	if ( shared_faces != 2 )
		return false;

	for ( int32_t i = fan.first [ gone ]; i < fan.first [ gone + 1 ]; i++ ) {

		const uint32_t* corner = triangles.data ( ) + static_cast < size_t > ( fan.faces [ static_cast < size_t > ( i ) ] ) * 3;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t other = corner [ k ];

			if ( other == gone || other == keep || other == opposite [ 0 ] || other == opposite [ 1 ] )
				continue;

			for ( int32_t j = fan.first [ keep ]; j < fan.first [ keep + 1 ]; j++ ) {

				const uint32_t* theirs = triangles.data ( ) + static_cast < size_t > ( fan.faces [ static_cast < size_t > ( j ) ] ) * 3;

				if ( theirs [ 0 ] == other || theirs [ 1 ] == other || theirs [ 2 ] == other )
					return false;

			}

		}

	}

	for ( int32_t i = fan.first [ gone ]; i < fan.first [ gone + 1 ]; i++ ) {

		const uint32_t* corner = triangles.data ( ) + static_cast < size_t > ( fan.faces [ static_cast < size_t > ( i ) ] ) * 3;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t other = corner [ k ];

			if ( other == gone )
				continue;

			int32_t uses = 0;

			for ( int32_t j = fan.first [ gone ]; j < fan.first [ gone + 1 ]; j++ ) {

				const uint32_t* theirs = triangles.data ( ) + static_cast < size_t > ( fan.faces [ static_cast < size_t > ( j ) ] ) * 3;

				uses += theirs [ 0 ] == other || theirs [ 1 ] == other || theirs [ 2 ] == other ? 1 : 0;

			}

			open_edges += uses == 2 ? 0 : 1;

		}

	}

	return open_edges == 0;

}

int32_t assets::coarsen_edges ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, float shortest, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	base::list < uint32_t > triangles = mesh.triangles;
	int32_t collapsed = 0;

	auto picked = [ & ] ( uint32_t v ) { return v < static_cast < uint32_t > ( vertices.count ( ) ) && vertices [ v ]; };

	for ( int32_t pass = 0; pass < coarsen_pass_limit && shortest > 0.0f; pass++ ) {

		coarsen_fan fan;
		base::list < uint8_t > locked;
		base::list < int32_t > into;
		int32_t face_count = triangles.count ( ) / 3;
		int32_t before = collapsed;

		coarsen_fans ( triangles, mesh.vertex_count, fan );
		locked.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

		for ( int32_t v = 0; v < mesh.vertex_count; v++ )
			into.push ( v );

		for ( int32_t f = 0; f < face_count; f++ )
			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t a = triangles [ static_cast < size_t > ( f * 3 + k ) ];
				uint32_t b = triangles [ static_cast < size_t > ( f * 3 + ( k + 1 ) % 3 ) ];

				if ( a == b || a >= static_cast < uint32_t > ( mesh.vertex_count ) || b >= static_cast < uint32_t > ( mesh.vertex_count ) || !picked ( a ) || !picked ( b ) || locked [ a ] || locked [ b ] )
					continue;

				float d [ 3 ];

				for ( int32_t axis = 0; axis < 3; axis++ )
					d [ axis ] = mesh.positions [ static_cast < size_t > ( a ) * 3 + axis ] - mesh.positions [ static_cast < size_t > ( b ) * 3 + axis ];

				if ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] >= shortest * shortest )
					continue;

				uint32_t keep = a;
				uint32_t gone = b;

				if ( !coarsen_allowed ( mesh, triangles, fan, keep, gone ) ) {

					keep = b;
					gone = a;

					if ( !coarsen_allowed ( mesh, triangles, fan, keep, gone ) )
						continue;

				}

				into [ gone ] = static_cast < int32_t > ( keep );
				collapsed++;

				uint32_t ends [ 2 ] = { keep, gone };

				for ( uint32_t end : ends )
					for ( int32_t i = fan.first [ end ]; i < fan.first [ end + 1 ]; i++ )
						for ( int32_t c = 0; c < 3; c++ )
							locked [ triangles [ static_cast < size_t > ( fan.faces [ static_cast < size_t > ( i ) ] * 3 + c ) ] ] = 1;

			}

		if ( collapsed == before )
			break;

		base::list < uint32_t > kept;

		for ( int32_t f = 0; f < face_count; f++ ) {

			uint32_t corner [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				corner [ k ] = static_cast < uint32_t > ( into [ triangles [ static_cast < size_t > ( f * 3 + k ) ] ] );

			if ( corner [ 0 ] == corner [ 1 ] || corner [ 1 ] == corner [ 2 ] || corner [ 0 ] == corner [ 2 ] )
				continue;

			for ( uint32_t value : corner )
				kept.push ( value );

		}

		triangles = static_cast < base::list < uint32_t >&& > ( kept );

	}

	if ( !collapsed ) {

		problem = base::text ( L"no selected edge shorter than the amount can be collapsed without folding or opening the surface" );

		return 0;

	}

	out.triangles = static_cast < base::list < uint32_t >&& > ( triangles );

	return collapsed;

}