#include "assets/simulate/mesh_collide/mesh_collide.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

bool assets::build_mesh_collider ( const base::list < float >& positions, const base::list < uint32_t >& triangles, sim_collider& out ) {

	out.mesh = false;
	out.corners.clear ( );
	out.starts.clear ( );
	out.items.clear ( );

	int32_t vertex_count = positions.count ( ) / 3;
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	out.low [ 0 ] = out.low [ 1 ] = out.low [ 2 ] = 1e30f;

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

		bool valid = true;

		for ( int32_t c = 0; c < 3; c++ )
			valid = valid && static_cast < int32_t > ( triangles [ static_cast < size_t > ( t + c ) ] ) < vertex_count;

		if ( !valid )
			continue;

		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t k = 0; k < 3; k++ ) {

				float value = positions [ static_cast < size_t > ( triangles [ static_cast < size_t > ( t + c ) ] ) * 3 + static_cast < size_t > ( k ) ];

				out.corners.push ( value );
				out.low [ k ] = base::min ( out.low [ k ], value );
				high [ k ] = base::max ( high [ k ], value );

			}

	}

	int32_t count = out.corners.count ( ) / 9;

	if ( !count )
		return false;

	float span = base::max ( high [ 0 ] - out.low [ 0 ], base::max ( high [ 1 ] - out.low [ 1 ], high [ 2 ] - out.low [ 2 ] ) );

	out.cell = base::max ( span / static_cast < float > ( mesh_collider_cells ), 1e-4f );

	for ( int32_t k = 0; k < 3; k++ )
		out.cells [ k ] = base::clamp ( static_cast < int32_t > ( ( high [ k ] - out.low [ k ] ) / out.cell ) + 1, 1, mesh_collider_cells + 1 );

	int32_t total = out.cells [ 0 ] * out.cells [ 1 ] * out.cells [ 2 ];
	base::list < int32_t > counts;

	counts.fill ( static_cast < size_t > ( total ) + 1, 0 );

	auto span_of = [ & ] ( int32_t t, int32_t* from, int32_t* to ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			float least = 1e30f;
			float most = -1e30f;

			for ( int32_t c = 0; c < 3; c++ ) {

				least = base::min ( least, out.corners [ static_cast < size_t > ( t * 9 + c * 3 + k ) ] );
				most = base::max ( most, out.corners [ static_cast < size_t > ( t * 9 + c * 3 + k ) ] );

			}

			from [ k ] = base::clamp ( static_cast < int32_t > ( ( least - out.low [ k ] ) / out.cell ), 0, out.cells [ k ] - 1 );
			to [ k ] = base::clamp ( static_cast < int32_t > ( ( most - out.low [ k ] ) / out.cell ), 0, out.cells [ k ] - 1 );

		}

	};

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		if ( pass == 1 ) {

			out.starts.fill ( static_cast < size_t > ( total ) + 1, 0 );

			for ( int32_t i = 0; i < total; i++ )
				out.starts [ static_cast < size_t > ( i + 1 ) ] = out.starts [ static_cast < size_t > ( i ) ] + counts [ static_cast < size_t > ( i ) ];

			out.items.fill ( static_cast < size_t > ( out.starts [ static_cast < size_t > ( total ) ] ), 0 );
			counts.fill ( static_cast < size_t > ( total ) + 1, 0 );

		}

		for ( int32_t t = 0; t < count; t++ ) {

			int32_t from [ 3 ];
			int32_t to [ 3 ];

			span_of ( t, from, to );

			for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ )
				for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ )
					for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

						int32_t at = ( z * out.cells [ 1 ] + y ) * out.cells [ 0 ] + x;

						if ( pass == 1 )
							out.items [ static_cast < size_t > ( out.starts [ static_cast < size_t > ( at ) ] + counts [ static_cast < size_t > ( at ) ] ) ] = t;

						counts [ static_cast < size_t > ( at ) ]++;

					}

		}

	}

	out.mesh = true;

	return true;

}

