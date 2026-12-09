#include "assets/poly_loops/poly_loops.h"
#include "assets/mesh_ops/mesh_ops.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/utility/utility.h"

void assets::find_quads ( const topology_mesh& mesh, poly_quads& out ) {

	out = poly_quads ( );
	canonical_vertices ( mesh, out.canon );

	int32_t count = mesh.triangles.count ( ) / 3;
	base::list < uint64_t > keys;
	base::list < int32_t > owners;
	base::list < int32_t > order;
	base::list < int32_t > longest;

	out.partner.fill ( static_cast < size_t > ( count ), -1 );

	auto corner = [ & ] ( int32_t t, int32_t k ) {

		return static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + k ) ] );

	};

	auto point = [ & ] ( int32_t v ) {

		return mesh.positions.data ( ) + static_cast < size_t > ( v ) * 3;

	};

	for ( int32_t t = 0; t < count; t++ ) {

		float best = -1.0f;
		int32_t pick = 0;

		for ( int32_t k = 0; k < 3; k++ ) {

			const float* p = point ( corner ( t, k ) );
			const float* q = point ( corner ( t, ( k + 1 ) % 3 ) );
			float length = ( p [ 0 ] - q [ 0 ] ) * ( p [ 0 ] - q [ 0 ] ) + ( p [ 1 ] - q [ 1 ] ) * ( p [ 1 ] - q [ 1 ] ) + ( p [ 2 ] - q [ 2 ] ) * ( p [ 2 ] - q [ 2 ] );

			if ( length > best ) {

				best = length;
				pick = k;

			}

			keys.push ( edge_key ( out.canon [ static_cast < size_t > ( corner ( t, k ) ) ], out.canon [ static_cast < size_t > ( corner ( t, ( k + 1 ) % 3 ) ) ] ) );
			owners.push ( t * 3 + k );

		}

		longest.push ( pick );

	}

	for ( int32_t i = 0; i < keys.count ( ); i++ )
		order.push ( i );

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		return keys [ static_cast < size_t > ( a ) ] < keys [ static_cast < size_t > ( b ) ];

	} );

	for ( int32_t i = 0; i < order.count ( ); ) {

		int32_t j = i;

		while ( j < order.count ( ) && keys [ static_cast < size_t > ( order [ static_cast < size_t > ( j ) ] ) ] == keys [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ] )
			j++;

		if ( j - i == 2 ) {

			int32_t first = owners [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ];
			int32_t second = owners [ static_cast < size_t > ( order [ static_cast < size_t > ( i + 1 ) ] ) ];
			int32_t t = first / 3;
			int32_t u = second / 3;
			int32_t a = out.canon [ static_cast < size_t > ( corner ( t, first % 3 ) ) ];
			int32_t b = out.canon [ static_cast < size_t > ( corner ( u, second % 3 ) ) ];

			if ( t != u && a != b && longest [ static_cast < size_t > ( t ) ] == first % 3 && longest [ static_cast < size_t > ( u ) ] == second % 3 && out.partner [ static_cast < size_t > ( t ) ] < 0 && out.partner [ static_cast < size_t > ( u ) ] < 0 ) {

				float n [ 3 ];
				float m [ 3 ];

				face_normal ( mesh, t, n );
				face_normal ( mesh, u, m );

				if ( n [ 0 ] * m [ 0 ] + n [ 1 ] * m [ 1 ] + n [ 2 ] * m [ 2 ] >= quad_planarity ) {

					out.partner [ static_cast < size_t > ( t ) ] = u;
					out.partner [ static_cast < size_t > ( u ) ] = t;

				}

			}

		}

		i = j;

	}

}

bool assets::quad_corners ( const topology_mesh& mesh, const poly_quads& quads, int32_t triangle, int32_t* corners ) {

	int32_t other = triangle >= 0 && triangle < quads.partner.count ( ) ? quads.partner [ static_cast < size_t > ( triangle ) ] : -1;

	if ( other < 0 )
		return false;

	auto corner = [ & ] ( int32_t t, int32_t k ) {

		return static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + k ) ] );

	};

	auto canon = [ & ] ( int32_t v ) {

		return quads.canon [ static_cast < size_t > ( v ) ];

	};

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t d0 = corner ( triangle, k );
		int32_t d1 = corner ( triangle, ( k + 1 ) % 3 );
		int32_t x = corner ( triangle, ( k + 2 ) % 3 );
		int32_t y = -1;
		int32_t shared = 0;

		for ( int32_t j = 0; j < 3; j++ ) {

			int32_t v = corner ( other, j );

			if ( canon ( v ) == canon ( d0 ) || canon ( v ) == canon ( d1 ) )
				shared++;
			else
				y = v;

		}

		if ( shared == 2 && y >= 0 ) {

			corners [ 0 ] = d0;
			corners [ 1 ] = y;
			corners [ 2 ] = d1;
			corners [ 3 ] = x;

			return true;

		}

	}

	return false;

}

