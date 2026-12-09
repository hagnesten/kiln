#include "editor/tools/uv_edit/uv_edit.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::set_uvs_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& indices, const base::list < float >& uvs, doc_history::doc_step* step, int32_t& written ) {

	written = 0;

	int32_t control = assets::control_block ( doc );

	if ( step && control >= 0 ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( const vertex_span& span : spans ) {

		base::list < int32_t > picked;
		base::list < int32_t > order;

		for ( int32_t i = 0; i < indices.count ( ); i++ ) {

			int32_t index = indices [ static_cast < size_t > ( i ) ];

			if ( index >= span.first && index < span.first + span.count ) {

				picked.push ( index - span.first );
				order.push ( i );

			}

		}

		if ( picked.empty ( ) )
			continue;

		base::list < assets::mesh_vertex_data > vertices;

		if ( !assets::read_mesh_vertices ( doc, span.mesh, vertices ) )
			continue;

		for ( assets::mesh_vertex_data& data : vertices ) {

			if ( data.buffer != span.buffer || data.uv_offset < 0 )
				continue;

			if ( step ) {

				doc_history::doc_raw& raw = step->raws.emplace ( );

				raw.block = data.block;
				raw.before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			}

			for ( int32_t p = 0; p < picked.count ( ); p++ ) {

				int32_t v = picked [ static_cast < size_t > ( p ) ];
				int32_t at = order [ static_cast < size_t > ( p ) ];

				if ( v >= data.count || at * 2 + 1 >= uvs.count ( ) )
					continue;

				assets::write_field ( data.bytes.data ( ) + static_cast < size_t > ( v ) * data.stride, data.uv_offset, data.uv_format, 2, uvs.data ( ) + static_cast < size_t > ( at ) * 2 );
				written++;

			}

			assets::store_mesh_vertices ( doc, data );

			if ( step )
				step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		}

	}

	if ( step && control >= 0 )
		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	return written > 0;

}

