#include "editor/tools/vertex_paint/vertex_paint.h"
#include "editor/views/skeleton/skeleton.h"
#include "render/trace/scene/scene.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool models::editor::vertex_paint_hit ( const float* origin, const float* direction, float* out ) {

	float best = 1e30f;

	for ( const assets::model_part& part : model_mesh.parts ) {

		if ( !( part.lod_mask & 1u ) )
			continue;

		for ( uint32_t i = part.first_index; i + 2 < part.first_index + part.index_count && i + 2 < static_cast < uint32_t > ( model_mesh.indices.count ( ) ); i += 3 ) {

			const float* p [ 3 ];
			bool valid = true;

			for ( int32_t k = 0; k < 3; k++ ) {

				uint32_t index = model_mesh.indices [ i + static_cast < uint32_t > ( k ) ];

				valid = valid && index < static_cast < uint32_t > ( model_mesh.vertices.count ( ) );
				p [ k ] = valid ? model_mesh.vertices [ index ].position : nullptr;

			}

			if ( !valid )
				continue;

			float e1 [ 3 ] = { p [ 1 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 1 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 1 ] [ 2 ] - p [ 0 ] [ 2 ] };
			float e2 [ 3 ] = { p [ 2 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 2 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 2 ] [ 2 ] - p [ 0 ] [ 2 ] };
			float h [ 3 ] = { direction [ 1 ] * e2 [ 2 ] - direction [ 2 ] * e2 [ 1 ], direction [ 2 ] * e2 [ 0 ] - direction [ 0 ] * e2 [ 2 ], direction [ 0 ] * e2 [ 1 ] - direction [ 1 ] * e2 [ 0 ] };
			float a = e1 [ 0 ] * h [ 0 ] + e1 [ 1 ] * h [ 1 ] + e1 [ 2 ] * h [ 2 ];

			if ( math::abs ( a ) < 1e-12f )
				continue;

			float f = 1.0f / a;
			float s [ 3 ] = { origin [ 0 ] - p [ 0 ] [ 0 ], origin [ 1 ] - p [ 0 ] [ 1 ], origin [ 2 ] - p [ 0 ] [ 2 ] };
			float u = f * ( s [ 0 ] * h [ 0 ] + s [ 1 ] * h [ 1 ] + s [ 2 ] * h [ 2 ] );

			if ( u < 0.0f || u > 1.0f )
				continue;

			float q [ 3 ] = { s [ 1 ] * e1 [ 2 ] - s [ 2 ] * e1 [ 1 ], s [ 2 ] * e1 [ 0 ] - s [ 0 ] * e1 [ 2 ], s [ 0 ] * e1 [ 1 ] - s [ 1 ] * e1 [ 0 ] };
			float v = f * ( direction [ 0 ] * q [ 0 ] + direction [ 1 ] * q [ 1 ] + direction [ 2 ] * q [ 2 ] );

			if ( v < 0.0f || u + v > 1.0f )
				continue;

			float t = f * ( e2 [ 0 ] * q [ 0 ] + e2 [ 1 ] * q [ 1 ] + e2 [ 2 ] * q [ 2 ] );

			if ( t > 1e-6f && t < best )
				best = t;

		}

	}

	if ( best >= 1e30f )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = origin [ k ] + direction [ k ] * best;

	return true;

}

int32_t models::editor::vertex_paint_dab ( const float* center ) {

	int32_t touched = 0;
	float radius = base::max ( model_vpaint_radius, 1e-4f );

	for ( assets::model_vertex& vertex : model_mesh.vertices ) {

		float dx = vertex.position [ 0 ] - center [ 0 ];
		float dy = vertex.position [ 1 ] - center [ 1 ];
		float dz = vertex.position [ 2 ] - center [ 2 ];
		float distance = math::sqrt ( dx * dx + dy * dy + dz * dz );

		if ( distance >= radius )
			continue;

		float t = distance / radius;
		float weight = model_vpaint_strength * ( 1.0f - t * t ) * ( 1.0f - t * t );

		for ( int32_t k = 0; k < 4; k++ )
			vertex.color [ k ] += ( model_vpaint_color [ k ] - vertex.color [ k ] ) * weight;

		touched++;

	}

	if ( touched > 0 ) {

		assets::capture_vertex_tints ( model_mesh, model_tints );
		model_tints_revision++;
		redraw ( 2 );

	}

	return touched;

}