int32_t assets::quad_side ( const topology_mesh& mesh, const poly_quads& quads, int32_t triangle, int32_t a, int32_t b ) {

	int32_t corners [ 4 ];

	if ( !quad_corners ( mesh, quads, triangle, corners ) )
		return -1;

	int32_t ca = quads.canon [ static_cast < size_t > ( a ) ];
	int32_t cb = quads.canon [ static_cast < size_t > ( b ) ];

	for ( int32_t s = 0; s < 4; s++ ) {

		int32_t p = quads.canon [ static_cast < size_t > ( corners [ s ] ) ];
		int32_t q = quads.canon [ static_cast < size_t > ( corners [ ( s + 1 ) % 4 ] ) ];

		if ( ( p == ca && q == cb ) || ( p == cb && q == ca ) )
			return s;

	}

	return -1;

}

bool assets::edge_ring ( const topology_mesh& mesh, const poly_quads& quads, int32_t a, int32_t b, base::list < int32_t >& triangles, base::list < int32_t >& sides ) {

	triangles.clear ( );
	sides.clear ( );

	int32_t count = mesh.triangles.count ( ) / 3;
	base::list < uint8_t > seen;

	seen.fill ( static_cast < size_t > ( count ), 0 );

	auto quads_on = [ & ] ( int32_t u, int32_t v, base::list < int32_t >& found ) {

		found.clear ( );

		for ( int32_t t = 0; t < count; t++ ) {

			if ( quads.partner [ static_cast < size_t > ( t ) ] < 0 || quads.partner [ static_cast < size_t > ( t ) ] < t )
				continue;

			if ( quad_side ( mesh, quads, t, u, v ) >= 0 )
				found.push ( t );

		}

	};

	base::list < int32_t > starts;

	quads_on ( a, b, starts );

	for ( int32_t start : starts ) {

		int32_t current = start;
		int32_t side = quad_side ( mesh, quads, current, a, b );

		while ( current >= 0 && side >= 0 && !seen [ static_cast < size_t > ( current ) ] ) {

			int32_t corners [ 4 ];

			seen [ static_cast < size_t > ( current ) ] = 1;
			seen [ static_cast < size_t > ( quads.partner [ static_cast < size_t > ( current ) ] ) ] = 1;
			triangles.push ( current );
			sides.push ( side );
			quad_corners ( mesh, quads, current, corners );

			int32_t u = corners [ ( side + 2 ) % 4 ];
			int32_t v = corners [ ( side + 3 ) % 4 ];
			base::list < int32_t > next;
			int32_t step = -1;

			quads_on ( u, v, next );

			for ( int32_t t : next )
				if ( t != current && !seen [ static_cast < size_t > ( t ) ] )
					step = t;

			current = step;
			side = step >= 0 ? quad_side ( mesh, quads, step, u, v ) : -1;

		}

	}

	return !triangles.empty ( );

}

