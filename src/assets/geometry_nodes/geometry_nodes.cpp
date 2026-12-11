#include "assets/geometry_nodes/geometry_nodes.h"
#include "assets/modifiers/stack/stack.h"
#include "assets/modifiers/basic/basic.h"
#include "assets/shader_nodes/shader_nodes.h"
#include "base/math/math.h"
#include "base/utility/utility.h"
#include "base/writer/writer.h"

const assets::node_kind_info assets::geo_kinds [ geo_kind_count ] = {
	{ L"object", L"The object's own mesh, before any nodes", 0, true, { }, { } },
	{ L"grid", L"A flat square of quads lying on the ground", 0, true, { L"size", L"cuts" }, { 20.0f, 10.0f } },
	{ L"cube", L"A box with equal sides", 0, true, { L"size" }, { 10.0f } },
	{ L"sphere", L"A round ball of rings and segments", 0, true, { L"radius", L"rings" }, { 5.0f, 12.0f } },
	{ L"transform", L"Moves, turns around the up axis and scales the geometry", 1, true, { L"move x", L"move y", L"move z", L"turn", L"scale" }, { 0.0f, 0.0f, 0.0f, 0.0f, 1.0f }, { L"geometry" } },
	{ L"join", L"Puts two pieces of geometry together into one", 2, true, { }, { }, { L"first", L"second" } },
	{ L"subdivide", L"Smooths and splits every triangle into four, levels times", 1, true, { L"levels" }, { 1.0f }, { L"geometry" } },
	{ L"smooth", L"Moves each point toward the average of its neighbours", 1, true, { L"factor", L"iterations" }, { 0.5f, 5.0f }, { L"geometry" } },
	{ L"solidify", L"Gives a surface a thickness", 1, true, { L"thickness" }, { 1.0f }, { L"geometry" } },
	{ L"wireframe", L"Turns every edge into a strut", 1, true, { L"thickness" }, { 0.3f }, { L"geometry" } },
	{ L"noise", L"Pushes points in and out along their normals by cloudy noise", 1, true, { L"strength", L"scale" }, { 1.0f, 0.2f }, { L"geometry" } },
	{ L"scatter", L"Random points spread evenly over the surface, each facing out", 1, true, { L"count", L"seed" }, { 100.0f, 1.0f }, { L"surface" } },
	{ L"instance", L"Puts a copy of the shape on every point; align 1 stands it along the point's normal, spread varies the sizes", 2, true, { L"scale", L"align", L"spread" }, { 1.0f, 1.0f, 0.0f }, { L"points", L"shape" } },
	{ L"merge", L"Merges points closer than the distance", 1, true, { L"distance" }, { 0.01f }, { L"geometry" } },
	{ L"output", L"What the object becomes; its modifiers then run on this", 1, false, { }, { }, { L"geometry" } },
	{ L"position", L"Field: each point's own position, read wherever the field is used", 0, true, { }, { } },
	{ L"normal", L"Field: the direction each point faces", 0, true, { }, { } },
	{ L"index", L"Field: each point's number, 0, 1, 2 and so on", 0, true, { }, { } },
	{ L"random", L"Field: a different random number for every point, between low and high", 0, true, { L"low", L"high", L"seed" }, { 0.0f, 1.0f, 1.0f } },
	{ L"noise field", L"Field: smooth cloudy noise from 0 to 1 sampled at each point", 0, true, { L"scale" }, { 0.2f } },
	{ L"field math", L"Field: combines fields point by point; operation 0 add, 1 subtract, 2 multiply, 3 divide, 4 minimum, 5 maximum. An open second input uses x y z", 2, true, { L"operation", L"x", L"y", L"z" }, { 2.0f, 0.0f, 0.0f, 1.0f }, { L"a", L"b" } },
	{ L"set position", L"Moves every point by the offset field, times strength", 2, true, { L"strength" }, { 1.0f }, { L"geometry", L"offset" } },
	{ L"delete where", L"Removes points (and faces touching them) where the field's first value is above the threshold", 2, true, { L"threshold" }, { 0.5f }, { L"geometry", L"field" } }
};

