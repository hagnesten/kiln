#include "assets/mesh_tools/mesh_tools.h"
#include "assets/mesh_ops/mesh_ops.h"
#include "assets/poly_loops/poly_loops.h"
#include "base/sort/sort.h"
#include "base/math/math.h"

void assets::add_blended_vertex ( topology_edit& out, int32_t source, const float* position, int32_t with, float weight, int32_t third, float third_weight ) {

	out.sources.push ( source );

	for ( int32_t k = 0; k < 3; k++ )
		out.positions.push ( position [ k ] );

	out.blend_with.push ( with < 0 ? source : with );
	out.blend_weight.push ( with < 0 ? 0.0f : weight );
	out.blend_third.push ( third < 0 ? source : third );
	out.blend_third_weight.push ( third < 0 ? 0.0f : third_weight );

}

void assets::vertex_neighbors ( const topology_mesh& mesh, const base::list < int32_t >& canon, base::list < int32_t >& starts, base::list < int32_t >& links ) {

	base::list < uint64_t > pairs;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t a = canon [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ];
			int32_t b = canon [ mesh.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ];

			if ( a == b )
				continue;

			pairs.push ( static_cast < uint64_t > ( static_cast < uint32_t > ( a ) ) << 32 | static_cast < uint32_t > ( b ) );
			pairs.push ( static_cast < uint64_t > ( static_cast < uint32_t > ( b ) ) << 32 | static_cast < uint32_t > ( a ) );

		}

	base::sort ( pairs.data ( ), pairs.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );
	starts.clear ( );
	links.clear ( );
	starts.fill ( static_cast < size_t > ( mesh.vertex_count + 1 ), 0 );

	for ( int32_t i = 0; i < pairs.count ( ); i++ ) {

		if ( i > 0 && pairs [ static_cast < size_t > ( i ) ] == pairs [ static_cast < size_t > ( i - 1 ) ] )
			continue;

		int32_t from = static_cast < int32_t > ( pairs [ static_cast < size_t > ( i ) ] >> 32 );

		starts [ static_cast < size_t > ( from + 1 ) ]++;
		links.push ( static_cast < int32_t > ( pairs [ static_cast < size_t > ( i ) ] & 0xFFFFFFFFu ) );

	}

	for ( int32_t v = 0; v < mesh.vertex_count; v++ )
		starts [ static_cast < size_t > ( v + 1 ) ] += starts [ static_cast < size_t > ( v ) ];

}

int32_t assets::poke_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, topology_edit& out ) {

	out = topology_edit ( );

	int32_t poked = 0;
	int32_t face_count = mesh.triangles.count ( ) / 3;

	for ( int32_t f = 0; f < face_count; f++ ) {

		const uint32_t* corner = mesh.triangles.data ( ) + f * 3;

		if ( f >= faces.count ( ) || !faces [ static_cast < size_t > ( f ) ] ) {

			for ( int32_t k = 0; k < 3; k++ )
				out.triangles.push ( corner [ k ] );

			continue;

		}

		float center [ 3 ] = { };

		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t k = 0; k < 3; k++ )
				center [ k ] += mesh.positions [ static_cast < size_t > ( corner [ c ] * 3 + k ) ] / 3.0f;

		uint32_t middle = static_cast < uint32_t > ( mesh.vertex_count + out.sources.count ( ) );

		add_blended_vertex ( out, static_cast < int32_t > ( corner [ 0 ] ), center, static_cast < int32_t > ( corner [ 1 ] ), 1.0f / 3.0f, static_cast < int32_t > ( corner [ 2 ] ), 1.0f / 3.0f );

		for ( int32_t c = 0; c < 3; c++ ) {

			out.triangles.push ( corner [ c ] );
			out.triangles.push ( corner [ ( c + 1 ) % 3 ] );
			out.triangles.push ( middle );

		}

		poked++;

	}

	return poked;

}

