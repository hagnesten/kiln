#include "assets/fracture/fracture.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/utility/utility.h"

uint32_t assets::cut_vertex ( mod_mesh& out, base::list < cut_edge >& made, const mod_mesh& in, uint32_t a, uint32_t b, const float* da, const int32_t* ids ) {

	uint32_t ia = static_cast < uint32_t > ( ids [ a ] );
	uint32_t ib = static_cast < uint32_t > ( ids [ b ] );
	uint64_t key = ia < ib ? ( static_cast < uint64_t > ( ia ) << 32 ) | ib : ( static_cast < uint64_t > ( ib ) << 32 ) | ia;

	if ( ib < ia ) {

		uint32_t swap = a;

		a = b;
		b = swap;

	}

	for ( const cut_edge& edge : made )
		if ( edge.key == key )
			return edge.vertex;

	float t = da [ a ] / ( da [ a ] - da [ b ] );
	bool normals = in.normals.count ( ) == in.positions.count ( );
	bool uvs = in.uvs.count ( ) * 3 == in.positions.count ( ) * 2;
	uint32_t index = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

	for ( int32_t k = 0; k < 3; k++ )
		out.positions.push ( in.positions [ static_cast < size_t > ( a * 3 + k ) ] + ( in.positions [ static_cast < size_t > ( b * 3 + k ) ] - in.positions [ static_cast < size_t > ( a * 3 + k ) ] ) * t );

	for ( int32_t k = 0; normals && k < 3; k++ )
		out.normals.push ( in.normals [ static_cast < size_t > ( a * 3 + k ) ] + ( in.normals [ static_cast < size_t > ( b * 3 + k ) ] - in.normals [ static_cast < size_t > ( a * 3 + k ) ] ) * t );

	for ( int32_t k = 0; uvs && k < 2; k++ )
		out.uvs.push ( in.uvs [ static_cast < size_t > ( a * 2 + k ) ] + ( in.uvs [ static_cast < size_t > ( b * 2 + k ) ] - in.uvs [ static_cast < size_t > ( a * 2 + k ) ] ) * t );

	cut_edge& edge = made.emplace ( );

	edge.key = key;
	edge.vertex = index;

	return index;

}

void assets::position_ids ( const mod_mesh& mesh, base::list < int32_t >& out ) {

	int32_t count = mesh.positions.count ( ) / 3;
	base::list < int32_t > order;
	const float* p = mesh.positions.data ( );

	out.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t v = 0; v < count; v++ )
		order.push ( v );

	auto less = [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ )
			if ( p [ a * 3 + k ] != p [ b * 3 + k ] )
				return p [ a * 3 + k ] < p [ b * 3 + k ];

		return false;

	};

	base::sort ( order.data ( ), order.count ( ), less );

	for ( int32_t i = 0, id = -1; i < count; i++ ) {

		if ( i == 0 || less ( order [ static_cast < size_t > ( i - 1 ) ], order [ static_cast < size_t > ( i ) ] ) )
			id++;

		out [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ] = id;

	}

}