bool assets::geo_is_field ( int32_t kind ) {

	return kind >= static_cast < int32_t > ( geo_kind::POSITION ) && kind <= static_cast < int32_t > ( geo_kind::FIELD_MATH );

}

bool assets::geo_field_socket ( int32_t kind, int32_t socket ) {

	if ( kind == static_cast < int32_t > ( geo_kind::FIELD_MATH ) )
		return true;

	return socket == 1 && ( kind == static_cast < int32_t > ( geo_kind::SET_POSITION ) || kind == static_cast < int32_t > ( geo_kind::DELETE_WHERE ) );

}

bool assets::geo_field ( const node_graph& graph, int32_t node, const mod_mesh& context, base::list < float >& out, int32_t depth, base::text& problem ) {

	int32_t points = context.positions.count ( ) / 3;

	out.clear ( );

	if ( node < 0 || node >= graph.nodes.count ( ) || depth > node_graph_limit ) {

		problem = base::text ( L"a field links to nothing, or the fields form a loop" );

		return false;

	}

	const graph_node& item = graph.nodes [ static_cast < size_t > ( node ) ];
	const float* v = item.values;

	if ( !geo_is_field ( item.kind ) ) {

		problem = base::text ( L"a geometry node is plugged into a field input; use position, normal, index, random, noise field or field math there" );

		return false;

	}

	out.resize ( static_cast < size_t > ( points ) * 3 );

	auto spread = [ & ] ( int32_t p, float value ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ static_cast < size_t > ( p * 3 + k ) ] = value;

	};

	switch ( static_cast < geo_kind > ( item.kind ) ) {

		case geo_kind::POSITION:
			for ( int32_t i = 0; i < points * 3; i++ )
				out [ static_cast < size_t > ( i ) ] = context.positions [ static_cast < size_t > ( i ) ];
			break;

		case geo_kind::NORMAL:
			for ( int32_t i = 0; i < points * 3; i++ )
				out [ static_cast < size_t > ( i ) ] = context.normals.count ( ) == points * 3 ? context.normals [ static_cast < size_t > ( i ) ] : ( i % 3 == 2 ? 1.0f : 0.0f );
			break;

		case geo_kind::INDEX:
			for ( int32_t p = 0; p < points; p++ )
				spread ( p, static_cast < float > ( p ) );
			break;

		case geo_kind::RANDOM:
			for ( int32_t p = 0; p < points; p++ ) {

				uint32_t h = static_cast < uint32_t > ( p ) * 747796405u + static_cast < uint32_t > ( v [ 2 ] ) * 2891336453u + 1u;

				h = ( ( h >> ( ( h >> 28u ) + 4u ) ) ^ h ) * 277803737u;
				h = ( h >> 22u ) ^ h;
				spread ( p, v [ 0 ] + ( v [ 1 ] - v [ 0 ] ) * static_cast < float > ( h & 0xFFFFFFu ) / 16777215.0f );

			}
			break;

		case geo_kind::NOISE_FIELD:
			for ( int32_t p = 0; p < points; p++ ) {

				const float* q = context.positions.data ( ) + p * 3;

				spread ( p, shader_noise ( q [ 0 ] * v [ 0 ], q [ 1 ] * v [ 0 ], q [ 2 ] * v [ 0 ] ) );

			}
			break;

		case geo_kind::FIELD_MATH: {

			base::list < float > a;
			base::list < float > b;
			int32_t from_a = graph_source ( graph, node, 0 );
			int32_t from_b = graph_source ( graph, node, 1 );
			int32_t operation = static_cast < int32_t > ( v [ 0 ] + 0.5f );

			if ( from_a >= 0 ) {

				if ( !geo_field ( graph, from_a, context, a, depth + 1, problem ) )
					return false;

			} else
				a.fill ( static_cast < size_t > ( points ) * 3, 0.0f );

			if ( from_b >= 0 ) {

				if ( !geo_field ( graph, from_b, context, b, depth + 1, problem ) )
					return false;

			} else
				for ( int32_t p = 0; p < points; p++ )
					for ( int32_t k = 0; k < 3; k++ )
						b.push ( v [ 1 + k ] );

			for ( size_t i = 0; i < out.size ( ); i++ ) {

				float x = a [ i ];
				float y = b [ i ];

				out [ i ] = operation == 0 ? x + y : operation == 1 ? x - y : operation == 2 ? x * y : operation == 3 ? ( math::abs ( y ) > 1e-12f ? x / y : 0.0f ) : operation == 4 ? base::min ( x, y ) : base::max ( x, y );

			}

			break;

		}

		default:
			break;

	}

	return true;

}

