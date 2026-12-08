#include "assets/poly_bevel/poly_bevel.h"
#include "assets/mesh_ops/mesh_ops.h"
#include "base/math/math.h"
#include "base/sort/sort.h"

void assets::bevel_steps ( float inset, float height, int32_t segments, float* insets, float* heights ) {

	float previous_inset = 0.0f;
	float previous_height = 0.0f;

	for ( int32_t i = 1; i <= segments; i++ ) {

		float angle = static_cast < float > ( i ) * 1.5707963f / static_cast < float > ( segments );
		float total_inset = inset * ( 1.0f - math::cos ( angle ) );
		float total_height = height * math::sin ( angle );

		insets [ i - 1 ] = 1.0f - ( 1.0f - total_inset ) / ( 1.0f - previous_inset );
		heights [ i - 1 ] = total_height - previous_height;
		previous_inset = total_inset;
		previous_height = total_height;

	}

}

int32_t assets::bevel_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, float inset, float height, int32_t segments, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	if ( segments < 1 || segments > bevel_segment_limit ) {

		problem = base::text ( L"bevel segments must be between 1 and 16" );

		return 0;

	}

	if ( !( inset >= 0.0f && inset < 1.0f ) ) {

		problem = base::text ( L"the bevel width must be a fraction from 0 to below 1" );

		return 0;

	}

	base::list < int32_t > canon;
	base::list < uint64_t > all_edges;
	base::list < uint64_t > picked_edges;

	canonical_vertices ( mesh, canon );

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t a = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + k ) ] ) ];
			int32_t b = canon [ static_cast < size_t > ( mesh.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ) ];

			if ( a == b )
				continue;

			all_edges.push ( edge_key ( a, b ) );

			if ( t / 3 < faces.count ( ) && faces [ static_cast < size_t > ( t / 3 ) ] )
				picked_edges.push ( edge_key ( a, b ) );

		}

	base::sort ( all_edges.data ( ), all_edges.count ( ), [ ] ( uint64_t x, uint64_t y ) { return x < y; } );

	for ( uint64_t key : picked_edges ) {

		int32_t low = 0;
		int32_t high = all_edges.count ( );

		while ( low < high ) {

			int32_t middle = ( low + high ) / 2;

			if ( all_edges [ static_cast < size_t > ( middle ) ] < key )
				low = middle + 1;
			else
				high = middle;

		}

		int32_t uses = 0;

		for ( int32_t i = low; i < all_edges.count ( ) && all_edges [ static_cast < size_t > ( i ) ] == key; i++ )
			uses++;

		if ( uses > 2 ) {

			problem = base::text ( L"the selection touches an edge shared by more than two faces" );

			return 0;

		}

	}

	float insets [ bevel_segment_limit ];
	float heights [ bevel_segment_limit ];

	bevel_steps ( inset, height, segments, insets, heights );

	topology_mesh work = mesh;
	int32_t made = 0;

	for ( int32_t s = 0; s < segments; s++ ) {

		topology_edit step;
		int32_t result = extrude_faces ( work, faces, heights [ s ], insets [ s ], true, step );

		if ( !result ) {

			problem = base::text ( L"select whole faces to bevel" );

			return 0;

		}

		made += result;

		for ( int32_t source : step.sources ) {

			int32_t original = source < mesh.vertex_count ? source : out.sources [ static_cast < size_t > ( source - mesh.vertex_count ) ];

			out.sources.push ( original );

		}

		for ( float value : step.positions ) {

			out.positions.push ( value );
			work.positions.push ( value );

		}

		work.vertex_count += step.sources.count ( );
		work.triangles = step.triangles;

	}

	out.triangles = work.triangles;

	return made;

}