bool assets::ear_clip (const base::list < float >& flat, base::list < int32_t >& out ) {

	int32_t count = flat.count ( ) / 2;
	base::list < int32_t > left;

	out.clear ( );

	if ( count < 3 )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		left.push ( i );

	auto x = [ & ] ( int32_t i ) { return flat [ static_cast < size_t > ( i * 2 ) ]; };
	auto y = [ & ] ( int32_t i ) { return flat [ static_cast < size_t > ( i * 2 + 1 ) ]; };
	auto cross = [ & ] ( int32_t a, int32_t b, int32_t c ) { return ( x ( b ) - x ( a ) ) * ( y ( c ) - y ( a ) ) - ( y ( b ) - y ( a ) ) * ( x ( c ) - x ( a ) ); };

	int32_t guard = count * count + 8;

	while ( left.count ( ) > 3 && guard-- > 0 ) {

		bool clipped = false;

		for ( int32_t k = 0; k < left.count ( ) && !clipped; k++ ) {

			int32_t a = left [ static_cast < size_t > ( ( k + left.count ( ) - 1 ) % left.count ( ) ) ];
			int32_t b = left [ static_cast < size_t > ( k ) ];
			int32_t c = left [ static_cast < size_t > ( ( k + 1 ) % left.count ( ) ) ];

			if ( cross ( a, b, c ) <= 1e-12f )
				continue;

			bool empty = true;

			for ( int32_t other : left ) {

				if ( other == a || other == b || other == c )
					continue;

				if ( cross ( a, b, other ) >= 0.0f && cross ( b, c, other ) >= 0.0f && cross ( c, a, other ) >= 0.0f )
					empty = false;

			}

			if ( !empty )
				continue;

			out.push ( a );
			out.push ( b );
			out.push ( c );
			left.remove_at ( static_cast < size_t > ( k ) );
			clipped = true;

		}

		if ( !clipped ) {

			for ( int32_t k = 1; k + 1 < left.count ( ); k++ ) {

				out.push ( left [ 0 ] );
				out.push ( left [ static_cast < size_t > ( k ) ] );
				out.push ( left [ static_cast < size_t > ( k + 1 ) ] );

			}

			return true;

		}

	}

	if ( left.count ( ) == 3 ) {

		out.push ( left [ 0 ] );
		out.push ( left [ 1 ] );
		out.push ( left [ 2 ] );

	}

	return true;

}