int32_t assets::collapse_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out ) {

	out = topology_edit ( );

	base::list < int32_t > canon;
	base::list < int32_t > starts;
	base::list < int32_t > links;
	base::list < int32_t > group;
	base::list < int32_t > queue;
	base::list < float > centers;
	base::list < int32_t > sizes;

	canonical_vertices ( mesh, canon );
	vertex_neighbors ( mesh, canon, starts, links );
	group.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );

	base::list < uint8_t > chosen;

	chosen.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

	for ( int32_t v = 0; v < mesh.vertex_count && v < vertices.count ( ); v++ )
		if ( vertices [ static_cast < size_t > ( v ) ] )
			chosen [ static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) ] = 1;

	int32_t groups = 0;

	for ( int32_t c = 0; c < mesh.vertex_count; c++ ) {

		if ( !chosen [ static_cast < size_t > ( c ) ] || group [ static_cast < size_t > ( c ) ] >= 0 )
			continue;

		queue.clear ( );
		queue.push ( c );
		group [ static_cast < size_t > ( c ) ] = groups;

		for ( int32_t q = 0; q < queue.count ( ); q++ ) {

			int32_t at = queue [ static_cast < size_t > ( q ) ];

			for ( int32_t l = starts [ static_cast < size_t > ( at ) ]; l < starts [ static_cast < size_t > ( at + 1 ) ]; l++ ) {

				int32_t next = links [ static_cast < size_t > ( l ) ];

				if ( chosen [ static_cast < size_t > ( next ) ] && group [ static_cast < size_t > ( next ) ] < 0 ) {

					group [ static_cast < size_t > ( next ) ] = groups;
					queue.push ( next );

				}

			}

		}

		groups++;

	}

	if ( !groups )
		return 0;

	centers.fill ( static_cast < size_t > ( groups * 3 ), 0.0f );
	sizes.fill ( static_cast < size_t > ( groups ), 0 );

	for ( int32_t c = 0; c < mesh.vertex_count; c++ ) {

		int32_t g = group [ static_cast < size_t > ( c ) ];

		if ( g < 0 || canon [ static_cast < size_t > ( c ) ] != c )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			centers [ static_cast < size_t > ( g * 3 + k ) ] += mesh.positions [ static_cast < size_t > ( c * 3 + k ) ];

		sizes [ static_cast < size_t > ( g ) ]++;

	}

	for ( int32_t g = 0; g < groups; g++ )
		for ( int32_t k = 0; k < 3; k++ )
			centers [ static_cast < size_t > ( g * 3 + k ) ] /= static_cast < float > ( base::max ( sizes [ static_cast < size_t > ( g ) ], 1 ) );

	base::list < int32_t > moved;

	moved.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );

	for ( int32_t v = 0; v < mesh.vertex_count; v++ ) {

		int32_t g = group [ static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) ];

		if ( g < 0 )
			continue;

		moved [ static_cast < size_t > ( v ) ] = mesh.vertex_count + out.sources.count ( );
		add_blended_vertex ( out, v, centers.data ( ) + g * 3, -1, 0.0f, -1, 0.0f );

	}

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		int32_t ids [ 3 ];
		uint32_t corners [ 3 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t v = mesh.triangles [ static_cast < size_t > ( t + k ) ];

			ids [ k ] = group [ static_cast < size_t > ( canon [ v ] ) ] >= 0 ? -1 - group [ static_cast < size_t > ( canon [ v ] ) ] : canon [ v ];
			corners [ k ] = moved [ v ] >= 0 ? static_cast < uint32_t > ( moved [ v ] ) : v;

		}

		if ( ids [ 0 ] == ids [ 1 ] || ids [ 1 ] == ids [ 2 ] || ids [ 0 ] == ids [ 2 ] )
			continue;

		for ( uint32_t corner : corners )
			out.triangles.push ( corner );

	}

	return groups;

}

int32_t assets::dissolve_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	base::list < int32_t > canon;
	base::list < uint8_t > chosen;
	base::list < uint8_t > border;
	topology_mesh opened;
	int32_t removed = 0;

	canonical_vertices ( mesh, canon );
	chosen.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );
	border.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

	for ( int32_t v = 0; v < mesh.vertex_count && v < vertices.count ( ); v++ )
		if ( vertices [ static_cast < size_t > ( v ) ] )
			chosen [ static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) ] = 1;

	opened.positions = mesh.positions;
	opened.vertex_count = mesh.vertex_count;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		bool touches = false;

		for ( int32_t k = 0; k < 3; k++ )
			touches = touches || chosen [ static_cast < size_t > ( canon [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ] ) ];

		if ( !touches ) {

			for ( int32_t k = 0; k < 3; k++ )
				opened.triangles.push ( mesh.triangles [ static_cast < size_t > ( t + k ) ] );

			continue;

		}

		removed++;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t v = mesh.triangles [ static_cast < size_t > ( t + k ) ];

			if ( !chosen [ static_cast < size_t > ( canon [ v ] ) ] )
				border [ v ] = 1;

		}

	}

	if ( !removed ) {

		problem = base::text ( L"no face uses the selected vertices" );

		return 0;

	}

	if ( fill_holes ( opened, border, out, problem ) <= 0 ) {

		out = topology_edit ( );
		out.triangles = opened.triangles;

	}

	return removed;

}

int32_t assets::connect_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	base::list < int32_t > canon;
	int32_t ends [ 2 ] = { -1, -1 };
	int32_t found = 0;

	canonical_vertices ( mesh, canon );

	for ( int32_t v = 0; v < mesh.vertex_count && v < vertices.count ( ); v++ ) {

		if ( !vertices [ static_cast < size_t > ( v ) ] )
			continue;

		int32_t c = canon [ static_cast < size_t > ( v ) ];

		if ( found > 0 && ( ends [ 0 ] == c || ( found > 1 && ends [ 1 ] == c ) ) )
			continue;

		if ( found < 2 )
			ends [ found ] = c;

		found++;

	}

	if ( found != 2 ) {

		problem = base::text ( L"select exactly two vertices across a face" );

		return 0;

	}

	int32_t face_count = mesh.triangles.count ( ) / 3;

	auto corner_of = [ & ] ( int32_t f, int32_t c ) {

		for ( int32_t k = 0; k < 3; k++ )
			if ( canon [ mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ] == c )
				return k;

		return -1;

	};

	for ( int32_t f = 0; f < face_count; f++ )
		if ( corner_of ( f, ends [ 0 ] ) >= 0 && corner_of ( f, ends [ 1 ] ) >= 0 ) {

			problem = base::text ( L"the two vertices are already joined by an edge" );

			return 0;

		}

	for ( int32_t f = 0; f < face_count; f++ ) {

		int32_t ka = corner_of ( f, ends [ 0 ] );

		if ( ka < 0 )
			continue;

		uint32_t a = mesh.triangles [ static_cast < size_t > ( f * 3 + ka ) ];
		uint32_t x = mesh.triangles [ static_cast < size_t > ( f * 3 + ( ka + 1 ) % 3 ) ];
		uint32_t y = mesh.triangles [ static_cast < size_t > ( f * 3 + ( ka + 2 ) % 3 ) ];

		for ( int32_t g = 0; g < face_count; g++ ) {

			int32_t kb = corner_of ( g, ends [ 1 ] );

			if ( g == f || kb < 0 )
				continue;

			int32_t kx = corner_of ( g, canon [ x ] );
			int32_t ky = corner_of ( g, canon [ y ] );

			if ( kx < 0 || ky < 0 )
				continue;

			uint32_t b = mesh.triangles [ static_cast < size_t > ( g * 3 + kb ) ];

			for ( int32_t t = 0; t < face_count; t++ ) {

				if ( t == f || t == g ) {

					if ( t == f ) {

						out.triangles.push ( a );
						out.triangles.push ( x );
						out.triangles.push ( b );
						out.triangles.push ( a );
						out.triangles.push ( b );
						out.triangles.push ( y );

					}

					continue;

				}

				for ( int32_t k = 0; k < 3; k++ )
					out.triangles.push ( mesh.triangles [ static_cast < size_t > ( t * 3 + k ) ] );

			}

			return 1;

		}

	}

	problem = base::text ( L"the two vertices do not share a quad; connect works across two triangles that form a quad" );

	return 0;

}

