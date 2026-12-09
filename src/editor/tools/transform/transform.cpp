#include "editor/tools/transform/transform.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/normals/normals.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/utility/utility.h"
#include "base/writer/writer.h"

float models::proportional_weight ( float distance, float radius ) {

	if ( !( radius > 0.0f ) || distance >= radius )
		return 0.0f;

	float t = 1.0f - distance / radius;

	return t * t * ( 3.0f - 2.0f * t );

}

void models::apply_transform ( const transform_settings& settings, const float* center, const float* rotation, const float* point, float* out ) {

	float local [ 3 ] = { ( point [ 0 ] - center [ 0 ] ) * settings.scale, ( point [ 1 ] - center [ 1 ] ) * settings.scale, ( point [ 2 ] - center [ 2 ] ) * settings.scale };
	float turned [ 3 ];

	assets::quaternion_rotate ( rotation, local, turned );

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = center [ k ] + turned [ k ] + settings.offset [ k ];

}

bool models::transform_vertices_doc ( assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, const transform_settings& input, doc_history::doc_step* step, transform_totals& totals ) {

	totals = transform_totals ( );

	if ( selection.empty ( ) )
		return false;

	transform_settings settings = input;

	if ( settings.snap > 0.0f )
		for ( int32_t k = 0; k < 3; k++ )
			settings.offset [ k ] = math::round ( settings.offset [ k ] / settings.snap ) * settings.snap;

	float rotation [ 4 ];

	assets::euler_to_quaternion ( settings.rotate, rotation );

	if ( settings.use_axis ) {

		float length = math::sqrt ( settings.axis [ 0 ] * settings.axis [ 0 ] + settings.axis [ 1 ] * settings.axis [ 1 ] + settings.axis [ 2 ] * settings.axis [ 2 ] );
		float half = settings.degrees * 0.00872664626f;
		float s = math::sin ( half ) / base::max ( length, 1e-9f );

		rotation [ 0 ] = settings.axis [ 0 ] * s;
		rotation [ 1 ] = settings.axis [ 1 ] * s;
		rotation [ 2 ] = settings.axis [ 2 ] * s;
		rotation [ 3 ] = math::cos ( half );

	}

	base::list < float > picked;
	base::list < uint8_t > chosen;
	int32_t highest = 0;

	for ( const vertex_span& span : spans )
		highest = base::max ( highest, span.first + span.count );

	chosen.fill ( static_cast < size_t > ( highest ), 0 );

	for ( int32_t index : selection )
		if ( index >= 0 && index < highest )
			chosen [ static_cast < size_t > ( index ) ] = 1;

	int32_t meshes = assets::embedded_mesh_count ( doc );

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < assets::mesh_vertex_data > buffers;

		if ( !assets::read_mesh_vertices ( doc, m, buffers ) )
			continue;

		for ( const vertex_span& span : spans ) {

			if ( span.mesh != m )
				continue;

			for ( const assets::mesh_vertex_data& data : buffers ) {

				if ( data.buffer != span.buffer )
					continue;

				for ( int32_t v = 0; v < span.count; v++ ) {

					float p [ 3 ];

					if ( chosen [ static_cast < size_t > ( span.first + v ) ] && assets::mesh_position ( data, v, p ) )
						for ( int32_t k = 0; k < 3; k++ )
							picked.push ( p [ k ] );

				}

			}

		}

	}

	int32_t count = picked.count ( ) / 3;

	if ( !count )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		for ( int32_t k = 0; k < 3; k++ )
			totals.center [ k ] += picked [ static_cast < size_t > ( i ) * 3 + static_cast < size_t > ( k ) ] / static_cast < float > ( count );

	base::list < uint64_t > cell_keys;
	base::list < int32_t > cell_order;
	float cell = settings.radius > 0.0f ? settings.radius : 1.0f;

	auto key_of = [ & ] ( int64_t x, int64_t y, int64_t z ) {

		return ( static_cast < uint64_t > ( x + 1048576 ) & 0x1FFFFF ) << 42 | ( static_cast < uint64_t > ( y + 1048576 ) & 0x1FFFFF ) << 21 | ( static_cast < uint64_t > ( z + 1048576 ) & 0x1FFFFF );

	};

	auto cell_of = [ & ] ( float value ) {

		return static_cast < int64_t > ( math::floor ( value / cell ) );

	};

	if ( settings.radius > 0.0f ) {

		for ( int32_t i = 0; i < count; i++ ) {

			const float* p = picked.data ( ) + static_cast < size_t > ( i ) * 3;

			cell_keys.push ( key_of ( cell_of ( p [ 0 ] ), cell_of ( p [ 1 ] ), cell_of ( p [ 2 ] ) ) );
			cell_order.push ( i );

		}

		base::sort ( cell_order.data ( ), cell_order.count ( ), [ & ] ( int32_t a, int32_t b ) {

			return cell_keys [ static_cast < size_t > ( a ) ] < cell_keys [ static_cast < size_t > ( b ) ];

		} );

	}

	auto nearest = [ & ] ( const float* p ) {

		float best = 1e30f;
		int64_t cx = cell_of ( p [ 0 ] );
		int64_t cy = cell_of ( p [ 1 ] );
		int64_t cz = cell_of ( p [ 2 ] );

		for ( int64_t dz = -1; dz <= 1; dz++ )
			for ( int64_t dy = -1; dy <= 1; dy++ )
				for ( int64_t dx = -1; dx <= 1; dx++ ) {

					uint64_t key = key_of ( cx + dx, cy + dy, cz + dz );
					int32_t low = 0;
					int32_t high = cell_order.count ( );

					while ( low < high ) {

						int32_t middle = ( low + high ) / 2;

						if ( cell_keys [ static_cast < size_t > ( cell_order [ static_cast < size_t > ( middle ) ] ) ] < key )
							low = middle + 1;
						else
							high = middle;

					}

					for ( int32_t i = low; i < cell_order.count ( ) && cell_keys [ static_cast < size_t > ( cell_order [ static_cast < size_t > ( i ) ] ) ] == key; i++ ) {

						const float* q = picked.data ( ) + static_cast < size_t > ( cell_order [ static_cast < size_t > ( i ) ] ) * 3;
						float d = ( p [ 0 ] - q [ 0 ] ) * ( p [ 0 ] - q [ 0 ] ) + ( p [ 1 ] - q [ 1 ] ) * ( p [ 1 ] - q [ 1 ] ) + ( p [ 2 ] - q [ 2 ] ) * ( p [ 2 ] - q [ 2 ] );

						best = base::min ( best, d );

					}

				}

		return math::sqrt ( best );

	};

	int32_t control = assets::control_block ( doc );

	if ( step && control >= 0 ) {

		step->block = control;
		step->before = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	}

	for ( int32_t m = 0; m < meshes; m++ ) {

		base::list < assets::mesh_vertex_data > buffers;

		if ( !assets::read_mesh_vertices ( doc, m, buffers ) )
			continue;

		for ( assets::mesh_vertex_data& data : buffers ) {

			const vertex_span* span = nullptr;

			for ( const vertex_span& candidate : spans )
				if ( candidate.mesh == m && candidate.buffer == data.buffer )
					span = &candidate;

			if ( !span )
				continue;

			base::list < uint8_t > moved;
			bool any = false;

			moved.fill ( static_cast < size_t > ( data.count ), 0 );

			for ( int32_t v = 0; v < span->count && v < data.count; v++ ) {

				float p [ 3 ];

				if ( !assets::mesh_position ( data, v, p ) )
					continue;

				float weight = chosen [ static_cast < size_t > ( span->first + v ) ] ? 1.0f : ( settings.radius > 0.0f ? proportional_weight ( nearest ( p ), settings.radius ) : 0.0f );

				if ( weight <= 0.0f )
					continue;

				float target [ 3 ];
				float result [ 3 ];

				apply_transform ( settings, settings.use_pivot ? settings.pivot : totals.center, rotation, p, target );

				for ( int32_t k = 0; k < 3; k++ )
					result [ k ] = weight >= 1.0f ? target [ k ] : p [ k ] + ( target [ k ] - p [ k ] ) * weight;

				assets::set_mesh_position ( data, v, result );
				moved [ static_cast < size_t > ( v ) ] = 1;
				any = true;

				if ( weight >= 1.0f )
					totals.moved++;
				else
					totals.partial++;

			}

			if ( !any )
				continue;

			doc_history::doc_raw* raw = nullptr;

			if ( step ) {

				raw = &step->raws.emplace ( );
				raw->block = data.block;
				raw->before = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

			}

			assets::store_mesh_vertices ( doc, data );

			base::list < assets::topology_call > calls;

			if ( assets::read_topology_calls ( doc, m, calls ) )
				for ( const assets::topology_call& call : calls )
					if ( call.vertex_buffer == data.buffer )
						totals.normals += assets::recompute_normals ( doc, call, moved );

			if ( raw )
				step->raws [ static_cast < size_t > ( step->raws.count ( ) - 1 ) ].after = doc.blocks [ static_cast < size_t > ( data.block ) ].raw;

		}

	}

	if ( step && control >= 0 )
		step->after = doc.blocks [ static_cast < size_t > ( control ) ].tree;

	return totals.moved + totals.partial > 0;

}

