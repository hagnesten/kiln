#include "editor/tools/compositor_ops/compositor_ops.h"
#include "editor/views/skeleton/skeleton.h"
#include "assets/compositor/compositor.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

bool models::compositor_is_plain ( const assets::node_graph& graph ) {

	if ( graph.nodes.count ( ) != 2 || graph.links.count ( ) != 1 )
		return false;

	const assets::graph_link& link = graph.links [ 0 ];

	return graph.nodes [ static_cast < size_t > ( link.from ) ].kind == static_cast < int32_t > ( assets::comp_kind::RENDER ) && graph.nodes [ static_cast < size_t > ( link.to ) ].kind == static_cast < int32_t > ( assets::comp_kind::OUTPUT );

}

void models::editor::ensure_compositor ( ) {

	if ( model_compositor_ready )
		return;

	assets::comp_default_graph ( model_compositor );
	model_compositor_ready = true;

}

bool models::editor::composite_buffers ( render::trace_buffers& buffers ) {

	ensure_compositor ( );

	if ( compositor_is_plain ( model_compositor ) )
		return false;

	size_t pixels = static_cast < size_t > ( buffers.width ) * static_cast < size_t > ( buffers.height );
	assets::comp_input input;
	base::list < float > out;

	input.width = buffers.width;
	input.height = buffers.height;
	input.color = buffers.color.count ( ) == pixels * 3 ? buffers.color.data ( ) : nullptr;
	input.albedo = buffers.albedo.count ( ) == pixels * 3 ? buffers.albedo.data ( ) : nullptr;
	input.depth = buffers.depth.count ( ) == pixels ? buffers.depth.data ( ) : nullptr;

	if ( !assets::comp_evaluate ( model_compositor, input, out ) )
		return false;

	buffers.color = static_cast < base::list < float >&& > ( out );

	return true;

}

bool models::editor::model_compositor_op ( const wchar_t* op, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note ) {

	ensure_compositor ( );

	const wchar_t* verb = op && *op ? op : L"list";
	assets::node_graph& graph = model_compositor;

	auto changed = [ & ] ( ) {

		model_node_fields_for = -1;
		redraw ( 2 );

		return true;

	};

	if ( base::same_text ( verb, L"show" ) || base::same_text ( verb, L"hide" ) || base::same_text ( verb, L"toggle" ) ) {

		model_node_view_open = base::same_text ( verb, L"toggle" ) ? !model_node_view_open : base::same_text ( verb, L"show" );
		note.add ( model_node_view_open ? L"The compositor's nodes show under the viewport" : L"Closed the compositor" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"kinds" ) ) {

		note.add ( L"Compositor nodes:" );

		for ( int32_t k = 0; k < assets::comp_kind_count; k++ ) {

			note.add ( L"\n" ).add ( assets::comp_kinds [ k ].name ).add ( L": " ).add ( assets::comp_kinds [ k ].about );

			for ( int32_t f = 0; f < assets::node_value_count && assets::comp_kinds [ k ].fields [ f ]; f++ )
				note.add ( f ? L", " : L" (" ).add ( assets::comp_kinds [ k ].fields [ f ] ).add ( L" " ).fixed ( assets::comp_kinds [ k ].defaults [ f ], 2 );

			if ( assets::comp_kinds [ k ].fields [ 0 ] )
				note.add ( L")" );

		}

		return true;

	}

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( L"Compositor: " ).number ( graph.nodes.count ( ) ).add ( L" nodes" ).add ( compositor_is_plain ( graph ) ? L", renders pass through unchanged" : L"" );

		for ( int32_t n = 0; n < graph.nodes.count ( ); n++ ) {

			const assets::graph_node& item = graph.nodes [ static_cast < size_t > ( n ) ];
			const assets::node_kind_info& info = assets::comp_kinds [ item.kind ];

			note.add ( L"\n" ).number ( n ).add ( L" " ).add ( info.name );

			for ( int32_t f = 0; f < assets::node_value_count && info.fields [ f ]; f++ )
				note.add ( f ? L", " : L": " ).add ( info.fields [ f ] ).add ( L" " ).fixed ( item.values [ f ], 2 );

			for ( int32_t s = 0; s < info.inputs; s++ ) {

				int32_t from = assets::graph_source ( graph, n, s );

				if ( from >= 0 )
					note.add ( L"; input " ).number ( s ).add ( L" from " ).number ( from );

			}

		}

		return true;

	}

	if ( base::same_text ( verb, L"reset" ) ) {

		assets::comp_default_graph ( graph );
		model_node_pick = -1;
		note.add ( L"The compositor is back to render into output" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"add" ) ) {

		int32_t found = assets::graph_find_kind ( assets::comp_kinds, assets::comp_kind_count, kind );

		if ( found < 0 ) {

			note.add ( L"Give a node kind; op kinds lists them." );

			return false;

		}

		int32_t made = assets::graph_add ( graph, assets::comp_kinds, assets::comp_kind_count, found, static_cast < float > ( x ), static_cast < float > ( y ) );

		if ( made < 0 ) {

			note.add ( L"The compositor is full." );

			return false;

		}

		if ( values && *values )
			parse_floats ( values, graph.nodes [ static_cast < size_t > ( made ) ].values, assets::node_value_count );

		model_node_pick = made;
		note.add ( L"Added " ).add ( assets::comp_kinds [ found ].name ).add ( L" as node " ).number ( made );

		return changed ( );

	}

	if ( base::same_text ( verb, L"set" ) ) {

		if ( node < 0 || node >= graph.nodes.count ( ) || !values || !*values ) {

			note.add ( L"Give a node number and values." );

			return false;

		}

		parse_floats ( values, graph.nodes [ static_cast < size_t > ( node ) ].values, assets::node_value_count );
		note.add ( L"Set node " ).number ( node );

		return changed ( );

	}

	if ( base::same_text ( verb, L"move" ) ) {

		if ( node < 0 || node >= graph.nodes.count ( ) ) {

			note.add ( L"Give a node number from list." );

			return false;

		}

		graph.nodes [ static_cast < size_t > ( node ) ].x = static_cast < float > ( x );
		graph.nodes [ static_cast < size_t > ( node ) ].y = static_cast < float > ( y );
		note.add ( L"Moved node " ).number ( node );

		return changed ( );

	}

	if ( base::same_text ( verb, L"link" ) ) {

		if ( !assets::graph_connect ( graph, assets::comp_kinds, node, target, socket < 0 ? 0 : socket ) ) {

			note.add ( L"That link is not possible: give node (from) and target (to) numbers and an input the target has, without making a loop." );

			return false;

		}

		note.add ( L"Linked node " ).number ( node ).add ( L" into node " ).number ( target );

		return changed ( );

	}

	if ( base::same_text ( verb, L"unlink" ) ) {

		if ( !assets::graph_disconnect ( graph, target, socket < 0 ? 0 : socket ) ) {

			note.add ( L"Nothing is linked there." );

			return false;

		}

		note.add ( L"Unlinked input " ).number ( socket < 0 ? 0 : socket ).add ( L" of node " ).number ( target );

		return changed ( );

	}

	if ( base::same_text ( verb, L"remove" ) ) {

		if ( !assets::graph_remove ( graph, node ) ) {

			note.add ( L"Give a node number from list." );

			return false;

		}

		model_node_pick = -1;
		note.add ( L"Removed node " ).number ( node );

		return changed ( );

	}

	note.add ( L"Compositor ops: show, hide, toggle, kinds, list, add, set, move, link, unlink, remove, reset." );

	return false;

}