bool assets::edge_loop ( const topology_mesh& mesh, const poly_quads& quads, int32_t a, int32_t b, base::list < int32_t >& vertices ) {

	vertices.clear ( );

	int32_t count = mesh.triangles.count ( ) / 3;

	auto canon = [ & ] ( int32_t v ) {

		return quads.canon [ static_cast < size_t > ( v ) ];

	};

	auto step = [ & ] ( int32_t previous, int32_t current ) {

		base::list < int32_t > neighbours;
		base::list < int32_t > excluded;

		auto add_unique = [ ] ( base::list < int32_t >& list, int32_t value ) {

			for ( int32_t item : list )
				if ( item == value )
					return;

			list.push ( value );

		};

		for ( int32_t t = 0; t < count; t++ ) {

			int32_t partner = quads.partner [ static_cast < size_t > ( t ) ];

			if ( partner >= 0 && partner < t )
				continue;

			int32_t ring [ 4 ];
			int32_t size = 3;

			if ( partner >= 0 ) {

				quad_corners ( mesh, quads, t, ring );
				size = 4;

			} else
				for ( int32_t k = 0; k < 3; k++ )
					ring [ k ] = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + k ) ] );

			int32_t at = -1;

			for ( int32_t k = 0; k < size; k++ )
				if ( canon ( ring [ k ] ) == current )
					at = k;

			if ( at < 0 )
				continue;

			int32_t left = canon ( ring [ ( at + size - 1 ) % size ] );
			int32_t right = canon ( ring [ ( at + 1 ) % size ] );

			add_unique ( neighbours, left );
			add_unique ( neighbours, right );

			if ( left == previous )
				add_unique ( excluded, right );

			if ( right == previous )
				add_unique ( excluded, left );

		}

		if ( neighbours.count ( ) != 4 )
			return -1;

		int32_t found = -1;
		int32_t options = 0;

		for ( int32_t n : neighbours ) {

			bool skip = n == previous;

			for ( int32_t e : excluded )
				skip = skip || n == e;

			if ( !skip ) {

				found = n;
				options++;

			}

		}

		return options == 1 ? found : -1;

	};

	int32_t start = canon ( a );
	int32_t second = canon ( b );
	base::list < int32_t > forward;
	base::list < int32_t > backward;
	bool closed = false;

	forward.push ( start );
	forward.push ( second );

	for ( int32_t guard = 0; guard < count * 3 + 8; guard++ ) {

		int32_t next = step ( forward [ static_cast < size_t > ( forward.count ( ) - 2 ) ], forward.back ( ) );

		if ( next < 0 )
			break;

		if ( next == start ) {

			closed = true;

			break;

		}

		bool repeat = false;

		for ( int32_t v : forward )
			repeat = repeat || v == next;

		if ( repeat )
			break;

		forward.push ( next );

	}

	if ( !closed ) {

		backward.push ( second );
		backward.push ( start );

		for ( int32_t guard = 0; guard < count * 3 + 8; guard++ ) {

			int32_t next = step ( backward [ static_cast < size_t > ( backward.count ( ) - 2 ) ], backward.back ( ) );
			bool repeat = next < 0;

			for ( int32_t v : forward )
				repeat = repeat || v == next;

			for ( int32_t v : backward )
				repeat = repeat || v == next;

			if ( repeat )
				break;

			backward.push ( next );

		}

	}

	for ( int32_t i = backward.count ( ) - 1; i >= 2; i-- )
		vertices.push ( backward [ static_cast < size_t > ( i ) ] );

	for ( int32_t v : forward )
		vertices.push ( v );

	return vertices.count ( ) >= 2;

}

bool assets::position_before ( const topology_mesh& mesh, int32_t a, int32_t b ) {

	const float* p = mesh.positions.data ( ) + static_cast < size_t > ( a ) * 3;
	const float* q = mesh.positions.data ( ) + static_cast < size_t > ( b ) * 3;

	for ( int32_t k = 0; k < 3; k++ )
		if ( p [ k ] != q [ k ] )
			return p [ k ] < q [ k ];

	return a < b;

}

