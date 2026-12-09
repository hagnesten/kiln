#include "editor/tools/compositor_ops/compositor_ops.h"
#include "editor/tools/graph_ops/graph_ops.h"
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

		model_node_view_open = base::same_text ( verb, L"toggle" ) ? !( model_node_view_open && model_node_target == 0 ) : base::same_text ( verb, L"show" );
		model_node_target = 0;
		model_node_pick = -1;
		note.add ( model_node_view_open ? L"The compositor's nodes show under the viewport" : L"Closed the compositor" );

		return changed ( );

	}

	if ( base::same_text ( verb, L"reset" ) ) {

		assets::comp_default_graph ( graph );
		model_node_pick = -1;
		note.add ( L"The compositor is back to render into output" );

		return changed ( );

	}

	int32_t done = model_graph_op ( graph, assets::comp_kinds, assets::comp_kind_count, L"The compositor", verb, kind, node, target, socket, values, x, y, note );

	if ( done != graph_op_unknown )
		return done == graph_op_done;

	note.add ( L"Compositor ops: show, hide, toggle, kinds, list, add, set, move, link, unlink, remove, reset." );

	return false;

}