int32_t assets::spin_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, float degrees, int32_t axis, int32_t steps, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );
	axis = base::clamp ( axis, 0, 2 );
	steps = base::clamp ( steps, 1, spin_step_limit );

	base::list < int32_t > canon;
	base::list < int32_t > used;
	base::list < uint64_t > edges;
	int32_t face_count = mesh.triangles.count ( ) / 3;
	float normal [ 3 ] = { };
	float centroid [ 3 ] = { };
	int32_t picked = 0;

	canonical_vertices ( mesh, canon );
	used.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );

	for ( int32_t f = 0; f < face_count && f < faces.count ( ); f++ ) {

		if ( !faces [ static_cast < size_t > ( f ) ] )
			continue;

		const uint32_t* c = mesh.triangles.data ( ) + f * 3;
		const float* p0 = mesh.positions.data ( ) + c [ 0 ] * 3;
		const float* p1 = mesh.positions.data ( ) + c [ 1 ] * 3;
		const float* p2 = mesh.positions.data ( ) + c [ 2 ] * 3;
		float u [ 3 ] = { p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] };
		float v [ 3 ] = { p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] };

		normal [ 0 ] += u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ];
		normal [ 1 ] += u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ];
		normal [ 2 ] += u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ];

		for ( int32_t k = 0; k < 3; k++ ) {

			used [ c [ k ] ] = 0;

			for ( int32_t a = 0; a < 3; a++ )
				centroid [ a ] += mesh.positions [ static_cast < size_t > ( c [ k ] * 3 + a ) ] / 3.0f;

			int32_t a = canon [ c [ k ] ];
			int32_t b = canon [ c [ ( k + 1 ) % 3 ] ];

			edges.push ( edge_key ( a, b ) );

		}

		picked++;

	}

	if ( !picked ) {

		problem = base::text ( L"select the faces to spin" );

		return 0;

	}

	for ( int32_t k = 0; k < 3; k++ )
		centroid [ k ] /= static_cast < float > ( picked );

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	bool full = math::abs ( math::abs ( degrees ) - 360.0f ) < 1e-3f;
	int32_t rings = full ? steps : steps + 1;
	base::list < int32_t > members;

	for ( int32_t v = 0; v < mesh.vertex_count; v++ )
		if ( used [ static_cast < size_t > ( v ) ] >= 0 ) {

			used [ static_cast < size_t > ( v ) ] = members.count ( );
			members.push ( v );

		}

	auto rotate = [ & ] ( const float* p, float angle, float* o ) {

		float s = math::sin ( angle );
		float c = math::cos ( angle );
		int32_t i = ( axis + 1 ) % 3;
		int32_t j = ( axis + 2 ) % 3;

		o [ axis ] = p [ axis ];
		o [ i ] = p [ i ] * c - p [ j ] * s;
		o [ j ] = p [ i ] * s + p [ j ] * c;

	};

	float step_angle = degrees * 3.14159265f / 180.0f / static_cast < float > ( steps );
	float ahead [ 3 ];

	rotate ( centroid, step_angle * 0.25f, ahead );

	float sweep = ( ahead [ 0 ] - centroid [ 0 ] ) * normal [ 0 ] + ( ahead [ 1 ] - centroid [ 1 ] ) * normal [ 1 ] + ( ahead [ 2 ] - centroid [ 2 ] ) * normal [ 2 ];
	bool flip = sweep < 0.0f;

	auto ring_index = [ & ] ( int32_t ring, uint32_t v ) {

		if ( ring == 0 || ( full && ring == steps ) )
			return v;

		return static_cast < uint32_t > ( mesh.vertex_count + ( ring - 1 ) * members.count ( ) + used [ v ] );

	};

	for ( int32_t ring = 1; ring < rings; ring++ )
		for ( int32_t m : members ) {

			float turned [ 3 ];

			rotate ( mesh.positions.data ( ) + m * 3, step_angle * static_cast < float > ( ring ), turned );
			add_blended_vertex ( out, m, turned, -1, 0.0f, -1, 0.0f );

		}

	auto push = [ & ] ( uint32_t a, uint32_t b, uint32_t c, bool reverse ) {

		out.triangles.push ( a );
		out.triangles.push ( reverse ? c : b );
		out.triangles.push ( reverse ? b : c );

	};

	for ( int32_t f = 0; f < face_count; f++ ) {

		const uint32_t* c = mesh.triangles.data ( ) + f * 3;
		bool selected = f < faces.count ( ) && faces [ static_cast < size_t > ( f ) ];

		if ( !selected ) {

			push ( c [ 0 ], c [ 1 ], c [ 2 ], false );

			continue;

		}

		if ( !full ) {

			push ( c [ 0 ], c [ 1 ], c [ 2 ], !flip );
			push ( ring_index ( steps, c [ 0 ] ), ring_index ( steps, c [ 1 ] ), ring_index ( steps, c [ 2 ] ), flip );

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t u = c [ k ];
			uint32_t w = c [ ( k + 1 ) % 3 ];
			uint64_t key = edge_key ( canon [ u ], canon [ w ] );
			int32_t at = 0;
			int32_t uses = 0;

			while ( at < edges.count ( ) && edges [ static_cast < size_t > ( at ) ] < key )
				at++;

			while ( at < edges.count ( ) && edges [ static_cast < size_t > ( at ) ] == key ) {

				uses++;
				at++;

			}

			if ( uses != 1 )
				continue;

			for ( int32_t ring = 0; ring < steps; ring++ ) {

				push ( ring_index ( ring, u ), ring_index ( ring, w ), ring_index ( ring + 1, w ), flip );
				push ( ring_index ( ring, u ), ring_index ( ring + 1, w ), ring_index ( ring + 1, u ), flip );

			}

		}

	}

	return steps;

}

