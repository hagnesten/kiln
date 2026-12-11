#include "editor/tools/dynamic_paint/dynamic_paint.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/scene_anim_ops/scene_anim_ops.h"
#include "editor/tools/hitbox/hitbox.h"
#include "assets/vertex_tints/vertex_tints.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

float models::brush_distance ( const paint_brush_cloud& cloud, const float* point, float reach ) {

	for ( int32_t k = 0; k < 3; k++ )
		if ( point [ k ] < cloud.low [ k ] - reach || point [ k ] > cloud.high [ k ] + reach )
			return 1e30f;

	float best = reach * reach;
	bool found = false;

	for ( int32_t i = 0; i + 2 < cloud.points.count ( ); i += 3 ) {

		float dx = cloud.points [ static_cast < size_t > ( i ) ] - point [ 0 ];
		float dy = cloud.points [ static_cast < size_t > ( i + 1 ) ] - point [ 1 ];
		float dz = cloud.points [ static_cast < size_t > ( i + 2 ) ] - point [ 2 ];
		float squared = dx * dx + dy * dy + dz * dz;

		if ( squared < best ) {

			best = squared;
			found = true;

		}

	}

	return found ? math::sqrt ( best ) : 1e30f;

}

bool models::editor::model_dynamic_paint ( const wchar_t* brushes, const wchar_t* color, double radius, double strength, int32_t first, int32_t last, base::writer& note ) {

	if ( !model_open || model_mesh.vertices.empty ( ) ) {

		note.add ( L"Open a model to paint on." );

		return false;

	}

	base::list < int32_t > objects;

	if ( brushes && *brushes ) {

		for ( const wchar_t* at = brushes; *at; ) {

			wchar_t name [ 128 ] = { };
			int32_t n = 0;

			while ( *at == L' ' || *at == L',' )
				at++;

			while ( *at && *at != L',' && n < 127 )
				name [ n++ ] = *at++;

			while ( n > 0 && name [ n - 1 ] == L' ' )
				name [ --n ] = 0;

			scene_ref ref = n ? scene_find ( name ) : scene_ref ( );

			if ( ref.kind == scene_kind::OBJECT )
				objects.push ( ref.index );
			else if ( n ) {

				note.add ( L"No scene object named " ).add ( name ).add ( L"." );

				return false;

			}

		}

	} else if ( model_scene_pick.kind == scene_kind::OBJECT )
		objects.push ( model_scene_pick.index );

	if ( objects.empty ( ) ) {

		note.add ( L"Name the brush objects, or pick one." );

		return false;

	}

	float paint [ 4 ] = { 0.85f, 0.1f, 0.08f, 1.0f };

	if ( color && *color && scene_read_numbers ( color, paint, 3 ) < 3 ) {

		note.add ( L"Give the color as r g b from 0 to 1." );

		return false;

	}

	float reach = static_cast < float > ( radius > 0.0 ? radius : dynamic_paint_radius );
	float force = static_cast < float > ( strength > 0.0 ? base::min ( strength, 1.0 ) : 0.5 );
	int32_t from = first >= 0 ? first : model_scene_start;
	int32_t to = last >= 0 ? last : model_scene_end;
	float keep = model_scene_time;
	int32_t touched = 0;
	base::list < uint8_t > marked;

	marked.fill ( static_cast < size_t > ( model_mesh.vertices.count ( ) ), 0 );

	for ( int32_t frame = from; frame <= to; frame++ ) {

		scene_evaluate ( static_cast < float > ( frame ) );

		for ( int32_t object : objects ) {

			const assets::mod_mesh& mesh = scene_mesh ( object );
			scene_matrix world;
			paint_brush_cloud cloud;
			int32_t count = mesh.positions.count ( ) / 3;
			int32_t step = base::max ( count / paint_brush_points, 1 );

			scene_world ( scene_ref { scene_kind::OBJECT, object }, world );

			for ( int32_t v = 0; v < count; v += step ) {

				float source [ 3 ];
				float view [ 3 ];

				matrix_point ( world, mesh.positions.data ( ) + v * 3, source );
				source_to_view ( source, view );

				for ( int32_t k = 0; k < 3; k++ ) {

					cloud.points.push ( view [ k ] );
					cloud.low [ k ] = base::min ( cloud.low [ k ], view [ k ] );
					cloud.high [ k ] = base::max ( cloud.high [ k ], view [ k ] );

				}

			}

			for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ ) {

				assets::model_vertex& vertex = model_mesh.vertices [ static_cast < size_t > ( v ) ];
				float distance = brush_distance ( cloud, vertex.position, reach );

				if ( distance >= reach )
					continue;

				float t = distance / reach;
				float weight = force * ( 1.0f - t * t ) * ( 1.0f - t * t );

				for ( int32_t k = 0; k < 4; k++ )
					vertex.color [ k ] += ( paint [ k ] - vertex.color [ k ] ) * weight;

				if ( !marked [ static_cast < size_t > ( v ) ] ) {

					marked [ static_cast < size_t > ( v ) ] = 1;
					touched++;

				}

			}

		}

	}

	scene_evaluate ( keep );

	if ( touched > 0 ) {

		assets::capture_vertex_tints ( model_mesh, model_tints );
		model_tints_revision++;

	}

	note.add ( L"Dynamic paint over frames " ).number ( from ).add ( L" to " ).number ( to ).add ( L": " ).number ( touched ).add ( L" of " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices took paint from " ).number ( objects.count ( ) ).add ( objects.count ( ) == 1 ? L" brush" : L" brushes" ).add ( L" within " ).fixed ( reach, 2 ).add ( L" units" );
	redraw ( 2 );

	return true;

}