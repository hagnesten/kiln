#include "assets/heat_weights/heat_weights.h"
#include "platform/parallel/parallel.h"
#include "base/sort/sort.h"
#include "base/math/math.h"

float assets::segment_distance ( const float* point, const float* head, const float* tail ) {

	float axis [ 3 ] = { tail [ 0 ] - head [ 0 ], tail [ 1 ] - head [ 1 ], tail [ 2 ] - head [ 2 ] };
	float to [ 3 ] = { point [ 0 ] - head [ 0 ], point [ 1 ] - head [ 1 ], point [ 2 ] - head [ 2 ] };
	float length = axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ];
	float t = length > 1e-12f ? base::clamp ( ( to [ 0 ] * axis [ 0 ] + to [ 1 ] * axis [ 1 ] + to [ 2 ] * axis [ 2 ] ) / length, 0.0f, 1.0f ) : 0.0f;
	float d [ 3 ] = { to [ 0 ] - axis [ 0 ] * t, to [ 1 ] - axis [ 1 ] * t, to [ 2 ] - axis [ 2 ] * t };

	return math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

}

void assets::closest_on_segment ( const float* point, const float* head, const float* tail, float* out ) {

	float axis [ 3 ] = { tail [ 0 ] - head [ 0 ], tail [ 1 ] - head [ 1 ], tail [ 2 ] - head [ 2 ] };
	float length = axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ];
	float t = length > 1e-12f ? base::clamp ( ( ( point [ 0 ] - head [ 0 ] ) * axis [ 0 ] + ( point [ 1 ] - head [ 1 ] ) * axis [ 1 ] + ( point [ 2 ] - head [ 2 ] ) * axis [ 2 ] ) / length, 0.0f, 1.0f ) : 0.0f;

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = head [ k ] + axis [ k ] * t;

}

void assets::build_heat_grid ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, heat_grid& grid ) {

	grid = heat_grid ( );

	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t k = 0; k < 3; k++ )
		grid.low [ k ] = 1e30f;

	for ( int32_t v = 0; v < count; v++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			grid.low [ k ] = base::min ( grid.low [ k ], positions [ v * 3 + k ] );
			high [ k ] = base::max ( high [ k ], positions [ v * 3 + k ] );

		}

	float longest = 0.0f;

	for ( int32_t k = 0; k < 3; k++ ) {

		float pad = ( high [ k ] - grid.low [ k ] ) * 0.001f + 1e-4f;

		grid.low [ k ] -= pad;
		high [ k ] += pad;
		longest = base::max ( longest, high [ k ] - grid.low [ k ] );

	}

	int32_t triangles = index_count / 3;
	int32_t across = 1;

	while ( across < heat_grid_limit && across * across * across < triangles * 2 )
		across++;

	grid.cell = longest / static_cast < float > ( across );

	for ( int32_t k = 0; k < 3; k++ )
		grid.size [ k ] = base::max ( 1, base::min ( heat_grid_limit, static_cast < int32_t > ( math::ceil ( ( high [ k ] - grid.low [ k ] ) / grid.cell ) ) ) );

	int32_t cells = grid.size [ 0 ] * grid.size [ 1 ] * grid.size [ 2 ];

	grid.starts.fill ( static_cast < size_t > ( cells + 1 ), 0 );

	auto range = [ & ] ( int32_t t, int32_t* from, int32_t* to ) {

		float lo [ 3 ] = { 1e30f, 1e30f, 1e30f };
		float hi [ 3 ] = { -1e30f, -1e30f, -1e30f };

		for ( int32_t c = 0; c < 3; c++ ) {

			const float* p = positions + static_cast < size_t > ( indices [ t * 3 + c ] ) * 3;

			for ( int32_t k = 0; k < 3; k++ ) {

				lo [ k ] = base::min ( lo [ k ], p [ k ] );
				hi [ k ] = base::max ( hi [ k ], p [ k ] );

			}

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			from [ k ] = base::clamp ( static_cast < int32_t > ( ( lo [ k ] - grid.low [ k ] ) / grid.cell ), 0, grid.size [ k ] - 1 );
			to [ k ] = base::clamp ( static_cast < int32_t > ( ( hi [ k ] - grid.low [ k ] ) / grid.cell ), 0, grid.size [ k ] - 1 );

		}

	};

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		base::list < int32_t > fill;

		if ( pass == 1 ) {

			for ( int32_t c = 0; c < cells; c++ )
				grid.starts [ static_cast < size_t > ( c + 1 ) ] += grid.starts [ static_cast < size_t > ( c ) ];

			grid.items.fill ( static_cast < size_t > ( grid.starts [ static_cast < size_t > ( cells ) ] ), 0 );

			for ( int32_t c = 0; c < cells; c++ )
				fill.push ( grid.starts [ static_cast < size_t > ( c ) ] );

		}

		for ( int32_t t = 0; t < triangles; t++ ) {

			if ( indices [ t * 3 ] >= static_cast < uint32_t > ( count ) || indices [ t * 3 + 1 ] >= static_cast < uint32_t > ( count ) || indices [ t * 3 + 2 ] >= static_cast < uint32_t > ( count ) )
				continue;

			int32_t from [ 3 ];
			int32_t to [ 3 ];

			range ( t, from, to );

			for ( int32_t z = from [ 2 ]; z <= to [ 2 ]; z++ )
				for ( int32_t y = from [ 1 ]; y <= to [ 1 ]; y++ )
					for ( int32_t x = from [ 0 ]; x <= to [ 0 ]; x++ ) {

						int32_t c = ( z * grid.size [ 1 ] + y ) * grid.size [ 0 ] + x;

						if ( pass == 0 )
							grid.starts [ static_cast < size_t > ( c + 1 ) ]++;
						else
							grid.items [ static_cast < size_t > ( fill [ static_cast < size_t > ( c ) ]++ ) ] = t;

					}

		}

	}

}