int32_t assets::rip_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	base::list < int32_t > canon;
	base::list < uint8_t > chosen;
	int32_t face_count = mesh.triangles.count ( ) / 3;
	int32_t split = 0;

	canonical_vertices ( mesh, canon );
	chosen.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

	for ( int32_t v = 0; v < mesh.vertex_count && v < vertices.count ( ); v++ )
		if ( vertices [ static_cast < size_t > ( v ) ] )
			chosen [ static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) ] = 1;

	for ( uint32_t value : mesh.triangles )
		out.triangles.push ( value );

	for ( int32_t c = 0; c < mesh.vertex_count; c++ ) {

		if ( !chosen [ static_cast < size_t > ( c ) ] || canon [ static_cast < size_t > ( c ) ] != c )
			continue;

		base::list < int32_t > around;
		base::list < int32_t > parent;

		for ( int32_t f = 0; f < face_count; f++ )
			for ( int32_t k = 0; k < 3; k++ )
				if ( canon [ mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ] ] == c ) {

					around.push ( f );
					parent.push ( around.count ( ) - 1 );

					break;

				}

		auto root = [ & ] ( int32_t i ) {

			while ( parent [ static_cast < size_t > ( i ) ] != i )
				i = parent [ static_cast < size_t > ( i ) ] = parent [ static_cast < size_t > ( parent [ static_cast < size_t > ( i ) ] ) ];

			return i;

		};

		for ( int32_t i = 0; i < around.count ( ); i++ )
			for ( int32_t j = i + 1; j < around.count ( ); j++ ) {

				int32_t shared = 0;
				bool cut = false;

				for ( int32_t a = 0; a < 3; a++ )
					for ( int32_t b = 0; b < 3; b++ ) {

						int32_t ca = canon [ mesh.triangles [ static_cast < size_t > ( around [ static_cast < size_t > ( i ) ] * 3 + a ) ] ];
						int32_t cb = canon [ mesh.triangles [ static_cast < size_t > ( around [ static_cast < size_t > ( j ) ] * 3 + b ) ] ];

						if ( ca == cb && ca != c ) {

							shared++;
							cut = cut || chosen [ static_cast < size_t > ( ca ) ];

						}

					}

				if ( shared >= 1 && !cut )
					parent [ static_cast < size_t > ( root ( i ) ) ] = root ( j );

			}

		int32_t first_root = around.empty ( ) ? -1 : root ( 0 );
		base::list < int32_t > roots;
		base::list < int32_t > made_from;
		base::list < int32_t > made_root;
		base::list < int32_t > made_index;

		for ( int32_t i = 0; i < around.count ( ); i++ ) {

			int32_t r = root ( i );

			if ( r == first_root )
				continue;

			bool known = false;

			for ( int32_t seen : roots )
				known = known || seen == r;

			if ( !known )
				roots.push ( r );

			int32_t f = around [ static_cast < size_t > ( i ) ];

			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t v = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];

				if ( canon [ v ] != c )
					continue;

				int32_t index = -1;

				for ( int32_t m = 0; m < made_from.count ( ) && index < 0; m++ )
					if ( made_from [ static_cast < size_t > ( m ) ] == static_cast < int32_t > ( v ) && made_root [ static_cast < size_t > ( m ) ] == r )
						index = made_index [ static_cast < size_t > ( m ) ];

				if ( index < 0 ) {

					index = mesh.vertex_count + out.sources.count ( );
					add_blended_vertex ( out, static_cast < int32_t > ( v ), mesh.positions.data ( ) + v * 3, -1, 0.0f, -1, 0.0f );
					made_from.push ( static_cast < int32_t > ( v ) );
					made_root.push ( r );
					made_index.push ( index );

				}

				out.triangles [ static_cast < size_t > ( f * 3 + k ) ] = static_cast < uint32_t > ( index );

			}

		}

		split += roots.count ( );

	}

	if ( !split )
		problem = base::text ( L"nothing to tear: select a line of at least two connected vertices across the surface" );

	return split;

}

