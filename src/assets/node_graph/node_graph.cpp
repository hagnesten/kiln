#include "assets/node_graph/node_graph.h"
#include "base/strings/strings.h"

int32_t assets::graph_add ( node_graph& graph, const node_kind_info* kinds, int32_t kind_count, int32_t kind, float x, float y ) {

	if ( kind < 0 || kind >= kind_count || graph.nodes.count ( ) >= node_graph_limit )
		return -1;

	graph_node& made = graph.nodes.emplace ( );

	made.kind = kind;
	made.x = x;
	made.y = y;

	for ( int32_t k = 0; k < node_value_count; k++ )
		made.values [ k ] = kinds [ kind ].defaults [ k ];

	return graph.nodes.count ( ) - 1;

}

bool assets::graph_remove ( node_graph& graph, int32_t node ) {

	if ( node < 0 || node >= graph.nodes.count ( ) )
		return false;

	graph.nodes.remove_at ( static_cast < size_t > ( node ) );

	for ( int32_t l = graph.links.count ( ) - 1; l >= 0; l-- ) {

		graph_link& link = graph.links [ static_cast < size_t > ( l ) ];

		if ( link.from == node || link.to == node ) {

			graph.links.remove_at ( static_cast < size_t > ( l ) );

			continue;

		}

		if ( link.from > node )
			link.from--;

		if ( link.to > node )
			link.to--;

	}

	return true;

}

bool assets::graph_reaches ( const node_graph& graph, int32_t from, int32_t to ) {

	if ( from == to )
		return true;

	base::list < int32_t > pending;
	base::list < uint8_t > seen;

	seen.fill ( static_cast < size_t > ( graph.nodes.count ( ) ), 0 );
	pending.push ( from );

	while ( !pending.empty ( ) ) {

		int32_t at = pending.back ( );

		pending.pop ( );

		if ( at == to )
			return true;

		if ( at < 0 || at >= graph.nodes.count ( ) || seen [ static_cast < size_t > ( at ) ] )
			continue;

		seen [ static_cast < size_t > ( at ) ] = 1;

		for ( const graph_link& link : graph.links )
			if ( link.from == at )
				pending.push ( link.to );

	}

	return false;

}

bool assets::graph_connect ( node_graph& graph, const node_kind_info* kinds, int32_t from, int32_t to, int32_t socket ) {

	if ( from < 0 || to < 0 || from >= graph.nodes.count ( ) || to >= graph.nodes.count ( ) || from == to )
		return false;

	if ( !kinds [ graph.nodes [ static_cast < size_t > ( from ) ].kind ].output || socket < 0 || socket >= kinds [ graph.nodes [ static_cast < size_t > ( to ) ].kind ].inputs )
		return false;

	if ( graph_reaches ( graph, to, from ) )
		return false;

	graph_disconnect ( graph, to, socket );

	graph_link& made = graph.links.emplace ( );

	made.from = from;
	made.to = to;
	made.socket = socket;

	return true;

}

bool assets::graph_disconnect ( node_graph& graph, int32_t to, int32_t socket ) {

	for ( int32_t l = 0; l < graph.links.count ( ); l++ )
		if ( graph.links [ static_cast < size_t > ( l ) ].to == to && graph.links [ static_cast < size_t > ( l ) ].socket == socket ) {

			graph.links.remove_at ( static_cast < size_t > ( l ) );

			return true;

		}

	return false;

}

int32_t assets::graph_source ( const node_graph& graph, int32_t to, int32_t socket ) {

	for ( const graph_link& link : graph.links )
		if ( link.to == to && link.socket == socket )
			return link.from;

	return -1;

}

int32_t assets::graph_find_kind ( const node_kind_info* kinds, int32_t kind_count, const wchar_t* name ) {

	for ( int32_t k = 0; name && k < kind_count; k++ )
		if ( !base::compare_folded ( kinds [ k ].name, name ) )
			return k;

	return -1;

}