bool assets::ear_clip ( const float* points, int32_t count, const float* normal, base::list < int32_t >& out ) {

	out.clear ( );

	if ( count < 3 )
		return false;

	float axis_u [ 3 ];
	float axis_v [ 3 ];
	float pick [ 3 ] = { 0.0f, 0.0f, 1.0f };

	if ( math::abs ( normal [ 2 ] ) > 0.9f ) {

		pick [ 0 ] = 1.0f;
		pick [ 2 ] = 0.0f;

	}

	axis_u [ 0 ] = pick [ 1 ] * normal [ 2 ] - pick [ 2 ] * normal [ 1 ];
	axis_u [ 1 ] = pick [ 2 ] * normal [ 0 ] - pick [ 0 ] * normal [ 2 ];
	axis_u [ 2 ] = pick [ 0 ] * normal [ 1 ] - pick [ 1 ] * normal [ 0 ];
	axis_v [ 0 ] = normal [ 1 ] * axis_u [ 2 ] - normal [ 2 ] * axis_u [ 1 ];
	axis_v [ 1 ] = normal [ 2 ] * axis_u [ 0 ] - normal [ 0 ] * axis_u [ 2 ];
	axis_v [ 2 ] = normal [ 0 ] * axis_u [ 1 ] - normal [ 1 ] * axis_u [ 0 ];

	base::list < double > flat;
	base::list < int32_t > alive;

	for ( int32_t i = 0; i < count; i++ ) {

		const float* p = points + static_cast < size_t > ( i ) * 3;

		flat.push ( p [ 0 ] * axis_u [ 0 ] + p [ 1 ] * axis_u [ 1 ] + p [ 2 ] * axis_u [ 2 ] );
		flat.push ( p [ 0 ] * axis_v [ 0 ] + p [ 1 ] * axis_v [ 1 ] + p [ 2 ] * axis_v [ 2 ] );
		alive.push ( i );

	}

	double area = 0.0;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t j = ( i + 1 ) % count;

		area += flat [ static_cast < size_t > ( i ) * 2 ] * flat [ static_cast < size_t > ( j ) * 2 + 1 ] - flat [ static_cast < size_t > ( j ) * 2 ] * flat [ static_cast < size_t > ( i ) * 2 + 1 ];

	}

	double turn = area >= 0.0 ? 1.0 : -1.0;

	auto cross = [ & ] ( int32_t a, int32_t b, int32_t c ) {

		double ax = flat [ static_cast < size_t > ( a ) * 2 ];
		double ay = flat [ static_cast < size_t > ( a ) * 2 + 1 ];

		return ( ( flat [ static_cast < size_t > ( b ) * 2 ] - ax ) * ( flat [ static_cast < size_t > ( c ) * 2 + 1 ] - ay ) - ( flat [ static_cast < size_t > ( b ) * 2 + 1 ] - ay ) * ( flat [ static_cast < size_t > ( c ) * 2 ] - ax ) ) * turn;

	};

	int32_t guard = count * count + 8;

	while ( alive.count ( ) > 3 && guard-- > 0 ) {

		int32_t n = alive.count ( );
		bool clipped = false;

		for ( int32_t i = 0; i < n && !clipped; i++ ) {

			int32_t a = alive [ static_cast < size_t > ( ( i + n - 1 ) % n ) ];
			int32_t b = alive [ static_cast < size_t > ( i ) ];
			int32_t c = alive [ static_cast < size_t > ( ( i + 1 ) % n ) ];

			if ( cross ( a, b, c ) <= 0.0 )
				continue;

			bool inside = false;

			for ( int32_t k = 0; k < n && !inside; k++ ) {

				int32_t p = alive [ static_cast < size_t > ( k ) ];

				if ( p == a || p == b || p == c )
					continue;

				bool twin = false;
				const int32_t corners [ 3 ] = { a, b, c };

				for ( int32_t corner : corners )
					twin = twin || ( flat [ static_cast < size_t > ( p ) * 2 ] == flat [ static_cast < size_t > ( corner ) * 2 ] && flat [ static_cast < size_t > ( p ) * 2 + 1 ] == flat [ static_cast < size_t > ( corner ) * 2 + 1 ] );

				if ( twin )
					continue;

				inside = cross ( a, b, p ) >= 0.0 && cross ( b, c, p ) >= 0.0 && cross ( c, a, p ) >= 0.0;

			}

			if ( inside )
				continue;

			out.push ( a );
			out.push ( b );
			out.push ( c );
			alive.remove_at ( static_cast < size_t > ( i ) );
			clipped = true;

		}

		if ( !clipped ) {

			int32_t a = alive [ 0 ];

			for ( int32_t i = 1; i + 1 < alive.count ( ); i++ ) {

				out.push ( a );
				out.push ( alive [ static_cast < size_t > ( i ) ] );
				out.push ( alive [ static_cast < size_t > ( i + 1 ) ] );

			}

			return true;

		}

	}

	if ( alive.count ( ) == 3 ) {

		out.push ( alive [ 0 ] );
		out.push ( alive [ 1 ] );
		out.push ( alive [ 2 ] );

	}

	return !out.empty ( );

}

void assets::hole_loops ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, base::list < int32_t >& flat, base::list < int32_t >& starts ) {

	flat.clear ( );
	starts.clear ( );

	base::list < int32_t > canon;
	int32_t count = mesh.triangles.count ( ) / 3;
	base::list < uint64_t > keys;
	base::list < int32_t > owners;
	base::list < int32_t > order;

	canonical_vertices ( mesh, canon );

	for ( int32_t t = 0; t < count; t++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			keys.push ( edge_key ( canon [ mesh.triangles [ static_cast < size_t > ( t * 3 + k ) ] ], canon [ mesh.triangles [ static_cast < size_t > ( t * 3 + ( k + 1 ) % 3 ) ] ] ) );
			owners.push ( t * 3 + k );

		}

	for ( int32_t i = 0; i < keys.count ( ); i++ )
		order.push ( i );

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		return keys [ static_cast < size_t > ( a ) ] < keys [ static_cast < size_t > ( b ) ];

	} );

	base::list < int32_t > from;
	base::list < int32_t > to;

	auto selected = [ & ] ( int32_t v ) {

		return v >= 0 && v < vertices.count ( ) && vertices [ static_cast < size_t > ( v ) ];

	};

	for ( int32_t i = 0; i < order.count ( ); ) {

		int32_t j = i;

		while ( j < order.count ( ) && keys [ static_cast < size_t > ( order [ static_cast < size_t > ( j ) ] ) ] == keys [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ] )
			j++;

		if ( j - i == 1 ) {

			int32_t owner = owners [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ];
			int32_t a = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( owner ) ] );
			int32_t b = static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( ( owner / 3 ) * 3 + ( owner % 3 + 1 ) % 3 ) ] );

			if ( selected ( a ) && selected ( b ) ) {

				from.push ( b );
				to.push ( a );

			}

		}

		i = j;

	}

	base::list < uint8_t > used;

	used.fill ( static_cast < size_t > ( from.count ( ) ), 0 );

	for ( int32_t start = 0; start < from.count ( ); start++ ) {

		if ( used [ static_cast < size_t > ( start ) ] )
			continue;

		base::list < int32_t > loop;
		int32_t at = start;
		bool closed = false;

		for ( int32_t guard = 0; guard <= from.count ( ); guard++ ) {

			used [ static_cast < size_t > ( at ) ] = 1;
			loop.push ( from [ static_cast < size_t > ( at ) ] );

			int32_t next = -1;

			for ( int32_t e = 0; e < from.count ( ) && next < 0; e++ )
				if ( !used [ static_cast < size_t > ( e ) ] && canon [ static_cast < size_t > ( from [ static_cast < size_t > ( e ) ] ) ] == canon [ static_cast < size_t > ( to [ static_cast < size_t > ( at ) ] ) ] )
					next = e;

			if ( canon [ static_cast < size_t > ( to [ static_cast < size_t > ( at ) ] ) ] == canon [ static_cast < size_t > ( from [ static_cast < size_t > ( start ) ] ) ] ) {

				closed = true;

				break;

			}

			if ( next < 0 )
				break;

			at = next;

		}

		if ( !closed || loop.count ( ) < 3 )
			continue;

		starts.push ( flat.count ( ) );

		for ( int32_t v : loop )
			flat.push ( v );

	}

	starts.push ( flat.count ( ) );

}