int32_t assets::refine_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, float longest, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	if ( !( longest > 0.0f ) ) {

		problem = base::text ( L"give the longest edge to keep, in units" );

		return 0;

	}

	topology_mesh work;
	base::list < uint8_t > picked;
	base::list < int32_t > origin;
	int32_t splits = 0;
	float limit = longest * longest;

	work.positions = mesh.positions;
	work.triangles = mesh.triangles;
	work.vertex_count = mesh.vertex_count;

	for ( int32_t f = 0; f < mesh.triangles.count ( ) / 3; f++ )
		picked.push ( f < faces.count ( ) && faces [ static_cast < size_t > ( f ) ] ? 1 : 0 );

	for ( int32_t v = 0; v < mesh.vertex_count; v++ )
		origin.push ( v );

	for ( int32_t pass = 0; pass < refine_pass_limit; pass++ ) {

		base::list < int32_t > canon;
		base::list < uint64_t > split_keys;
		int32_t face_count = work.triangles.count ( ) / 3;

		canonical_vertices ( work, canon );

		auto length2 = [ & ] ( uint32_t a, uint32_t b ) {

			const float* p = work.positions.data ( ) + a * 3;
			const float* q = work.positions.data ( ) + b * 3;

			return ( p [ 0 ] - q [ 0 ] ) * ( p [ 0 ] - q [ 0 ] ) + ( p [ 1 ] - q [ 1 ] ) * ( p [ 1 ] - q [ 1 ] ) + ( p [ 2 ] - q [ 2 ] ) * ( p [ 2 ] - q [ 2 ] );

		};

		for ( int32_t f = 0; f < face_count; f++ ) {

			if ( !picked [ static_cast < size_t > ( f ) ] )
				continue;

			const uint32_t* c = work.triangles.data ( ) + f * 3;
			int32_t best = -1;
			float best_length = limit;

			for ( int32_t k = 0; k < 3; k++ ) {

				float l = length2 ( c [ k ], c [ ( k + 1 ) % 3 ] );

				if ( l > best_length ) {

					best_length = l;
					best = k;

				}

			}

			if ( best >= 0 )
				split_keys.push ( edge_key ( canon [ c [ best ] ], canon [ c [ ( best + 1 ) % 3 ] ] ) );

		}

		if ( split_keys.empty ( ) || work.vertex_count >= refine_vertex_limit )
			break;

		base::sort ( split_keys.data ( ), split_keys.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

		auto marked = [ & ] ( uint64_t key ) {

			int32_t low = 0;
			int32_t high = split_keys.count ( );

			while ( low < high ) {

				int32_t middle = ( low + high ) / 2;

				if ( split_keys [ static_cast < size_t > ( middle ) ] < key )
					low = middle + 1;
				else
					high = middle;

			}

			return low < split_keys.count ( ) && split_keys [ static_cast < size_t > ( low ) ] == key;

		};

		base::list < uint64_t > made_keys;
		base::list < uint32_t > made_index;
		uint64_t room = 1024;

		while ( room < static_cast < uint64_t > ( split_keys.count ( ) ) * 8 )
			room <<= 1;

		made_keys.fill ( static_cast < size_t > ( room ), ~0ull );
		made_index.fill ( static_cast < size_t > ( room ), 0 );

		auto midpoint = [ & ] ( uint32_t a, uint32_t b ) {

			uint64_t key = static_cast < uint64_t > ( base::min ( a, b ) ) << 32 | base::max ( a, b );
			uint64_t slot = ( key * 0x9E3779B97F4A7C15ull ) >> 20 & ( room - 1 );

			while ( made_keys [ static_cast < size_t > ( slot ) ] != ~0ull ) {

				if ( made_keys [ static_cast < size_t > ( slot ) ] == key )
					return made_index [ static_cast < size_t > ( slot ) ];

				slot = ( slot + 1 ) & ( room - 1 );

			}

			uint32_t index = static_cast < uint32_t > ( work.vertex_count++ );
			float p [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				p [ k ] = ( work.positions [ static_cast < size_t > ( a * 3 + k ) ] + work.positions [ static_cast < size_t > ( b * 3 + k ) ] ) * 0.5f;
				work.positions.push ( p [ k ] );

			}

			int32_t from_a = origin [ a ];
			int32_t from_b = origin [ b ];

			add_blended_vertex ( out, from_a, p, from_b, 0.5f, -1, 0.0f );
			origin.push ( from_a );
			made_keys [ static_cast < size_t > ( slot ) ] = key;
			made_index [ static_cast < size_t > ( slot ) ] = index;
			splits++;

			return index;

		};

		base::list < uint32_t > next;
		base::list < uint8_t > next_picked;

		for ( int32_t f = 0; f < face_count; f++ ) {

			const uint32_t c [ 3 ] = { work.triangles [ static_cast < size_t > ( f * 3 ) ], work.triangles [ static_cast < size_t > ( f * 3 + 1 ) ], work.triangles [ static_cast < size_t > ( f * 3 + 2 ) ] };
			bool cut [ 3 ];
			int32_t cuts = 0;

			for ( int32_t k = 0; k < 3; k++ ) {

				cut [ k ] = marked ( edge_key ( canon [ c [ k ] ], canon [ c [ ( k + 1 ) % 3 ] ] ) );
				cuts += cut [ k ] ? 1 : 0;

			}

			uint8_t flag = picked [ static_cast < size_t > ( f ) ];

			auto emit = [ & ] ( uint32_t a, uint32_t b, uint32_t d ) {

				next.push ( a );
				next.push ( b );
				next.push ( d );
				next_picked.push ( flag );

			};

			if ( cuts == 0 ) {

				emit ( c [ 0 ], c [ 1 ], c [ 2 ] );

				continue;

			}

			if ( cuts == 3 ) {

				uint32_t m0 = midpoint ( c [ 0 ], c [ 1 ] );
				uint32_t m1 = midpoint ( c [ 1 ], c [ 2 ] );
				uint32_t m2 = midpoint ( c [ 2 ], c [ 0 ] );

				emit ( c [ 0 ], m0, m2 );
				emit ( m0, c [ 1 ], m1 );
				emit ( m2, m1, c [ 2 ] );
				emit ( m0, m1, m2 );

				continue;

			}

			if ( cuts == 1 ) {

				int32_t k = cut [ 0 ] ? 0 : cut [ 1 ] ? 1 : 2;
				uint32_t a = c [ k ];
				uint32_t b = c [ ( k + 1 ) % 3 ];
				uint32_t d = c [ ( k + 2 ) % 3 ];
				uint32_t m = midpoint ( a, b );

				emit ( a, m, d );
				emit ( m, b, d );

				continue;

			}

			int32_t keep = !cut [ 0 ] ? 0 : !cut [ 1 ] ? 1 : 2;
			uint32_t a = c [ keep ];
			uint32_t b = c [ ( keep + 1 ) % 3 ];
			uint32_t d = c [ ( keep + 2 ) % 3 ];
			uint32_t m1 = midpoint ( b, d );
			uint32_t m2 = midpoint ( d, a );

			emit ( a, b, m1 );
			emit ( a, m1, m2 );
			emit ( m2, m1, d );

		}

		work.triangles = next;
		picked = next_picked;

	}

	if ( !splits ) {

		problem = base::text ( L"every selected edge is already shorter than that" );

		return 0;

	}

	out.triangles = work.triangles;

	return splits;

}