bool assets::clip_mesh_plane ( const mod_mesh& in, const float* normal, float offset, mod_mesh& out ) {

	out = mod_mesh ( );

	int32_t vertex_count = in.positions.count ( ) / 3;
	bool normals = in.normals.count ( ) == in.positions.count ( );
	bool uvs = in.uvs.count ( ) * 3 == in.positions.count ( ) * 2;
	base::list < float > dist;
	base::list < int32_t > mapped;
	base::list < cut_edge > made;
	base::list < cut_segment > segments;

	base::list < int32_t > ids;

	position_ids ( in, ids );

	for ( int32_t v = 0; v < vertex_count; v++ )
		dist.push ( in.positions [ static_cast < size_t > ( v * 3 ) ] * normal [ 0 ] + in.positions [ static_cast < size_t > ( v * 3 + 1 ) ] * normal [ 1 ] + in.positions [ static_cast < size_t > ( v * 3 + 2 ) ] * normal [ 2 ] - offset );

	mapped.fill ( static_cast < size_t > ( vertex_count ), -1 );

	auto keep = [ & ] ( uint32_t v ) {

		if ( mapped [ v ] < 0 ) {

			mapped [ v ] = out.positions.count ( ) / 3;

			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( in.positions [ static_cast < size_t > ( v * 3 + k ) ] );

			for ( int32_t k = 0; normals && k < 3; k++ )
				out.normals.push ( in.normals [ static_cast < size_t > ( v * 3 + k ) ] );

			for ( int32_t k = 0; uvs && k < 2; k++ )
				out.uvs.push ( in.uvs [ static_cast < size_t > ( v * 2 + k ) ] );

		}

		return static_cast < uint32_t > ( mapped [ v ] );

	};

	for ( int32_t t = 0; t + 2 < in.triangles.count ( ); t += 3 ) {

		uint32_t corners [ 3 ] = { in.triangles [ static_cast < size_t > ( t ) ], in.triangles [ static_cast < size_t > ( t + 1 ) ], in.triangles [ static_cast < size_t > ( t + 2 ) ] };
		bool inside [ 3 ] = { dist [ corners [ 0 ] ] <= 0.0f, dist [ corners [ 1 ] ] <= 0.0f, dist [ corners [ 2 ] ] <= 0.0f };
		int32_t kept = ( inside [ 0 ] ? 1 : 0 ) + ( inside [ 1 ] ? 1 : 0 ) + ( inside [ 2 ] ? 1 : 0 );

		if ( kept == 0 )
			continue;

		if ( kept == 3 ) {

			for ( uint32_t corner : corners )
				out.triangles.push ( keep ( corner ) );

			continue;

		}

		uint32_t polygon [ 4 ] = { };
		bool fresh [ 4 ] = { };
		int32_t count = 0;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t here = corners [ k ];
			uint32_t next = corners [ ( k + 1 ) % 3 ];

			if ( inside [ k ] ) {

				polygon [ count ] = keep ( here );
				fresh [ count++ ] = false;

			}

			if ( inside [ k ] != inside [ ( k + 1 ) % 3 ] ) {

				polygon [ count ] = cut_vertex ( out, made, in, here, next, dist.data ( ), ids.data ( ) );
				fresh [ count++ ] = true;

			}

		}

		for ( int32_t k = 1; k + 1 < count; k++ ) {

			out.triangles.push ( polygon [ 0 ] );
			out.triangles.push ( polygon [ k ] );
			out.triangles.push ( polygon [ k + 1 ] );

		}

		for ( int32_t k = 0; k < count; k++ )
			if ( fresh [ k ] && fresh [ ( k + 1 ) % count ] ) {

				cut_segment& segment = segments.emplace ( );

				segment.from = polygon [ ( k + 1 ) % count ];
				segment.to = polygon [ k ];

			}

	}

	if ( out.triangles.empty ( ) )
		return false;

	float u [ 3 ];
	float axis [ 3 ] = { math::abs ( normal [ 0 ] ) < 0.9f ? 1.0f : 0.0f, math::abs ( normal [ 0 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f };
	float v [ 3 ];

	u [ 0 ] = axis [ 1 ] * normal [ 2 ] - axis [ 2 ] * normal [ 1 ];
	u [ 1 ] = axis [ 2 ] * normal [ 0 ] - axis [ 0 ] * normal [ 2 ];
	u [ 2 ] = axis [ 0 ] * normal [ 1 ] - axis [ 1 ] * normal [ 0 ];

	float length = math::sqrt ( u [ 0 ] * u [ 0 ] + u [ 1 ] * u [ 1 ] + u [ 2 ] * u [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ )
		u [ k ] /= length;

	v [ 0 ] = normal [ 1 ] * u [ 2 ] - normal [ 2 ] * u [ 1 ];
	v [ 1 ] = normal [ 2 ] * u [ 0 ] - normal [ 0 ] * u [ 2 ];
	v [ 2 ] = normal [ 0 ] * u [ 1 ] - normal [ 1 ] * u [ 0 ];

	base::list < uint8_t > used;

	used.fill ( static_cast < size_t > ( segments.count ( ) ), 0 );

	for ( int32_t s = 0; s < segments.count ( ); s++ ) {

		if ( used [ static_cast < size_t > ( s ) ] )
			continue;

		base::list < uint32_t > loop;
		int32_t at = s;
		bool closed = false;

		for ( int32_t guard = 0; guard <= segments.count ( ); guard++ ) {

			used [ static_cast < size_t > ( at ) ] = 1;
			loop.push ( segments [ static_cast < size_t > ( at ) ].from );

			uint32_t end = segments [ static_cast < size_t > ( at ) ].to;

			if ( end == segments [ static_cast < size_t > ( s ) ].from ) {

				closed = true;

				break;

			}

			int32_t next = -1;

			for ( int32_t k = 0; k < segments.count ( ) && next < 0; k++ )
				if ( !used [ static_cast < size_t > ( k ) ] && segments [ static_cast < size_t > ( k ) ].from == end )
					next = k;

			if ( next < 0 )
				break;

			at = next;

		}

		if ( !closed || loop.count ( ) < 3 )
			continue;

		base::list < float > flat;
		float area = 0.0f;

		for ( uint32_t corner : loop ) {

			const float* p = out.positions.data ( ) + corner * 3;

			flat.push ( p [ 0 ] * u [ 0 ] + p [ 1 ] * u [ 1 ] + p [ 2 ] * u [ 2 ] );
			flat.push ( p [ 0 ] * v [ 0 ] + p [ 1 ] * v [ 1 ] + p [ 2 ] * v [ 2 ] );

		}

		for ( int32_t k = 0; k < loop.count ( ); k++ ) {

			int32_t next = ( k + 1 ) % loop.count ( );

			area += flat [ static_cast < size_t > ( k * 2 ) ] * flat [ static_cast < size_t > ( next * 2 + 1 ) ] - flat [ static_cast < size_t > ( next * 2 ) ] * flat [ static_cast < size_t > ( k * 2 + 1 ) ];

		}

		if ( area < 0.0f ) {

			base::list < uint32_t > reversed;
			base::list < float > back;

			for ( int32_t k = loop.count ( ) - 1; k >= 0; k-- ) {

				reversed.push ( loop [ static_cast < size_t > ( k ) ] );
				back.push ( flat [ static_cast < size_t > ( k * 2 ) ] );
				back.push ( flat [ static_cast < size_t > ( k * 2 + 1 ) ] );

			}

			loop = static_cast < base::list < uint32_t >&& > ( reversed );
			flat = static_cast < base::list < float >&& > ( back );

		}

		base::list < int32_t > ears;
		uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

		ear_clip ( flat, ears );

		for ( int32_t k = 0; k < loop.count ( ); k++ ) {

			for ( int32_t c = 0; c < 3; c++ )
				out.positions.push ( out.positions [ static_cast < size_t > ( loop [ static_cast < size_t > ( k ) ] * 3 + c ) ] );

			for ( int32_t c = 0; normals && c < 3; c++ )
				out.normals.push ( normal [ c ] );

			if ( uvs ) {

				out.uvs.push ( flat [ static_cast < size_t > ( k * 2 ) ] * 0.05f );
				out.uvs.push ( flat [ static_cast < size_t > ( k * 2 + 1 ) ] * 0.05f );

			}

		}

		for ( int32_t ear : ears )
			out.triangles.push ( first + static_cast < uint32_t > ( ear ) );

	}

	return true;

}

float assets::mesh_volume ( const mod_mesh& mesh, float* center ) {

	double total = 0.0;
	double sum [ 3 ] = { };

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		const float* a = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t ) ] * 3;
		const float* b = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t + 1 ) ] * 3;
		const float* c = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t + 2 ) ] * 3;
		double six = static_cast < double > ( a [ 0 ] ) * ( b [ 1 ] * c [ 2 ] - b [ 2 ] * c [ 1 ] ) - a [ 1 ] * ( static_cast < double > ( b [ 0 ] ) * c [ 2 ] - b [ 2 ] * c [ 0 ] ) + a [ 2 ] * ( static_cast < double > ( b [ 0 ] ) * c [ 1 ] - b [ 1 ] * c [ 0 ] );

		total += six;

		for ( int32_t k = 0; k < 3; k++ )
			sum [ k ] += six * ( a [ k ] + b [ k ] + c [ k ] );

	}

	for ( int32_t k = 0; center && k < 3; k++ )
		center [ k ] = math::abs ( static_cast < float > ( total ) ) > 1e-12f ? static_cast < float > ( sum [ k ] / ( 4.0 * total ) ) : 0.0f;

	return static_cast < float > ( total / 6.0 );

}

