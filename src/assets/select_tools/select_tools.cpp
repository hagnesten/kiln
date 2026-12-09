#include "assets/select_tools/select_tools.h"
#include "base/sort/sort.h"
#include "base/math/math.h"

void assets::build_select_graph ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, select_graph& out ) {

	base::list < int32_t > order;
	base::list < uint64_t > pairs;

	out.canon.clear ( );

	for ( int32_t v = 0; v < count; v++ ) {

		order.push ( v );
		out.canon.push ( v );

	}

	base::sort ( order.data ( ), order.count ( ), [ positions ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ )
			if ( positions [ a * 3 + k ] != positions [ b * 3 + k ] )
				return positions [ a * 3 + k ] < positions [ b * 3 + k ];

		return a < b;

	} );

	for ( int32_t i = 1; i < order.count ( ); i++ ) {

		int32_t a = order [ static_cast < size_t > ( i - 1 ) ];
		int32_t b = order [ static_cast < size_t > ( i ) ];

		if ( positions [ a * 3 ] == positions [ b * 3 ] && positions [ a * 3 + 1 ] == positions [ b * 3 + 1 ] && positions [ a * 3 + 2 ] == positions [ b * 3 + 2 ] )
			out.canon [ static_cast < size_t > ( b ) ] = out.canon [ static_cast < size_t > ( a ) ];

	}

	for ( int32_t i = 0; i + 2 < index_count; i += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = indices [ i + k ];
			uint32_t b = indices [ i + ( k + 1 ) % 3 ];

			if ( a >= static_cast < uint32_t > ( count ) || b >= static_cast < uint32_t > ( count ) )
				continue;

			int32_t ca = out.canon [ a ];
			int32_t cb = out.canon [ b ];

			if ( ca == cb )
				continue;

			pairs.push ( static_cast < uint64_t > ( static_cast < uint32_t > ( ca ) ) << 32 | static_cast < uint32_t > ( cb ) );
			pairs.push ( static_cast < uint64_t > ( static_cast < uint32_t > ( cb ) ) << 32 | static_cast < uint32_t > ( ca ) );

		}

	base::sort ( pairs.data ( ), pairs.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );
	out.starts.clear ( );
	out.links.clear ( );
	out.starts.fill ( static_cast < size_t > ( count + 1 ), 0 );

	for ( int32_t i = 0; i < pairs.count ( ); i++ ) {

		if ( i > 0 && pairs [ static_cast < size_t > ( i ) ] == pairs [ static_cast < size_t > ( i - 1 ) ] )
			continue;

		out.starts [ static_cast < size_t > ( ( pairs [ static_cast < size_t > ( i ) ] >> 32 ) + 1 ) ]++;
		out.links.push ( static_cast < int32_t > ( pairs [ static_cast < size_t > ( i ) ] & 0xFFFFFFFFu ) );

	}

	for ( int32_t v = 0; v < count; v++ )
		out.starts [ static_cast < size_t > ( v + 1 ) ] += out.starts [ static_cast < size_t > ( v ) ];

}

void assets::spread_canon ( const select_graph& graph, base::list < uint8_t >& marks ) {

	base::list < uint8_t > by_canon;

	by_canon.fill ( static_cast < size_t > ( graph.canon.count ( ) ), 0 );

	for ( int32_t v = 0; v < marks.count ( ) && v < graph.canon.count ( ); v++ )
		if ( marks [ static_cast < size_t > ( v ) ] )
			by_canon [ static_cast < size_t > ( graph.canon [ static_cast < size_t > ( v ) ] ) ] = 1;

	for ( int32_t v = 0; v < marks.count ( ) && v < graph.canon.count ( ); v++ )
		marks [ static_cast < size_t > ( v ) ] = by_canon [ static_cast < size_t > ( graph.canon [ static_cast < size_t > ( v ) ] ) ];

}

int32_t assets::select_linked ( const select_graph& graph, base::list < uint8_t >& marks ) {

	base::list < uint8_t > reached;
	base::list < int32_t > queue;
	int32_t count = graph.canon.count ( );

	reached.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t v = 0; v < count && v < marks.count ( ); v++ ) {

		int32_t c = graph.canon [ static_cast < size_t > ( v ) ];

		if ( marks [ static_cast < size_t > ( v ) ] && !reached [ static_cast < size_t > ( c ) ] ) {

			reached [ static_cast < size_t > ( c ) ] = 1;
			queue.push ( c );

		}

	}

	for ( int32_t q = 0; q < queue.count ( ); q++ ) {

		int32_t at = queue [ static_cast < size_t > ( q ) ];

		for ( int32_t l = graph.starts [ static_cast < size_t > ( at ) ]; l < graph.starts [ static_cast < size_t > ( at + 1 ) ]; l++ ) {

			int32_t next = graph.links [ static_cast < size_t > ( l ) ];

			if ( !reached [ static_cast < size_t > ( next ) ] ) {

				reached [ static_cast < size_t > ( next ) ] = 1;
				queue.push ( next );

			}

		}

	}

	int32_t total = 0;

	for ( int32_t v = 0; v < count && v < marks.count ( ); v++ ) {

		marks [ static_cast < size_t > ( v ) ] = reached [ static_cast < size_t > ( graph.canon [ static_cast < size_t > ( v ) ] ) ];
		total += marks [ static_cast < size_t > ( v ) ];

	}

	return total;

}

