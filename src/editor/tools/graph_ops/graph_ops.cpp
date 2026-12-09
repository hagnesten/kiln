#include "editor/tools/graph_ops/graph_ops.h"
#include "editor/views/skeleton/skeleton.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

int32_t models::editor::model_graph_op ( assets::node_graph& graph, const assets::node_kind_info* kinds, int32_t kind_count, const wchar_t* title, const wchar_t* verb, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note ) {

	auto changed = [ & ] ( ) {

		model_node_fields_for = -1;
		redraw ( 2 );

		return graph_op_done;

	};

	if ( base::same_text ( verb, L"kinds" ) ) {

		note.add ( title ).add ( L" nodes:" );

		for ( int32_t k = 0; k < kind_count; k++ ) {

			note.add ( L"\n" ).add ( kinds [ k ].name ).add ( L": " ).add ( kinds [ k ].about );

			for ( int32_t s = 0; s < kinds [ k ].inputs && kinds [ k ].sockets [ s ]; s++ )
				note.add ( s ? L", " : L"; inputs " ).number ( s ).add ( L" " ).add ( kinds [ k ].sockets [ s ] );

			for ( int32_t f = 0; f < assets::node_value_count && kinds [ k ].fields [ f ]; f++ )
				note.add ( f ? L", " : L"; values " ).add ( kinds [ k ].fields [ f ] ).add ( L" " ).fixed ( kinds [ k ].defaults [ f ], 2 );

		}

		return graph_op_done;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( title ).add ( L": " ).number ( graph.nodes.count ( ) ).add ( L" nodes" );

		for ( int32_t n = 0; n < graph.nodes.count ( ); n++ ) {

			const assets::graph_node& item = graph.nodes [ static_cast < size_t > ( n ) ];
			const assets::node_kind_info& info = kinds [ item.kind ];

			note.add ( L"\n" ).number ( n ).add ( L" " ).add ( info.name );

			for ( int32_t f = 0; f < assets::node_value_count && info.fields [ f ]; f++ )
				note.add ( f ? L", " : L": " ).add ( info.fields [ f ] ).add ( L" " ).fixed ( item.values [ f ], 2 );

			for ( int32_t s = 0; s < info.inputs; s++ ) {

				int32_t from = assets::graph_source ( graph, n, s );

				if ( from >= 0 )
					note.add ( L"; " ).add ( info.sockets [ s ] ? info.sockets [ s ] : L"input" ).add ( L" from " ).number ( from );

			}

		}

		return graph_op_done;

	}

	if ( base::same_text ( verb, L"add" ) ) {

		int32_t found = assets::graph_find_kind ( kinds, kind_count, kind );

		if ( found < 0 ) {

			note.add ( L"Give a node kind; op kinds lists them." );

			return graph_op_failed;

		}

		int32_t made = assets::graph_add ( graph, kinds, kind_count, found, static_cast < float > ( x ), static_cast < float > ( y ) );

		if ( made < 0 ) {

			note.add ( title ).add ( L" is full." );

			return graph_op_failed;

		}

		if ( values && *values )
			parse_floats ( values, graph.nodes [ static_cast < size_t > ( made ) ].values, assets::node_value_count );

		model_node_pick = made;
		note.add ( L"Added " ).add ( kinds [ found ].name ).add ( L" as node " ).number ( made );

		return changed ( );

	}

	bool known = node >= 0 && node < graph.nodes.count ( );

	if ( base::same_text ( verb, L"set" ) ) {

		if ( !known || !values || !*values ) {

			note.add ( L"Give a node number and values." );

			return graph_op_failed;

		}

		parse_floats ( values, graph.nodes [ static_cast < size_t > ( node ) ].values, assets::node_value_count );
		note.add ( L"Set node " ).number ( node );

		return changed ( );

	}

	if ( base::same_text ( verb, L"move" ) ) {

		if ( !known ) {

			note.add ( L"Give a node number from list." );

			return graph_op_failed;

		}

		graph.nodes [ static_cast < size_t > ( node ) ].x = static_cast < float > ( x );
		graph.nodes [ static_cast < size_t > ( node ) ].y = static_cast < float > ( y );
		note.add ( L"Moved node " ).number ( node );

		return changed ( );

	}

	if ( base::same_text ( verb, L"link" ) ) {

		if ( !assets::graph_connect ( graph, kinds, node, target, socket < 0 ? 0 : socket ) ) {

			note.add ( L"That link is not possible: give node (from) and target (to) numbers and an input the target has, without making a loop." );

			return graph_op_failed;

		}

		note.add ( L"Linked node " ).number ( node ).add ( L" into node " ).number ( target );

		return changed ( );

	}

	if ( base::same_text ( verb, L"unlink" ) ) {

		if ( !assets::graph_disconnect ( graph, target, socket < 0 ? 0 : socket ) ) {

			note.add ( L"Nothing is linked there." );

			return graph_op_failed;

		}

		note.add ( L"Unlinked input " ).number ( socket < 0 ? 0 : socket ).add ( L" of node " ).number ( target );

		return changed ( );

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		if ( !known || !kinds [ graph.nodes [ static_cast < size_t > ( node ) ].kind ].output || !assets::graph_remove ( graph, node ) ) {

			note.add ( L"Give a node number from list; the output node stays." );

			return graph_op_failed;

		}

		model_node_pick = -1;
		note.add ( L"Removed node " ).number ( node );

		return changed ( );

	}

	return graph_op_unknown;

}