bool assets::segment_blocked ( const heat_grid& grid, const float* positions, const uint32_t* indices, const int32_t* weld, int32_t skip, const float* from, const float* to ) {

	float way [ 3 ] = { to [ 0 ] - from [ 0 ], to [ 1 ] - from [ 1 ], to [ 2 ] - from [ 2 ] };
	int32_t cell [ 3 ];
	int32_t step [ 3 ];
	float next [ 3 ];
	float delta [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		float local = ( from [ k ] - grid.low [ k ] ) / grid.cell;

		cell [ k ] = base::clamp ( static_cast < int32_t > ( math::floor ( local ) ), 0, grid.size [ k ] - 1 );
		step [ k ] = way [ k ] > 0.0f ? 1 : way [ k ] < 0.0f ? -1 : 0;

		if ( step [ k ] == 0 ) {

			next [ k ] = 1e30f;
			delta [ k ] = 1e30f;

			continue;

		}

		float edge = grid.low [ k ] + static_cast < float > ( cell [ k ] + ( step [ k ] > 0 ? 1 : 0 ) ) * grid.cell;

		next [ k ] = ( edge - from [ k ] ) / way [ k ];
		delta [ k ] = grid.cell / math::abs ( way [ k ] );

	}

	float reach = 1.0f - heat_sight_margin;

	for ( int32_t guard = 0; guard < grid.size [ 0 ] + grid.size [ 1 ] + grid.size [ 2 ] + 3; guard++ ) {

		int32_t c = ( cell [ 2 ] * grid.size [ 1 ] + cell [ 1 ] ) * grid.size [ 0 ] + cell [ 0 ];

		for ( int32_t i = grid.starts [ static_cast < size_t > ( c ) ]; i < grid.starts [ static_cast < size_t > ( c + 1 ) ]; i++ ) {

			int32_t t = grid.items [ static_cast < size_t > ( i ) ];
			uint32_t a = indices [ t * 3 ];
			uint32_t b = indices [ t * 3 + 1 ];
			uint32_t d = indices [ t * 3 + 2 ];

			if ( weld [ a ] == skip || weld [ b ] == skip || weld [ d ] == skip )
				continue;

			float hit = math::ray_triangle ( from, way, positions + static_cast < size_t > ( a ) * 3, positions + static_cast < size_t > ( b ) * 3, positions + static_cast < size_t > ( d ) * 3 );

			if ( hit > 1e-4f && hit < reach )
				return true;

		}

		int32_t axis = next [ 0 ] < next [ 1 ] ? ( next [ 0 ] < next [ 2 ] ? 0 : 2 ) : ( next [ 1 ] < next [ 2 ] ? 1 : 2 );

		if ( next [ axis ] > reach )
			return false;

		cell [ axis ] += step [ axis ];

		if ( cell [ axis ] < 0 || cell [ axis ] >= grid.size [ axis ] )
			return false;

		next [ axis ] += delta [ axis ];

	}

	return false;

}