bool assets::mesh_collider_push ( const sim_collider& collider, float* point, const float* previous, float thickness, float friction ) {

	if ( !collider.mesh || collider.starts.empty ( ) )
		return false;

	int32_t from [ 3 ];
	int32_t to [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		float least = base::min ( point [ k ], previous [ k ] ) - thickness;
		float most = base::max ( point [ k ], previous [ k ] ) + thickness;

		from [ k ] = static_cast < int32_t > ( math::floor ( ( least - collider.low [ k ] ) / collider.cell ) );
		to [ k ] = static_cast < int32_t > ( math::floor ( ( most - collider.low [ k ] ) / collider.cell ) );

		if ( to [ k ] < 0 || from [ k ] >= collider.cells [ k ] )
			return false;

		from [ k ] = base::max ( from [ k ], 0 );
		to [ k ] = base::min ( to [ k ], collider.cells [ k ] - 1 );

		if ( to [ k ] - from [ k ] > mesh_collider_cells )
			to [ k ] = from [ k ] + mesh_collider_cells;

	}

	bool moved = false;

	for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ )
		for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ )
			for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

				int32_t at = ( z * collider.cells [ 1 ] + y ) * collider.cells [ 0 ] + x;

				for ( int32_t i = collider.starts [ static_cast < size_t > ( at ) ]; i < collider.starts [ static_cast < size_t > ( at + 1 ) ]; i++ ) {

					const float* a = collider.corners.data ( ) + static_cast < size_t > ( collider.items [ static_cast < size_t > ( i ) ] ) * 9;
					const float* b = a + 3;
					const float* c = a + 6;
					float ab [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
					float ac [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
					float n [ 3 ] = { ab [ 1 ] * ac [ 2 ] - ab [ 2 ] * ac [ 1 ], ab [ 2 ] * ac [ 0 ] - ab [ 0 ] * ac [ 2 ], ab [ 0 ] * ac [ 1 ] - ab [ 1 ] * ac [ 0 ] };
					float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

					if ( length < 1e-12f )
						continue;

					for ( float& value : n )
						value /= length;

					float was = ( previous [ 0 ] - a [ 0 ] ) * n [ 0 ] + ( previous [ 1 ] - a [ 1 ] ) * n [ 1 ] + ( previous [ 2 ] - a [ 2 ] ) * n [ 2 ];
					float now = ( point [ 0 ] - a [ 0 ] ) * n [ 0 ] + ( point [ 1 ] - a [ 1 ] ) * n [ 1 ] + ( point [ 2 ] - a [ 2 ] ) * n [ 2 ];
					float side = was >= 0.0f ? 1.0f : -1.0f;
					float closest [ 3 ];
					float weights [ 3 ];
					float target [ 3 ];
					bool hit = false;

					if ( was * now < 0.0f ) {

						float t = was / ( was - now );
						float cross [ 3 ];

						for ( int32_t k = 0; k < 3; k++ )
							cross [ k ] = previous [ k ] + ( point [ k ] - previous [ k ] ) * t;

						math::triangle_closest ( cross, a, b, c, closest, weights );

						float gap [ 3 ] = { cross [ 0 ] - closest [ 0 ], cross [ 1 ] - closest [ 1 ], cross [ 2 ] - closest [ 2 ] };

						if ( gap [ 0 ] * gap [ 0 ] + gap [ 1 ] * gap [ 1 ] + gap [ 2 ] * gap [ 2 ] < thickness * thickness * 0.01f + 1e-10f ) {

							for ( int32_t k = 0; k < 3; k++ )
								target [ k ] = closest [ k ] + n [ k ] * side * thickness;

							hit = true;

						}

					}

					if ( !hit ) {

						math::triangle_closest ( point, a, b, c, closest, weights );

						float away [ 3 ] = { point [ 0 ] - closest [ 0 ], point [ 1 ] - closest [ 1 ], point [ 2 ] - closest [ 2 ] };
						float distance = math::sqrt ( away [ 0 ] * away [ 0 ] + away [ 1 ] * away [ 1 ] + away [ 2 ] * away [ 2 ] );

						if ( distance >= thickness )
							continue;

						float facing = now >= 0.0f ? 1.0f : -1.0f;

						for ( int32_t k = 0; k < 3; k++ )
							target [ k ] = closest [ k ] + ( distance > 1e-6f ? away [ k ] / distance : n [ k ] * facing ) * thickness;

					}

					float slide [ 3 ] = { previous [ 0 ] - target [ 0 ], previous [ 1 ] - target [ 1 ], previous [ 2 ] - target [ 2 ] };
					float along = slide [ 0 ] * n [ 0 ] + slide [ 1 ] * n [ 1 ] + slide [ 2 ] * n [ 2 ];

					for ( int32_t k = 0; k < 3; k++ )
						point [ k ] = target [ k ] + ( slide [ k ] - n [ k ] * along ) * friction;

					moved = true;

				}

			}

	return moved;

}