int32_t assets::open_edges ( const mod_mesh& mesh ) {

	int32_t count = mesh.positions.count ( ) / 3;
	base::list < int64_t > keys;
	base::list < int32_t > order;
	base::list < int32_t > ids;

	for ( int32_t v = 0; v < count; v++ ) {

		int64_t key = 0;

		for ( int32_t k = 0; k < 3; k++ )
			key = key * 2000003 + static_cast < int64_t > ( math::round ( mesh.positions [ static_cast < size_t > ( v * 3 + k ) ] * 1000.0f ) );

		keys.push ( key );
		order.push ( v );

	}

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) { return keys [ static_cast < size_t > ( a ) ] < keys [ static_cast < size_t > ( b ) ]; } );
	ids.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t i = 0, id = -1; i < count; i++ ) {

		if ( i == 0 || keys [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ] != keys [ static_cast < size_t > ( order [ static_cast < size_t > ( i - 1 ) ] ) ] )
			id++;

		ids [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ] = id;

	}

	base::list < uint64_t > edges;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = static_cast < uint32_t > ( ids [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ] );
			uint32_t b = static_cast < uint32_t > ( ids [ mesh.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ] );

			if ( a != b )
				edges.push ( ( static_cast < uint64_t > ( a ) << 32 ) | b );

		}

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t open = 0;

	for ( uint64_t edge : edges ) {

		uint64_t twin = ( edge << 32 ) | ( edge >> 32 );
		int32_t low = 0;
		int32_t high = edges.count ( );

		while ( low < high ) {

			int32_t middle = ( low + high ) / 2;

			if ( edges [ static_cast < size_t > ( middle ) ] < twin )
				low = middle + 1;
			else
				high = middle;

		}

		if ( low >= edges.count ( ) || edges [ static_cast < size_t > ( low ) ] != twin )
			open++;

	}

	return open;

}