bool assets::heat_weights ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, const float* segments, int32_t bones, base::list < float >& out, bool visibility ) {

	out.clear ( );

	if ( !positions || !indices || count <= 0 || index_count < 3 || bones <= 0 )
		return false;

	base::list < int32_t > order;
	base::list < int32_t > weld;
	int32_t welds = 0;

	for ( int32_t v = 0; v < count; v++ )
		order.push ( v );

	auto at = [ & ] ( int32_t v ) { return positions + static_cast < size_t > ( v ) * 3; };

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ )
			if ( at ( a ) [ k ] != at ( b ) [ k ] )
				return at ( a ) [ k ] < at ( b ) [ k ];

		return a < b;

	} );

	weld.fill ( static_cast < size_t > ( count ), -1 );

	base::list < int32_t > first_of;

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		int32_t v = order [ static_cast < size_t > ( i ) ];
		bool same = i > 0;

		for ( int32_t k = 0; same && k < 3; k++ )
			same = at ( v ) [ k ] == at ( order [ static_cast < size_t > ( i - 1 ) ] ) [ k ];

		if ( !same ) {

			welds++;
			first_of.push ( v );

		}

		weld [ static_cast < size_t > ( v ) ] = welds - 1;

	}

	base::list < uint64_t > keys;
	base::list < float > edge_weight;
	base::list < float > mass;

	mass.fill ( static_cast < size_t > ( welds ), 0.0f );

	for ( int32_t t = 0; t + 2 < index_count; t += 3 ) {

		uint32_t corner [ 3 ] = { indices [ t ], indices [ t + 1 ], indices [ t + 2 ] };

		if ( corner [ 0 ] >= static_cast < uint32_t > ( count ) || corner [ 1 ] >= static_cast < uint32_t > ( count ) || corner [ 2 ] >= static_cast < uint32_t > ( count ) )
			continue;

		int32_t w [ 3 ] = { weld [ corner [ 0 ] ], weld [ corner [ 1 ] ], weld [ corner [ 2 ] ] };

		if ( w [ 0 ] == w [ 1 ] || w [ 1 ] == w [ 2 ] || w [ 0 ] == w [ 2 ] )
			continue;

		const float* p [ 3 ] = { at ( static_cast < int32_t > ( corner [ 0 ] ) ), at ( static_cast < int32_t > ( corner [ 1 ] ) ), at ( static_cast < int32_t > ( corner [ 2 ] ) ) };
		float u [ 3 ] = { p [ 1 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 1 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 1 ] [ 2 ] - p [ 0 ] [ 2 ] };
		float s [ 3 ] = { p [ 2 ] [ 0 ] - p [ 0 ] [ 0 ], p [ 2 ] [ 1 ] - p [ 0 ] [ 1 ], p [ 2 ] [ 2 ] - p [ 0 ] [ 2 ] };
		float n [ 3 ] = { u [ 1 ] * s [ 2 ] - u [ 2 ] * s [ 1 ], u [ 2 ] * s [ 0 ] - u [ 0 ] * s [ 2 ], u [ 0 ] * s [ 1 ] - u [ 1 ] * s [ 0 ] };
		float twice_area = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		if ( twice_area < 1e-12f )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			mass [ static_cast < size_t > ( w [ k ] ) ] += twice_area / 6.0f;

			const float* o = p [ k ];
			const float* a = p [ ( k + 1 ) % 3 ];
			const float* b = p [ ( k + 2 ) % 3 ];
			float e1 [ 3 ] = { a [ 0 ] - o [ 0 ], a [ 1 ] - o [ 1 ], a [ 2 ] - o [ 2 ] };
			float e2 [ 3 ] = { b [ 0 ] - o [ 0 ], b [ 1 ] - o [ 1 ], b [ 2 ] - o [ 2 ] };
			float cosine = e1 [ 0 ] * e2 [ 0 ] + e1 [ 1 ] * e2 [ 1 ] + e1 [ 2 ] * e2 [ 2 ];
			float cotangent = base::max ( cosine / twice_area, 1e-3f ) * 0.5f;
			uint64_t x = static_cast < uint64_t > ( w [ ( k + 1 ) % 3 ] );
			uint64_t y = static_cast < uint64_t > ( w [ ( k + 2 ) % 3 ] );

			keys.push ( x < y ? ( x << 32 ) | y : ( y << 32 ) | x );
			edge_weight.push ( cotangent );

		}

	}

	if ( keys.empty ( ) )
		return false;

	base::list < int32_t > record;

	for ( int32_t i = 0; i < keys.count ( ); i++ )
		record.push ( i );

	base::sort ( record.data ( ), record.count ( ), [ & ] ( int32_t a, int32_t b ) { return keys [ static_cast < size_t > ( a ) ] < keys [ static_cast < size_t > ( b ) ]; } );

	base::list < int32_t > edge_a;
	base::list < int32_t > edge_b;
	base::list < float > edge_w;

	for ( int32_t i = 0; i < record.count ( ); i++ ) {

		uint64_t key = keys [ static_cast < size_t > ( record [ static_cast < size_t > ( i ) ] ) ];
		float value = edge_weight [ static_cast < size_t > ( record [ static_cast < size_t > ( i ) ] ) ];

		if ( !edge_a.empty ( ) && i > 0 && keys [ static_cast < size_t > ( record [ static_cast < size_t > ( i - 1 ) ] ) ] == key ) {

			edge_w [ static_cast < size_t > ( edge_w.count ( ) - 1 ) ] += value;

			continue;

		}

		edge_a.push ( static_cast < int32_t > ( key >> 32 ) );
		edge_b.push ( static_cast < int32_t > ( key & 0xFFFFFFFFull ) );
		edge_w.push ( value );

	}

	base::list < int32_t > starts;
	base::list < int32_t > columns;
	base::list < float > values;
	base::list < int32_t > fill;
	base::list < float > diagonal;

	starts.fill ( static_cast < size_t > ( welds + 1 ), 0 );
	diagonal.fill ( static_cast < size_t > ( welds ), 0.0f );

	for ( int32_t e = 0; e < edge_a.count ( ); e++ ) {

		starts [ static_cast < size_t > ( edge_a [ static_cast < size_t > ( e ) ] + 1 ) ]++;
		starts [ static_cast < size_t > ( edge_b [ static_cast < size_t > ( e ) ] + 1 ) ]++;
		diagonal [ static_cast < size_t > ( edge_a [ static_cast < size_t > ( e ) ] ) ] += edge_w [ static_cast < size_t > ( e ) ];
		diagonal [ static_cast < size_t > ( edge_b [ static_cast < size_t > ( e ) ] ) ] += edge_w [ static_cast < size_t > ( e ) ];

	}

	for ( int32_t v = 0; v < welds; v++ )
		starts [ static_cast < size_t > ( v + 1 ) ] += starts [ static_cast < size_t > ( v ) ];

	columns.resize ( static_cast < size_t > ( starts [ static_cast < size_t > ( welds ) ] ) );
	values.resize ( static_cast < size_t > ( starts [ static_cast < size_t > ( welds ) ] ) );

	for ( int32_t v = 0; v < welds; v++ )
		fill.push ( starts [ static_cast < size_t > ( v ) ] );

	for ( int32_t e = 0; e < edge_a.count ( ); e++ ) {

		int32_t a = edge_a [ static_cast < size_t > ( e ) ];
		int32_t b = edge_b [ static_cast < size_t > ( e ) ];

		columns [ static_cast < size_t > ( fill [ static_cast < size_t > ( a ) ] ) ] = b;
		values [ static_cast < size_t > ( fill [ static_cast < size_t > ( a ) ]++ ) ] = -edge_w [ static_cast < size_t > ( e ) ];
		columns [ static_cast < size_t > ( fill [ static_cast < size_t > ( b ) ] ) ] = a;
		values [ static_cast < size_t > ( fill [ static_cast < size_t > ( b ) ]++ ) ] = -edge_w [ static_cast < size_t > ( e ) ];

	}

	base::list < float > heat;
	base::list < float > nearest;

	heat.fill ( static_cast < size_t > ( welds ), 0.0f );
	nearest.fill ( static_cast < size_t > ( welds ) * static_cast < size_t > ( bones ), 0.0f );

	heat_grid grid;

	if ( visibility )
		build_heat_grid ( positions, count, indices, index_count - index_count % 3, grid );

	auto sources = [ & ] ( int32_t begin, int32_t end ) {

		base::list < float > distance;
		base::list < int32_t > order_of;
		base::list < uint8_t > seen;

		distance.fill ( static_cast < size_t > ( bones ), 0.0f );
		order_of.fill ( static_cast < size_t > ( bones ), 0 );
		seen.fill ( static_cast < size_t > ( bones ), 0 );

		for ( int32_t v = begin; v < end; v++ ) {

			const float* p = at ( first_of [ static_cast < size_t > ( v ) ] );

			for ( int32_t b = 0; b < bones; b++ ) {

				distance [ static_cast < size_t > ( b ) ] = segment_distance ( p, segments + b * 6, segments + b * 6 + 3 );
				order_of [ static_cast < size_t > ( b ) ] = b;
				seen [ static_cast < size_t > ( b ) ] = 0;

			}

			base::sort ( order_of.data ( ), order_of.count ( ), [ & ] ( int32_t a, int32_t b ) { return distance [ static_cast < size_t > ( a ) ] < distance [ static_cast < size_t > ( b ) ]; } );

			float best = -1.0f;

			for ( int32_t o = 0; o < bones; o++ ) {

				int32_t b = order_of [ static_cast < size_t > ( o ) ];

				if ( best >= 0.0f && distance [ static_cast < size_t > ( b ) ] > best * 1.0001f + 1e-6f )
					break;

				bool open = true;

				if ( visibility ) {

					float closest [ 3 ];

					closest_on_segment ( p, segments + b * 6, segments + b * 6 + 3, closest );
					open = !segment_blocked ( grid, positions, indices, weld.data ( ), v, closest, p );

				}

				if ( !open )
					continue;

				if ( best < 0.0f )
					best = distance [ static_cast < size_t > ( b ) ];

				seen [ static_cast < size_t > ( b ) ] = 1;

			}

			if ( best < 0.0f )
				continue;

			int32_t ties = 0;

			for ( int32_t b = 0; b < bones; b++ )
				ties += seen [ static_cast < size_t > ( b ) ];

			for ( int32_t b = 0; b < bones; b++ )
				if ( seen [ static_cast < size_t > ( b ) ] )
					nearest [ static_cast < size_t > ( v ) * static_cast < size_t > ( bones ) + static_cast < size_t > ( b ) ] = 1.0f / static_cast < float > ( ties );

			heat [ static_cast < size_t > ( v ) ] = mass [ static_cast < size_t > ( v ) ] / base::max ( best * best, 1e-8f );

		}

	};

	platform::parallel_for ( welds, 256, sources );

	bool heated = false;

	for ( int32_t v = 0; v < welds && !heated; v++ )
		heated = heat [ static_cast < size_t > ( v ) ] > 0.0f;

	if ( !heated && visibility )
		return heat_weights ( positions, count, indices, index_count, segments, bones, out, false );

	base::list < float > solved;

	solved.fill ( static_cast < size_t > ( welds ) * static_cast < size_t > ( bones ), 0.0f );

	auto solve = [ & ] ( int32_t begin, int32_t end ) {

		base::list < float > x;
		base::list < float > r;
		base::list < float > z;
		base::list < float > d;
		base::list < float > q;
		base::list < float > rhs;

		x.resize ( static_cast < size_t > ( welds ) );
		r.resize ( static_cast < size_t > ( welds ) );
		z.resize ( static_cast < size_t > ( welds ) );
		d.resize ( static_cast < size_t > ( welds ) );
		q.resize ( static_cast < size_t > ( welds ) );
		rhs.resize ( static_cast < size_t > ( welds ) );

		auto apply = [ & ] ( const base::list < float >& in, base::list < float >& result ) {

			for ( int32_t v = 0; v < welds; v++ ) {

				double sum = ( diagonal [ static_cast < size_t > ( v ) ] + heat [ static_cast < size_t > ( v ) ] ) * in [ static_cast < size_t > ( v ) ];

				for ( int32_t k = starts [ static_cast < size_t > ( v ) ]; k < starts [ static_cast < size_t > ( v + 1 ) ]; k++ )
					sum += values [ static_cast < size_t > ( k ) ] * in [ static_cast < size_t > ( columns [ static_cast < size_t > ( k ) ] ) ];

				result [ static_cast < size_t > ( v ) ] = static_cast < float > ( sum );

			}

		};

		for ( int32_t b = begin; b < end; b++ ) {

			double target = 0.0;

			for ( int32_t v = 0; v < welds; v++ ) {

				float p = nearest [ static_cast < size_t > ( v ) * static_cast < size_t > ( bones ) + static_cast < size_t > ( b ) ];

				rhs [ static_cast < size_t > ( v ) ] = heat [ static_cast < size_t > ( v ) ] * p;
				x [ static_cast < size_t > ( v ) ] = p;
				target += static_cast < double > ( rhs [ static_cast < size_t > ( v ) ] ) * rhs [ static_cast < size_t > ( v ) ];

			}

			if ( target <= 0.0 )
				continue;

			apply ( x, q );

			double rz = 0.0;
			double rr = 0.0;

			for ( int32_t v = 0; v < welds; v++ ) {

				r [ static_cast < size_t > ( v ) ] = rhs [ static_cast < size_t > ( v ) ] - q [ static_cast < size_t > ( v ) ];
				z [ static_cast < size_t > ( v ) ] = r [ static_cast < size_t > ( v ) ] / ( diagonal [ static_cast < size_t > ( v ) ] + heat [ static_cast < size_t > ( v ) ] );
				d [ static_cast < size_t > ( v ) ] = z [ static_cast < size_t > ( v ) ];
				rz += static_cast < double > ( r [ static_cast < size_t > ( v ) ] ) * z [ static_cast < size_t > ( v ) ];

			}

			for ( int32_t step = 0; step < heat_iteration_limit; step++ ) {

				apply ( d, q );

				double dq = 0.0;

				for ( int32_t v = 0; v < welds; v++ )
					dq += static_cast < double > ( d [ static_cast < size_t > ( v ) ] ) * q [ static_cast < size_t > ( v ) ];

				if ( dq <= 0.0 )
					break;

				double alpha = rz / dq;

				rr = 0.0;

				for ( int32_t v = 0; v < welds; v++ ) {

					x [ static_cast < size_t > ( v ) ] += static_cast < float > ( alpha * d [ static_cast < size_t > ( v ) ] );
					r [ static_cast < size_t > ( v ) ] -= static_cast < float > ( alpha * q [ static_cast < size_t > ( v ) ] );
					rr += static_cast < double > ( r [ static_cast < size_t > ( v ) ] ) * r [ static_cast < size_t > ( v ) ];

				}

				if ( rr <= target * static_cast < double > ( heat_tolerance ) * static_cast < double > ( heat_tolerance ) )
					break;

				double next = 0.0;

				for ( int32_t v = 0; v < welds; v++ ) {

					z [ static_cast < size_t > ( v ) ] = r [ static_cast < size_t > ( v ) ] / ( diagonal [ static_cast < size_t > ( v ) ] + heat [ static_cast < size_t > ( v ) ] );
					next += static_cast < double > ( r [ static_cast < size_t > ( v ) ] ) * z [ static_cast < size_t > ( v ) ];

				}

				double beta = next / rz;

				rz = next;

				for ( int32_t v = 0; v < welds; v++ )
					d [ static_cast < size_t > ( v ) ] = z [ static_cast < size_t > ( v ) ] + static_cast < float > ( beta * d [ static_cast < size_t > ( v ) ] );

			}

			for ( int32_t v = 0; v < welds; v++ )
				solved [ static_cast < size_t > ( v ) * static_cast < size_t > ( bones ) + static_cast < size_t > ( b ) ] = base::max ( x [ static_cast < size_t > ( v ) ], 0.0f );

		}

	};

	platform::parallel_for ( bones, 1, solve );

	out.resize ( static_cast < size_t > ( count ) * static_cast < size_t > ( bones ) );

	for ( int32_t v = 0; v < count; v++ ) {

		const float* row = solved.data ( ) + static_cast < size_t > ( weld [ static_cast < size_t > ( v ) ] ) * static_cast < size_t > ( bones );
		float sum = 0.0f;

		for ( int32_t b = 0; b < bones; b++ )
			sum += row [ b ];

		for ( int32_t b = 0; b < bones; b++ )
			out [ static_cast < size_t > ( v ) * static_cast < size_t > ( bones ) + static_cast < size_t > ( b ) ] = sum > 1e-12f ? row [ b ] / sum : 1.0f / static_cast < float > ( bones );

	}

	return true;

}