bool assets::loop_normal ( const topology_mesh& mesh, const int32_t* loop, int32_t count, float* normal ) {

	normal [ 0 ] = normal [ 1 ] = normal [ 2 ] = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		const float* p = mesh.positions.data ( ) + static_cast < size_t > ( loop [ i ] ) * 3;
		const float* q = mesh.positions.data ( ) + static_cast < size_t > ( loop [ ( i + 1 ) % count ] ) * 3;

		normal [ 0 ] += ( p [ 1 ] - q [ 1 ] ) * ( p [ 2 ] + q [ 2 ] );
		normal [ 1 ] += ( p [ 2 ] - q [ 2 ] ) * ( p [ 0 ] + q [ 0 ] );
		normal [ 2 ] += ( p [ 0 ] - q [ 0 ] ) * ( p [ 1 ] + q [ 1 ] );

	}

	float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

	if ( !( length > 0.0f ) )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		normal [ k ] /= length;

	return true;

}

int32_t assets::fill_holes ( const topology_mesh& mesh, const base::list < uint8_t >& vertices, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	base::list < int32_t > flat;
	base::list < int32_t > starts;
	int32_t holes = 0;

	hole_loops ( mesh, vertices, flat, starts );

	for ( uint32_t value : mesh.triangles )
		out.triangles.push ( value );

	for ( int32_t h = 0; h + 1 < starts.count ( ); h++ ) {

		const int32_t* loop_data = flat.data ( ) + starts [ static_cast < size_t > ( h ) ];
		int32_t loop_count = starts [ static_cast < size_t > ( h + 1 ) ] - starts [ static_cast < size_t > ( h ) ];
		base::list < int32_t > loop;

		for ( int32_t i = 0; i < loop_count; i++ )
			loop.push ( loop_data [ i ] );

		base::list < float > points;
		float normal [ 3 ] = { };

		for ( int32_t v : loop )
			for ( int32_t k = 0; k < 3; k++ )
				points.push ( mesh.positions [ static_cast < size_t > ( v ) * 3 + static_cast < size_t > ( k ) ] );

		if ( !loop_normal ( mesh, loop.data ( ), loop.count ( ), normal ) )
			continue;

		base::list < int32_t > pieces;

		if ( !ear_clip ( points.data ( ), loop.count ( ), normal, pieces ) )
			continue;

		for ( int32_t i = 0; i + 2 < pieces.count ( ); i += 3 ) {

			int32_t a = loop [ static_cast < size_t > ( pieces [ static_cast < size_t > ( i ) ] ) ];
			int32_t b = loop [ static_cast < size_t > ( pieces [ static_cast < size_t > ( i + 1 ) ] ) ];
			int32_t c = loop [ static_cast < size_t > ( pieces [ static_cast < size_t > ( i + 2 ) ] ) ];
			const float* pa = mesh.positions.data ( ) + static_cast < size_t > ( a ) * 3;
			const float* pb = mesh.positions.data ( ) + static_cast < size_t > ( b ) * 3;
			const float* pc = mesh.positions.data ( ) + static_cast < size_t > ( c ) * 3;
			float e [ 3 ] = { pb [ 0 ] - pa [ 0 ], pb [ 1 ] - pa [ 1 ], pb [ 2 ] - pa [ 2 ] };
			float f [ 3 ] = { pc [ 0 ] - pa [ 0 ], pc [ 1 ] - pa [ 1 ], pc [ 2 ] - pa [ 2 ] };
			float n [ 3 ] = { e [ 1 ] * f [ 2 ] - e [ 2 ] * f [ 1 ], e [ 2 ] * f [ 0 ] - e [ 0 ] * f [ 2 ], e [ 0 ] * f [ 1 ] - e [ 1 ] * f [ 0 ] };

			if ( n [ 0 ] * normal [ 0 ] + n [ 1 ] * normal [ 1 ] + n [ 2 ] * normal [ 2 ] < 0.0f )
				base::swap ( b, c );

			out.triangles.push ( static_cast < uint32_t > ( a ) );
			out.triangles.push ( static_cast < uint32_t > ( b ) );
			out.triangles.push ( static_cast < uint32_t > ( c ) );

		}

		holes++;

	}

	if ( !holes )
		problem = base::text ( L"no closed hole runs through the selected vertices" );

	return holes;

}