int32_t assets::slide_vertices ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, float amount, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	base::list < int32_t > canon;
	base::list < int32_t > starts;
	base::list < int32_t > links;
	base::list < uint8_t > chosen;
	base::list < int32_t > reps;

	canonical_vertices ( mesh, canon );
	vertex_neighbors ( mesh, canon, starts, links );
	chosen.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

	for ( int32_t v = 0; v < mesh.vertex_count && v < vertices.count ( ); v++ )
		if ( vertices [ static_cast < size_t > ( v ) ] && !chosen [ static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) ] ) {

			chosen [ static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) ] = 1;
			reps.push ( canon [ static_cast < size_t > ( v ) ] );

		}

	if ( reps.empty ( ) ) {

		problem = base::text ( L"select the vertices to slide" );

		return 0;

	}

	const float* p = mesh.positions.data ( );
	float along [ 3 ] = { 1.0f, 0.0f, 0.0f };
	float far = -1.0f;

	for ( int32_t a : reps )
		for ( int32_t b : reps ) {

			float d [ 3 ] = { p [ b * 3 ] - p [ a * 3 ], p [ b * 3 + 1 ] - p [ a * 3 + 1 ], p [ b * 3 + 2 ] - p [ a * 3 + 2 ] };
			float length = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];

			if ( length > far ) {

				far = length;

				for ( int32_t k = 0; k < 3; k++ )
					along [ k ] = d [ k ];

			}

		}

	float normal [ 3 ] = { };

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		const uint32_t* c = mesh.triangles.data ( ) + t;

		if ( !chosen [ static_cast < size_t > ( canon [ c [ 0 ] ] ) ] && !chosen [ static_cast < size_t > ( canon [ c [ 1 ] ] ) ] && !chosen [ static_cast < size_t > ( canon [ c [ 2 ] ] ) ] )
			continue;

		float u [ 3 ] = { p [ c [ 1 ] * 3 ] - p [ c [ 0 ] * 3 ], p [ c [ 1 ] * 3 + 1 ] - p [ c [ 0 ] * 3 + 1 ], p [ c [ 1 ] * 3 + 2 ] - p [ c [ 0 ] * 3 + 2 ] };
		float v [ 3 ] = { p [ c [ 2 ] * 3 ] - p [ c [ 0 ] * 3 ], p [ c [ 2 ] * 3 + 1 ] - p [ c [ 0 ] * 3 + 1 ], p [ c [ 2 ] * 3 + 2 ] - p [ c [ 0 ] * 3 + 2 ] };

		normal [ 0 ] += u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ];
		normal [ 1 ] += u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ];
		normal [ 2 ] += u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ];

	}

	float side [ 3 ] = { along [ 1 ] * normal [ 2 ] - along [ 2 ] * normal [ 1 ], along [ 2 ] * normal [ 0 ] - along [ 0 ] * normal [ 2 ], along [ 0 ] * normal [ 1 ] - along [ 1 ] * normal [ 0 ] };
	float sign = amount < 0.0f ? -1.0f : 1.0f;
	float share = base::min ( math::abs ( amount ), 1.0f );
	base::list < float > target;
	int32_t moved = 0;

	target.fill ( static_cast < size_t > ( mesh.vertex_count * 3 ), 0.0f );

	for ( int32_t c : reps ) {

		int32_t best = -1;
		float best_dot = -1e30f;

		for ( int32_t l = starts [ static_cast < size_t > ( c ) ]; l < starts [ static_cast < size_t > ( c + 1 ) ]; l++ ) {

			int32_t w = links [ static_cast < size_t > ( l ) ];

			if ( chosen [ static_cast < size_t > ( w ) ] )
				continue;

			float d [ 3 ] = { p [ w * 3 ] - p [ c * 3 ], p [ w * 3 + 1 ] - p [ c * 3 + 1 ], p [ w * 3 + 2 ] - p [ c * 3 + 2 ] };
			float length = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
			float score = length > 1e-9f ? ( d [ 0 ] * side [ 0 ] + d [ 1 ] * side [ 1 ] + d [ 2 ] * side [ 2 ] ) * sign / length : -1e30f;

			if ( score > best_dot ) {

				best_dot = score;
				best = w;

			}

		}

		for ( int32_t k = 0; k < 3; k++ )
			target [ static_cast < size_t > ( c * 3 + k ) ] = best >= 0 ? p [ c * 3 + k ] + ( p [ best * 3 + k ] - p [ c * 3 + k ] ) * share : p [ c * 3 + k ];

		moved += best >= 0 ? 1 : 0;

	}

	if ( !moved ) {

		problem = base::text ( L"no unselected edge to slide along" );

		return 0;

	}

	base::list < int32_t > copy;

	copy.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );

	for ( int32_t v = 0; v < mesh.vertex_count; v++ )
		if ( chosen [ static_cast < size_t > ( canon [ static_cast < size_t > ( v ) ] ) ] ) {

			copy [ static_cast < size_t > ( v ) ] = mesh.vertex_count + out.sources.count ( );
			add_blended_vertex ( out, v, target.data ( ) + canon [ static_cast < size_t > ( v ) ] * 3, -1, 0.0f, -1, 0.0f );

		}

	for ( uint32_t v : mesh.triangles )
		out.triangles.push ( copy [ v ] >= 0 ? static_cast < uint32_t > ( copy [ v ] ) : v );

	return moved;

}

