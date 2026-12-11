#include "assets/retopology/retopology.h"
#include "assets/quad_remesh/quad_remesh.h"
#include "render/trace/nearest/nearest.h"
#include "base/sort/sort.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void assets::retopo_surface ( const mod_mesh& target, render::trace_scene& out ) {

	topology_mesh mesh;

	mesh.positions = target.positions;
	mesh.triangles = target.triangles;
	mesh.vertex_count = target.positions.count ( ) / 3;
	surface_scene ( mesh, out );

}

bool assets::retopo_snap ( const render::trace_scene& surface, const float* point, float* out, float* normal, float offset ) {

	render::trace_closest_point hit;

	if ( !render::trace_nearest ( surface, point, 0.0f, hit ) || hit.triangle < 0 )
		return false;

	float lift [ 3 ] = { };
	float* facing = normal ? normal : lift;

	if ( normal || offset != 0.0f ) {

		const uint32_t* corner = surface.indices.data ( ) + static_cast < size_t > ( hit.triangle ) * 3;
		const float* a = surface.positions.data ( ) + static_cast < size_t > ( corner [ 0 ] ) * 3;
		const float* b = surface.positions.data ( ) + static_cast < size_t > ( corner [ 1 ] ) * 3;
		const float* c = surface.positions.data ( ) + static_cast < size_t > ( corner [ 2 ] ) * 3;
		math::vec3 n = math::normalize ( math::cross ( math::vec3 ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] ), math::vec3 ( c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] ) ) );

		facing [ 0 ] = n.x;
		facing [ 1 ] = n.y;
		facing [ 2 ] = n.z;

	}

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = hit.point [ k ] + facing [ k ] * offset;

	return true;

}

bool assets::retopo_add_face ( base::list < float >& positions, base::list < uint32_t >& triangles, const render::trace_scene& surface, const float* points, int32_t count, float merge, float offset, retopo_face_report& report ) {

	report = retopo_face_report ( );

	if ( count < 3 || count > 4 )
		return false;

	uint32_t corners [ 4 ] = { };
	float snapped [ 12 ] = { };
	int32_t distinct = 0;

	for ( int32_t i = 0; i < count; i++ ) {

		float* p = snapped + distinct * 3;

		if ( !retopo_snap ( surface, points + i * 3, p, nullptr, offset ) )
			for ( int32_t k = 0; k < 3; k++ )
				p [ k ] = points [ i * 3 + k ];

		int32_t found = -1;
		float best = merge * merge;

		for ( int32_t v = 0; v * 3 + 2 < positions.count ( ); v++ ) {

			const float* q = positions.data ( ) + static_cast < size_t > ( v ) * 3;
			float d [ 3 ] = { q [ 0 ] - p [ 0 ], q [ 1 ] - p [ 1 ], q [ 2 ] - p [ 2 ] };
			float squared = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];

			if ( squared <= best ) {

				best = squared;
				found = v;

			}

		}

		uint32_t index = found >= 0 ? static_cast < uint32_t > ( found ) : static_cast < uint32_t > ( positions.count ( ) / 3 );
		bool repeat = false;

		for ( int32_t j = 0; j < distinct; j++ )
			repeat = repeat || corners [ j ] == index;

		if ( repeat )
			continue;

		if ( found >= 0 ) {

			for ( int32_t k = 0; k < 3; k++ )
				p [ k ] = positions [ static_cast < size_t > ( found * 3 + k ) ];

			report.reused++;

		} else {

			for ( int32_t k = 0; k < 3; k++ )
				positions.push ( p [ k ] );

			report.added++;

		}

		corners [ distinct++ ] = index;

	}

	if ( distinct < 3 ) {

		positions.resize ( static_cast < size_t > ( positions.count ( ) - report.added * 3 ) );
		report.added = 0;

		return false;

	}

	float middle [ 3 ] = { };

	for ( int32_t i = 0; i < distinct; i++ )
		for ( int32_t k = 0; k < 3; k++ )
			middle [ k ] += snapped [ i * 3 + k ] / static_cast < float > ( distinct );

	float face [ 3 ] = { };

	for ( int32_t i = 0; i < distinct; i++ ) {

		const float* a = snapped + i * 3;
		const float* b = snapped + ( ( i + 1 ) % distinct ) * 3;

		face [ 0 ] += ( a [ 1 ] - b [ 1 ] ) * ( a [ 2 ] + b [ 2 ] );
		face [ 1 ] += ( a [ 2 ] - b [ 2 ] ) * ( a [ 0 ] + b [ 0 ] );
		face [ 2 ] += ( a [ 0 ] - b [ 0 ] ) * ( a [ 1 ] + b [ 1 ] );

	}

	float on [ 3 ];
	float normal [ 3 ];

	if ( retopo_snap ( surface, middle, on, normal ) && face [ 0 ] * normal [ 0 ] + face [ 1 ] * normal [ 1 ] + face [ 2 ] * normal [ 2 ] < 0.0f ) {

		for ( int32_t i = 0; i < distinct / 2; i++ ) {

			uint32_t keep = corners [ i ];

			corners [ i ] = corners [ distinct - 1 - i ];
			corners [ distinct - 1 - i ] = keep;

		}

		report.flipped = true;

	}

	triangles.push ( corners [ 0 ] );
	triangles.push ( corners [ 1 ] );
	triangles.push ( corners [ 2 ] );

	if ( distinct == 4 ) {

		triangles.push ( corners [ 0 ] );
		triangles.push ( corners [ 2 ] );
		triangles.push ( corners [ 3 ] );

	}

	return true;

}