int32_t assets::knife_plane ( const topology_mesh& mesh, const base::list < uint8_t >& faces, int32_t axis, float offset, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	if ( axis < 0 || axis > 2 ) {

		problem = base::text ( L"the knife axis must be 0, 1 or 2" );

		return 0;

	}

	int32_t count = mesh.triangles.count ( ) / 3;
	base::list < uint64_t > made_keys;
	base::list < int32_t > made_index;
	int32_t cut = 0;

	auto side = [ & ] ( int32_t v ) {

		return mesh.positions [ static_cast < size_t > ( v ) * 3 + static_cast < size_t > ( axis ) ] - offset;

	};

	auto split = [ & ] ( int32_t u, int32_t v ) {

		int32_t low = base::min ( u, v );
		int32_t high = base::max ( u, v );
		uint64_t key = ( static_cast < uint64_t > ( low ) << 32 ) | static_cast < uint64_t > ( high );

		for ( int32_t i = 0; i < made_keys.count ( ); i++ )
			if ( made_keys [ static_cast < size_t > ( i ) ] == key )
				return made_index [ static_cast < size_t > ( i ) ];

		int32_t first = position_before ( mesh, high, low ) ? high : low;
		int32_t second = first == low ? high : low;
		float dl = side ( first );
		float dh = side ( second );
		float t = dl / ( dl - dh );
		const float* p = mesh.positions.data ( ) + static_cast < size_t > ( first ) * 3;
		const float* q = mesh.positions.data ( ) + static_cast < size_t > ( second ) * 3;
		int32_t index = mesh.vertex_count + out.sources.count ( );

		out.sources.push ( first );
		out.blend_with.push ( second );
		out.blend_weight.push ( t );

		for ( int32_t c = 0; c < 3; c++ )
			out.positions.push ( c == axis ? offset : p [ c ] + ( q [ c ] - p [ c ] ) * t );

		made_keys.push ( key );
		made_index.push ( index );

		return index;

	};

	auto emit = [ & ] ( int32_t a, int32_t b, int32_t c ) {

		out.triangles.push ( static_cast < uint32_t > ( a ) );
		out.triangles.push ( static_cast < uint32_t > ( b ) );
		out.triangles.push ( static_cast < uint32_t > ( c ) );

	};

	for ( int32_t t = 0; t < count; t++ ) {

		int32_t v [ 3 ] = { static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 ) ] ), static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + 1 ) ] ), static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + 2 ) ] ) };
		float d [ 3 ] = { side ( v [ 0 ] ), side ( v [ 1 ] ), side ( v [ 2 ] ) };
		bool chosen = t < faces.count ( ) && faces [ static_cast < size_t > ( t ) ];
		int32_t lone = -1;

		for ( int32_t k = 0; k < 3 && chosen; k++ ) {

			float a = d [ k ];
			float b = d [ ( k + 1 ) % 3 ];
			float c = d [ ( k + 2 ) % 3 ];

			if ( ( a > 0.0f && b < 0.0f && c < 0.0f ) || ( a < 0.0f && b > 0.0f && c > 0.0f ) )
				lone = k;

		}

		int32_t touching = -1;

		for ( int32_t k = 0; k < 3 && chosen && lone < 0; k++ )
			if ( d [ k ] == 0.0f && ( ( d [ ( k + 1 ) % 3 ] > 0.0f && d [ ( k + 2 ) % 3 ] < 0.0f ) || ( d [ ( k + 1 ) % 3 ] < 0.0f && d [ ( k + 2 ) % 3 ] > 0.0f ) ) )
				touching = k;

		if ( touching >= 0 ) {

			int32_t a = v [ touching ];
			int32_t b = v [ ( touching + 1 ) % 3 ];
			int32_t c = v [ ( touching + 2 ) % 3 ];
			int32_t middle = split ( b, c );

			emit ( a, b, middle );
			emit ( a, middle, c );
			cut++;

			continue;

		}

		if ( lone < 0 ) {

			emit ( v [ 0 ], v [ 1 ], v [ 2 ] );

			continue;

		}

		int32_t a = v [ lone ];
		int32_t b = v [ ( lone + 1 ) % 3 ];
		int32_t c = v [ ( lone + 2 ) % 3 ];
		int32_t ab = split ( a, b );
		int32_t ac = split ( a, c );

		emit ( a, ab, ac );
		emit ( ab, b, c );
		emit ( ab, c, ac );
		cut++;

	}

	if ( !cut )
		problem = base::text ( L"the plane crosses none of the selected faces" );

	return cut;

}

