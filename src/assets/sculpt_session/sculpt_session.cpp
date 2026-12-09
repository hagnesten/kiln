#include "assets/sculpt_session/sculpt_session.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/utility/utility.h"

uint64_t assets::sculpt_cell_key ( int64_t x, int64_t y, int64_t z ) {

	return ( static_cast < uint64_t > ( x + 1048576 ) & 0x1FFFFF ) << 42 | ( static_cast < uint64_t > ( y + 1048576 ) & 0x1FFFFF ) << 21 | ( static_cast < uint64_t > ( z + 1048576 ) & 0x1FFFFF );

}

void assets::sculpt_session_grid ( sculpt_session& session ) {

	sculpt_surface& surface = session.surface;
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t k = 0; k < 3; k++ )
		session.low [ k ] = 1e30f;

	for ( int32_t w = 0; w < surface.welds; w++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			session.low [ k ] = base::min ( session.low [ k ], surface.positions [ static_cast < size_t > ( w ) * 3 + static_cast < size_t > ( k ) ] );
			high [ k ] = base::max ( high [ k ], surface.positions [ static_cast < size_t > ( w ) * 3 + static_cast < size_t > ( k ) ] );

		}

	float extent = base::max ( high [ 0 ] - session.low [ 0 ], base::max ( high [ 1 ] - session.low [ 1 ], high [ 2 ] - session.low [ 2 ] ) );

	session.cell = base::max ( extent / static_cast < float > ( sculpt_grid_cells ), 1e-4f );
	session.cell_keys.resize ( static_cast < size_t > ( surface.welds ) );
	session.cell_order.resize ( static_cast < size_t > ( surface.welds ) );

	for ( int32_t w = 0; w < surface.welds; w++ ) {

		const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
		int64_t c [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			c [ k ] = static_cast < int64_t > ( math::floor ( ( p [ k ] - session.low [ k ] ) / session.cell ) );

		session.cell_keys [ static_cast < size_t > ( w ) ] = sculpt_cell_key ( c [ 0 ], c [ 1 ], c [ 2 ] );
		session.cell_order [ static_cast < size_t > ( w ) ] = w;

	}

	base::sort ( session.cell_order.data ( ), session.cell_order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		uint64_t ka = session.cell_keys [ static_cast < size_t > ( a ) ];
		uint64_t kb = session.cell_keys [ static_cast < size_t > ( b ) ];

		return ka != kb ? ka < kb : a < b;

	} );

	session.grid_positions = surface.positions;
	session.drift = 0.0f;

}

bool assets::begin_sculpt_session ( const topology_mesh& mesh, sculpt_session& out ) {

	out = sculpt_session ( );

	if ( !build_sculpt_surface ( mesh, out.surface ) )
		return false;

	out.mesh = mesh;
	out.start = out.surface.positions;
	out.touched.fill ( static_cast < size_t > ( out.surface.welds ), 0 );
	out.stamps.fill ( static_cast < size_t > ( out.surface.welds ), 0 );
	out.triangle_start.fill ( static_cast < size_t > ( out.surface.welds ) + 1, 0 );

	for ( uint32_t corner : mesh.triangles )
		out.triangle_start [ static_cast < size_t > ( out.surface.weld [ corner ] ) + 1 ]++;

	for ( int32_t w = 0; w < out.surface.welds; w++ )
		out.triangle_start [ static_cast < size_t > ( w ) + 1 ] += out.triangle_start [ static_cast < size_t > ( w ) ];

	base::list < int32_t > fill = out.triangle_start;

	out.triangles_of.fill ( static_cast < size_t > ( mesh.triangles.count ( ) ), 0 );

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			int32_t w = out.surface.weld [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ];

			out.triangles_of [ static_cast < size_t > ( fill [ static_cast < size_t > ( w ) ]++ ) ] = t;

		}

	sculpt_session_grid ( out );
	out.ready = true;

	return true;

}

void assets::sculpt_session_query ( const sculpt_session& session, const float* center, float radius, base::list < int32_t >& out ) {

	out.clear ( );

	float reach = radius + session.drift;
	int64_t from [ 3 ];
	int64_t to [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		from [ k ] = static_cast < int64_t > ( math::floor ( ( center [ k ] - reach - session.low [ k ] ) / session.cell ) );
		to [ k ] = static_cast < int64_t > ( math::floor ( ( center [ k ] + reach - session.low [ k ] ) / session.cell ) );

	}

	for ( int64_t z = from [ 2 ]; z <= to [ 2 ]; z++ )
		for ( int64_t y = from [ 1 ]; y <= to [ 1 ]; y++ )
			for ( int64_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

				uint64_t key = sculpt_cell_key ( x, y, z );
				int32_t low = 0;
				int32_t high = session.cell_order.count ( );

				while ( low < high ) {

					int32_t middle = ( low + high ) / 2;

					if ( session.cell_keys [ static_cast < size_t > ( session.cell_order [ static_cast < size_t > ( middle ) ] ) ] < key )
						low = middle + 1;
					else
						high = middle;

				}

				for ( int32_t i = low; i < session.cell_order.count ( ) && session.cell_keys [ static_cast < size_t > ( session.cell_order [ static_cast < size_t > ( i ) ] ) ] == key; i++ )
					out.push ( session.cell_order [ static_cast < size_t > ( i ) ] );

			}

	base::sort ( out.data ( ), out.count ( ), [ ] ( int32_t a, int32_t b ) { return a < b; } );

}