int32_t assets::retopo_border_edges ( const base::list < uint32_t >& triangles ) {

	base::list < uint64_t > edges;

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t a = triangles [ static_cast < size_t > ( t + k ) ];
			uint32_t b = triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ];

			edges.push ( a < b ? ( static_cast < uint64_t > ( a ) << 32 ) | b : ( static_cast < uint64_t > ( b ) << 32 ) | a );

		}

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	int32_t border = 0;

	for ( int32_t i = 0; i < edges.count ( ); ) {

		int32_t j = i;

		while ( j < edges.count ( ) && edges [ static_cast < size_t > ( j ) ] == edges [ static_cast < size_t > ( i ) ] )
			j++;

		border += j - i == 1 ? 1 : 0;
		i = j;

	}

	return border;

}

int32_t assets::retopo_relax ( base::list < float >& positions, const base::list < uint32_t >& triangles, const render::trace_scene& surface, int32_t rounds, float offset ) {

	int32_t count = positions.count ( ) / 3;
	base::list < uint64_t > edges;

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

		bool quad_first = t + 5 < triangles.count ( ) && triangles [ static_cast < size_t > ( t ) ] == triangles [ static_cast < size_t > ( t + 3 ) ] && triangles [ static_cast < size_t > ( t + 2 ) ] == triangles [ static_cast < size_t > ( t + 4 ) ];
		bool quad_second = t >= 3 && triangles [ static_cast < size_t > ( t ) ] == triangles [ static_cast < size_t > ( t - 3 ) ] && triangles [ static_cast < size_t > ( t + 1 ) ] == triangles [ static_cast < size_t > ( t - 1 ) ];

		for ( int32_t k = 0; k < 3; k++ ) {

			if ( ( quad_first && k == 2 ) || ( quad_second && k == 0 ) )
				continue;

			uint32_t a = triangles [ static_cast < size_t > ( t + k ) ];
			uint32_t b = triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ];

			edges.push ( a < b ? ( static_cast < uint64_t > ( a ) << 32 ) | b : ( static_cast < uint64_t > ( b ) << 32 ) | a );

		}

	}

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) { return a < b; } );

	base::list < uint8_t > border;
	base::list < uint64_t > unique;

	border.fill ( static_cast < size_t > ( count ), 0 );

	for ( int32_t i = 0; i < edges.count ( ); ) {

		int32_t j = i;

		while ( j < edges.count ( ) && edges [ static_cast < size_t > ( j ) ] == edges [ static_cast < size_t > ( i ) ] )
			j++;

		uint64_t edge = edges [ static_cast < size_t > ( i ) ];
		uint32_t a = static_cast < uint32_t > ( edge >> 32 );
		uint32_t b = static_cast < uint32_t > ( edge & 0xFFFFFFFFull );

		if ( j - i == 1 && static_cast < int32_t > ( a ) < count && static_cast < int32_t > ( b ) < count ) {

			border [ a ] = 1;
			border [ b ] = 1;

		}

		unique.push ( edge );
		i = j;

	}

	base::list < float > sums;
	base::list < int32_t > counts;
	int32_t moved = 0;

	for ( int32_t round = 0; round < base::clamp ( rounds, 1, retopo_relax_limit ); round++ ) {

		sums.clear ( );
		sums.fill ( static_cast < size_t > ( count ) * 3, 0.0f );
		counts.clear ( );
		counts.fill ( static_cast < size_t > ( count ), 0 );

		for ( uint64_t edge : unique ) {

			int32_t a = static_cast < int32_t > ( edge >> 32 );
			int32_t b = static_cast < int32_t > ( edge & 0xFFFFFFFFull );

			if ( a >= count || b >= count )
				continue;

			for ( int32_t k = 0; k < 3; k++ ) {

				sums [ static_cast < size_t > ( a * 3 + k ) ] += positions [ static_cast < size_t > ( b * 3 + k ) ];
				sums [ static_cast < size_t > ( b * 3 + k ) ] += positions [ static_cast < size_t > ( a * 3 + k ) ];

			}

			counts [ static_cast < size_t > ( a ) ]++;
			counts [ static_cast < size_t > ( b ) ]++;

		}

		moved = 0;

		for ( int32_t v = 0; v < count; v++ ) {

			if ( border [ static_cast < size_t > ( v ) ] || counts [ static_cast < size_t > ( v ) ] < 2 )
				continue;

			float* p = positions.data ( ) + static_cast < size_t > ( v ) * 3;
			float wanted [ 3 ];
			float on [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				wanted [ k ] = p [ k ] + ( sums [ static_cast < size_t > ( v * 3 + k ) ] / static_cast < float > ( counts [ static_cast < size_t > ( v ) ] ) - p [ k ] ) * 0.5f;

			if ( !retopo_snap ( surface, wanted, on, nullptr, offset ) )
				continue;

			for ( int32_t k = 0; k < 3; k++ )
				p [ k ] = on [ k ];

			moved++;

		}

	}

	return moved;

}

int32_t assets::retopo_snap_all ( base::list < float >& positions, const render::trace_scene& surface, float offset ) {

	int32_t moved = 0;

	for ( int32_t i = 0; i + 2 < positions.count ( ); i += 3 ) {

		float on [ 3 ];

		if ( !retopo_snap ( surface, positions.data ( ) + i, on, nullptr, offset ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			positions [ static_cast < size_t > ( i + k ) ] = on [ k ];

		moved++;

	}

	return moved;

}

float assets::retopo_worst_gap ( const base::list < float >& positions, const render::trace_scene& surface ) {

	float worst = 0.0f;

	for ( int32_t i = 0; i + 2 < positions.count ( ); i += 3 ) {

		float on [ 3 ];

		if ( !retopo_snap ( surface, positions.data ( ) + i, on, nullptr ) )
			continue;

		const float* p = positions.data ( ) + i;
		float d [ 3 ] = { on [ 0 ] - p [ 0 ], on [ 1 ] - p [ 1 ], on [ 2 ] - p [ 2 ] };

		worst = base::max ( worst, math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] ) );

	}

	return worst;

}