void assets::geo_keep_points ( const mod_mesh& from, const base::list < uint8_t >& keep, mod_mesh& out ) {

	int32_t points = from.positions.count ( ) / 3;
	base::list < int32_t > remap;

	out = mod_mesh ( );
	remap.fill ( static_cast < size_t > ( points ), -1 );

	for ( int32_t p = 0; p < points; p++ ) {

		if ( !keep [ static_cast < size_t > ( p ) ] )
			continue;

		remap [ static_cast < size_t > ( p ) ] = out.positions.count ( ) / 3;

		for ( int32_t k = 0; k < 3; k++ ) {

			out.positions.push ( from.positions [ static_cast < size_t > ( p * 3 + k ) ] );

			if ( from.normals.count ( ) == points * 3 )
				out.normals.push ( from.normals [ static_cast < size_t > ( p * 3 + k ) ] );

		}

		for ( int32_t k = 0; k < 2 && from.uvs.count ( ) == points * 2; k++ )
			out.uvs.push ( from.uvs [ static_cast < size_t > ( p * 2 + k ) ] );

	}

	for ( int32_t t = 0; t + 2 < from.triangles.count ( ); t += 3 ) {

		int32_t a = remap [ from.triangles [ static_cast < size_t > ( t ) ] ];
		int32_t b = remap [ from.triangles [ static_cast < size_t > ( t + 1 ) ] ];
		int32_t c = remap [ from.triangles [ static_cast < size_t > ( t + 2 ) ] ];

		if ( a < 0 || b < 0 || c < 0 )
			continue;

		out.triangles.push ( static_cast < uint32_t > ( a ) );
		out.triangles.push ( static_cast < uint32_t > ( b ) );
		out.triangles.push ( static_cast < uint32_t > ( c ) );

		if ( from.face_slots.count ( ) == from.triangles.count ( ) / 3 )
			out.face_slots.push ( from.face_slots [ static_cast < size_t > ( t / 3 ) ] );

	}

}

void assets::geo_default_graph ( node_graph& graph ) {

	graph = node_graph ( );

	int32_t object = graph_add ( graph, geo_kinds, geo_kind_count, static_cast < int32_t > ( geo_kind::OBJECT ), 30.0f, 40.0f );
	int32_t output = graph_add ( graph, geo_kinds, geo_kind_count, static_cast < int32_t > ( geo_kind::OUTPUT ), 420.0f, 40.0f );

	graph_connect ( graph, geo_kinds, object, output, 0 );

}

bool assets::geo_is_plain ( const node_graph& graph ) {

	if ( graph.nodes.count ( ) < 2 )
		return true;

	if ( graph.nodes.count ( ) != 2 || graph.links.count ( ) != 1 )
		return false;

	const graph_link& link = graph.links [ 0 ];

	return graph.nodes [ static_cast < size_t > ( link.from ) ].kind == static_cast < int32_t > ( geo_kind::OBJECT ) && graph.nodes [ static_cast < size_t > ( link.to ) ].kind == static_cast < int32_t > ( geo_kind::OUTPUT );

}