int32_t assets::symmetrize_faces ( const topology_mesh& mesh, const base::list < uint8_t >& faces, int32_t axis, bool backward, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	if ( axis < 0 || axis > 2 || !mesh.vertex_count ) {

		problem = base::text ( L"the axis must be 0, 1 or 2" );

		return 0;

	}

	float low = 1e30f;
	float high = -1e30f;
	float extent = 0.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		float a = 1e30f;
		float b = -1e30f;

		for ( int32_t v = 0; v < mesh.vertex_count; v++ ) {

			a = base::min ( a, mesh.positions [ static_cast < size_t > ( v * 3 + k ) ] );
			b = base::max ( b, mesh.positions [ static_cast < size_t > ( v * 3 + k ) ] );

		}

		extent += ( b - a ) * ( b - a );
		low = k == axis ? a : low;
		high = k == axis ? b : high;

	}

	float plane = base::max ( math::sqrt ( extent ) * symmetry_plane_share, 1e-5f );
	float side = backward ? -1.0f : 1.0f;
	int32_t face_count = mesh.triangles.count ( ) / 3;
	base::list < int32_t > snapped;
	base::list < int32_t > mirrored;
	base::list < uint32_t > kept;
	int32_t made = 0;

	snapped.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );
	mirrored.fill ( static_cast < size_t > ( mesh.vertex_count ), -1 );

	auto offset = [ & ] ( uint32_t v ) { return mesh.positions [ static_cast < size_t > ( v ) * 3 + axis ] * side; };

	auto snap = [ & ] ( uint32_t v ) {

		if ( offset ( v ) >= -plane )
			return v;

		if ( snapped [ v ] < 0 ) {

			float position [ 3 ] = { mesh.positions [ static_cast < size_t > ( v ) * 3 ], mesh.positions [ static_cast < size_t > ( v ) * 3 + 1 ], mesh.positions [ static_cast < size_t > ( v ) * 3 + 2 ] };

			position [ axis ] = 0.0f;
			snapped [ v ] = mesh.vertex_count + out.sources.count ( );
			add_blended_vertex ( out, static_cast < int32_t > ( v ), position, -1, 0.0f, -1, 0.0f );

		}

		return static_cast < uint32_t > ( snapped [ v ] );

	};

	auto mirror = [ & ] ( uint32_t v, uint32_t placed ) {

		const float* at = placed < static_cast < uint32_t > ( mesh.vertex_count ) ? mesh.positions.data ( ) + placed * 3 : out.positions.data ( ) + ( placed - mesh.vertex_count ) * 3;

		if ( math::abs ( at [ axis ] ) <= plane )
			return placed;

		if ( mirrored [ v ] < 0 ) {

			float position [ 3 ] = { at [ 0 ], at [ 1 ], at [ 2 ] };

			position [ axis ] = -position [ axis ];
			mirrored [ v ] = mesh.vertex_count + out.sources.count ( );
			add_blended_vertex ( out, static_cast < int32_t > ( v ), position, -1, 0.0f, -1, 0.0f );

		}

		return static_cast < uint32_t > ( mirrored [ v ] );

	};

	for ( int32_t f = 0; f < face_count; f++ ) {

		const uint32_t* corners = mesh.triangles.data ( ) + f * 3;
		bool picked = f < faces.count ( ) && faces [ static_cast < size_t > ( f ) ];

		if ( !picked ) {

			for ( int32_t k = 0; k < 3; k++ )
				out.triangles.push ( corners [ k ] );

			continue;

		}

		float center = ( offset ( corners [ 0 ] ) + offset ( corners [ 1 ] ) + offset ( corners [ 2 ] ) ) / 3.0f;

		if ( center <= 0.0f )
			continue;

		uint32_t placed [ 3 ] = { snap ( corners [ 0 ] ), snap ( corners [ 1 ] ), snap ( corners [ 2 ] ) };

		for ( int32_t k = 0; k < 3; k++ ) {

			out.triangles.push ( placed [ k ] );
			kept.push ( corners [ k ] );
			kept.push ( placed [ k ] );

		}

	}

	for ( int32_t i = 0; i + 5 < kept.count ( ); i += 6 ) {

		uint32_t a = mirror ( kept [ static_cast < size_t > ( i ) ], kept [ static_cast < size_t > ( i + 1 ) ] );
		uint32_t b = mirror ( kept [ static_cast < size_t > ( i + 2 ) ], kept [ static_cast < size_t > ( i + 3 ) ] );
		uint32_t c = mirror ( kept [ static_cast < size_t > ( i + 4 ) ], kept [ static_cast < size_t > ( i + 5 ) ] );

		out.triangles.push ( a );
		out.triangles.push ( c );
		out.triangles.push ( b );
		made++;

	}

	if ( !made ) {

		problem = base::text ( high * side <= plane && low * side <= plane ? L"nothing of the selection lies on the side being copied" : L"select whole faces on the side being copied" );

		return 0;

	}

	return made;

}

