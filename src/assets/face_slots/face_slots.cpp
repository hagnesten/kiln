#include "assets/face_slots/face_slots.h"
#include "base/math/math.h"

void assets::face_centers ( const mod_mesh& mesh, base::list < float >& out ) {

	out.clear ( );

	int32_t count = mesh.positions.count ( ) / 3;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		float center [ 3 ] = { };

		for ( int32_t k = 0; k < 3; k++ ) {

			uint32_t v = mesh.triangles [ static_cast < size_t > ( t + k ) ];

			for ( int32_t c = 0; c < 3 && v < static_cast < uint32_t > ( count ); c++ )
				center [ c ] += mesh.positions [ static_cast < size_t > ( v ) * 3 + static_cast < size_t > ( c ) ] / 3.0f;

		}

		for ( float value : center )
			out.push ( value );

	}

}

bool assets::face_slots_used ( const mod_mesh& mesh ) {

	if ( mesh.face_slots.count ( ) != mesh.triangles.count ( ) / 3 )
		return false;

	for ( int32_t slot : mesh.face_slots )
		if ( slot != 0 )
			return true;

	return false;

}

void assets::transfer_face_slots ( const base::list < float >& centers, const base::list < int32_t >& slots, mod_mesh& mesh ) {

	int32_t faces = mesh.triangles.count ( ) / 3;
	int32_t known = base::min ( centers.count ( ) / 3, slots.count ( ) );

	mesh.face_slots.clear ( );

	if ( known <= 0 ) {

		mesh.face_slots.fill ( static_cast < size_t > ( faces ), 0 );

		return;

	}

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	for ( int32_t f = 0; f < known; f++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], centers [ static_cast < size_t > ( f * 3 + k ) ] );
			high [ k ] = base::max ( high [ k ], centers [ static_cast < size_t > ( f * 3 + k ) ] );

		}

	int32_t side = base::clamp ( static_cast < int32_t > ( math::ceil ( math::pow ( static_cast < float > ( known ), 1.0f / 3.0f ) ) ), 1, face_grid_limit );
	float extent = base::max ( base::max ( high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ] ), high [ 2 ] - low [ 2 ] );
	float cell = base::max ( extent / static_cast < float > ( side ), 1e-6f );
	int32_t size [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		size [ k ] = base::clamp ( static_cast < int32_t > ( ( high [ k ] - low [ k ] ) / cell ) + 1, 1, face_grid_limit );

	auto cell_of = [ & ] ( const float* p, int32_t* out ) {

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = base::clamp ( static_cast < int32_t > ( ( p [ k ] - low [ k ] ) / cell ), 0, size [ k ] - 1 );

	};

	base::list < int32_t > heads;
	base::list < int32_t > next;

	heads.fill ( static_cast < size_t > ( size [ 0 ] * size [ 1 ] * size [ 2 ] ), -1 );
	next.fill ( static_cast < size_t > ( known ), -1 );

	for ( int32_t f = 0; f < known; f++ ) {

		int32_t at [ 3 ];

		cell_of ( centers.data ( ) + f * 3, at );

		int32_t index = ( at [ 2 ] * size [ 1 ] + at [ 1 ] ) * size [ 0 ] + at [ 0 ];

		next [ static_cast < size_t > ( f ) ] = heads [ static_cast < size_t > ( index ) ];
		heads [ static_cast < size_t > ( index ) ] = f;

	}

	base::list < float > fresh;

	face_centers ( mesh, fresh );

	int32_t widest = base::max ( base::max ( size [ 0 ], size [ 1 ] ), size [ 2 ] );

	for ( int32_t f = 0; f < faces; f++ ) {

		const float* p = fresh.data ( ) + f * 3;
		int32_t at [ 3 ];
		int32_t best = 0;
		float best_distance = 1e30f;

		cell_of ( p, at );

		for ( int32_t ring = 0; ring <= widest; ring++ ) {

			if ( best_distance < 1e29f && static_cast < float > ( ring - 1 ) * cell > math::sqrt ( best_distance ) )
				break;

			for ( int32_t z = at [ 2 ] - ring; z <= at [ 2 ] + ring; z++ )
				for ( int32_t y = at [ 1 ] - ring; y <= at [ 1 ] + ring; y++ )
					for ( int32_t x = at [ 0 ] - ring; x <= at [ 0 ] + ring; x++ ) {

						if ( x < 0 || y < 0 || z < 0 || x >= size [ 0 ] || y >= size [ 1 ] || z >= size [ 2 ] )
							continue;

						int32_t dx = x > at [ 0 ] ? x - at [ 0 ] : at [ 0 ] - x;
						int32_t dy = y > at [ 1 ] ? y - at [ 1 ] : at [ 1 ] - y;
						int32_t dz = z > at [ 2 ] ? z - at [ 2 ] : at [ 2 ] - z;

						if ( base::max ( base::max ( dx, dy ), dz ) != ring )
							continue;

						for ( int32_t o = heads [ static_cast < size_t > ( ( z * size [ 1 ] + y ) * size [ 0 ] + x ) ]; o >= 0; o = next [ static_cast < size_t > ( o ) ] ) {

							const float* q = centers.data ( ) + o * 3;
							float d = ( p [ 0 ] - q [ 0 ] ) * ( p [ 0 ] - q [ 0 ] ) + ( p [ 1 ] - q [ 1 ] ) * ( p [ 1 ] - q [ 1 ] ) + ( p [ 2 ] - q [ 2 ] ) * ( p [ 2 ] - q [ 2 ] );

							if ( d < best_distance ) {

								best_distance = d;
								best = o;

							}

						}

					}

		}

		mesh.face_slots.push ( slots [ static_cast < size_t > ( best ) ] );

	}

}