void assets::geo_join ( mod_mesh& into, const mod_mesh& from ) {

	uint32_t offset = static_cast < uint32_t > ( into.positions.count ( ) / 3 );
	int32_t count = from.positions.count ( ) / 3;
	int32_t had = into.positions.count ( ) / 3;
	bool uvs = !into.uvs.empty ( ) || !from.uvs.empty ( );

	if ( uvs && into.uvs.count ( ) != had * 2 )
		into.uvs.fill ( static_cast < size_t > ( had ) * 2, 0.0f );

	if ( into.normals.count ( ) != had * 3 )
		into.normals.fill ( static_cast < size_t > ( had ) * 3, 0.0f );

	for ( int32_t v = 0; v < count; v++ ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			into.positions.push ( from.positions [ static_cast < size_t > ( v * 3 + k ) ] );
			into.normals.push ( from.normals.count ( ) == count * 3 ? from.normals [ static_cast < size_t > ( v * 3 + k ) ] : ( k == 2 ? 1.0f : 0.0f ) );

		}

		if ( uvs )
			for ( int32_t k = 0; k < 2; k++ )
				into.uvs.push ( from.uvs.count ( ) == count * 2 ? from.uvs [ static_cast < size_t > ( v * 2 + k ) ] : 0.0f );

	}

	for ( uint32_t index : from.triangles )
		into.triangles.push ( index + offset );

	into.edge_marks.clear ( );
	into.face_slots.clear ( );

}

void assets::geo_grid ( float size, int32_t cuts, mod_mesh& out ) {

	out = mod_mesh ( );
	cuts = base::max ( 1, base::min ( cuts, 256 ) );

	for ( int32_t y = 0; y <= cuts; y++ )
		for ( int32_t x = 0; x <= cuts; x++ ) {

			float u = static_cast < float > ( x ) / static_cast < float > ( cuts );
			float v = static_cast < float > ( y ) / static_cast < float > ( cuts );

			out.positions.push ( ( u - 0.5f ) * size );
			out.positions.push ( ( v - 0.5f ) * size );
			out.positions.push ( 0.0f );
			out.normals.push ( 0.0f );
			out.normals.push ( 0.0f );
			out.normals.push ( 1.0f );
			out.uvs.push ( u );
			out.uvs.push ( 1.0f - v );

		}

	for ( int32_t y = 0; y < cuts; y++ )
		for ( int32_t x = 0; x < cuts; x++ ) {

			uint32_t a = static_cast < uint32_t > ( y * ( cuts + 1 ) + x );
			uint32_t b = a + 1;
			uint32_t c = a + static_cast < uint32_t > ( cuts + 1 );
			uint32_t d = c + 1;
			uint32_t corners [ 6 ] = { a, b, d, a, d, c };

			for ( uint32_t index : corners )
				out.triangles.push ( index );

		}

}

void assets::geo_cube ( float size, mod_mesh& out ) {

	out = mod_mesh ( );

	float h = size * 0.5f;
	float normals [ 6 ] [ 3 ] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };

	for ( int32_t f = 0; f < 6; f++ ) {

		const float* n = normals [ f ];
		float side [ 3 ] = { n [ 1 ] + n [ 2 ], n [ 2 ] + n [ 0 ], n [ 0 ] + n [ 1 ] };
		float up [ 3 ] = { n [ 1 ] * side [ 2 ] - n [ 2 ] * side [ 1 ], n [ 2 ] * side [ 0 ] - n [ 0 ] * side [ 2 ], n [ 0 ] * side [ 1 ] - n [ 1 ] * side [ 0 ] };
		float corners [ 4 ] [ 2 ] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } };
		uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

		for ( int32_t c = 0; c < 4; c++ ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				out.positions.push ( ( n [ k ] + side [ k ] * corners [ c ] [ 0 ] + up [ k ] * corners [ c ] [ 1 ] ) * h );
				out.normals.push ( n [ k ] );

			}

			out.uvs.push ( corners [ c ] [ 0 ] * 0.5f + 0.5f );
			out.uvs.push ( 0.5f - corners [ c ] [ 1 ] * 0.5f );

		}

		uint32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		for ( uint32_t index : order )
			out.triangles.push ( first + index );

	}

}