int32_t assets::loop_cut ( const topology_mesh& mesh, int32_t a, int32_t b, int32_t cuts, topology_edit& out, base::text& problem ) {

	out = topology_edit ( );

	if ( cuts < 1 || cuts > loop_cut_limit ) {

		problem = base::text ( L"cuts must be between 1 and 16" );

		return 0;

	}

	poly_quads quads;
	base::list < int32_t > ring;
	base::list < int32_t > sides;

	find_quads ( mesh, quads );

	if ( a < 0 || b < 0 || a >= mesh.vertex_count || b >= mesh.vertex_count || !edge_ring ( mesh, quads, a, b, ring, sides ) ) {

		problem = base::text ( L"the edge has no quads on either side to cut across" );

		return 0;

	}

	int32_t count = mesh.triangles.count ( ) / 3;
	int32_t steps = cuts + 1;
	base::list < uint8_t > removed;
	base::list < uint64_t > made_keys;
	base::list < int32_t > made_index;

	removed.fill ( static_cast < size_t > ( count ), 0 );

	auto point_on = [ & ] ( int32_t u, int32_t v, int32_t k ) {

		if ( k == 0 )
			return u;

		if ( k == steps )
			return v;

		int32_t low = base::min ( u, v );
		int32_t high = base::max ( u, v );
		int32_t share = u < v ? k : steps - k;
		uint64_t key = ( static_cast < uint64_t > ( low ) << 40 ) | ( static_cast < uint64_t > ( high ) << 8 ) | static_cast < uint64_t > ( share );

		for ( int32_t i = 0; i < made_keys.count ( ); i++ )
			if ( made_keys [ static_cast < size_t > ( i ) ] == key )
				return made_index [ static_cast < size_t > ( i ) ];

		int32_t first = low;
		int32_t second = high;
		float t = static_cast < float > ( share ) / static_cast < float > ( steps );

		if ( position_before ( mesh, high, low ) ) {

			first = high;
			second = low;
			t = static_cast < float > ( steps - share ) / static_cast < float > ( steps );

		}

		const float* p = mesh.positions.data ( ) + static_cast < size_t > ( first ) * 3;
		const float* q = mesh.positions.data ( ) + static_cast < size_t > ( second ) * 3;
		int32_t index = mesh.vertex_count + out.sources.count ( );

		out.sources.push ( first );
		out.blend_with.push ( second );
		out.blend_weight.push ( t );

		for ( int32_t c = 0; c < 3; c++ )
			out.positions.push ( p [ c ] + ( q [ c ] - p [ c ] ) * t );

		made_keys.push ( key );
		made_index.push ( index );

		return index;

	};

	base::list < uint32_t > added;
	base::list < uint64_t > cut_edges;

	for ( int32_t i = 0; i < ring.count ( ); i++ ) {

		int32_t t = ring [ static_cast < size_t > ( i ) ];
		int32_t s = sides [ static_cast < size_t > ( i ) ];
		int32_t corners [ 4 ];

		quad_corners ( mesh, quads, t, corners );

		int32_t q0 = corners [ s ];
		int32_t q1 = corners [ ( s + 1 ) % 4 ];
		int32_t q2 = corners [ ( s + 2 ) % 4 ];
		int32_t q3 = corners [ ( s + 3 ) % 4 ];

		cut_edges.push ( edge_key ( quads.canon [ static_cast < size_t > ( q0 ) ], quads.canon [ static_cast < size_t > ( q1 ) ] ) );
		cut_edges.push ( edge_key ( quads.canon [ static_cast < size_t > ( q3 ) ], quads.canon [ static_cast < size_t > ( q2 ) ] ) );
		removed [ static_cast < size_t > ( t ) ] = 1;
		removed [ static_cast < size_t > ( quads.partner [ static_cast < size_t > ( t ) ] ) ] = 1;

		for ( int32_t j = 0; j < steps; j++ ) {

			int32_t a0 = point_on ( q0, q1, j );
			int32_t a1 = point_on ( q0, q1, j + 1 );
			int32_t b0 = point_on ( q3, q2, j );
			int32_t b1 = point_on ( q3, q2, j + 1 );
			const int32_t order [ 6 ] = { a0, a1, b1, a0, b1, b0 };

			for ( int32_t value : order )
				added.push ( static_cast < uint32_t > ( value ) );

		}

	}

	auto is_cut = [ & ] ( int32_t u, int32_t v ) {

		uint64_t key = edge_key ( quads.canon [ static_cast < size_t > ( u ) ], quads.canon [ static_cast < size_t > ( v ) ] );

		for ( uint64_t item : cut_edges )
			if ( item == key )
				return true;

		return false;

	};

	auto position_of = [ & ] ( int32_t v ) {

		return v < mesh.vertex_count ? mesh.positions.data ( ) + static_cast < size_t > ( v ) * 3 : out.positions.data ( ) + static_cast < size_t > ( v - mesh.vertex_count ) * 3;

	};

	for ( int32_t t = 0; t < count; t++ ) {

		if ( removed [ static_cast < size_t > ( t ) ] )
			continue;

		int32_t v [ 3 ] = { static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 ) ] ), static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + 1 ) ] ), static_cast < int32_t > ( mesh.triangles [ static_cast < size_t > ( t * 3 + 2 ) ] ) };
		bool touched = is_cut ( v [ 0 ], v [ 1 ] ) || is_cut ( v [ 1 ], v [ 2 ] ) || is_cut ( v [ 2 ], v [ 0 ] );

		if ( !touched ) {

			for ( int32_t k = 0; k < 3; k++ )
				out.triangles.push ( static_cast < uint32_t > ( v [ k ] ) );

			continue;

		}

		base::list < int32_t > polygon;

		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t u = v [ k ];
			int32_t w = v [ ( k + 1 ) % 3 ];

			polygon.push ( u );

			if ( is_cut ( u, w ) )
				for ( int32_t j = 1; j < steps; j++ )
					polygon.push ( point_on ( u, w, j ) );

		}

		base::list < float > points;
		float normal [ 3 ];

		face_normal ( mesh, t, normal );

		for ( int32_t index : polygon )
			for ( int32_t c = 0; c < 3; c++ )
				points.push ( position_of ( index ) [ c ] );

		base::list < int32_t > pieces;

		if ( !ear_clip ( points.data ( ), polygon.count ( ), normal, pieces ) ) {

			for ( int32_t k = 0; k < 3; k++ )
				out.triangles.push ( static_cast < uint32_t > ( v [ k ] ) );

			continue;

		}

		for ( int32_t i = 0; i + 2 < pieces.count ( ); i += 3 ) {

			int32_t a = polygon [ static_cast < size_t > ( pieces [ static_cast < size_t > ( i ) ] ) ];
			int32_t b = polygon [ static_cast < size_t > ( pieces [ static_cast < size_t > ( i + 1 ) ] ) ];
			int32_t c = polygon [ static_cast < size_t > ( pieces [ static_cast < size_t > ( i + 2 ) ] ) ];
			const float* pa = position_of ( a );
			const float* pb = position_of ( b );
			const float* pc = position_of ( c );
			float e [ 3 ] = { pb [ 0 ] - pa [ 0 ], pb [ 1 ] - pa [ 1 ], pb [ 2 ] - pa [ 2 ] };
			float f [ 3 ] = { pc [ 0 ] - pa [ 0 ], pc [ 1 ] - pa [ 1 ], pc [ 2 ] - pa [ 2 ] };
			float n [ 3 ] = { e [ 1 ] * f [ 2 ] - e [ 2 ] * f [ 1 ], e [ 2 ] * f [ 0 ] - e [ 0 ] * f [ 2 ], e [ 0 ] * f [ 1 ] - e [ 1 ] * f [ 0 ] };

			if ( n [ 0 ] * normal [ 0 ] + n [ 1 ] * normal [ 1 ] + n [ 2 ] * normal [ 2 ] < 0.0f )
				base::swap ( b, c );

			out.triangles.push ( static_cast < uint32_t > ( a ) );
			out.triangles.push ( static_cast < uint32_t > ( b ) );
			out.triangles.push ( static_cast < uint32_t > ( c ) );

		}

	}

	for ( uint32_t value : added )
		out.triangles.push ( value );

	return ring.count ( );

}