bool models::fit_pinned_charts ( const assets::model_mesh& mesh, int32_t mesh_index, const base::list < int32_t >& pins, const base::list < float >& pinned, base::list < int32_t >& indices, base::list < float >& uvs ) {

	indices.clear ( );
	uvs.clear ( );

	int32_t count = mesh.vertices.count ( );
	base::list < int32_t > parent;

	parent.resize ( static_cast < size_t > ( count ) );

	for ( int32_t v = 0; v < count; v++ )
		parent [ static_cast < size_t > ( v ) ] = v;

	auto root = [ & ] ( int32_t v ) {

		while ( parent [ static_cast < size_t > ( v ) ] != v ) {

			parent [ static_cast < size_t > ( v ) ] = parent [ static_cast < size_t > ( parent [ static_cast < size_t > ( v ) ] ) ];
			v = parent [ static_cast < size_t > ( v ) ];

		}

		return v;

	};

	for ( const assets::model_part& part : mesh.parts ) {

		if ( part.mesh != mesh_index )
			continue;

		for ( uint32_t i = 0; i + 2 < part.index_count; i += 3 ) {

			int32_t a = root ( static_cast < int32_t > ( mesh.indices [ static_cast < size_t > ( part.first_index + i ) ] ) );

			for ( uint32_t k = 1; k < 3; k++ ) {

				int32_t b = root ( static_cast < int32_t > ( mesh.indices [ static_cast < size_t > ( part.first_index + i + k ) ] ) );

				if ( a != b )
					parent [ static_cast < size_t > ( b ) ] = a;

			}

		}

	}

	base::list < int32_t > charts;

	for ( int32_t pin : pins )
		if ( pin >= 0 && pin < count ) {

			int32_t chart = root ( pin );
			bool seen = false;

			for ( int32_t known : charts )
				seen = seen || known == chart;

			if ( !seen )
				charts.push ( chart );

		}

	for ( int32_t chart : charts ) {

		double now [ 2 ] = { };
		double was [ 2 ] = { };
		int32_t used = 0;

		for ( int32_t p = 0; p < pins.count ( ); p++ ) {

			int32_t pin = pins [ static_cast < size_t > ( p ) ];

			if ( pin < 0 || pin >= count || root ( pin ) != chart )
				continue;

			now [ 0 ] += mesh.vertices [ static_cast < size_t > ( pin ) ].uv [ 0 ];
			now [ 1 ] += mesh.vertices [ static_cast < size_t > ( pin ) ].uv [ 1 ];
			was [ 0 ] += pinned [ static_cast < size_t > ( p * 2 ) ];
			was [ 1 ] += pinned [ static_cast < size_t > ( p * 2 + 1 ) ];
			used++;

		}

		now [ 0 ] /= used;
		now [ 1 ] /= used;
		was [ 0 ] /= used;
		was [ 1 ] /= used;

		double cross_re = 0.0;
		double cross_im = 0.0;
		double spread = 0.0;

		for ( int32_t p = 0; p < pins.count ( ); p++ ) {

			int32_t pin = pins [ static_cast < size_t > ( p ) ];

			if ( pin < 0 || pin >= count || root ( pin ) != chart )
				continue;

			double zx = mesh.vertices [ static_cast < size_t > ( pin ) ].uv [ 0 ] - now [ 0 ];
			double zy = mesh.vertices [ static_cast < size_t > ( pin ) ].uv [ 1 ] - now [ 1 ];
			double wx = pinned [ static_cast < size_t > ( p * 2 ) ] - was [ 0 ];
			double wy = pinned [ static_cast < size_t > ( p * 2 + 1 ) ] - was [ 1 ];

			cross_re += wx * zx + wy * zy;
			cross_im += wy * zx - wx * zy;
			spread += zx * zx + zy * zy;

		}

		double a_re = 1.0;
		double a_im = 0.0;

		if ( used > 1 && spread > 1e-12 ) {

			a_re = cross_re / spread;
			a_im = cross_im / spread;

		}

		for ( int32_t v = 0; v < count; v++ ) {

			if ( root ( v ) != chart )
				continue;

			double zx = mesh.vertices [ static_cast < size_t > ( v ) ].uv [ 0 ] - now [ 0 ];
			double zy = mesh.vertices [ static_cast < size_t > ( v ) ].uv [ 1 ] - now [ 1 ];

			indices.push ( v );
			uvs.push ( static_cast < float > ( was [ 0 ] + a_re * zx - a_im * zy ) );
			uvs.push ( static_cast < float > ( was [ 1 ] + a_im * zx + a_re * zy ) );

		}

	}

	return !indices.empty ( );

}