int32_t assets::sculpt_session_dab ( sculpt_session& session, const sculpt_settings& settings, const float* center, base::list < int32_t >& changed ) {

	changed.clear ( );

	if ( !session.ready )
		return 0;

	sculpt_surface& surface = session.surface;
	base::list < int32_t > candidates;
	base::list < float > before;
	base::list < int32_t > moved;
	float centers [ 2 ] [ 3 ] = { { center [ 0 ], center [ 1 ], center [ 2 ] }, { center [ 0 ], center [ 1 ], center [ 2 ] } };
	sculpt_settings mirrored = settings;
	int32_t passes = settings.mirror >= 0 && settings.mirror < 3 ? 2 : 1;

	if ( passes == 2 ) {

		centers [ 1 ] [ settings.mirror ] = -centers [ 1 ] [ settings.mirror ];
		mirrored.delta [ settings.mirror ] = -settings.delta [ settings.mirror ];

	}

	float search = settings.radius;

	for ( int32_t pass = 0; pass < passes; pass++ ) {

		sculpt_session_query ( session, centers [ pass ], search, candidates );
		before.resize ( static_cast < size_t > ( candidates.count ( ) ) * 3 );

		for ( int32_t i = 0; i < candidates.count ( ); i++ )
			for ( int32_t k = 0; k < 3; k++ )
				before [ static_cast < size_t > ( i ) * 3 + static_cast < size_t > ( k ) ] = surface.positions [ static_cast < size_t > ( candidates [ static_cast < size_t > ( i ) ] ) * 3 + static_cast < size_t > ( k ) ];

		sculpt_dab ( surface, session.start, pass ? mirrored : settings, centers [ pass ], session.touched, &candidates );

		for ( int32_t i = 0; i < candidates.count ( ); i++ ) {

			int32_t w = candidates [ static_cast < size_t > ( i ) ];
			bool changed_here = false;

			for ( int32_t k = 0; k < 3; k++ )
				changed_here = changed_here || surface.positions [ static_cast < size_t > ( w ) * 3 + static_cast < size_t > ( k ) ] != before [ static_cast < size_t > ( i ) * 3 + static_cast < size_t > ( k ) ];

			if ( !changed_here )
				continue;

			moved.push ( w );

			float gap = 0.0f;

			for ( int32_t k = 0; k < 3; k++ ) {

				float d = surface.positions [ static_cast < size_t > ( w ) * 3 + static_cast < size_t > ( k ) ] - session.grid_positions [ static_cast < size_t > ( w ) * 3 + static_cast < size_t > ( k ) ];

				gap += d * d;

			}

			session.drift = base::max ( session.drift, math::sqrt ( gap ) );

		}

	}

	session.dabs += passes;
	session.stamp++;

	base::list < int32_t >& mark = session.stamps;
	int32_t stamp = session.stamp;

	for ( int32_t w : moved )
		for ( int32_t i = session.triangle_start [ static_cast < size_t > ( w ) ]; i < session.triangle_start [ static_cast < size_t > ( w ) + 1 ]; i++ ) {

			int32_t t = session.triangles_of [ static_cast < size_t > ( i ) ];

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t corner = surface.weld [ session.mesh.triangles [ static_cast < size_t > ( t + k ) ] ];

				if ( mark [ static_cast < size_t > ( corner ) ] != stamp ) {

					mark [ static_cast < size_t > ( corner ) ] = stamp;
					changed.push ( corner );

				}

			}

		}

	for ( int32_t w : changed ) {

		float n [ 3 ] = { };

		for ( int32_t i = session.triangle_start [ static_cast < size_t > ( w ) ]; i < session.triangle_start [ static_cast < size_t > ( w ) + 1 ]; i++ ) {

			int32_t t = session.triangles_of [ static_cast < size_t > ( i ) ];
			int32_t c [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				c [ k ] = surface.weld [ session.mesh.triangles [ static_cast < size_t > ( t + k ) ] ];

			const float* a = surface.positions.data ( ) + static_cast < size_t > ( c [ 0 ] ) * 3;
			const float* b = surface.positions.data ( ) + static_cast < size_t > ( c [ 1 ] ) * 3;
			const float* d = surface.positions.data ( ) + static_cast < size_t > ( c [ 2 ] ) * 3;
			float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
			float v [ 3 ] = { d [ 0 ] - a [ 0 ], d [ 1 ] - a [ 1 ], d [ 2 ] - a [ 2 ] };
			float face [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };

			for ( int32_t k = 0; k < 3; k++ )
				n [ k ] += face [ k ];

		}

		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			surface.normals [ static_cast < size_t > ( w ) * 3 + static_cast < size_t > ( k ) ] = length > 1e-12f ? n [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

	}

	if ( session.drift > session.cell * 2.0f )
		sculpt_session_grid ( session );

	return moved.count ( );

}

void assets::sculpt_session_result ( const sculpt_session& session, base::list < float >& moved, base::list < uint8_t >& touched_vertices ) {

	const sculpt_surface& surface = session.surface;

	moved = session.mesh.positions;
	touched_vertices.fill ( static_cast < size_t > ( session.mesh.vertex_count ), 0 );

	for ( int32_t w = 0; w < surface.welds; w++ ) {

		if ( !session.touched [ static_cast < size_t > ( w ) ] )
			continue;

		for ( int32_t m = surface.first_vertex [ static_cast < size_t > ( w ) ]; m < surface.first_vertex [ static_cast < size_t > ( w ) + 1 ]; m++ ) {

			int32_t v = surface.members [ static_cast < size_t > ( m ) ];

			for ( int32_t k = 0; k < 3; k++ )
				moved [ static_cast < size_t > ( v ) * 3 + static_cast < size_t > ( k ) ] = surface.positions [ static_cast < size_t > ( w ) * 3 + static_cast < size_t > ( k ) ];

			touched_vertices [ static_cast < size_t > ( v ) ] = 1;

		}

	}

}