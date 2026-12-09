#include "editor/tools/selection/selection.h"
#include "assets/poly_loops/poly_loops.h"
#include "assets/select_modes/select_modes.h"
#include "assets/select_tools/select_tools.h"
#include "editor/tools/mesh/mesh.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::sort_unique ( base::list < int32_t >& values ) {

	if ( values.empty ( ) )
		return;

	int32_t high = 0;

	for ( int32_t value : values )
		high = base::max ( high, value );

	base::list < bool > seen;

	for ( int32_t k = 0; k <= high; k++ )
		seen.push ( false );

	for ( int32_t value : values )
		if ( value >= 0 )
			seen [ static_cast < size_t > ( value ) ] = true;

	values.clear ( );

	for ( int32_t k = 0; k <= high; k++ )
		if ( seen [ static_cast < size_t > ( k ) ] )
			values.push ( k );

}

bool models::editor::model_refresh_spans ( ) {

	if ( model_spans_ready )
		return model_span_total == model_mesh.vertices.count ( );

	model_spans_ready = true;

	if ( !build_vertex_spans ( model, model_spans, model_span_total ) )
		model_span_total = -1;

	return model_span_total == model_mesh.vertices.count ( );

}

bool models::editor::model_move_selection ( const float* offset, float scale ) {

	if ( model_selection.empty ( ) || !model_refresh_spans ( ) )
		return false;

	doc_history::doc_step step;

	if ( !move_vertices_doc ( model, model_spans, model_selection, offset, scale, &step ) )
		return false;

	step.label = base::text ( base::writer ( ).add ( L"Move " ).number ( model_selection.count ( ) ).add ( L" vertices" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}

int32_t models::editor::model_delete_faces ( ) {

	if ( model_selection.empty ( ) || !model_refresh_spans ( ) )
		return 0;

	doc_history::doc_step step;
	int32_t removed = delete_faces_doc ( model, model_spans, model_selection, &step );

	if ( removed <= 0 )
		return 0;

	step.label = base::text ( base::writer ( ).add ( L"Delete " ).number ( removed ).add ( removed == 1 ? L" face" : L" faces" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return removed;

}

int32_t models::editor::model_grow_selection ( ) {

	int32_t total = model_mesh.vertices.count ( );
	base::list < bool > marked;

	for ( int32_t k = 0; k < total; k++ )
		marked.push ( false );

	for ( int32_t index : model_selection )
		if ( index >= 0 && index < total )
			marked [ static_cast < size_t > ( index ) ] = true;

	base::list < int32_t > added;

	for ( int32_t i = 0; i + 2 < model_mesh.indices.count ( ); i += 3 ) {

		uint32_t corners [ 3 ] = { model_mesh.indices [ static_cast < size_t > ( i ) ], model_mesh.indices [ static_cast < size_t > ( i + 1 ) ], model_mesh.indices [ static_cast < size_t > ( i + 2 ) ] };
		bool any = false;

		for ( uint32_t corner : corners )
			any = any || ( corner < static_cast < uint32_t > ( total ) && marked [ corner ] );

		if ( !any )
			continue;

		for ( uint32_t corner : corners )
			if ( corner < static_cast < uint32_t > ( total ) )
				added.push ( static_cast < int32_t > ( corner ) );

	}

	for ( int32_t index : added )
		model_selection.push ( index );

	sort_unique ( model_selection );
	redraw ( 2 );

	return model_selection.count ( );

}

int32_t models::editor::model_select_loop ( bool ring ) {

	if ( model_selection.count ( ) < 2 || !model_refresh_spans ( ) )
		return 0;

	int32_t first = model_selection [ 0 ];
	int32_t second = -1;
	const vertex_span* span = nullptr;

	for ( const vertex_span& candidate : model_spans )
		if ( first >= candidate.first && first < candidate.first + candidate.count )
			span = &candidate;

	if ( !span )
		return 0;

	base::list < assets::topology_call > calls;
	assets::topology_mesh mesh;
	bool found = false;

	if ( !assets::read_topology_calls ( model, span->mesh, calls ) )
		return 0;

	for ( const assets::topology_call& call : calls )
		if ( !found && call.vertex_buffer == span->buffer )
			found = assets::read_topology_mesh ( model, call, mesh );

	if ( !found )
		return 0;

	assets::poly_quads quads;

	assets::find_quads ( mesh, quads );

	int32_t a = first - span->first;

	for ( int32_t index : model_selection ) {

		int32_t local = index - span->first;

		if ( second < 0 && local >= 0 && local < span->count && local < quads.canon.count ( ) && quads.canon [ static_cast < size_t > ( local ) ] != quads.canon [ static_cast < size_t > ( a ) ] )
			second = local;

	}

	if ( second < 0 )
		return 0;

	base::list < uint8_t > keep;

	keep.fill ( static_cast < size_t > ( quads.canon.count ( ) ), 0 );

	if ( ring ) {

		base::list < int32_t > triangles;
		base::list < int32_t > sides;

		if ( !assets::edge_ring ( mesh, quads, a, second, triangles, sides ) )
			return 0;

		for ( int32_t i = 0; i < triangles.count ( ); i++ ) {

			int32_t corners [ 4 ];

			assets::quad_corners ( mesh, quads, triangles [ static_cast < size_t > ( i ) ], corners );

			int32_t s = sides [ static_cast < size_t > ( i ) ];
			const int32_t picks [ 4 ] = { corners [ s ], corners [ ( s + 1 ) % 4 ], corners [ ( s + 2 ) % 4 ], corners [ ( s + 3 ) % 4 ] };

			for ( int32_t v : picks )
				keep [ static_cast < size_t > ( quads.canon [ static_cast < size_t > ( v ) ] ) ] = 1;

		}

	} else {

		base::list < int32_t > loop;

		if ( !assets::edge_loop ( mesh, quads, a, second, loop ) )
			return 0;

		for ( int32_t c : loop )
			keep [ static_cast < size_t > ( c ) ] = 1;

	}

	model_selection.clear ( );

	for ( int32_t v = 0; v < span->count && v < quads.canon.count ( ); v++ )
		if ( keep [ static_cast < size_t > ( quads.canon [ static_cast < size_t > ( v ) ] ) ] )
			model_selection.push ( span->first + v );

	sort_unique ( model_selection );
	redraw ( 2 );

	return model_selection.count ( );

}

int32_t models::editor::model_select_rule ( const wchar_t* rule, double value, bool add ) {

	if ( base::same_text ( rule, L"loop" ) || base::same_text ( rule, L"ring" ) )
		return model_select_loop ( base::same_text ( rule, L"ring" ) );

	if ( assets::select_mode_index ( rule ) >= 0 )
		return model_set_select_mode ( assets::select_mode_index ( rule ) );

	if ( base::same_text ( rule, L"linked" ) || base::same_text ( rule, L"more" ) || base::same_text ( rule, L"less" ) || base::same_text ( rule, L"similar" ) || base::same_text ( rule, L"path" ) )
		return model_select_graph_rule ( rule, value );

	if ( !add )
		model_selection.clear ( );

	if ( base::same_text ( rule, L"grow" ) )
		return model_grow_selection ( );

	if ( base::same_text ( rule, L"mesh" ) ) {

		if ( model_refresh_spans ( ) )
			for ( const vertex_span& span : model_spans )
				if ( span.mesh == static_cast < int32_t > ( value ) )
					for ( int32_t v = 0; v < span.count; v++ )
						model_selection.push ( span.first + v );

	} else {

		bool above = base::same_text ( rule, L"above" );
		bool below = base::same_text ( rule, L"below" );

		for ( int32_t v = 0; ( above || below ) && v < model_mesh.vertices.count ( ); v++ ) {

			float height = model_mesh.vertices [ static_cast < size_t > ( v ) ].position [ 1 ];

			if ( ( above && height > value ) || ( below && height < value ) )
				model_selection.push ( v );

		}

	}

	sort_unique ( model_selection );
	redraw ( 2 );

	return model_selection.count ( );

}

int32_t models::editor::model_select_graph_rule ( const wchar_t* rule, double value ) {

	int32_t total = model_mesh.vertices.count ( );
	base::list < float > positions;
	base::list < uint8_t > marks;
	assets::select_graph graph;
	int32_t ends [ 2 ] = { -1, -1 };

	for ( int32_t v = 0; v < total; v++ )
		for ( int32_t k = 0; k < 3; k++ )
			positions.push ( model_mesh.vertices [ static_cast < size_t > ( v ) ].position [ k ] );

	marks.fill ( static_cast < size_t > ( total ), 0 );

	for ( int32_t index : model_selection )
		if ( index >= 0 && index < total )
			marks [ static_cast < size_t > ( index ) ] = 1;

	assets::build_select_graph ( positions.data ( ), total, model_mesh.indices.data ( ), model_mesh.indices.count ( ), graph );

	if ( base::same_text ( rule, L"path" ) ) {

		for ( int32_t index : model_selection ) {

			if ( index < 0 || index >= total )
				continue;

			if ( ends [ 0 ] < 0 )
				ends [ 0 ] = index;
			else if ( graph.canon [ static_cast < size_t > ( index ) ] != graph.canon [ static_cast < size_t > ( ends [ 0 ] ) ] )
				ends [ 1 ] = index;

		}

		if ( ends [ 1 ] < 0 || !assets::select_path ( graph, positions.data ( ), ends [ 0 ], ends [ 1 ], marks ) )
			return 0;

	} else if ( base::same_text ( rule, L"linked" ) )
		assets::select_linked ( graph, marks );
	else if ( base::same_text ( rule, L"more" ) )
		assets::select_more ( graph, marks );
	else if ( base::same_text ( rule, L"less" ) )
		assets::select_less ( graph, marks );
	else if ( !assets::select_similar ( positions.data ( ), total, model_mesh.indices.data ( ), model_mesh.indices.count ( ), value > 0.0 ? static_cast < float > ( value ) : 10.0f, marks ) )
		return 0;

	assets::spread_canon ( graph, marks );
	model_selection.clear ( );

	for ( int32_t v = 0; v < total; v++ )
		if ( marks [ static_cast < size_t > ( v ) ] )
			model_selection.push ( v );

	redraw ( 2 );

	return model_selection.count ( );

}

int32_t models::editor::model_set_select_mode ( int32_t mode ) {

	if ( mode < assets::select_vertex || mode > assets::select_face )
		return -1;

	model_select_mode = mode;
	assets::filter_selection ( model_mesh.indices.data ( ), model_mesh.indices.count ( ), model_mesh.vertices.count ( ), mode, model_selection );
	redraw ( 2 );

	return model_selection.count ( );

}

bool models::editor::model_selection_center ( float* out ) const {

	out [ 0 ] = out [ 1 ] = out [ 2 ] = 0.0f;

	int32_t count = 0;

	for ( int32_t v : model_selection ) {

		if ( v < 0 || v >= model_mesh.vertices.count ( ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] += model_mesh.vertices [ static_cast < size_t > ( v ) ].position [ k ];

		count++;

	}

	if ( !count )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] /= static_cast < float > ( count );

	return true;

}

int32_t models::editor::model_select_box ( math::rect box, math::rect view, bool add ) {

	base::list < int32_t > kept;

	if ( add )
		kept = model_selection;

	model_selection.clear ( );

	bool posed = ( model_animating ( ) || model_ik_active || model_constrained ) && model_skinned.count ( ) >= model_mesh.vertices.count ( ) * stage::mesh_vertex_floats;

	for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ ) {

		const float* position = posed ? model_skinned.data ( ) + static_cast < size_t > ( v ) * stage::mesh_vertex_floats : model_mesh.vertices [ static_cast < size_t > ( v ) ].position;
		math::vec2 at;

		if ( stage::project_point ( model_frame, view, position, at ) && box.contains ( at ) )
			model_selection.push ( v );

	}

	assets::filter_selection ( model_mesh.indices.data ( ), model_mesh.indices.count ( ), model_mesh.vertices.count ( ), model_select_mode, model_selection );

	for ( int32_t v : kept )
		model_selection.push ( v );

	sort_unique ( model_selection );
	redraw ( 2 );

	return model_selection.count ( );

}