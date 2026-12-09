#include "assets/simulate/rigid/rigid.h"
#include "assets/simulate/forces/forces.h"
#include "base/math/math.h"

void assets::rigid_corner_contacts ( sim_body& body, const sim_world& world ) {

	float rotation [ 9 ];
	float extent [ 3 ] = { body.half [ 0 ] * 2.0f, body.half [ 1 ] * 2.0f, body.half [ 2 ] * 2.0f };
	float inertia [ 3 ] = {
		body.mass / 12.0f * ( extent [ 1 ] * extent [ 1 ] + extent [ 2 ] * extent [ 2 ] ),
		body.mass / 12.0f * ( extent [ 0 ] * extent [ 0 ] + extent [ 2 ] * extent [ 2 ] ),
		body.mass / 12.0f * ( extent [ 0 ] * extent [ 0 ] + extent [ 1 ] * extent [ 1 ] ) };

	quat_matrix ( body.rotation, rotation );

	auto inverse_inertia = [ & ] ( const float* v, float* out ) {

		float local [ 3 ];

		for ( int32_t r = 0; r < 3; r++ )
			local [ r ] = rotation [ r ] * v [ 0 ] + rotation [ 3 + r ] * v [ 1 ] + rotation [ 6 + r ] * v [ 2 ];

		for ( int32_t r = 0; r < 3; r++ )
			local [ r ] /= base::max ( inertia [ r ], 1e-6f );

		for ( int32_t r = 0; r < 3; r++ )
			out [ r ] = rotation [ r * 3 ] * local [ 0 ] + rotation [ r * 3 + 1 ] * local [ 1 ] + rotation [ r * 3 + 2 ] * local [ 2 ];

	};
	auto cross = [ ] ( const float* a, const float* b, float* out ) {

		float made [ 3 ] = { a [ 1 ] * b [ 2 ] - a [ 2 ] * b [ 1 ], a [ 2 ] * b [ 0 ] - a [ 0 ] * b [ 2 ], a [ 0 ] * b [ 1 ] - a [ 1 ] * b [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = made [ k ];

	};
	auto apply = [ & ] ( const float* r, const float* impulse ) {

		float torque [ 3 ];
		float change [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			body.velocity [ k ] += impulse [ k ] / body.mass;

		cross ( r, impulse, torque );
		inverse_inertia ( torque, change );

		for ( int32_t k = 0; k < 3; k++ )
			body.spin [ k ] += change [ k ];

	};
	auto effective = [ & ] ( const float* r, const float* n ) {

		float rn [ 3 ];
		float turned [ 3 ];
		float back [ 3 ];

		cross ( r, n, rn );
		inverse_inertia ( rn, turned );
		cross ( turned, r, back );

		return 1.0f / body.mass + back [ 0 ] * n [ 0 ] + back [ 1 ] * n [ 1 ] + back [ 2 ] * n [ 2 ];

	};

	float deepest = 0.0f;

	for ( int32_t c = 0; c < 8; c++ ) {

		float local [ 3 ] = { c & 1 ? body.half [ 0 ] : -body.half [ 0 ], c & 2 ? body.half [ 1 ] : -body.half [ 1 ], c & 4 ? body.half [ 2 ] : -body.half [ 2 ] };
		float r [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			r [ k ] = rotation [ k * 3 ] * local [ 0 ] + rotation [ k * 3 + 1 ] * local [ 1 ] + rotation [ k * 3 + 2 ] * local [ 2 ];

		float height = body.center [ 2 ] + r [ 2 ];

		if ( height >= world.ground )
			continue;

		deepest = base::max ( deepest, world.ground - height );

		float spin_r [ 3 ];

		cross ( body.spin, r, spin_r );

		float contact [ 3 ] = { body.velocity [ 0 ] + spin_r [ 0 ], body.velocity [ 1 ] + spin_r [ 1 ], body.velocity [ 2 ] + spin_r [ 2 ] };
		float up [ 3 ] = { 0.0f, 0.0f, 1.0f };

		if ( contact [ 2 ] >= 0.0f )
			continue;

		float j = -( 1.0f + body.bounce ) * contact [ 2 ] / effective ( r, up );
		float push [ 3 ] = { 0.0f, 0.0f, j };

		apply ( r, push );

		float slide [ 3 ] = { contact [ 0 ], contact [ 1 ], 0.0f };
		float speed = math::sqrt ( slide [ 0 ] * slide [ 0 ] + slide [ 1 ] * slide [ 1 ] );

		if ( speed < 1e-5f )
			continue;

		float along [ 3 ] = { -slide [ 0 ] / speed, -slide [ 1 ] / speed, 0.0f };
		float stop = speed / effective ( r, along );
		float rub = base::min ( body.friction * j, stop );
		float drag [ 3 ] = { along [ 0 ] * rub, along [ 1 ] * rub, 0.0f };

		apply ( r, drag );

	}

	body.center [ 2 ] += deepest;

}

bool assets::rigid_bake ( base::list < sim_body > bodies, const sim_world& world, int32_t frames, sim_cache& out ) {

	out = sim_cache ( );

	if ( bodies.empty ( ) || frames <= 0 )
		return false;

	frames = base::min ( frames, sim_frame_limit );
	out.frames = frames;
	out.stride = bodies.count ( ) * 7;
	out.grid [ 0 ] = bodies.count ( );
	out.data.resize ( static_cast < size_t > ( frames ) * static_cast < size_t > ( out.stride ) );

	float dt = 1.0f / world.fps / static_cast < float > ( sim_substeps );

	for ( int32_t f = 0; f < frames; f++ ) {

		for ( int32_t s = 0; f > 0 && s < sim_substeps; s++ )
			rigid_step ( bodies, world, dt, ( static_cast < float > ( f - 1 ) + static_cast < float > ( s ) / static_cast < float > ( sim_substeps ) ) / world.fps );

		float* write = out.data.data ( ) + static_cast < size_t > ( f ) * static_cast < size_t > ( out.stride );

		for ( int32_t b = 0; b < bodies.count ( ); b++ ) {

			const sim_body& body = bodies [ static_cast < size_t > ( b ) ];

			for ( int32_t k = 0; k < 3; k++ )
				write [ b * 7 + k ] = body.center [ k ];

			for ( int32_t k = 0; k < 4; k++ )
				write [ b * 7 + 3 + k ] = body.rotation [ k ];

		}

	}

	return true;

}

void assets::rigid_step (base::list < sim_body >& bodies, const sim_world& world, float dt, float time ) {

	for ( sim_body& body : bodies ) {

		if ( !body.moving )
			continue;

		float force [ 3 ];

		field_force ( world, body.center, time, force );

		for ( int32_t k = 0; k < 3; k++ ) {

			body.velocity [ k ] += force [ k ] * dt;
			body.velocity [ k ] *= 1.0f - rigid_damping;
			body.spin [ k ] *= 1.0f - rigid_damping * 2.0f;
			body.center [ k ] += body.velocity [ k ] * dt;

		}

		float spin_quat [ 4 ] = { body.spin [ 0 ], body.spin [ 1 ], body.spin [ 2 ], 0.0f };
		float change [ 4 ];

		quat_multiply ( spin_quat, body.rotation, change );

		for ( int32_t k = 0; k < 4; k++ )
			body.rotation [ k ] += change [ k ] * 0.5f * dt;

		quat_normalize ( body.rotation );
		rigid_corner_contacts ( body, world );

	}

	for ( int32_t a = 0; a < bodies.count ( ); a++ )
		for ( int32_t b = a + 1; b < bodies.count ( ); b++ ) {

			sim_body& one = bodies [ static_cast < size_t > ( a ) ];
			sim_body& two = bodies [ static_cast < size_t > ( b ) ];

			if ( !one.moving && !two.moving )
				continue;

			float d [ 3 ] = { two.center [ 0 ] - one.center [ 0 ], two.center [ 1 ] - one.center [ 1 ], two.center [ 2 ] - one.center [ 2 ] };
			float distance = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
			float reach = one.radius + two.radius;

			if ( distance >= reach || distance < 1e-5f )
				continue;

			float n [ 3 ] = { d [ 0 ] / distance, d [ 1 ] / distance, d [ 2 ] / distance };
			float inv_one = one.moving ? 1.0f / one.mass : 0.0f;
			float inv_two = two.moving ? 1.0f / two.mass : 0.0f;
			float share = inv_one + inv_two;
			float overlap = reach - distance;

			for ( int32_t k = 0; k < 3; k++ ) {

				one.center [ k ] -= n [ k ] * overlap * inv_one / share;
				two.center [ k ] += n [ k ] * overlap * inv_two / share;

			}

			float closing = ( two.velocity [ 0 ] - one.velocity [ 0 ] ) * n [ 0 ] + ( two.velocity [ 1 ] - one.velocity [ 1 ] ) * n [ 1 ] + ( two.velocity [ 2 ] - one.velocity [ 2 ] ) * n [ 2 ];

			if ( closing >= 0.0f )
				continue;

			float j = -( 1.0f + base::min ( one.bounce, two.bounce ) ) * closing / share;

			for ( int32_t k = 0; k < 3; k++ ) {

				one.velocity [ k ] -= n [ k ] * j * inv_one;
				two.velocity [ k ] += n [ k ] * j * inv_two;

			}

		}

	for ( sim_body& body : bodies ) {

		if ( !body.moving )
			continue;

		for ( const sim_collider& collider : world.colliders ) {

			float d [ 3 ] = { body.center [ 0 ] - collider.center [ 0 ], body.center [ 1 ] - collider.center [ 1 ], body.center [ 2 ] - collider.center [ 2 ] };
			float distance = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
			float reach = body.radius + collider.radius;

			if ( distance >= reach || distance < 1e-5f )
				continue;

			float n [ 3 ] = { d [ 0 ] / distance, d [ 1 ] / distance, d [ 2 ] / distance };
			float closing = body.velocity [ 0 ] * n [ 0 ] + body.velocity [ 1 ] * n [ 1 ] + body.velocity [ 2 ] * n [ 2 ];

			for ( int32_t k = 0; k < 3; k++ )
				body.center [ k ] += n [ k ] * ( reach - distance );

			if ( closing < 0.0f )
				for ( int32_t k = 0; k < 3; k++ )
					body.velocity [ k ] -= n [ k ] * closing * ( 1.0f + body.bounce );

		}

	}

}