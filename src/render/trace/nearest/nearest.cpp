#include "render/trace/nearest/nearest.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

float render::point_triangle ( const float* p, const float* a, const float* e1, const float* e2, float* closest, float& u, float& v ) {

	double ab [ 3 ] = { e1 [ 0 ], e1 [ 1 ], e1 [ 2 ] };
	double ac [ 3 ] = { e2 [ 0 ], e2 [ 1 ], e2 [ 2 ] };
	double ap [ 3 ] = { static_cast < double > ( p [ 0 ] ) - a [ 0 ], static_cast < double > ( p [ 1 ] ) - a [ 1 ], static_cast < double > ( p [ 2 ] ) - a [ 2 ] };
	double d1 = ab [ 0 ] * ap [ 0 ] + ab [ 1 ] * ap [ 1 ] + ab [ 2 ] * ap [ 2 ];
	double d2 = ac [ 0 ] * ap [ 0 ] + ac [ 1 ] * ap [ 1 ] + ac [ 2 ] * ap [ 2 ];
	double s = 0.0;
	double t = 0.0;
	double cross [ 3 ] = { ab [ 1 ] * ac [ 2 ] - ab [ 2 ] * ac [ 1 ], ab [ 2 ] * ac [ 0 ] - ab [ 0 ] * ac [ 2 ], ab [ 0 ] * ac [ 1 ] - ab [ 1 ] * ac [ 0 ] };
	double area = cross [ 0 ] * cross [ 0 ] + cross [ 1 ] * cross [ 1 ] + cross [ 2 ] * cross [ 2 ];
	double ab2 = ab [ 0 ] * ab [ 0 ] + ab [ 1 ] * ab [ 1 ] + ab [ 2 ] * ab [ 2 ];
	double ac2 = ac [ 0 ] * ac [ 0 ] + ac [ 1 ] * ac [ 1 ] + ac [ 2 ] * ac [ 2 ];

	if ( area <= 1e-12 * ab2 * ac2 ) {

		double best = 1e300;
		double edges [ 3 ] [ 2 ] [ 2 ] = { { { 0.0, 0.0 }, { 1.0, 0.0 } }, { { 0.0, 0.0 }, { 0.0, 1.0 } }, { { 1.0, 0.0 }, { 0.0, 1.0 } } };

		for ( auto& edge : edges ) {

			double from [ 3 ];
			double span [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				from [ k ] = a [ k ] + ab [ k ] * edge [ 0 ] [ 0 ] + ac [ k ] * edge [ 0 ] [ 1 ];
				span [ k ] = ab [ k ] * ( edge [ 1 ] [ 0 ] - edge [ 0 ] [ 0 ] ) + ac [ k ] * ( edge [ 1 ] [ 1 ] - edge [ 0 ] [ 1 ] );

			}

			double length = span [ 0 ] * span [ 0 ] + span [ 1 ] * span [ 1 ] + span [ 2 ] * span [ 2 ];
			double along = length > 0.0 ? ( ( p [ 0 ] - from [ 0 ] ) * span [ 0 ] + ( p [ 1 ] - from [ 1 ] ) * span [ 1 ] + ( p [ 2 ] - from [ 2 ] ) * span [ 2 ] ) / length : 0.0;

			along = along < 0.0 ? 0.0 : ( along > 1.0 ? 1.0 : along );

			double gap = 0.0;

			for ( int32_t k = 0; k < 3; k++ ) {

				double d = from [ k ] + span [ k ] * along - p [ k ];

				gap += d * d;

			}

			if ( gap < best ) {

				best = gap;
				s = edge [ 0 ] [ 0 ] + ( edge [ 1 ] [ 0 ] - edge [ 0 ] [ 0 ] ) * along;
				t = edge [ 0 ] [ 1 ] + ( edge [ 1 ] [ 1 ] - edge [ 0 ] [ 1 ] ) * along;

			}

		}

	} else if ( d1 <= 0.0 && d2 <= 0.0 ) {

		s = 0.0;
		t = 0.0;

	} else {

		double bp [ 3 ] = { ap [ 0 ] - ab [ 0 ], ap [ 1 ] - ab [ 1 ], ap [ 2 ] - ab [ 2 ] };
		double d3 = ab [ 0 ] * bp [ 0 ] + ab [ 1 ] * bp [ 1 ] + ab [ 2 ] * bp [ 2 ];
		double d4 = ac [ 0 ] * bp [ 0 ] + ac [ 1 ] * bp [ 1 ] + ac [ 2 ] * bp [ 2 ];
		double cp [ 3 ] = { ap [ 0 ] - ac [ 0 ], ap [ 1 ] - ac [ 1 ], ap [ 2 ] - ac [ 2 ] };
		double d5 = ab [ 0 ] * cp [ 0 ] + ab [ 1 ] * cp [ 1 ] + ab [ 2 ] * cp [ 2 ];
		double d6 = ac [ 0 ] * cp [ 0 ] + ac [ 1 ] * cp [ 1 ] + ac [ 2 ] * cp [ 2 ];
		double vc = d1 * d4 - d3 * d2;
		double vb = d5 * d2 - d1 * d6;
		double va = d3 * d6 - d5 * d4;

		if ( d3 >= 0.0 && d4 <= d3 ) {

			s = 1.0;
			t = 0.0;

		} else if ( vc <= 0.0 && d1 >= 0.0 && d3 <= 0.0 ) {

			s = d1 / ( d1 - d3 );
			t = 0.0;

		} else if ( d6 >= 0.0 && d5 <= d6 ) {

			s = 0.0;
			t = 1.0;

		} else if ( vb <= 0.0 && d2 >= 0.0 && d6 <= 0.0 ) {

			s = 0.0;
			t = d2 / ( d2 - d6 );

		} else if ( va <= 0.0 && ( d4 - d3 ) >= 0.0 && ( d5 - d6 ) >= 0.0 ) {

			double w = ( d4 - d3 ) / ( ( d4 - d3 ) + ( d5 - d6 ) );

			s = 1.0 - w;
			t = w;

		} else {

			double total = va + vb + vc;
			double inverse = total != 0.0 ? 1.0 / total : 0.0;

			s = vb * inverse;
			t = vc * inverse;

		}

	}

	double distance = 0.0;

	for ( int32_t k = 0; k < 3; k++ ) {

		double q = a [ k ] + ab [ k ] * s + ac [ k ] * t;
		double d = q - p [ k ];

		closest [ k ] = static_cast < float > ( q );
		distance += d * d;

	}

	u = static_cast < float > ( s );
	v = static_cast < float > ( t );

	return static_cast < float > ( distance );

}