int32_t assets::select_more ( const select_graph& graph, base::list < uint8_t >& marks ) {

	int32_t count = graph.canon.count ( );
	base::list < uint8_t > by_canon;
	base::list < uint8_t > grown;

	by_canon.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t v = 0; v < count && v < marks.count ( ); v++ )
		if ( marks [ static_cast < size_t > ( v ) ] )
			by_canon [ static_cast < size_t > ( graph.canon [ static_cast < size_t > ( v ) ] ) ] = 1;

	grown = by_canon;

	for ( int32_t c = 0; c < count; c++ )
		if ( by_canon [ static_cast < size_t > ( c ) ] )
			for ( int32_t l = graph.starts [ static_cast < size_t > ( c ) ]; l < graph.starts [ static_cast < size_t > ( c + 1 ) ]; l++ )
				grown [ static_cast < size_t > ( graph.links [ static_cast < size_t > ( l ) ] ) ] = 1;

	int32_t total = 0;

	for ( int32_t v = 0; v < count && v < marks.count ( ); v++ ) {

		marks [ static_cast < size_t > ( v ) ] = grown [ static_cast < size_t > ( graph.canon [ static_cast < size_t > ( v ) ] ) ];
		total += marks [ static_cast < size_t > ( v ) ];

	}

	return total;

}

int32_t assets::select_less ( const select_graph& graph, base::list < uint8_t >& marks ) {

	int32_t count = graph.canon.count ( );
	base::list < uint8_t > by_canon;
	base::list < uint8_t > kept;

	by_canon.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t v = 0; v < count && v < marks.count ( ); v++ )
		if ( marks [ static_cast < size_t > ( v ) ] )
			by_canon [ static_cast < size_t > ( graph.canon [ static_cast < size_t > ( v ) ] ) ] = 1;

	kept = by_canon;

	for ( int32_t c = 0; c < count; c++ )
		if ( by_canon [ static_cast < size_t > ( c ) ] )
			for ( int32_t l = graph.starts [ static_cast < size_t > ( c ) ]; l < graph.starts [ static_cast < size_t > ( c + 1 ) ]; l++ )
				if ( !by_canon [ static_cast < size_t > ( graph.links [ static_cast < size_t > ( l ) ] ) ] )
					kept [ static_cast < size_t > ( c ) ] = 0;

	int32_t total = 0;

	for ( int32_t v = 0; v < count && v < marks.count ( ); v++ ) {

		marks [ static_cast < size_t > ( v ) ] = kept [ static_cast < size_t > ( graph.canon [ static_cast < size_t > ( v ) ] ) ];
		total += marks [ static_cast < size_t > ( v ) ];

	}

	return total;

}