void assets::fracture_seeds ( const mod_mesh& mesh, int32_t count, uint32_t seed, base::list < float >& out ) {

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
	uint32_t state = seed * 747796405u + 2891336453u;

	out.clear ( );

	for ( int32_t i = 0; i + 2 < mesh.positions.count ( ); i += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], mesh.positions [ static_cast < size_t > ( i + k ) ] );
			high [ k ] = base::max ( high [ k ], mesh.positions [ static_cast < size_t > ( i + k ) ] );

		}

	for ( int32_t s = 0; s < count; s++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			state = state * 1664525u + 1013904223u;

			float t = 0.1f + 0.8f * static_cast < float > ( state >> 8 ) / 16777216.0f;

			out.push ( low [ k ] + ( high [ k ] - low [ k ] ) * t );

		}

}

bool assets::fracture_mesh ( const mod_mesh& mesh, const base::list < float >& seeds, base::list < fracture_piece >& out ) {

	out.clear ( );

	int32_t count = base::min ( seeds.count ( ) / 3, fracture_piece_limit );

	for ( int32_t i = 0; i < count; i++ ) {

		mod_mesh piece = mesh;
		bool alive = true;
		const float* mine = seeds.data ( ) + i * 3;

		for ( int32_t j = 0; j < count && alive; j++ ) {

			if ( j == i )
				continue;

			const float* other = seeds.data ( ) + j * 3;
			float normal [ 3 ] = { other [ 0 ] - mine [ 0 ], other [ 1 ] - mine [ 1 ], other [ 2 ] - mine [ 2 ] };
			float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

			if ( length < 1e-6f )
				continue;

			for ( int32_t k = 0; k < 3; k++ )
				normal [ k ] /= length;

			float offset = ( ( mine [ 0 ] + other [ 0 ] ) * normal [ 0 ] + ( mine [ 1 ] + other [ 1 ] ) * normal [ 1 ] + ( mine [ 2 ] + other [ 2 ] ) * normal [ 2 ] ) * 0.5f;
			mod_mesh clipped;

			alive = clip_mesh_plane ( piece, normal, offset, clipped );
			piece = static_cast < mod_mesh&& > ( clipped );

		}

		if ( !alive || piece.triangles.count ( ) < 12 )
			continue;

		fracture_piece& made = out.emplace ( );

		made.mesh = static_cast < mod_mesh&& > ( piece );
		made.volume = mesh_volume ( made.mesh, made.center );

	}

	return !out.empty ( );

}