void assets::geo_sphere ( float radius, int32_t rings, mod_mesh& out ) {

	out = mod_mesh ( );
	rings = base::max ( 3, base::min ( rings, 128 ) );

	int32_t segments = rings * 2;

	for ( int32_t r = 0; r <= rings; r++ )
		for ( int32_t s = 0; s <= segments; s++ ) {

			float u = static_cast < float > ( s ) / static_cast < float > ( segments );
			float v = static_cast < float > ( r ) / static_cast < float > ( rings );
			float lat_sin = 0.0f;
			float lat_cos = 1.0f;
			float lon_sin = 0.0f;
			float lon_cos = 1.0f;

			math::sin_cos ( v * 3.14159265f, lat_sin, lat_cos );
			math::sin_cos ( u * 6.2831853f, lon_sin, lon_cos );

			float n [ 3 ] = { lat_sin * lon_cos, lat_sin * lon_sin, lat_cos };

			for ( int32_t k = 0; k < 3; k++ ) {

				out.positions.push ( n [ k ] * radius );
				out.normals.push ( n [ k ] );

			}

			out.uvs.push ( u );
			out.uvs.push ( v );

		}

	for ( int32_t r = 0; r < rings; r++ )
		for ( int32_t s = 0; s < segments; s++ ) {

			uint32_t a = static_cast < uint32_t > ( r * ( segments + 1 ) + s );
			uint32_t b = a + 1;
			uint32_t c = a + static_cast < uint32_t > ( segments + 1 );
			uint32_t d = c + 1;

			if ( r > 0 ) {

				out.triangles.push ( a );
				out.triangles.push ( c );
				out.triangles.push ( b );

			}

			if ( r < rings - 1 ) {

				out.triangles.push ( b );
				out.triangles.push ( c );
				out.triangles.push ( d );

			}

		}

}

void assets::geo_scatter ( const mod_mesh& surface, int32_t count, uint32_t seed, mod_mesh& out ) {

	out = mod_mesh ( );

	int32_t faces = surface.triangles.count ( ) / 3;

	if ( faces <= 0 || count <= 0 )
		return;

	base::list < float > areas;
	float total = 0.0f;

	for ( int32_t f = 0; f < faces; f++ ) {

		const float* a = surface.positions.data ( ) + static_cast < size_t > ( surface.triangles [ static_cast < size_t > ( f * 3 ) ] ) * 3;
		const float* b = surface.positions.data ( ) + static_cast < size_t > ( surface.triangles [ static_cast < size_t > ( f * 3 + 1 ) ] ) * 3;
		const float* c = surface.positions.data ( ) + static_cast < size_t > ( surface.triangles [ static_cast < size_t > ( f * 3 + 2 ) ] ) * 3;
		math::vec3 cross = math::cross ( math::vec3 ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] ), math::vec3 ( c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] ) );

		total += math::sqrt ( math::dot ( cross, cross ) ) * 0.5f;
		areas.push ( total );

	}

	if ( total <= 0.0f )
		return;

	count = base::min ( count, geo_instance_limit );

	for ( int32_t p = 0; p < count; p++ ) {

		float pick = shader_unit ( shader_hash ( p, 1, 0, seed ) ) * total;
		int32_t low = 0;
		int32_t high = faces - 1;

		while ( low < high ) {

			int32_t middle = ( low + high ) / 2;

			if ( areas [ static_cast < size_t > ( middle ) ] < pick )
				low = middle + 1;
			else
				high = middle;

		}

		const float* a = surface.positions.data ( ) + static_cast < size_t > ( surface.triangles [ static_cast < size_t > ( low * 3 ) ] ) * 3;
		const float* b = surface.positions.data ( ) + static_cast < size_t > ( surface.triangles [ static_cast < size_t > ( low * 3 + 1 ) ] ) * 3;
		const float* c = surface.positions.data ( ) + static_cast < size_t > ( surface.triangles [ static_cast < size_t > ( low * 3 + 2 ) ] ) * 3;
		float r1 = math::sqrt ( shader_unit ( shader_hash ( p, 2, 0, seed ) ) );
		float r2 = shader_unit ( shader_hash ( p, 3, 0, seed ) );
		float wa = 1.0f - r1;
		float wb = r1 * ( 1.0f - r2 );
		float wc = r1 * r2;
		math::vec3 n = math::normalize ( math::cross ( math::vec3 ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] ), math::vec3 ( c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] ) ) );

		for ( int32_t k = 0; k < 3; k++ )
			out.positions.push ( a [ k ] * wa + b [ k ] * wb + c [ k ] * wc );

		out.normals.push ( n.x );
		out.normals.push ( n.y );
		out.normals.push ( n.z );

	}

}

