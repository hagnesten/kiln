#include "editor/tools/uv/uv.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/udim/udim.h"
#include "base/writer/writer.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

bool models::call_uvs ( const assets::editable_doc& doc, const assets::topology_call& call, base::list < float >& uvs ) {

	uvs.clear ( );

	base::list < assets::mesh_vertex_data > vertices;

	if ( !assets::read_mesh_vertices ( doc, call.mesh, vertices ) )
		return false;

	for ( const assets::mesh_vertex_data& data : vertices ) {

		if ( data.buffer != call.vertex_buffer || data.uv_offset < 0 )
			continue;

		assets::vertex_field field;

		field.format = data.uv_format;
		field.offset = data.uv_offset;

		for ( int32_t v = 0; v < data.count; v++ ) {

			float value [ 2 ] = { };

			assets::read_field ( data.bytes.data ( ) + static_cast < size_t > ( v ) * data.stride, field, 2, value );
			uvs.push ( value [ 0 ] );
			uvs.push ( value [ 1 ] );

		}

		return true;

	}

	return false;

}

bool models::unwrap_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call_index, float margin, doc_history::doc_step* step, uv_totals& out, base::text& problem, bool angle ) {

	out = uv_totals ( );

	base::list < assets::topology_call > calls;
	assets::topology_mesh current;

	if ( !assets::read_topology_calls ( doc, mesh, calls ) || call_index < 0 || call_index >= calls.count ( ) ) {

		problem = base::text ( L"there is no such draw call" );

		return false;

	}

	const assets::topology_call call = calls [ static_cast < size_t > ( call_index ) ];

	if ( !assets::read_topology_mesh ( doc, call, current ) || current.triangles.empty ( ) ) {

		problem = base::text ( L"the draw call's mesh cannot be read" );

		return false;

	}

	base::list < uint32_t > live;

	for ( int32_t t = 0; t + 2 < current.triangles.count ( ); t += 3 ) {

		uint32_t a = current.triangles [ static_cast < size_t > ( t ) ];
		uint32_t b = current.triangles [ static_cast < size_t > ( t + 1 ) ];
		uint32_t c = current.triangles [ static_cast < size_t > ( t + 2 ) ];

		if ( a == b || b == c || a == c )
			continue;

		live.push ( a );
		live.push ( b );
		live.push ( c );

	}

	assets::uv_unwrap_result result;
	assets::uv_angle_report angles;
	bool unwrapped = angle ? assets::unwrap_angle ( current.positions.data ( ), current.vertex_count, live, margin, result, angles ) : assets::unwrap_box ( current.positions.data ( ), current.vertex_count, live, margin, result );

	if ( !unwrapped ) {

		problem = base::text ( L"the faces could not be unwrapped" );

		return false;

	}

	base::list < int32_t > blocks;

	if ( !assets::topology_blocks ( doc, call, blocks ) ) {

		problem = base::text ( L"the mesh buffers could not be found" );

		return false;

	}

	if ( step ) {

		int32_t control = assets::control_block ( doc );

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

		for ( int32_t block : blocks ) {

			doc_history::doc_raw& raw = step->raws.emplace ( );

			raw.block = block;
			raw.before = doc.blocks [ static_cast < size_t > ( block ) ].raw;

		}

		doc_history::doc_tree& tree = step->trees.emplace ( );

		tree.block = call.data_block;
		tree.before = doc.blocks [ static_cast < size_t > ( call.data_block ) ].tree;

	}

	if ( !result.sources.empty ( ) || live.count ( ) != current.triangles.count ( ) ) {

		assets::topology_edit edit;
		base::list < int32_t > touched;

		edit.sources = result.sources;
		edit.positions = result.positions;
		edit.triangles = result.triangles;

		if ( call.meshlets || call.morphs ) {

			problem = base::text ( L"this draw call is split into meshlets or has morph targets, so its seams cannot be split" );

			return false;

		}

		if ( !assets::apply_topology ( doc, call, edit, touched, problem ) )
			return false;

	}

	base::list < assets::mesh_vertex_data > vertices;

	if ( !assets::read_mesh_vertices ( doc, mesh, vertices ) ) {

		problem = base::text ( L"the vertex buffer could not be read back" );

		return false;

	}

	bool written = false;

	for ( assets::mesh_vertex_data& data : vertices ) {

		if ( data.buffer != call.vertex_buffer || data.uv_offset < 0 )
			continue;

		for ( int32_t v = 0; v < data.count && v * 2 + 1 < result.uvs.count ( ); v++ ) {

			if ( result.uvs [ static_cast < size_t > ( v * 2 ) ] < 0.0f )
				continue;

			assets::write_field ( data.bytes.data ( ) + static_cast < size_t > ( v ) * data.stride, data.uv_offset, data.uv_format, 2, result.uvs.data ( ) + static_cast < size_t > ( v ) * 2 );

		}

		assets::store_mesh_vertices ( doc, data );
		written = true;

	}

	if ( !written ) {

		problem = base::text ( L"the draw call's vertices have no texture coordinates" );

		return false;

	}

	if ( step ) {

		step->after = doc.blocks [ static_cast < size_t > ( step->block ) ].tree;

		for ( doc_history::doc_raw& raw : step->raws )
			raw.after = doc.blocks [ static_cast < size_t > ( raw.block ) ].raw;

		for ( doc_history::doc_tree& tree : step->trees )
			tree.after = doc.blocks [ static_cast < size_t > ( tree.block ) ].tree;

	}

	out.triangles = live.count ( ) / 3;
	out.charts = result.charts;
	out.seam_vertices = result.seam_vertices;
	out.used_area = result.used_area;
	out.angle_error_box = angles.angle_error_box;
	out.angle_error = angles.angle_error;
	out.flipped = angles.flipped;

	return true;

}

