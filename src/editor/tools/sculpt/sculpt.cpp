#include "editor/tools/sculpt/sculpt.h"
#include "editor/tools/hitbox/hitbox.h"
#include "editor/tools/sculpt_layers/sculpt_layers.h"
#include "editor/tools/selection/selection.h"
#include "platform/parallel/parallel.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "assets/mesh_import/mesh_import.h"
#include "editor/shared/model_scene/model_scene.h"
#include "base/math/math.h"
#include "base/writer/writer.h"
#include "base/strings/strings.h"

bool models::parse_sculpt_points ( const wchar_t* text, base::list < float >& out ) {

	out.clear ( );

	if ( !text )
		return false;

	const wchar_t* at = text;

	while ( *at ) {

		while ( *at == L' ' || *at == L',' || *at == L';' || *at == L'\t' || *at == L'\n' || *at == L'\r' )
			at++;

		if ( !*at )
			break;

		wchar_t word [ 48 ] = { };
		int32_t length = 0;

		while ( *at && *at != L' ' && *at != L',' && *at != L';' && *at != L'\t' && *at != L'\n' && *at != L'\r' ) {

			if ( length < 47 )
				word [ length++ ] = *at;

			at++;

		}

		double value = 0.0;

		if ( !base::parse_real ( word, value ) )
			return false;

		out.push ( static_cast < float > ( value ) );

	}

	return out.count ( ) >= 3 && out.count ( ) % 3 == 0;

}

bool models::sculpt_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const base::list < float >& points, const assets::sculpt_settings& settings, doc_history::doc_step* step, sculpt_totals& out, base::text& problem, base::list < float >* mask, base::list < int32_t >* sets ) {

	out = sculpt_totals ( );

	base::list < assets::topology_call > calls;

	if ( !assets::read_topology_calls ( doc, mesh, calls ) || call < 0 || call >= calls.count ( ) ) {

		problem = base::text ( L"no such draw call" );

		return false;

	}

	const assets::topology_call target = calls [ static_cast < size_t > ( call ) ];
	assets::topology_mesh current;
	base::list < float > moved;
	base::list < uint8_t > touched;
	assets::sculpt_report report;

	if ( !assets::read_topology_mesh ( doc, target, current ) ) {

		problem = base::text ( L"the draw call's vertices cannot be read" );

		return false;

	}

	if ( !assets::sculpt_stroke ( current, points, settings, moved, touched, report, mask, sets ) ) {

		problem = base::text ( L"the stroke has no points" );

		return false;

	}

	out.dabs = report.dabs;
	out.largest_move = report.largest_move;

	if ( settings.brush == assets::sculpt_brush::mask || settings.brush == assets::sculpt_brush::face_set )
		return true;

	if ( !report.touched ) {

		problem = base::text ( L"the brush did not reach any vertex; put the stroke on the surface or widen the radius" );

		return false;

	}

	base::list < assets::mesh_vertex_data > vertex_list;

	if ( !assets::read_mesh_vertices ( doc, mesh, vertex_list ) ) {

		problem = base::text ( L"the vertex buffer cannot be read" );

		return false;

	}

	assets::mesh_vertex_data* data = nullptr;

	for ( assets::mesh_vertex_data& candidate : vertex_list )
		if ( candidate.buffer == target.vertex_buffer )
			data = &candidate;

	if ( !data ) {

		problem = base::text ( L"the draw call's vertex buffer is missing" );

		return false;

	}

	int32_t control = assets::control_block ( doc );

	if ( step ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		doc_history::doc_raw& raw = step->raws.emplace ( );

		raw.block = data->block;
		raw.before = doc.blocks [ static_cast < size_t > ( data->block ) ].raw;

	}

	for ( int32_t v = 0; v < data->count && v < touched.count ( ); v++ ) {

		if ( !touched [ static_cast < size_t > ( v ) ] )
			continue;

		assets::set_mesh_position ( *data, v, moved.data ( ) + static_cast < size_t > ( v ) * 3 );
		out.vertices++;

	}

	assets::store_mesh_vertices ( doc, *data );
	out.normals = assets::recompute_normals ( doc, target, touched );

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

	}

	return true;

}