bool models::editor::model_uv_edit ( const wchar_t* op, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"pins";

	if ( base::same_text ( verb, L"pins" ) ) {

		note.add ( L"Pinned UV vertices: " ).number ( model_uv_pins.count ( ) ).add ( model_uv_pins.empty ( ) ? L". Select vertices and pin them so an unwrap keeps their charts in place." : L"; the next unwrap fits their charts back onto them" );

		return true;

	}

	if ( base::same_text ( verb, L"unpin" ) ) {

		model_uv_pins.clear ( );
		model_uv_pinned.clear ( );
		note.add ( L"No UV vertices are pinned" );

		return true;

	}

	if ( !model_open || model_selection.empty ( ) || !model_refresh_spans ( ) ) {

		note.add ( L"Select vertices first: align and stitch change the selected vertices' UVs, pin remembers them." );

		return false;

	}

	base::list < int32_t > indices;
	base::list < float > uvs;
	const base::list < assets::model_vertex >& vertices = model_mesh.vertices;

	if ( base::same_text ( verb, L"pin" ) ) {

		for ( int32_t index : model_selection ) {

			if ( index < 0 || index >= vertices.count ( ) )
				continue;

			bool known = false;

			for ( int32_t pin : model_uv_pins )
				known = known || pin == index;

			if ( known )
				continue;

			model_uv_pins.push ( index );
			model_uv_pinned.push ( vertices [ static_cast < size_t > ( index ) ].uv [ 0 ] );
			model_uv_pinned.push ( vertices [ static_cast < size_t > ( index ) ].uv [ 1 ] );

		}

		note.add ( L"Pinned " ).number ( model_uv_pins.count ( ) ).add ( L" UV vertices; unwrapping keeps their charts where they are" );

		return true;

	}

	bool align_u = base::same_text ( verb, L"align_u" );
	bool align_v = base::same_text ( verb, L"align_v" );
	bool stitch = base::same_text ( verb, L"stitch" );

	if ( !align_u && !align_v && !stitch ) {

		note.add ( L"UV edit ops: align_u, align_v, stitch, pin, unpin, pins." );

		return false;

	}

	if ( align_u || align_v ) {

		double centre = 0.0;
		int32_t used = 0;

		for ( int32_t index : model_selection )
			if ( index >= 0 && index < vertices.count ( ) ) {

				centre += vertices [ static_cast < size_t > ( index ) ].uv [ align_u ? 0 : 1 ];
				used++;

			}

		for ( int32_t index : model_selection )
			if ( index >= 0 && index < vertices.count ( ) ) {

				indices.push ( index );
				uvs.push ( align_u ? static_cast < float > ( centre / used ) : vertices [ static_cast < size_t > ( index ) ].uv [ 0 ] );
				uvs.push ( align_v ? static_cast < float > ( centre / used ) : vertices [ static_cast < size_t > ( index ) ].uv [ 1 ] );

			}

	} else {

		for ( int32_t index : model_selection ) {

			if ( index < 0 || index >= vertices.count ( ) )
				continue;

			const float* p = vertices [ static_cast < size_t > ( index ) ].position;
			double sum [ 2 ] = { };
			int32_t group = 0;

			for ( int32_t other : model_selection ) {

				if ( other < 0 || other >= vertices.count ( ) )
					continue;

				const float* q = vertices [ static_cast < size_t > ( other ) ].position;

				if ( math::abs ( p [ 0 ] - q [ 0 ] ) > uv_stitch_distance || math::abs ( p [ 1 ] - q [ 1 ] ) > uv_stitch_distance || math::abs ( p [ 2 ] - q [ 2 ] ) > uv_stitch_distance )
					continue;

				sum [ 0 ] += vertices [ static_cast < size_t > ( other ) ].uv [ 0 ];
				sum [ 1 ] += vertices [ static_cast < size_t > ( other ) ].uv [ 1 ];
				group++;

			}

			if ( group < 2 )
				continue;

			indices.push ( index );
			uvs.push ( static_cast < float > ( sum [ 0 ] / group ) );
			uvs.push ( static_cast < float > ( sum [ 1 ] / group ) );

		}

		if ( indices.empty ( ) ) {

			note.add ( L"Nothing to stitch: select vertices on both sides of a UV seam (the same point in 3D with different UVs)." );

			return false;

		}

	}

	doc_history::doc_step step;
	int32_t written = 0;

	if ( !set_uvs_doc ( model, model_spans, indices, uvs, &step, written ) ) {

		note.add ( L"No selected vertex has texture coordinates." );

		return false;

	}

	step.label = base::text ( base::writer ( ).add ( stitch ? L"Stitch UVs of " : align_u ? L"Align U of " : L"Align V of " ).number ( written ).add ( L" vertices" ).text ( ) );
	note.add ( step.label.get ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );
	model_uv_revision = -1;

	return true;

}

bool models::editor::model_uv_keep_pins ( int32_t mesh, base::writer& note ) {

	if ( model_uv_pins.empty ( ) || !model_refresh_spans ( ) )
		return false;

	base::list < int32_t > indices;
	base::list < float > uvs;

	if ( !fit_pinned_charts ( model_mesh, mesh, model_uv_pins, model_uv_pinned, indices, uvs ) )
		return false;

	doc_history::doc_step step;
	int32_t written = 0;

	if ( !set_uvs_doc ( model, model_spans, indices, uvs, &step, written ) )
		return false;

	step.label = base::text ( L"Keep pinned UV charts in place" );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );
	model_uv_revision = -1;
	note.add ( L"; " ).number ( written ).add ( L" vertices fitted back onto " ).number ( model_uv_pins.count ( ) ).add ( L" pins" );

	return true;

}