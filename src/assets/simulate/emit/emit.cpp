#include "assets/simulate/emit/emit.h"
#include "assets/simulate/mesh_collide/mesh_collide.h"
#include "base/math/math.h"

void assets::surface_prepare ( const mod_mesh& mesh, surface_sampler& out ) {

	out.sums.clear ( );
	out.total = 0.0f;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		const float* a = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t ) ] * 3;
		const float* b = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t + 1 ) ] * 3;
		const float* c = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t + 2 ) ] * 3;
		float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float v [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float n [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };

		out.total += math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] ) * 0.5f;
		out.sums.push ( out.total );

	}

}

bool assets::surface_point ( const mod_mesh& mesh, const surface_sampler& sampler, base::random& random, float* point, float* normal ) {

	if ( sampler.sums.empty ( ) || sampler.total <= 0.0f )
		return false;

	float pick = random.unit ( ) * sampler.total;
	int32_t low = 0;
	int32_t high = sampler.sums.count ( ) - 1;

	while ( low < high ) {

		int32_t middle = ( low + high ) / 2;

		if ( sampler.sums [ static_cast < size_t > ( middle ) ] < pick )
			low = middle + 1;
		else
			high = middle;

	}

	const float* a = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( low * 3 ) ] * 3;
	const float* b = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( low * 3 + 1 ) ] * 3;
	const float* c = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( low * 3 + 2 ) ] * 3;
	float s = random.unit ( );
	float t = random.unit ( );

	if ( s + t > 1.0f ) {

		s = 1.0f - s;
		t = 1.0f - t;

	}

	float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
	float v [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
	float n [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
	float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ ) {

		point [ k ] = a [ k ] + u [ k ] * s + v [ k ] * t;
		normal [ k ] = length > 1e-12f ? n [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

	}

	return true;

}

void assets::sim_collide ( const sim_world& world, float* point, const float* previous, float thickness, float friction ) {

	if ( point [ 2 ] < world.ground + thickness ) {

		point [ 2 ] = world.ground + thickness;
		point [ 0 ] += ( previous [ 0 ] - point [ 0 ] ) * friction;
		point [ 1 ] += ( previous [ 1 ] - point [ 1 ] ) * friction;

	}

	for ( const sim_collider& collider : world.colliders ) {

		float d [ 3 ] = { point [ 0 ] - collider.center [ 0 ], point [ 1 ] - collider.center [ 1 ], point [ 2 ] - collider.center [ 2 ] };

		if ( collider.mesh && !collider.box ) {

			mesh_collider_push ( collider, point, previous, thickness, friction );

			continue;

		}

		if ( collider.box ) {

			int32_t axis = -1;
			float least = 1e30f;

			for ( int32_t k = 0; k < 3; k++ ) {

				float inside = collider.half [ k ] + thickness - math::abs ( d [ k ] );

				if ( inside <= 0.0f ) {

					axis = -1;
					least = -1.0f;

					break;

				}

				if ( inside < least ) {

					least = inside;
					axis = k;

				}

			}

			if ( axis < 0 )
				continue;

			point [ axis ] = collider.center [ axis ] + ( d [ axis ] < 0.0f ? -1.0f : 1.0f ) * ( collider.half [ axis ] + thickness );

			for ( int32_t k = 0; k < 3; k++ )
				if ( k != axis )
					point [ k ] += ( previous [ k ] - point [ k ] ) * friction;

			continue;

		}

		float distance = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
		float reach = collider.radius + thickness;

		if ( distance >= reach || distance < 1e-6f )
			continue;

		float n [ 3 ] = { d [ 0 ] / distance, d [ 1 ] / distance, d [ 2 ] / distance };

		for ( int32_t k = 0; k < 3; k++ )
			point [ k ] = collider.center [ k ] + n [ k ] * reach;

		float slide [ 3 ] = { previous [ 0 ] - point [ 0 ], previous [ 1 ] - point [ 1 ], previous [ 2 ] - point [ 2 ] };
		float along = slide [ 0 ] * n [ 0 ] + slide [ 1 ] * n [ 1 ] + slide [ 2 ] * n [ 2 ];

		for ( int32_t k = 0; k < 3; k++ )
			point [ k ] += ( slide [ k ] - n [ k ] * along ) * friction;

	}

}