bool models::editor::model_unwrap ( int32_t mesh, int32_t call, float margin, base::writer& note, bool angle ) {

	doc_history::doc_step step;
	uv_totals totals;
	base::text problem;

	if ( !model_open || !unwrap_doc ( model, mesh, call, margin, &step, totals, problem, angle ) ) {

		note.add ( L"Unwrap failed: " ).add ( problem.get ( ) ? problem.get ( ) : L"no model is open" );

		return false;

	}

	note.add ( L"Unwrapped " ).number ( totals.triangles ).add ( L" triangles into " ).number ( totals.charts ).add ( L" charts, " ).number ( totals.seam_vertices ).add ( L" seam vertices, " ).number ( static_cast < int64_t > ( totals.used_area * 100.0f + 0.5f ) ).add ( L"% of the square used" );

	if ( angle )
		note.add ( L", angle-based: mean angle error " ).fixed ( totals.angle_error * 57.2957795, 2 ).add ( L" degrees against " ).fixed ( totals.angle_error_box * 57.2957795, 2 ).add ( L" for box projection, " ).number ( totals.flipped ).add ( L" flipped triangles" );
	step.label = base::text ( base::writer ( ).add ( L"Unwrap mesh " ).number ( mesh ).add ( L" call " ).number ( call ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );
	model_uv_mesh = mesh;
	model_uv_call = call;
	model_uv_keep_pins ( mesh, note );

	return true;

}

bool models::move_uvs_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, float du, float dv, float scale, float turn, doc_history::doc_step* step, int32_t& moved ) {

	moved = 0;

	int32_t control = assets::control_block ( doc );
	float sine = 0.0f;
	float cosine = 1.0f;

	math::sin_cos ( turn * 0.0174532925f, sine, cosine );

	if ( step && control >= 0 ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( const vertex_span& span : spans ) {

		base::list < int32_t > picked;

		for ( int32_t index : selection )
			if ( index >= span.first && index < span.first + span.count )
				picked.push ( index - span.first );

		if ( picked.empty ( ) )
			continue;

		base::list < assets::mesh_vertex_data > vertices;

		if ( !assets::read_mesh_vertices ( doc, span.mesh, vertices ) )
			continue;

		for ( assets::mesh_vertex_data& data : vertices ) {

			if ( data.buffer != span.buffer || data.uv_offset < 0 )
				continue;

			assets::vertex_field field;
			double center [ 2 ] = { };
			int32_t used = 0;

			field.format = data.uv_format;
			field.offset = data.uv_offset;

			for ( int32_t v : picked ) {

				float value [ 2 ] = { };

				if ( v >= data.count )
					continue;

				assets::read_field ( data.bytes.data ( ) + static_cast < size_t > ( v ) * data.stride, field, 2, value );
				center [ 0 ] += value [ 0 ];
				center [ 1 ] += value [ 1 ];
				used++;

			}

			if ( !used )
				continue;

			center [ 0 ] /= used;
			center [ 1 ] /= used;

			doc_history::doc_raw* raw = nullptr;

			if ( step ) {

				raw = &step->raws.emplace ( );
				raw->block = data.block;
				raw->before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			}

			for ( int32_t v : picked ) {

				float value [ 2 ] = { };

				if ( v >= data.count )
					continue;

				uint8_t* bytes = data.bytes.data ( ) + static_cast < size_t > ( v ) * data.stride;

				assets::read_field ( bytes, field, 2, value );

				float x = static_cast < float > ( ( value [ 0 ] - center [ 0 ] ) * scale );
				float y = static_cast < float > ( ( value [ 1 ] - center [ 1 ] ) * scale );
				float result [ 2 ] = { static_cast < float > ( center [ 0 ] + x * cosine - y * sine + du ), static_cast < float > ( center [ 1 ] + x * sine + y * cosine + dv ) };

				assets::write_field ( bytes, data.uv_offset, data.uv_format, 2, result );
				moved++;

			}

			assets::store_mesh_vertices ( doc, data );

			if ( raw )
				step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		}

	}

	if ( step && control >= 0 )
		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	return moved > 0;

}

bool models::editor::model_move_uvs ( float du, float dv, float scale, float turn, base::writer& note ) {

	if ( !model_open || model_selection.empty ( ) || !model_refresh_spans ( ) ) {

		note.add ( L"Select vertices first." );

		return false;

	}

	doc_history::doc_step step;
	int32_t moved = 0;

	if ( !move_uvs_doc ( model, model_spans, model_selection, du, dv, scale, turn, &step, moved ) ) {

		note.add ( L"No selected vertex has texture coordinates." );

		return false;

	}

	note.add ( L"Moved the UVs of " ).number ( moved ).add ( L" vertices" );
	step.label = base::text ( base::writer ( ).add ( L"Move UVs of " ).number ( moved ).add ( L" vertices" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );
	model_uv_revision = -1;

	return true;

}
void models::editor::draw_model_uvs ( math::rect area ) {

	base::list < assets::topology_call > calls;
	assets::topology_mesh current;

	if ( !assets::read_topology_calls ( model, model_uv_mesh, calls ) || model_uv_call < 0 || model_uv_call >= calls.count ( ) )
		return;

	const assets::topology_call& call = calls [ static_cast < size_t > ( model_uv_call ) ];

	if ( model_uv_revision != model_mesh_revision ) {

		model_uv_revision = model_mesh_revision;

		if ( !assets::read_topology_mesh ( model, call, current ) || !call_uvs ( model, call, model_uv_points ) )
			model_uv_points.clear ( );

		model_uv_triangles = current.triangles;

	}

	plugin::painter& c = paint ( );
	float side = area.h - 20.0f;
	math::rect square ( area.x + 180.0f, area.y + 10.0f, side, side );
	base::writer heading;

	c.fill ( area, 0.0f, ink ( tone::PANEL ) );
	c.fill ( math::rect ( area.x, area.y, area.w, 1.0f ), 0.0f, ink ( tone::LINE ) );
	heading.add ( L"UVs, mesh " ).number ( model_uv_mesh ).add ( L" call " ).number ( model_uv_call );
	c.text ( heading.text ( ), render::font::SMALL_STRONG, math::vec2 ( area.x + 12.0f, area.y + 18.0f ), ink ( tone::INK ), render::align::LEFT, 160.0f );
	const wchar_t* uv_ops [ 5 ] = { L"align_u", L"align_v", L"stitch", L"pin", L"unpin" };
	const wchar_t* uv_labels [ 5 ] = { L"Align U", L"Align V", L"Stitch seam", L"Pin", L"Unpin all" };
	const wchar_t* uv_tips [ 5 ] = { L"Line the selected vertices up on their average U", L"Line the selected vertices up on their average V", L"Give selected vertices at the same 3D point one shared UV, closing the seam between their charts", L"Keep the selected vertices' UVs: the next unwrap fits their charts back onto them", L"Forget every pin" };
	base::writer uv_note;

	for ( int32_t b = 0; b < 5; b++ ) {

		uint64_t uv_id = make_id ( "model_uv_op", b );
		math::rect uv_box ( area.x + 12.0f, area.y + 36.0f + static_cast < float > ( b ) * 30.0f, 156.0f, 26.0f );

		if ( button ( uv_id, uv_box, uv_labels [ b ], 0, false ) )
			model_uv_edit ( uv_ops [ b ], uv_note );

		tip ( uv_id, uv_tips [ b ], uv_box );

	}

	if ( !model_uv_pins.empty ( ) )
		c.text ( base::writer ( ).number ( model_uv_pins.count ( ) ).add ( L" pinned" ).text ( ), render::font::TINY, math::vec2 ( area.x + 12.0f, area.y + 196.0f ), ink ( tone::INK_FAINT ) );

	if ( uv_note.size ( ) )
		model_save_note = base::text ( uv_note.text ( ) );

	c.fill ( square, 0.0f, ink ( tone::BASE ) );
	c.outline ( square, 0.0f, ink ( tone::BASE ), 1.0f, ink ( tone::LINE ) );

	float span = 1.0f;

	for ( float value : model_uv_points )
		span = base::max ( span, math::ceil ( value - 1e-4f ) );

	span = base::min ( span, static_cast < float > ( assets::udim_grid_limit ) );

	bool atlas = false;

	for ( const udim_set& set : model_udims )
		atlas = atlas || static_cast < float > ( set.grid ) == span;

	bool painting = draw_uv_canvas ( span > 1.0f && !atlas ? math::rect ( square.x, square.y, square.w / span, square.h / span ) : square );

	if ( span > 1.0f )
		for ( int32_t row = 0; row < static_cast < int32_t > ( span ); row++ )
			for ( int32_t column = 0; column < static_cast < int32_t > ( span ); column++ ) {

				math::rect cell ( square.x + square.w * static_cast < float > ( column ) / span, square.y + square.h * static_cast < float > ( row ) / span, square.w / span, square.h / span );

				c.outline ( cell, 0.0f, render::color ( 0.0f, 0.0f, 0.0f, 0.0f ), 1.0f, ink ( tone::LINE_STRONG ) );
				c.text ( base::writer ( ).number ( assets::udim_number ( column, row ) ).text ( ), render::font::TINY, math::vec2 ( cell.x + 6.0f, cell.y + 10.0f ), ink ( tone::INK_FAINT ) );

			}

	if ( model_uv_points.empty ( ) )
		return;

	c.push_clip ( square );

	int32_t shown = 0;
	render::color tint = ink ( tone::INK_SOFT );

	for ( int32_t t = 0; t + 2 < model_uv_triangles.count ( ) && shown < uv_pane_triangles; t += 3 ) {

		uint32_t corners [ 3 ] = { model_uv_triangles [ static_cast < size_t > ( t ) ], model_uv_triangles [ static_cast < size_t > ( t + 1 ) ], model_uv_triangles [ static_cast < size_t > ( t + 2 ) ] };

		if ( corners [ 0 ] == corners [ 1 ] || corners [ 1 ] == corners [ 2 ] )
			continue;

		shown++;

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = corners [ k ];
			uint32_t b = corners [ ( k + 1 ) % 3 ];

			if ( a * 2 + 1 >= static_cast < uint32_t > ( model_uv_points.count ( ) ) || b * 2 + 1 >= static_cast < uint32_t > ( model_uv_points.count ( ) ) )
				continue;

			math::vec2 from ( square.x + square.w * model_uv_points [ a * 2 ] / span, square.y + square.h * model_uv_points [ a * 2 + 1 ] / span );
			math::vec2 to ( square.x + square.w * model_uv_points [ b * 2 ] / span, square.y + square.h * model_uv_points [ b * 2 + 1 ] / span );
			float length = math::sqrt ( ( to.x - from.x ) * ( to.x - from.x ) + ( to.y - from.y ) * ( to.y - from.y ) );
			int32_t steps = base::clamp ( static_cast < int32_t > ( length / 2.5f ), 1, 64 );

			for ( int32_t s = 0; s <= steps; s++ ) {

				float share = static_cast < float > ( s ) / static_cast < float > ( steps );

				c.fill ( math::rect ( from.x + ( to.x - from.x ) * share - 0.5f, from.y + ( to.y - from.y ) * share - 0.5f, 1.0f, 1.0f ), 0.0f, tint );

			}

		}

	}

	uint64_t id = make_id ( "model_uv_square" );
	plugin::widget& item = state ( id );
	int32_t first = -1;

	interact ( id, square, item );

	if ( !model_selection.empty ( ) && model_refresh_spans ( ) )
		for ( const vertex_span& span : model_spans )
			if ( span.mesh == model_uv_mesh && span.buffer == call.vertex_buffer )
				first = span.first;

	if ( first >= 0 && !painting && active_id ( ) == id && press_event && square.contains ( mouse ) ) {

		model_uv_dragging = true;
		model_uv_from = mouse;

	}

	float shift_x = model_uv_dragging ? ( mouse.x - model_uv_from.x ) : 0.0f;
	float shift_y = model_uv_dragging ? ( mouse.y - model_uv_from.y ) : 0.0f;

	for ( int32_t index : model_selection ) {

		int32_t local = first >= 0 ? index - first : -1;

		if ( local < 0 || local * 2 + 1 >= model_uv_points.count ( ) )
			continue;

		math::vec2 at ( square.x + square.w * model_uv_points [ static_cast < size_t > ( local ) * 2 ] / span + shift_x, square.y + square.h * model_uv_points [ static_cast < size_t > ( local ) * 2 + 1 ] / span + shift_y );

		c.fill ( math::rect ( at.x - 1.5f, at.y - 1.5f, 3.0f, 3.0f ), 0.0f, ink ( tone::ACCENT ) );

	}

	c.pop_clip ( );

	if ( model_uv_dragging && !mouse_down ) {

		model_uv_dragging = false;

		if ( ( shift_x != 0.0f || shift_y != 0.0f ) && square.w > 0.0f ) {

			base::writer note;

			model_move_uvs ( shift_x / square.w * span, shift_y / square.h * span, 1.0f, 0.0f, note );
			model_save_note = base::text ( note.text ( ) );

		}

	}

	if ( model_uv_dragging )
		redraw ( 2 );

	if ( first >= 0 )
		tip ( id, L"Drag to move the selected vertices' UVs", square );

}