bool models::editor::model_vertex_colors ( const wchar_t* op, const wchar_t* color, double radius, double strength, const wchar_t* at, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"state";

	if ( model_mesh.vertices.empty ( ) ) {

		note.add ( L"Open a model first: vertex colours live on its vertices." );

		return false;

	}

	if ( color && *color ) {

		float parts [ 3 ] = { };
		bool spaced = false;

		for ( const wchar_t* c = color; *c; c++ )
			spaced = spaced || *c == L' ' || *c == L'.';

		if ( spaced && parse_floats ( color, parts, 3 ) >= 3 ) {

			for ( int32_t k = 0; k < 3; k++ )
				model_vpaint_color [ k ] = parts [ k ];

		} else {

			uint32_t packed = 0;
			int32_t digits = 0;

			for ( const wchar_t* c = color; *c && digits < 6; c++ ) {

				int32_t value = *c >= L'0' && *c <= L'9' ? *c - L'0' : *c >= L'a' && *c <= L'f' ? *c - L'a' + 10 : *c >= L'A' && *c <= L'F' ? *c - L'A' + 10 : -1;

				if ( value < 0 )
					continue;

				packed = packed * 16 + static_cast < uint32_t > ( value );
				digits++;

			}

			if ( digits != 6 ) {

				note.add ( L"Give the colour as six hex digits like d23c1e, or three numbers from 0 to 1." );

				return false;

			}

			for ( int32_t k = 0; k < 3; k++ )
				model_vpaint_color [ k ] = render::srgb_to_linear ( static_cast < float > ( ( packed >> ( 16 - k * 8 ) ) & 255u ) / 255.0f );

		}

	}

	if ( radius > 0.0 )
		model_vpaint_radius = static_cast < float > ( radius );

	if ( strength >= 0.0 )
		model_vpaint_strength = static_cast < float > ( base::min ( strength, 1.0 ) );

	auto finish = [ & ] ( const wchar_t* label ) {

		model_scene_watch ( label );

		return true;

	};

	if ( base::same_text ( verb, L"state" ) || base::same_text ( verb, L"set" ) ) {

		note.add ( L"Vertex paint " ).add ( model_vpaint_on ? L"on" : L"off" ).add ( L": colour " ).fixed ( model_vpaint_color [ 0 ], 2 ).add ( L" " ).fixed ( model_vpaint_color [ 1 ], 2 ).add ( L" " ).fixed ( model_vpaint_color [ 2 ], 2 ).add ( L", radius " ).fixed ( model_vpaint_radius, 2 ).add ( L", strength " ).fixed ( model_vpaint_strength, 2 ).add ( L"; " ).number ( assets::count_tinted ( model_mesh ) ).add ( L" of " ).number ( model_mesh.vertices.count ( ) ).add ( L" vertices coloured" );

		return true;

	}

	if ( base::same_text ( verb, L"on" ) || base::same_text ( verb, L"off" ) || base::same_text ( verb, L"toggle" ) ) {

		model_vpaint_on = base::same_text ( verb, L"on" ) || ( base::same_text ( verb, L"toggle" ) && !model_vpaint_on );

		if ( model_vpaint_on ) {

			model_tex_on = false;
			model_pencil_on = false;

		}

		note.add ( model_vpaint_on ? L"Vertex paint is on: drag on the model to colour its vertices" : L"Vertex paint is off; the viewport orbits and picks again" );
		redraw ( 2 );

		return true;

	}

	if ( base::same_text ( verb, L"fill" ) ) {

		int32_t filled = 0;
		bool picked = !model_selection.empty ( );

		for ( int32_t v = 0; v < model_mesh.vertices.count ( ); v++ ) {

			bool chosen = !picked;

			for ( int32_t s = 0; picked && !chosen && s < model_selection.count ( ); s++ )
				chosen = model_selection [ static_cast < size_t > ( s ) ] == v;

			if ( !chosen )
				continue;

			assets::model_vertex& vertex = model_mesh.vertices [ static_cast < size_t > ( v ) ];

			for ( int32_t k = 0; k < 4; k++ )
				vertex.color [ k ] += ( model_vpaint_color [ k ] - vertex.color [ k ] ) * model_vpaint_strength;

			filled++;

		}

		assets::capture_vertex_tints ( model_mesh, model_tints );
		model_tints_revision++;
		note.add ( L"Filled " ).number ( filled ).add ( picked ? L" selected vertices" : L" vertices" );
		redraw ( 2 );

		return finish ( note.text ( ) );

	}

	if ( base::same_text ( verb, L"paint" ) ) {

		float point [ 3 ] = { };

		if ( parse_floats ( at ? at : L"", point, 3 ) < 3 ) {

			note.add ( L"Give at as x y z on the model (Z up, the axes the gizmo shows)." );

			return false;

		}

		float center [ 3 ] = { point [ 0 ], point [ 2 ], -point [ 1 ] };
		int32_t touched = vertex_paint_dab ( center );

		note.add ( L"Painted " ).number ( touched ).add ( L" vertices" );

		return touched > 0 ? finish ( note.text ( ) ) : true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		for ( assets::model_vertex& vertex : model_mesh.vertices )
			for ( int32_t k = 0; k < 4; k++ )
				vertex.color [ k ] = 1.0f;

		model_tints.clear ( );
		model_tints_revision++;
		note.add ( L"Cleared the vertex colours" );
		redraw ( 2 );

		return finish ( note.text ( ) );

	}

	note.add ( L"Vertex colour ops: state, set, on, off, toggle, fill, paint, clear." );

	return false;

}