bool models::editor::model_sculpt_dab ( math::vec2 at, math::rect view, bool invert ) {

	if ( !model_open || model_mesh.vertices.empty ( ) )
		return false;

	float radius_pixels = 36.0f;
	double field_value = 0.0;

	if ( model_sculpt_radius_field.text [ 0 ] && base::parse_real ( model_sculpt_radius_field.text, field_value ) && field_value > 2.0 )
		radius_pixels = static_cast < float > ( field_value );

	int32_t best = -1;
	float best_distance = radius_pixels;
	float eye [ 3 ] = { };
	float matrix [ 16 ] = { };

	render::orbit_matrix ( model_camera, view.w / base::max ( view.h, 1.0f ), 1.0f, 100000.0f, matrix, eye );

	if ( model_sculpt_used_revision != model_mesh_revision ) {

		model_sculpt_used.fill ( static_cast < size_t > ( model_mesh.vertices.count ( ) ), 0 );

		for ( const assets::model_part& part : model_mesh.parts )
			if ( part.lod_mask & 1u )
				for ( uint32_t i = 0; i < part.index_count; i++ ) {

					uint32_t index = model_mesh.indices [ static_cast < size_t > ( part.first_index + i ) ];

					if ( index < static_cast < uint32_t > ( model_sculpt_used.count ( ) ) )
						model_sculpt_used [ index ] = 1;

				}

		model_sculpt_used_revision = model_mesh_revision;

	}

	int32_t chunks = ( model_mesh.vertices.count ( ) + sculpt_pick_chunk - 1 ) / sculpt_pick_chunk;
	base::list < int32_t > chunk_best;
	base::list < float > chunk_distance;

	chunk_best.fill ( static_cast < size_t > ( chunks ), -1 );
	chunk_distance.fill ( static_cast < size_t > ( chunks ), radius_pixels );

	auto pick = [ & ] ( int32_t begin, int32_t end ) {

		for ( int32_t c = begin; c < end; c++ )
			for ( int32_t v = c * sculpt_pick_chunk; v < base::min ( ( c + 1 ) * sculpt_pick_chunk, model_mesh.vertices.count ( ) ); v++ ) {

				if ( !model_sculpt_used [ static_cast < size_t > ( v ) ] )
					continue;

				const assets::model_vertex& vertex = model_mesh.vertices [ static_cast < size_t > ( v ) ];
				math::vec2 screen;

				if ( !stage::project_point ( model_frame, view, vertex.position, screen ) )
					continue;

				float facing = ( eye [ 0 ] - vertex.position [ 0 ] ) * vertex.normal [ 0 ] + ( eye [ 1 ] - vertex.position [ 1 ] ) * vertex.normal [ 1 ] + ( eye [ 2 ] - vertex.position [ 2 ] ) * vertex.normal [ 2 ];
				float d = math::sqrt ( ( screen.x - at.x ) * ( screen.x - at.x ) + ( screen.y - at.y ) * ( screen.y - at.y ) );

				if ( facing > 0.0f && d < chunk_distance [ static_cast < size_t > ( c ) ] ) {

					chunk_distance [ static_cast < size_t > ( c ) ] = d;
					chunk_best [ static_cast < size_t > ( c ) ] = v;

				}

			}

	};

	platform::parallel_for ( chunks, 1, pick );

	for ( int32_t c = 0; c < chunks; c++ )
		if ( chunk_best [ static_cast < size_t > ( c ) ] >= 0 && chunk_distance [ static_cast < size_t > ( c ) ] < best_distance ) {

			best_distance = chunk_distance [ static_cast < size_t > ( c ) ];
			best = chunk_best [ static_cast < size_t > ( c ) ];

		}

	if ( best < 0 && model_sculpt_dyntopo && !model_sculpt_refining && !sculpt_brush_drags ( ) ) {

		float origin [ 3 ];
		float direction [ 3 ];
		float hit [ 3 ];

		if ( !screen_ray ( at, view, origin, direction ) || !vertex_paint_hit ( origin, direction, hit ) )
			return false;

		if ( model_sculpt_stroke ) {

			base::writer pulse;

			model_sculpt_finish ( pulse );

		}

		float reach_sine = 0.0f;
		float reach_cosine = 1.0f;
		float hit_depth = math::sqrt ( ( eye [ 0 ] - hit [ 0 ] ) * ( eye [ 0 ] - hit [ 0 ] ) + ( eye [ 1 ] - hit [ 1 ] ) * ( eye [ 1 ] - hit [ 1 ] ) + ( eye [ 2 ] - hit [ 2 ] ) * ( eye [ 2 ] - hit [ 2 ] ) );

		math::sin_cos ( model_camera.field * 0.5f, reach_sine, reach_cosine );

		float reach = 2.0f * hit_depth * reach_sine / base::max ( reach_cosine, 0.01f ) * radius_pixels / base::max ( view.h, 1.0f ) * sculpt_pulse_reach;
		base::list < int32_t > region;
		int32_t total = model_mesh.vertices.count ( );

		for ( int32_t i = 0; i + 2 < model_mesh.indices.count ( ); i += 3 ) {

			uint32_t corners [ 3 ] = { model_mesh.indices [ static_cast < size_t > ( i ) ], model_mesh.indices [ static_cast < size_t > ( i + 1 ) ], model_mesh.indices [ static_cast < size_t > ( i + 2 ) ] };

			if ( corners [ 0 ] >= static_cast < uint32_t > ( total ) || corners [ 1 ] >= static_cast < uint32_t > ( total ) || corners [ 2 ] >= static_cast < uint32_t > ( total ) )
				continue;

			if ( math::triangle_distance ( hit, model_mesh.vertices [ corners [ 0 ] ].position, model_mesh.vertices [ corners [ 1 ] ].position, model_mesh.vertices [ corners [ 2 ] ].position ) <= reach )
				for ( uint32_t corner : corners )
					region.push ( static_cast < int32_t > ( corner ) );

		}

		base::writer topo_note;

		if ( sculpt_dyntopo_region ( region, topo_note ) <= 0 )
			return false;

		model_sculpt_refining = true;

		bool again = model_sculpt_dab ( at, view, invert );

		model_sculpt_refining = false;

		return again;

	}

	if ( best < 0 )
		return false;

	const float* picked = model_mesh.vertices [ static_cast < size_t > ( best ) ].position;
	float depth = math::sqrt ( ( eye [ 0 ] - picked [ 0 ] ) * ( eye [ 0 ] - picked [ 0 ] ) + ( eye [ 1 ] - picked [ 1 ] ) * ( eye [ 1 ] - picked [ 1 ] ) + ( eye [ 2 ] - picked [ 2 ] ) * ( eye [ 2 ] - picked [ 2 ] ) );
	float half_sine = 0.0f;
	float half_cosine = 1.0f;

	math::sin_cos ( model_camera.field * 0.5f, half_sine, half_cosine );

	float radius = 2.0f * depth * half_sine / base::max ( half_cosine, 0.01f ) * radius_pixels / base::max ( view.h, 1.0f );

	if ( !model_sculpt_stroke ) {

		if ( !model_refresh_spans ( ) )
			return false;

		int32_t mesh = -1;
		int32_t buffer = -1;
		int32_t local = -1;

		for ( const vertex_span& span : model_spans )
			if ( best >= span.first && best < span.first + span.count ) {

				mesh = span.mesh;
				buffer = span.buffer;
				local = best - span.first;

			}

		base::list < assets::topology_call > calls;

		if ( mesh < 0 || !assets::read_topology_calls ( model, mesh, calls ) )
			return false;

		int32_t call = -1;

		for ( int32_t c = 0; c < calls.count ( ) && call < 0; c++ ) {

			assets::topology_mesh probe;

			if ( calls [ static_cast < size_t > ( c ) ].vertex_buffer != buffer || calls [ static_cast < size_t > ( c ) ].meshlets || !assets::read_topology_mesh ( model, calls [ static_cast < size_t > ( c ) ], probe ) )
				continue;

			for ( uint32_t corner : probe.triangles )
				if ( static_cast < int32_t > ( corner ) == local )
					call = c;

		}

		base::list < assets::mesh_vertex_data > vertex_list;

		if ( call < 0 || !assets::read_mesh_vertices ( model, mesh, vertex_list ) )
			return false;

		model_sculpt_block = -1;

		for ( const assets::mesh_vertex_data& data : vertex_list )
			if ( data.buffer == buffer )
				model_sculpt_block = data.block;

		int32_t control = assets::control_block ( model );

		if ( model_sculpt_block < 0 || control < 0 )
			return false;

		model_sculpt_step = doc_history::doc_step ( );
		model_sculpt_step.block = control;
		model_sculpt_step.before = model.blocks [ static_cast < size_t > ( control ) ].tree;

		doc_history::doc_raw& raw = model_sculpt_step.raws.emplace ( );

		raw.block = model_sculpt_block;
		raw.before = model.blocks [ static_cast < size_t > ( model_sculpt_block ) ].raw;
		model_sculpt_mesh = mesh;
		model_sculpt_call = call;
		model_sculpt_dabs = 0;

		assets::topology_mesh topology;

		if ( !assets::read_topology_mesh ( model, calls [ static_cast < size_t > ( call ) ], topology ) || !assets::begin_sculpt_session ( topology, model_sculpt_session ) )
			return false;

		model_sculpt_display_first = 0;

		for ( const vertex_span& span : model_spans )
			if ( span.mesh == mesh && span.buffer == buffer )
				model_sculpt_display_first = span.first;

		sculpt_layers_ready ( );

		assets::sculpt_surface& layers = model_sculpt_session.surface;

		for ( int32_t w = 0; w < layers.welds; w++ )
			for ( int32_t m = layers.first_vertex [ static_cast < size_t > ( w ) ]; m < layers.first_vertex [ static_cast < size_t > ( w ) + 1 ]; m++ ) {

				int32_t display = model_sculpt_display_first + layers.members [ static_cast < size_t > ( m ) ];

				if ( display < 0 || display >= model_sculpt_mask.count ( ) )
					continue;

				layers.mask [ static_cast < size_t > ( w ) ] = base::max ( layers.mask [ static_cast < size_t > ( w ) ], model_sculpt_mask [ static_cast < size_t > ( display ) ] );
				layers.face_set [ static_cast < size_t > ( w ) ] = model_sculpt_sets [ static_cast < size_t > ( display ) ];

			}

		model_sculpt_dirty_low = -1;
		model_sculpt_dirty_high = -1;
		model_sculpt_stroke = true;

	}

	assets::sculpt_settings settings;
	float source [ 3 ];
	double strength = 0.5;

	assets::view_to_source ( picked, source );

	if ( model_sculpt_strength_field.text [ 0 ] )
		base::parse_real ( model_sculpt_strength_field.text, strength );

	settings.brush = static_cast < assets::sculpt_brush > ( base::clamp ( model_sculpt_brush, 0, assets::sculpt_brush_count - 1 ) );
	settings.radius = radius;
	settings.strength = static_cast < float > ( base::clamp ( strength, 0.0, 1.0 ) );
	settings.mirror = model_sculpt_mirror;
	settings.symmetry = model_sculpt_symmetry;
	settings.alpha = static_cast < assets::sculpt_alpha > ( base::clamp ( model_sculpt_alpha, 0, assets::sculpt_alpha_count - 1 ) );
	sculpt_alpha_settings ( settings );
	settings.method = static_cast < assets::sculpt_method > ( base::clamp ( model_sculpt_method, 0, assets::sculpt_method_count - 1 ) );
	settings.face_set_only = model_sculpt_face_set_only;
	settings.face_set_value = model_sculpt_face_set_value;
	settings.subtract = invert;

	bool dragging = settings.brush == assets::sculpt_brush::grab || settings.brush == assets::sculpt_brush::snake_hook || settings.brush == assets::sculpt_brush::thumb || settings.brush == assets::sculpt_brush::elastic || settings.brush == assets::sculpt_brush::pose || settings.brush == assets::sculpt_brush::boundary || settings.brush == assets::sculpt_brush::cloth;

	if ( dragging ) {

		if ( model_sculpt_dabs == 0 ) {

			model_sculpt_dabs = 1;

			return true;

		}

		float per_pixel = 2.0f * depth * half_sine / base::max ( half_cosine, 0.01f ) / base::max ( view.h, 1.0f );
		float yaw_sine = 0.0f;
		float yaw_cosine = 1.0f;
		float dx = ( at.x - model_sculpt_last.x ) * per_pixel;
		float dy = ( at.y - model_sculpt_last.y ) * per_pixel;

		math::sin_cos ( model_camera.yaw, yaw_sine, yaw_cosine );

		float moving_view [ 3 ] = { yaw_cosine * dx, -dy, -yaw_sine * dx };

		assets::view_to_source ( moving_view, settings.delta );

	}

	base::list < int32_t > changed;
	const assets::sculpt_surface& surface = model_sculpt_session.surface;

	assets::sculpt_session_dab ( model_sculpt_session, settings, source, changed );
	model_sculpt_dabs++;

	if ( settings.brush == assets::sculpt_brush::mask || settings.brush == assets::sculpt_brush::face_set ) {

		for ( int32_t w = 0; w < surface.welds; w++ )
			for ( int32_t m = surface.first_vertex [ static_cast < size_t > ( w ) ]; m < surface.first_vertex [ static_cast < size_t > ( w ) + 1 ]; m++ ) {

				int32_t display = model_sculpt_display_first + surface.members [ static_cast < size_t > ( m ) ];

				if ( display < 0 || display >= model_sculpt_mask.count ( ) )
					continue;

				model_sculpt_mask [ static_cast < size_t > ( display ) ] = surface.mask [ static_cast < size_t > ( w ) ];
				model_sculpt_sets [ static_cast < size_t > ( display ) ] = surface.face_set [ static_cast < size_t > ( w ) ];

			}

		redraw ( 2 );

		return true;

	}

	for ( int32_t w : changed )
		for ( int32_t m = surface.first_vertex [ static_cast < size_t > ( w ) ]; m < surface.first_vertex [ static_cast < size_t > ( w ) + 1 ]; m++ ) {

			int32_t display = model_sculpt_display_first + surface.members [ static_cast < size_t > ( m ) ];

			if ( display < 0 || display >= model_mesh.vertices.count ( ) )
				continue;

			float view_position [ 3 ];
			float view_normal [ 3 ];

			source_to_view ( surface.positions.data ( ) + static_cast < size_t > ( w ) * 3, view_position );
			source_to_view ( surface.normals.data ( ) + static_cast < size_t > ( w ) * 3, view_normal );

			for ( int32_t k = 0; k < 3; k++ ) {

				model_mesh.vertices [ static_cast < size_t > ( display ) ].position [ k ] = view_position [ k ];
				model_mesh.vertices [ static_cast < size_t > ( display ) ].normal [ k ] = view_normal [ k ];

				if ( display < model_display.vertices.count ( ) ) {

					model_display.vertices [ static_cast < size_t > ( display ) ].position [ k ] = view_position [ k ];
					model_display.vertices [ static_cast < size_t > ( display ) ].normal [ k ] = view_normal [ k ];

				}

			}

			model_sculpt_dirty_low = model_sculpt_dirty_low < 0 ? display : base::min ( model_sculpt_dirty_low, display );
			model_sculpt_dirty_high = base::max ( model_sculpt_dirty_high, display );

		}

	redraw ( 2 );

	return true;

}