void assets::geo_instance ( const mod_mesh& points, const mod_mesh& shape, float scale, bool align, float spread, mod_mesh& out ) {

	out = mod_mesh ( );

	int32_t count = base::min ( points.positions.count ( ) / 3, geo_instance_limit );
	int32_t shape_points = shape.positions.count ( ) / 3;

	if ( !shape_points || count * shape_points > geo_vertex_limit )
		count = shape_points ? base::min ( count, geo_vertex_limit / shape_points ) : 0;

	for ( int32_t p = 0; p < count; p++ ) {

		const float* at = points.positions.data ( ) + static_cast < size_t > ( p ) * 3;
		math::vec3 up ( 0.0f, 0.0f, 1.0f );

		if ( align && points.normals.count ( ) == points.positions.count ( ) )
			up = math::normalize ( math::vec3 ( points.normals [ static_cast < size_t > ( p * 3 ) ], points.normals [ static_cast < size_t > ( p * 3 + 1 ) ], points.normals [ static_cast < size_t > ( p * 3 + 2 ) ] ) );

		math::vec3 side = math::abs ( up.z ) < 0.9f ? math::normalize ( math::cross ( math::vec3 ( 0.0f, 0.0f, 1.0f ), up ) ) : math::vec3 ( 1.0f, 0.0f, 0.0f );
		math::vec3 front = math::cross ( up, side );
		float size = scale * ( 1.0f + spread * ( shader_unit ( shader_hash ( p, 7, 0, 11u ) ) * 2.0f - 1.0f ) );
		mod_mesh copy = shape;

		for ( int32_t v = 0; v < shape_points; v++ ) {

			float* q = copy.positions.data ( ) + static_cast < size_t > ( v ) * 3;
			math::vec3 local ( q [ 0 ] * size, q [ 1 ] * size, q [ 2 ] * size );
			math::vec3 placed = side * local.x + front * local.y + up * local.z;

			q [ 0 ] = at [ 0 ] + placed.x;
			q [ 1 ] = at [ 1 ] + placed.y;
			q [ 2 ] = at [ 2 ] + placed.z;

			if ( copy.normals.count ( ) == copy.positions.count ( ) ) {

				float* n = copy.normals.data ( ) + static_cast < size_t > ( v ) * 3;
				math::vec3 turned = side * n [ 0 ] + front * n [ 1 ] + up * n [ 2 ];

				n [ 0 ] = turned.x;
				n [ 1 ] = turned.y;
				n [ 2 ] = turned.z;

			}

		}

		geo_join ( out, copy );

	}

}