int32_t assets::select_path ( const select_graph& graph, const float* positions, int32_t from, int32_t to, base::list < uint8_t >& marks ) {

	int32_t count = graph.canon.count ( );

	if ( from < 0 || to < 0 || from >= count || to >= count )
		return 0;

	int32_t start = graph.canon [ static_cast < size_t > ( from ) ];
	int32_t goal = graph.canon [ static_cast < size_t > ( to ) ];
	base::list < float > best;
	base::list < int32_t > back;
	base::list < float > heap_cost;
	base::list < int32_t > heap_node;

	best.fill ( static_cast < size_t > ( count ), 1e30f );
	back.fill ( static_cast < size_t > ( count ), -1 );
	best [ static_cast < size_t > ( start ) ] = 0.0f;
	heap_cost.push ( 0.0f );
	heap_node.push ( start );

	auto swap_at = [ & ] ( int32_t a, int32_t b ) {

		base::swap ( heap_cost [ static_cast < size_t > ( a ) ], heap_cost [ static_cast < size_t > ( b ) ] );
		base::swap ( heap_node [ static_cast < size_t > ( a ) ], heap_node [ static_cast < size_t > ( b ) ] );

	};

	while ( !heap_cost.empty ( ) ) {

		float cost = heap_cost [ 0 ];
		int32_t at = heap_node [ 0 ];
		int32_t last = heap_cost.count ( ) - 1;

		swap_at ( 0, last );
		heap_cost.pop ( );
		heap_node.pop ( );

		for ( int32_t i = 0; ; ) {

			int32_t l = i * 2 + 1;
			int32_t r = l + 1;
			int32_t low = i;

			if ( l < heap_cost.count ( ) && heap_cost [ static_cast < size_t > ( l ) ] < heap_cost [ static_cast < size_t > ( low ) ] )
				low = l;

			if ( r < heap_cost.count ( ) && heap_cost [ static_cast < size_t > ( r ) ] < heap_cost [ static_cast < size_t > ( low ) ] )
				low = r;

			if ( low == i )
				break;

			swap_at ( i, low );
			i = low;

		}

		if ( cost > best [ static_cast < size_t > ( at ) ] )
			continue;

		if ( at == goal )
			break;

		for ( int32_t e = graph.starts [ static_cast < size_t > ( at ) ]; e < graph.starts [ static_cast < size_t > ( at + 1 ) ]; e++ ) {

			int32_t next = graph.links [ static_cast < size_t > ( e ) ];
			float d [ 3 ] = { positions [ next * 3 ] - positions [ at * 3 ], positions [ next * 3 + 1 ] - positions [ at * 3 + 1 ], positions [ next * 3 + 2 ] - positions [ at * 3 + 2 ] };
			float through = cost + math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

			if ( through >= best [ static_cast < size_t > ( next ) ] )
				continue;

			best [ static_cast < size_t > ( next ) ] = through;
			back [ static_cast < size_t > ( next ) ] = at;
			heap_cost.push ( through );
			heap_node.push ( next );

			for ( int32_t i = heap_cost.count ( ) - 1; i > 0; ) {

				int32_t up = ( i - 1 ) / 2;

				if ( heap_cost [ static_cast < size_t > ( up ) ] <= heap_cost [ static_cast < size_t > ( i ) ] )
					break;

				swap_at ( i, up );
				i = up;

			}

		}

	}

	if ( best [ static_cast < size_t > ( goal ) ] >= 1e30f )
		return 0;

	base::list < uint8_t > on_path;
	int32_t steps = 0;

	on_path.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t at = goal; at >= 0; at = back [ static_cast < size_t > ( at ) ] ) {

		on_path [ static_cast < size_t > ( at ) ] = 1;
		steps++;

	}

	for ( int32_t v = 0; v < count && v < marks.count ( ); v++ )
		marks [ static_cast < size_t > ( v ) ] = on_path [ static_cast < size_t > ( graph.canon [ static_cast < size_t > ( v ) ] ) ];

	return steps;

}

int32_t assets::select_similar ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, float degrees, base::list < uint8_t >& marks ) {

	base::list < float > normals;
	base::list < uint8_t > picked;
	int32_t faces = index_count / 3;

	for ( int32_t f = 0; f < faces; f++ ) {

		const uint32_t* c = indices + f * 3;
		bool valid = c [ 0 ] < static_cast < uint32_t > ( count ) && c [ 1 ] < static_cast < uint32_t > ( count ) && c [ 2 ] < static_cast < uint32_t > ( count );
		float n [ 3 ] = { };

		if ( valid ) {

			const float* a = positions + c [ 0 ] * 3;
			const float* b = positions + c [ 1 ] * 3;
			const float* d = positions + c [ 2 ] * 3;
			float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
			float v [ 3 ] = { d [ 0 ] - a [ 0 ], d [ 1 ] - a [ 1 ], d [ 2 ] - a [ 2 ] };

			n [ 0 ] = u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ];
			n [ 1 ] = u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ];
			n [ 2 ] = u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ];

			float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

			for ( int32_t k = 0; k < 3; k++ )
				n [ k ] = length > 1e-12f ? n [ k ] / length : 0.0f;

		}

		for ( int32_t k = 0; k < 3; k++ )
			normals.push ( n [ k ] );

		picked.push ( valid && marks [ c [ 0 ] ] && marks [ c [ 1 ] ] && marks [ c [ 2 ] ] ? 1 : 0 );

	}

	base::list < float > wanted;

	for ( int32_t f = 0; f < faces; f++ ) {

		if ( !picked [ static_cast < size_t > ( f ) ] )
			continue;

		const float* n = normals.data ( ) + f * 3;
		bool known = false;

		for ( int32_t w = 0; w + 2 < wanted.count ( ) && !known; w += 3 )
			known = n [ 0 ] * wanted [ static_cast < size_t > ( w ) ] + n [ 1 ] * wanted [ static_cast < size_t > ( w + 1 ) ] + n [ 2 ] * wanted [ static_cast < size_t > ( w + 2 ) ] > 0.9999f;

		for ( int32_t k = 0; !known && k < 3; k++ )
			wanted.push ( n [ k ] );

	}

	if ( wanted.empty ( ) )
		return 0;

	float limit = math::cos ( degrees * 3.14159265f / 180.0f );
	int32_t total = 0;

	for ( int32_t f = 0; f < faces; f++ ) {

		const float* n = normals.data ( ) + f * 3;
		bool close = false;

		for ( int32_t w = 0; w + 2 < wanted.count ( ) && !close; w += 3 )
			close = n [ 0 ] * wanted [ static_cast < size_t > ( w ) ] + n [ 1 ] * wanted [ static_cast < size_t > ( w + 1 ) ] + n [ 2 ] * wanted [ static_cast < size_t > ( w + 2 ) ] >= limit;

		if ( !close )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			marks [ indices [ f * 3 + k ] ] = 1;

	}

	for ( uint8_t mark : marks )
		total += mark;

	return total;

}