void models::editor::model_sculpt_push_range ( ) {

	if ( model_sculpt_dirty_low < 0 || !owner )
		return;

	int32_t first = model_sculpt_dirty_low;
	int32_t count = model_sculpt_dirty_high - model_sculpt_dirty_low + 1;
	base::list < float > packed;

	model_sculpt_dirty_low = -1;
	model_sculpt_dirty_high = -1;

	if ( model_stage.mesh_uploaded != model_display_revision || first + count > model_display.vertices.count ( ) ) {

		model_display_revision++;

		return;

	}

	packed.reserve ( static_cast < size_t > ( count ) * stage::mesh_vertex_floats );

	for ( int32_t v = first; v < first + count; v++ ) {

		const assets::model_vertex& vertex = model_display.vertices [ static_cast < size_t > ( v ) ];

		for ( int32_t k = 0; k < 3; k++ )
			packed.push ( vertex.position [ k ] );

		for ( int32_t k = 0; k < 3; k++ )
			packed.push ( vertex.normal [ k ] );

		packed.push ( vertex.uv [ 0 ] );
		packed.push ( vertex.uv [ 1 ] );

	}

	if ( !owner->scene_update_range ( packed.data ( ), first, count ) )
		model_display_revision++;

}

int32_t models::editor::model_sculpt_finish ( base::writer& note ) {

	if ( !model_sculpt_stroke )
		return 0;

	model_sculpt_stroke = false;

	if ( !model_sculpt_dabs )
		return 0;

	if ( model_sculpt_brush == static_cast < int32_t > ( assets::sculpt_brush::mask ) || model_sculpt_brush == static_cast < int32_t > ( assets::sculpt_brush::face_set ) ) {

		int32_t marked = 0;

		for ( float value : model_sculpt_mask )
			marked += value > 0.5f ? 1 : 0;

		model_sculpt_session = assets::sculpt_session ( );
		model_sculpt_step = doc_history::doc_step ( );

		if ( model_sculpt_brush == static_cast < int32_t > ( assets::sculpt_brush::mask ) )
			note.add ( L"Mask now covers " ).number ( marked ).add ( L" vertices; other brushes leave them alone" );
		else
			note.add ( L"Painted face set " ).number ( model_sculpt_face_set_value );

		return model_sculpt_dabs;

	}

	base::list < float > moved;
	base::list < uint8_t > touched;
	base::list < assets::topology_call > calls;
	base::list < assets::mesh_vertex_data > vertex_list;
	base::list < int32_t > refine_region;

	assets::sculpt_session_result ( model_sculpt_session, moved, touched );

	for ( int32_t v = 0; model_sculpt_dyntopo && v < touched.count ( ); v++ )
		if ( touched [ static_cast < size_t > ( v ) ] )
			refine_region.push ( model_sculpt_display_first + v );

	if ( assets::read_topology_calls ( model, model_sculpt_mesh, calls ) && model_sculpt_call < calls.count ( ) && assets::read_mesh_vertices ( model, model_sculpt_mesh, vertex_list ) ) {

		for ( assets::mesh_vertex_data& data : vertex_list ) {

			if ( data.block != model_sculpt_block )
				continue;

			for ( int32_t v = 0; v < data.count && v < touched.count ( ); v++ )
				if ( touched [ static_cast < size_t > ( v ) ] )
					assets::set_mesh_position ( data, v, moved.data ( ) + static_cast < size_t > ( v ) * 3 );

			assets::store_mesh_vertices ( model, data );
			assets::recompute_normals ( model, calls [ static_cast < size_t > ( model_sculpt_call ) ], touched );

		}

	}

	model_sculpt_session = assets::sculpt_session ( );
	model_sculpt_step.after = model.blocks [ static_cast < size_t > ( model_sculpt_step.block ) ].tree;

	for ( doc_history::doc_raw& raw : model_sculpt_step.raws )
		raw.after = model.blocks [ static_cast < size_t > ( raw.block ) ].raw;

	note.add ( L"Sculpted " ).add ( assets::sculpt_brush_names [ base::clamp ( model_sculpt_brush, 0, assets::sculpt_brush_count - 1 ) ] ).add ( L" over " ).number ( model_sculpt_dabs ).add ( L" dabs on mesh " ).number ( model_sculpt_mesh ).add ( L" call " ).number ( model_sculpt_call );
	model_sculpt_step.label = base::text ( note.text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( model_sculpt_step ) );
	model_sculpt_step = doc_history::doc_step ( );
	model_rebuild ( );

	if ( model_sculpt_dyntopo && !refine_region.empty ( ) )
		sculpt_dyntopo_region ( refine_region, note );

	return model_sculpt_dabs;

}