int32_t assets::degenerate_root ( base::list < int32_t >& parent, int32_t v ) {

	while ( parent [ static_cast < size_t > ( v ) ] != v ) {

		parent [ static_cast < size_t > ( v ) ] = parent [ static_cast < size_t > ( parent [ static_cast < size_t > ( v ) ] ) ];
		v = parent [ static_cast < size_t > ( v ) ];

	}

	return v;

}

int32_t assets::dissolve_degenerate ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, float distance, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	float limit = distance > 0.0f ? distance : 1e-5f;
	base::list < int32_t > parent;
	int32_t face_count = mesh.triangles.count ( ) / 3;
	int32_t collapsed = 0;
	int32_t dropped = 0;

	for ( int32_t v = 0; v < mesh.vertex_count; v++ )
		parent.push ( v );

	auto picked = [ & ] ( uint32_t v ) { return v < static_cast < uint32_t > ( vertices.count ( ) ) && vertices [ v ]; };

	auto length = [ & ] ( uint32_t a, uint32_t b ) {

		float d [ 3 ] = { };

		for ( int32_t k = 0; k < 3; k++ )
			d [ k ] = mesh.positions [ static_cast < size_t > ( a ) * 3 + k ] - mesh.positions [ static_cast < size_t > ( b ) * 3 + k ];

		return math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

	};

	for ( int32_t f = 0; f < face_count; f++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];
			uint32_t b = mesh.triangles [ static_cast < size_t > ( f * 3 + ( k + 1 ) % 3 ) ];

			if ( a == b || !picked ( a ) || !picked ( b ) || length ( a, b ) >= limit )
				continue;

			int32_t ra = degenerate_root ( parent, static_cast < int32_t > ( a ) );
			int32_t rb = degenerate_root ( parent, static_cast < int32_t > ( b ) );

			if ( ra == rb )
				continue;

			parent [ static_cast < size_t > ( base::max ( ra, rb ) ) ] = base::min ( ra, rb );
			collapsed++;

		}

	for ( int32_t f = 0; f < face_count; f++ ) {

		uint32_t corners [ 3 ] = { };
		bool all_picked = true;
		bool any_picked = false;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t corner = mesh.triangles [ static_cast < size_t > ( f * 3 + k ) ];

			corners [ k ] = static_cast < uint32_t > ( degenerate_root ( parent, static_cast < int32_t > ( corner ) ) );
			all_picked = all_picked && picked ( corner );
			any_picked = any_picked || picked ( corner );

		}

		bool shared = corners [ 0 ] == corners [ 1 ] || corners [ 1 ] == corners [ 2 ] || corners [ 0 ] == corners [ 2 ];
		bool flat = false;

		if ( !shared && all_picked ) {

			const float* p0 = mesh.positions.data ( ) + corners [ 0 ] * 3;
			const float* p1 = mesh.positions.data ( ) + corners [ 1 ] * 3;
			const float* p2 = mesh.positions.data ( ) + corners [ 2 ] * 3;
			float e1 [ 3 ] = { p1 [ 0 ] - p0 [ 0 ], p1 [ 1 ] - p0 [ 1 ], p1 [ 2 ] - p0 [ 2 ] };
			float e2 [ 3 ] = { p2 [ 0 ] - p0 [ 0 ], p2 [ 1 ] - p0 [ 1 ], p2 [ 2 ] - p0 [ 2 ] };
			float cross [ 3 ] = { e1 [ 1 ] * e2 [ 2 ] - e1 [ 2 ] * e2 [ 1 ], e1 [ 2 ] * e2 [ 0 ] - e1 [ 0 ] * e2 [ 2 ], e1 [ 0 ] * e2 [ 1 ] - e1 [ 1 ] * e2 [ 0 ] };
			float doubled = math::sqrt ( cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ] );
			float longest = base::max ( base::max ( length ( corners [ 0 ], corners [ 1 ] ), length ( corners [ 1 ], corners [ 2 ] ) ), length ( corners [ 0 ], corners [ 2 ] ) );

			flat = doubled <= limit * longest * 0.5f;

		}

		if ( ( shared && any_picked ) || flat ) {

			dropped++;

			continue;

		}

		for ( uint32_t corner : corners )
			out.triangles.push ( corner );

	}

	if ( !collapsed && !dropped ) {

		problem = base::text ( L"no edge of the selection is shorter than the distance and no face is flat" );

		return 0;

	}

	return collapsed + dropped;

}