bool assets::geo_node ( const node_graph& graph, int32_t node, const mod_mesh& object, base::list < mod_mesh >& results, base::list < int32_t >& state, int32_t depth, base::text& problem ) {

	if ( node < 0 || node >= graph.nodes.count ( ) || depth > node_graph_limit ) {

		problem = base::text ( L"a node links to nothing" );

		return false;

	}

	if ( state [ static_cast < size_t > ( node ) ] == 2 )
		return true;

	if ( state [ static_cast < size_t > ( node ) ] == 1 ) {

		problem = base::text ( L"the nodes form a loop" );

		return false;

	}

	state [ static_cast < size_t > ( node ) ] = 1;

	const graph_node& item = graph.nodes [ static_cast < size_t > ( node ) ];
	const node_kind_info& info = geo_kinds [ item.kind ];
	const float* v = item.values;
	const mod_mesh* inputs [ node_input_limit ] = { };

	for ( int32_t s = 0; s < info.inputs; s++ ) {

		int32_t from = graph_source ( graph, node, s );

		if ( from < 0 || geo_field_socket ( item.kind, s ) )
			continue;

		if ( geo_is_field ( graph.nodes [ static_cast < size_t > ( from ) ].kind ) ) {

			problem = base::text ( L"a field is plugged into a geometry input; fields go into set position, delete where or field math" );

			return false;

		}

		if ( !geo_node ( graph, from, object, results, state, depth + 1, problem ) )
			return false;

		inputs [ s ] = &results [ static_cast < size_t > ( from ) ];

	}

	mod_mesh empty;
	const mod_mesh& first = inputs [ 0 ] ? *inputs [ 0 ] : empty;
	mod_mesh made;

	auto modifier = [ & ] ( modifier_kind kind, float a, float b ) {

		modifier_spec spec;
		modifier_input none;
		base::text failed;

		spec.kind = kind;
		spec.values [ 0 ] = a;
		spec.values [ 1 ] = b;
		made = first;

		if ( made.normals.count ( ) != made.positions.count ( ) && !made.triangles.empty ( ) )
			mesh_normals ( made );

		if ( !made.triangles.empty ( ) && !run_modifier ( made, spec, none, failed ) )
			made = first;

	};

	switch ( static_cast < geo_kind > ( item.kind ) ) {

		case geo_kind::OBJECT:
			made = object;
			break;

		case geo_kind::GRID:
			geo_grid ( v [ 0 ], static_cast < int32_t > ( v [ 1 ] ), made );
			break;

		case geo_kind::CUBE:
			geo_cube ( v [ 0 ], made );
			break;

		case geo_kind::SPHERE:
			geo_sphere ( v [ 0 ], static_cast < int32_t > ( v [ 1 ] ), made );
			break;

		case geo_kind::TRANSFORM: {

			made = first;

			float sine = 0.0f;
			float cosine = 1.0f;

			math::sin_cos ( v [ 3 ] * 0.0174532925f, sine, cosine );

			for ( int32_t p = 0; p + 2 < made.positions.count ( ); p += 3 ) {

				float* q = made.positions.data ( ) + p;
				float x = q [ 0 ] * v [ 4 ];
				float y = q [ 1 ] * v [ 4 ];

				q [ 0 ] = x * cosine - y * sine + v [ 0 ];
				q [ 1 ] = x * sine + y * cosine + v [ 1 ];
				q [ 2 ] = q [ 2 ] * v [ 4 ] + v [ 2 ];

			}

			for ( int32_t p = 0; p + 2 < made.normals.count ( ); p += 3 ) {

				float* n = made.normals.data ( ) + p;
				float x = n [ 0 ];

				n [ 0 ] = x * cosine - n [ 1 ] * sine;
				n [ 1 ] = x * sine + n [ 1 ] * cosine;

			}

			break;

		}

		case geo_kind::JOIN:
			made = first;

			if ( inputs [ 1 ] )
				geo_join ( made, *inputs [ 1 ] );

			break;

		case geo_kind::SUBDIVIDE:
			modifier ( modifier_kind::SUBDIVISION, base::max ( 1.0f, base::min ( v [ 0 ], 3.0f ) ), 0.0f );
			break;

		case geo_kind::SMOOTH:
			modifier ( modifier_kind::SMOOTH, v [ 0 ], v [ 1 ] );
			break;

		case geo_kind::SOLIDIFY:
			modifier ( modifier_kind::SOLIDIFY, v [ 0 ], 0.0f );
			break;

		case geo_kind::WIREFRAME:
			modifier ( modifier_kind::WIREFRAME, v [ 0 ], 0.0f );
			break;

		case geo_kind::MERGE:
			modifier ( modifier_kind::WELD, v [ 0 ], 0.0f );
			break;

		case geo_kind::NOISE: {

			made = first;

			if ( made.normals.count ( ) != made.positions.count ( ) && !made.triangles.empty ( ) )
				mesh_normals ( made );

			for ( int32_t p = 0; p + 2 < made.positions.count ( ) && made.normals.count ( ) == made.positions.count ( ); p += 3 ) {

				float* q = made.positions.data ( ) + p;
				float push = ( shader_noise ( q [ 0 ] * v [ 1 ], q [ 1 ] * v [ 1 ], q [ 2 ] * v [ 1 ] ) - 0.5f ) * 2.0f * v [ 0 ];

				for ( int32_t k = 0; k < 3; k++ )
					q [ k ] += made.normals [ static_cast < size_t > ( p + k ) ] * push;

			}

			if ( !made.triangles.empty ( ) )
				mesh_normals ( made );

			break;

		}

		case geo_kind::SCATTER:
			geo_scatter ( first, static_cast < int32_t > ( v [ 0 ] ), static_cast < uint32_t > ( v [ 1 ] ), made );
			break;

		case geo_kind::INSTANCE:
			if ( inputs [ 1 ] )
				geo_instance ( first, *inputs [ 1 ], v [ 0 ], v [ 1 ] > 0.5f, v [ 2 ], made );
			break;

		case geo_kind::OUTPUT:
			made = first;
			break;

		case geo_kind::SET_POSITION:
		case geo_kind::DELETE_WHERE: {

			made = first;

			int32_t from = graph_source ( graph, node, 1 );

			if ( from < 0 || made.positions.empty ( ) )
				break;

			if ( made.normals.count ( ) != made.positions.count ( ) && !made.triangles.empty ( ) )
				mesh_normals ( made );

			base::list < float > field;

			if ( !geo_field ( graph, from, made, field, depth + 1, problem ) )
				return false;

			int32_t points = made.positions.count ( ) / 3;

			if ( static_cast < geo_kind > ( item.kind ) == geo_kind::SET_POSITION ) {

				for ( int32_t i = 0; i < points * 3; i++ )
					made.positions [ static_cast < size_t > ( i ) ] += field [ static_cast < size_t > ( i ) ] * v [ 0 ];

				if ( !made.triangles.empty ( ) )
					mesh_normals ( made );

			} else {

				base::list < uint8_t > keep;

				for ( int32_t p = 0; p < points; p++ )
					keep.push ( field [ static_cast < size_t > ( p * 3 ) ] > v [ 0 ] ? 0 : 1 );

				mod_mesh kept;

				geo_keep_points ( made, keep, kept );
				made = static_cast < mod_mesh&& > ( kept );

			}

			break;

		}

		default:
			problem = base::text ( L"a field node cannot be the geometry; plug it into set position, delete where or field math" );

			return false;

	}

	results [ static_cast < size_t > ( node ) ] = static_cast < mod_mesh&& > ( made );
	state [ static_cast < size_t > ( node ) ] = 2;

	return true;

}

bool assets::geo_evaluate ( const node_graph& graph, const mod_mesh& object, mod_mesh& out, base::text& problem ) {

	int32_t output = graph_find_kind ( geo_kinds, geo_kind_count, L"output" );
	int32_t at = -1;

	for ( int32_t n = 0; n < graph.nodes.count ( ) && at < 0; n++ )
		if ( graph.nodes [ static_cast < size_t > ( n ) ].kind == output )
			at = n;

	if ( at < 0 ) {

		problem = base::text ( L"there is no output node" );

		return false;

	}

	base::list < mod_mesh > results;
	base::list < int32_t > state;

	results.resize ( graph.nodes.count ( ) );
	state.fill ( graph.nodes.count ( ), 0 );

	if ( !geo_node ( graph, at, object, results, state, 0, problem ) )
		return false;

	out = static_cast < mod_mesh&& > ( results [ static_cast < size_t > ( at ) ] );

	return true;

}