bool models::editor::sculpt_brush_drags ( ) const {

	assets::sculpt_brush brush = static_cast < assets::sculpt_brush > ( base::clamp ( model_sculpt_brush, 0, assets::sculpt_brush_count - 1 ) );

	return brush == assets::sculpt_brush::grab || brush == assets::sculpt_brush::snake_hook || brush == assets::sculpt_brush::thumb || brush == assets::sculpt_brush::elastic || brush == assets::sculpt_brush::pose || brush == assets::sculpt_brush::boundary || brush == assets::sculpt_brush::cloth;

}

int32_t models::editor::sculpt_dyntopo_region ( const base::list < int32_t >& vertices, base::writer& note ) {

	if ( vertices.empty ( ) )
		return 0;

	base::list < int32_t > kept = model_selection;
	base::writer refined;
	int32_t changed = 0;

	model_selection = vertices;
	sort_unique ( model_selection );

	int32_t split = model_geometry_op ( L"refine", model_sculpt_detail, 1.0f, refined );

	if ( split > 0 ) {

		note.add ( L"; dyntopo: " ).add ( refined.text ( ) );
		changed += split;

	}

	base::writer collapsed;
	int32_t merged = !model_selection.empty ( ) ? model_geometry_op ( L"coarsen", model_sculpt_detail * sculpt_collapse_share, 1.0f, collapsed ) : 0;

	if ( merged > 0 ) {

		note.add ( L"; dyntopo: " ).add ( collapsed.text ( ) );
		changed += merged;

	}

	model_selection = kept;
	model_sculpt_mask.clear ( );
	model_sculpt_sets.clear ( );

	return changed;

}

