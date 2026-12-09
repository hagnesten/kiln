#include "assets/modifiers/deform/deform.h"
#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"

bool assets::curve_mesh ( mod_mesh& mesh, const base::list < float >& points, int32_t axis ) {

	int32_t stops = points.count ( ) / 3;

	if ( stops < 2 || mesh.positions.empty ( ) )
		return false;

	int32_t a = base::clamp ( axis, 0, 2 );
	int32_t u = ( a + 1 ) % 3;
	int32_t w = ( a + 2 ) % 3;
	base::list < float > lengths;
	float total = 0.0f;
	float low [ 3 ];
	float high [ 3 ];

	lengths.push ( 0.0f );

	for ( int32_t s = 1; s < stops; s++ ) {

		const float* p = points.data ( ) + ( s - 1 ) * 3;
		const float* q = points.data ( ) + s * 3;

		total += math::sqrt ( ( q [ 0 ] - p [ 0 ] ) * ( q [ 0 ] - p [ 0 ] ) + ( q [ 1 ] - p [ 1 ] ) * ( q [ 1 ] - p [ 1 ] ) + ( q [ 2 ] - p [ 2 ] ) * ( q [ 2 ] - p [ 2 ] ) );
		lengths.push ( total );

	}

	if ( total < 1e-6f )
		return false;

	mesh_bounds ( mesh, low, high );

	float span = base::max ( high [ a ] - low [ a ], 1e-6f );

	for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 ) {

		float* p = mesh.positions.data ( ) + v;
		float along = ( p [ a ] - low [ a ] ) / span * total;
		int32_t segment = 0;

		while ( segment < stops - 2 && lengths [ static_cast < size_t > ( segment + 1 ) ] < along )
			segment++;

		const float* s0 = points.data ( ) + segment * 3;
		const float* s1 = points.data ( ) + ( segment + 1 ) * 3;
		float piece = base::max ( lengths [ static_cast < size_t > ( segment + 1 ) ] - lengths [ static_cast < size_t > ( segment ) ], 1e-6f );
		float t = base::clamp ( ( along - lengths [ static_cast < size_t > ( segment ) ] ) / piece, 0.0f, 1.0f );
		math::vec3 tangent = math::normalize ( math::vec3 ( s1 [ 0 ] - s0 [ 0 ], s1 [ 1 ] - s0 [ 1 ], s1 [ 2 ] - s0 [ 2 ] ) );
		math::vec3 helper = math::abs ( tangent.z ) < 0.95f ? math::vec3 ( 0.0f, 0.0f, 1.0f ) : math::vec3 ( 0.0f, 1.0f, 0.0f );
		math::vec3 side = math::normalize ( math::cross ( helper, tangent ) );
		math::vec3 up = math::cross ( tangent, side );
		float offset_u = p [ u ];
		float offset_w = p [ w ];
		float base_point [ 3 ] = { s0 [ 0 ] + ( s1 [ 0 ] - s0 [ 0 ] ) * t, s0 [ 1 ] + ( s1 [ 1 ] - s0 [ 1 ] ) * t, s0 [ 2 ] + ( s1 [ 2 ] - s0 [ 2 ] ) * t };

		p [ 0 ] = base_point [ 0 ] + side.x * offset_u + up.x * offset_w;
		p [ 1 ] = base_point [ 1 ] + side.y * offset_u + up.y * offset_w;
		p [ 2 ] = base_point [ 2 ] + side.z * offset_u + up.z * offset_w;

	}

	return true;

}

bool assets::lattice_mesh ( mod_mesh& mesh, const base::list < float >& corners ) {

	if ( corners.count ( ) < lattice_corners * 3 || mesh.positions.empty ( ) )
		return false;

	float low [ 3 ];
	float high [ 3 ];

	mesh_bounds ( mesh, low, high );

	for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 ) {

		float* p = mesh.positions.data ( ) + v;
		float t [ 3 ];
		float made [ 3 ] = { };

		for ( int32_t k = 0; k < 3; k++ )
			t [ k ] = high [ k ] - low [ k ] > 1e-6f ? ( p [ k ] - low [ k ] ) / ( high [ k ] - low [ k ] ) : 0.5f;

		for ( int32_t c = 0; c < lattice_corners; c++ ) {

			float weight = ( c & 1 ? t [ 0 ] : 1.0f - t [ 0 ] ) * ( c & 2 ? t [ 1 ] : 1.0f - t [ 1 ] ) * ( c & 4 ? t [ 2 ] : 1.0f - t [ 2 ] );

			for ( int32_t k = 0; k < 3; k++ )
				made [ k ] += corners [ static_cast < size_t > ( c * 3 + k ) ] * weight;

		}

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] = made [ k ];

	}

	return true;

}

void assets::matrix_mesh ( mod_mesh& mesh, const float* matrix ) {

	for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 ) {

		float* p = mesh.positions.data ( ) + v;
		float made [ 3 ];

		for ( int32_t r = 0; r < 3; r++ )
			made [ r ] = matrix [ r * 4 ] * p [ 0 ] + matrix [ r * 4 + 1 ] * p [ 1 ] + matrix [ r * 4 + 2 ] * p [ 2 ] + matrix [ r * 4 + 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] = made [ k ];

	}

}