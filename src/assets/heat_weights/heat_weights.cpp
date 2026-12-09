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

bool assets::heat_weights ( const float* positions, int32_t count, const uint32_t* indices, int32_t index_count, const float* segments, int32_t bones, base::list < float >& out ) {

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

	for ( int32_t v = 0; v < welds; v++ ) {

		const float* p = at ( first_of [ static_cast < size_t > ( v ) ] );
		float best = 1e30f;

		for ( int32_t b = 0; b < bones; b++ )
			best = base::min ( best, segment_distance ( p, segments + b * 6, segments + b * 6 + 3 ) );

		int32_t ties = 0;

		for ( int32_t b = 0; b < bones; b++ )
			if ( segment_distance ( p, segments + b * 6, segments + b * 6 + 3 ) <= best * 1.0001f + 1e-6f )
				ties++;

		for ( int32_t b = 0; b < bones; b++ )
			if ( segment_distance ( p, segments + b * 6, segments + b * 6 + 3 ) <= best * 1.0001f + 1e-6f )
				nearest [ static_cast < size_t > ( v ) * static_cast < size_t > ( bones ) + static_cast < size_t > ( b ) ] = 1.0f / static_cast < float > ( ties );

		heat [ static_cast < size_t > ( v ) ] = mass [ static_cast < size_t > ( v ) ] / base::max ( best * best, 1e-8f );

	}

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