void models::editor::model_sculpt_release ( base::writer& note ) {

	if ( model_sculpt_holding && model_sculpt_mark >= 0 && model_steps.at > model_sculpt_mark + 1 && model_steps.at == model_steps.steps.count ( ) ) {

		base::writer label;

		label.add ( L"Sculpt " ).add ( assets::sculpt_brush_names [ base::clamp ( model_sculpt_brush, 0, assets::sculpt_brush_count - 1 ) ] ).add ( L" with dyntopo" );
		model_steps.merge_from ( model_sculpt_mark, label.text ( ) );

		if ( !note.size ( ) )
			note.add ( label.text ( ) );

	}

	model_sculpt_holding = false;
	model_sculpt_mark = -1;

}

bool models::editor::model_sculpt ( int32_t mesh, int32_t call, const wchar_t* brush, const wchar_t* points, float radius, float strength, const wchar_t* mirror, const wchar_t* delta, bool subtract, base::writer& note ) {

	if ( !model_open ) {

		note.add ( L"Open a model first." );

		return false;

	}

	assets::sculpt_settings settings;
	base::list < float > stroke;
	base::list < float > moving;

	if ( !assets::parse_sculpt_brush ( brush, settings.brush ) ) {

		note.add ( L"Brushes:" );

		for ( int32_t k = 0; k < assets::sculpt_brush_count; k++ )
			note.add ( k ? L", " : L" " ).add ( assets::sculpt_brush_names [ k ] );

		return false;

	}

	if ( !parse_sculpt_points ( points, stroke ) ) {

		note.add ( L"Give the stroke as x y z points in model units, separated by spaces, commas or semicolons." );

		return false;

	}

	bool dragging = settings.brush == assets::sculpt_brush::grab || settings.brush == assets::sculpt_brush::snake_hook || settings.brush == assets::sculpt_brush::thumb || settings.brush == assets::sculpt_brush::elastic || settings.brush == assets::sculpt_brush::pose || settings.brush == assets::sculpt_brush::cloth;

	if ( ( dragging || ( delta && *delta ) ) && ( !parse_sculpt_points ( delta, moving ) || moving.count ( ) != 3 ) ) {

		note.add ( L"This brush needs a delta of x y z units to drag by." );

		return false;

	}

	for ( int32_t k = 0; k < moving.count ( ) && k < 3; k++ )
		settings.delta [ k ] = moving [ static_cast < size_t > ( k ) ];

	settings.radius = radius;
	settings.strength = strength;
	settings.subtract = subtract;
	settings.symmetry = model_sculpt_symmetry;
	settings.mirror = model_sculpt_mirror;
	settings.alpha = static_cast < assets::sculpt_alpha > ( base::clamp ( model_sculpt_alpha, 0, assets::sculpt_alpha_count - 1 ) );
	sculpt_alpha_settings ( settings );
	settings.method = static_cast < assets::sculpt_method > ( base::clamp ( model_sculpt_method, 0, assets::sculpt_method_count - 1 ) );
	settings.face_set_only = model_sculpt_face_set_only;
	settings.face_set_value = model_sculpt_face_set_value;

	if ( mirror && *mirror ) {

		settings.mirror = -1;
		settings.symmetry = 0;

		for ( const wchar_t* at = mirror; *at; at++ )
			settings.symmetry |= *at == L'x' ? 1 : *at == L'y' ? 2 : *at == L'z' ? 4 : 0;

	}

	int32_t stroke_points = stroke.count ( ) / 3;
	bool shaping = settings.brush != assets::sculpt_brush::mask && settings.brush != assets::sculpt_brush::face_set;

	if ( !model_sculpt_dyntopo || !shaping )
		return sculpt_pass ( mesh, call, stroke, settings, brush, note );

	int32_t mark = model_steps.at;
	int32_t passes = 0;
	int32_t reshaped = 0;
	float reach = settings.radius * sculpt_pulse_reach;

	for ( int32_t start = 0; start < stroke_points; start += sculpt_pulse_points ) {

		base::list < float > chunk;
		base::writer pass_note;
		int32_t stop = base::min ( start + sculpt_pulse_points, stroke_points );

		for ( int32_t p = start; p < stop; p++ )
			for ( int32_t k = 0; k < 3; k++ )
				chunk.push ( stroke [ static_cast < size_t > ( p ) * 3 + static_cast < size_t > ( k ) ] );

		base::list < int32_t > region;
		int32_t total = model_mesh.vertices.count ( );

		for ( int32_t i = 0; i + 2 < model_mesh.indices.count ( ); i += 3 ) {

			uint32_t corners [ 3 ] = { model_mesh.indices [ static_cast < size_t > ( i ) ], model_mesh.indices [ static_cast < size_t > ( i + 1 ) ], model_mesh.indices [ static_cast < size_t > ( i + 2 ) ] };
			float placed [ 3 ] [ 3 ];

			if ( corners [ 0 ] >= static_cast < uint32_t > ( total ) || corners [ 1 ] >= static_cast < uint32_t > ( total ) || corners [ 2 ] >= static_cast < uint32_t > ( total ) )
				continue;

			for ( int32_t k = 0; k < 3; k++ )
				assets::view_to_source ( model_mesh.vertices [ corners [ k ] ].position, placed [ k ] );

			for ( int32_t c = 0; c + 2 < chunk.count ( ); c += 3 )
				if ( math::triangle_distance ( chunk.data ( ) + c, placed [ 0 ], placed [ 1 ], placed [ 2 ] ) <= reach ) {

					for ( uint32_t corner : corners )
						region.push ( static_cast < int32_t > ( corner ) );

					break;

				}

		}

		base::writer topo_note;

		reshaped += sculpt_dyntopo_region ( region, topo_note );

		if ( !sculpt_pass ( mesh, call, chunk, settings, brush, pass_note ) ) {

			if ( model_steps.at > mark + 1 )
				model_steps.merge_from ( mark, nullptr );

			note.add ( pass_note.text ( ) );

			return passes > 0;

		}

		passes++;

	}

	base::writer label;

	label.add ( L"Sculpt " ).add ( brush ).add ( L" with dyntopo" );

	if ( model_steps.at > mark + 1 )
		model_steps.merge_from ( mark, label.text ( ) );

	note.add ( L"Sculpted " ).add ( brush ).add ( L" in " ).number ( passes ).add ( L" passes, dyntopo adding detail ahead of each and changing " ).number ( reshaped ).add ( L" edges in all; one undo step" );

	return true;

}