bool render::trace_nearest ( const trace_scene& scene, const float* point, float limit, trace_closest_point& out ) {

	out = trace_closest_point ( );

	if ( scene.nodes.empty ( ) )
		return false;

	float best = limit > 0.0f ? limit * limit : trace_far;
	int32_t stack [ nearest_stack_limit ];
	int32_t depth = 0;

	auto box_distance = [ & ] ( const trace_node& node ) {

		float sum = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float d = base::max ( base::max ( node.low [ k ] - point [ k ], 0.0f ), point [ k ] - node.high [ k ] );

			sum += d * d;

		}

		return sum;

	};

	stack [ depth++ ] = 0;

	while ( depth > 0 ) {

		const trace_node& node = scene.nodes [ static_cast < size_t > ( stack [ --depth ] ) ];

		if ( box_distance ( node ) > best )
			continue;

		if ( node.count ) {

			for ( int32_t i = node.start; i < node.start + node.count; i++ ) {

				const float* packed = scene.packed.data ( ) + static_cast < size_t > ( i ) * 9;
				float closest [ 3 ];
				float u = 0.0f;
				float v = 0.0f;
				float d = point_triangle ( point, packed, packed + 3, packed + 6, closest, u, v );

				if ( d < best ) {

					best = d;
					out.triangle = scene.order [ static_cast < size_t > ( i ) ];
					out.u = u;
					out.v = v;

					for ( int32_t k = 0; k < 3; k++ )
						out.point [ k ] = closest [ k ];

				}

			}

			continue;

		}

		if ( depth + 2 > nearest_stack_limit )
			continue;

		const trace_node& left = scene.nodes [ static_cast < size_t > ( node.start ) ];
		const trace_node& right = scene.nodes [ static_cast < size_t > ( node.start + 1 ) ];
		float near_left = box_distance ( left );
		float near_right = box_distance ( right );

		if ( near_left < near_right ) {

			stack [ depth++ ] = node.start + 1;
			stack [ depth++ ] = node.start;

		} else {

			stack [ depth++ ] = node.start;
			stack [ depth++ ] = node.start + 1;

		}

	}

	if ( out.triangle < 0 )
		return false;

	out.distance = math::sqrt ( best );

	return true;

}