bool models::editor::model_transform_selection ( const float* offset, const float* rotate, float scale, float radius, float snap, base::writer& note ) {

	transform_settings settings;

	for ( int32_t k = 0; k < 3; k++ ) {

		settings.offset [ k ] = offset ? offset [ k ] : 0.0f;
		settings.rotate [ k ] = rotate ? rotate [ k ] : 0.0f;

	}

	settings.scale = scale;
	settings.radius = radius;
	settings.snap = snap;

	if ( model_selection.empty ( ) || !model_refresh_spans ( ) ) {

		note.add ( L"Select vertices first." );

		return false;

	}

	doc_history::doc_step step;
	transform_totals totals;

	if ( !transform_vertices_doc ( model, model_spans, model_selection, settings, &step, totals ) ) {

		note.add ( L"Nothing moved." );

		return false;

	}

	note.add ( L"Transformed " ).number ( totals.moved ).add ( L" selected vertices" );

	if ( totals.partial )
		note.add ( L" and " ).number ( totals.partial ).add ( L" more by proportional falloff" );

	note.add ( L", " ).number ( totals.normals ).add ( L" normals recomputed" );
	step.label = base::text ( base::writer ( ).add ( L"Transform " ).number ( totals.moved + totals.partial ).add ( L" vertices" ).text ( ) );
	model_steps.commit ( model, static_cast < doc_history::doc_step&& > ( step ) );
	model_rebuild ( );

	return true;

}