bool models::editor::sculpt_pass ( int32_t mesh, int32_t call, const base::list < float >& stroke, const assets::sculpt_settings& settings, const wchar_t* brush, base::writer& note ) {

	doc_history::doc_step step;
	sculpt_totals totals;
	base::text problem;
	base::list < float > local_mask;
	base::list < int32_t > local_sets;
	int32_t first = -1;
	int32_t span_count = 0;
	base::list < assets::topology_call > calls;

	sculpt_layers_ready ( );

	if ( model_refresh_spans ( ) && assets::read_topology_calls ( model, mesh, calls ) && call >= 0 && call < calls.count ( ) )
		for ( const vertex_span& span : model_spans )
			if ( span.mesh == mesh && span.buffer == calls [ static_cast < size_t > ( call ) ].vertex_buffer ) {

				first = span.first;
				span_count = span.count;

			}

	for ( int32_t v = 0; first >= 0 && v < span_count && first + v < model_sculpt_mask.count ( ); v++ ) {

		local_mask.push ( model_sculpt_mask [ static_cast < size_t > ( first + v ) ] );
		local_sets.push ( model_sculpt_sets [ static_cast < size_t > ( first + v ) ] );

	}

	if ( !sculpt_doc ( model, mesh, call, stroke, settings, &step, totals, problem, first >= 0 ? &local_mask : nullptr, first >= 0 ? &local_sets : nullptr ) ) {

		note.add ( L"Cannot sculpt: " ).add ( problem.get ( ) );

		return false;

	}

	for ( int32_t v = 0; first >= 0 && v < local_mask.count ( ) && first + v < model_sculpt_mask.count ( ); v++ ) {

		model_sculpt_mask [ static_cast < size_t > ( first + v ) ] = local_mask [ static_cast < size_t > ( v ) ];
		model_sculpt_sets [ static_cast < size_t > ( first + v ) ] = local_sets [ static_cast < size_t > ( v ) ];

	}

	if ( settings.brush == assets::sculpt_brush::mask || settings.brush == assets::sculpt_brush::face_set ) {

		int32_t marked = 0;

		for ( float value : model_sculpt_mask )
			marked += value > 0.5f ? 1 : 0;

		note.add ( settings.brush == assets::sculpt_brush::mask ? L"Mask now covers " : L"Face set painted; mask covers " ).number ( marked ).add ( L" vertices" );
		redraw ( 2 );

		return true;

	}

	note.add ( L"Sculpted " ).add ( brush ).add ( L" over " ).number ( totals.dabs ).add ( L" dabs: " ).number ( totals.vertices ).add ( L" vertices moved, the largest by " ).fixed ( totals.largest_move, 3 ).add ( L" units, " ).number ( totals.normals ).add ( L" normals recomputed" );
	step.label = base::text ( base::writer ( ).add ( L"Sculpt " ).add ( brush ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}