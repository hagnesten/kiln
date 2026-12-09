#include "assets/simulate/particles/particles.h"
#include "assets/simulate/deform/deform.h"
#include "assets/simulate/forces/forces.h"
#include "assets/simulate/emit/emit.h"
#include "base/random/random.h"
#include "base/math/math.h"

bool assets::particles_bake ( const sim_settings& settings, const mod_mesh& emitter, const sim_world& world, int32_t frames, sim_cache& out ) {

	surface_sampler sampler;
	base::random random;
	int32_t count = base::clamp ( static_cast < int32_t > ( settings.values [ 0 ] ), 1, sim_particle_limit );
	float first = settings.values [ 1 ];
	float last = base::max ( settings.values [ 2 ], first );
	float life = base::max ( settings.values [ 3 ], 1.0f );
	float speed = settings.values [ 4 ];
	float spread = base::max ( settings.values [ 5 ], 0.0f );
	float size = base::max ( settings.values [ 6 ], 0.001f );
	float bounce = base::clamp ( settings.values [ 7 ], 0.0f, 1.0f );

	out = sim_cache ( );
	surface_prepare ( emitter, sampler );

	if ( frames <= 0 || sampler.total <= 0.0f )
		return false;

	frames = base::min ( frames, base::min ( sim_frame_limit, sim_float_limit / ( count * 4 ) ) );
	out.frames = frames;
	out.stride = count * 4;
	out.grid [ 0 ] = count;
	out.data.resize ( static_cast < size_t > ( frames ) * static_cast < size_t > ( out.stride ) );
	random.seed ( 0x5EED0001ull );

	base::list < float > position;
	base::list < float > velocity;
	base::list < float > birth;
	base::list < float > death;

	position.resize ( static_cast < size_t > ( count * 3 ) );
	velocity.resize ( static_cast < size_t > ( count * 3 ) );
	birth.resize ( static_cast < size_t > ( count ) );
	death.resize ( static_cast < size_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		float point [ 3 ];
		float normal [ 3 ];

		birth [ static_cast < size_t > ( i ) ] = first + ( last - first ) * static_cast < float > ( i ) / static_cast < float > ( count );
		death [ static_cast < size_t > ( i ) ] = birth [ static_cast < size_t > ( i ) ] + life * ( 0.8f + random.unit ( ) * 0.4f );
		surface_point ( emitter, sampler, random, point, normal );

		for ( int32_t k = 0; k < 3; k++ ) {

			position [ static_cast < size_t > ( i * 3 + k ) ] = point [ k ];
			velocity [ static_cast < size_t > ( i * 3 + k ) ] = ( normal [ k ] + ( random.unit ( ) * 2.0f - 1.0f ) * spread ) * speed;

		}

	}

	int32_t steps = 2;
	float dt = 1.0f / world.fps / static_cast < float > ( steps );

	for ( int32_t f = 0; f < frames; f++ ) {

		float now = static_cast < float > ( f );

		for ( int32_t i = 0; i < count; i++ ) {

			float* p = position.data ( ) + i * 3;
			float* v = velocity.data ( ) + i * 3;
			float* write = out.data.data ( ) + static_cast < size_t > ( f ) * static_cast < size_t > ( out.stride ) + i * 4;
			float born = birth [ static_cast < size_t > ( i ) ];

			if ( now > born && now <= death [ static_cast < size_t > ( i ) ] + 1.0f )
				for ( int32_t s = 0; s < steps; s++ ) {

					float force [ 3 ];
					float was [ 3 ] = { p [ 0 ], p [ 1 ], p [ 2 ] };

					field_force ( world, p, now / world.fps, force );

					for ( int32_t k = 0; k < 3; k++ ) {

						v [ k ] += force [ k ] * dt;
						p [ k ] += v [ k ] * dt;

					}

					if ( p [ 2 ] < world.ground + size * 0.5f && v [ 2 ] < 0.0f ) {

						v [ 2 ] = -v [ 2 ] * bounce;
						v [ 0 ] *= 0.8f;
						v [ 1 ] *= 0.8f;

					}

					sim_collide ( world, p, was, size * 0.5f, 0.0f );

				}

			bool alive = now >= born && now <= death [ static_cast < size_t > ( i ) ];

			for ( int32_t k = 0; k < 3; k++ )
				write [ k ] = p [ k ];

			write [ 3 ] = alive ? size : 0.0f;

		}

	}

	return true;

}

int32_t assets::particles_alive ( const sim_cache& cache, int32_t frame ) {

	if ( cache.frames <= 0 || cache.grid [ 0 ] <= 0 )
		return 0;

	frame = base::clamp ( frame, 0, cache.frames - 1 );

	const float* read = cache.data.data ( ) + static_cast < size_t > ( frame ) * static_cast < size_t > ( cache.stride );
	int32_t alive = 0;

	for ( int32_t i = 0; i < cache.grid [ 0 ]; i++ )
		if ( read [ i * 4 + 3 ] > 0.0f )
			alive++;

	return alive;

}

bool assets::hair_bake ( const sim_settings& settings, const mod_mesh& emitter, const sim_world& world, int32_t frames, sim_cache& out ) {

	surface_sampler sampler;
	base::random random;
	int32_t strands = base::clamp ( static_cast < int32_t > ( settings.values [ 0 ] ), 1, sim_particle_limit );
	float length = base::max ( settings.values [ 1 ], 0.01f );
	int32_t segments = base::clamp ( static_cast < int32_t > ( settings.values [ 2 ] ), 1, 32 );
	float stiffness = base::clamp ( settings.values [ 3 ], 0.0f, 1.0f );
	float thickness = base::max ( settings.values [ 4 ], 0.0f );
	float damping = base::clamp ( settings.values [ 5 ], 0.0f, 1.0f );
	float jitter = base::clamp ( settings.values [ 6 ], 0.0f, 1.0f );
	int32_t knots = segments + 1;

	out = sim_cache ( );
	surface_prepare ( emitter, sampler );

	if ( frames <= 0 || sampler.total <= 0.0f )
		return false;

	frames = base::max ( 1, base::min ( frames, base::min ( sim_frame_limit, sim_float_limit / ( strands * knots * 3 ) ) ) );
	out.frames = frames;
	out.stride = strands * knots * 3;
	out.grid [ 0 ] = strands;
	out.grid [ 1 ] = knots;
	out.data.resize ( static_cast < size_t > ( frames ) * static_cast < size_t > ( out.stride ) );
	random.seed ( 0x5EED0002ull );

	base::list < float > p;
	base::list < float > was;
	float piece = length / static_cast < float > ( segments );

	p.resize ( static_cast < size_t > ( out.stride ) );

	for ( int32_t s = 0; s < strands; s++ ) {

		float root [ 3 ];
		float normal [ 3 ];

		surface_point ( emitter, sampler, random, root, normal );

		for ( int32_t k = 0; k < 3; k++ )
			normal [ k ] += ( random.unit ( ) * 2.0f - 1.0f ) * jitter;

		float n = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

		for ( int32_t j = 0; j < knots; j++ )
			for ( int32_t k = 0; k < 3; k++ )
				p [ static_cast < size_t > ( ( s * knots + j ) * 3 + k ) ] = root [ k ] + normal [ k ] / base::max ( n, 1e-6f ) * piece * static_cast < float > ( j );

	}

	was = p;

	float dt = 1.0f / world.fps / static_cast < float > ( sim_substeps );

	for ( int32_t f = 0; f < frames; f++ ) {

		for ( int32_t step = 0; f > 0 && step < sim_substeps; step++ ) {

			float time = ( static_cast < float > ( f - 1 ) + static_cast < float > ( step ) / static_cast < float > ( sim_substeps ) ) / world.fps;

			for ( int32_t s = 0; s < strands; s++ )
				for ( int32_t j = 1; j < knots; j++ ) {

					float* at = p.data ( ) + ( s * knots + j ) * 3;
					float* before = was.data ( ) + ( s * knots + j ) * 3;
					float force [ 3 ];

					field_force ( world, at, time, force );

					for ( int32_t k = 0; k < 3; k++ ) {

						float speed = ( at [ k ] - before [ k ] ) / dt * ( 1.0f - damping );

						before [ k ] = at [ k ];
						at [ k ] += ( speed + force [ k ] * dt ) * dt;

					}

				}

			for ( int32_t pass = 0; pass < 4; pass++ )
				for ( int32_t s = 0; s < strands; s++ ) {

					float* chain = p.data ( ) + s * knots * 3;

					for ( int32_t j = 1; j < knots; j++ ) {

						float* a = chain + ( j - 1 ) * 3;
						float* b = chain + j * 3;
						float d [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
						float span = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

						if ( span < 1e-9f )
							continue;

						float pull = ( span - piece ) / span;
						float share = j == 1 ? 1.0f : 0.5f;

						for ( int32_t k = 0; k < 3; k++ ) {

							b [ k ] -= d [ k ] * pull * share;

							if ( j > 1 )
								a [ k ] += d [ k ] * pull * 0.5f;

						}

						if ( stiffness > 0.0f && j >= 2 ) {

							float* c = chain + ( j - 2 ) * 3;

							for ( int32_t k = 0; k < 3; k++ ) {

								float goal = a [ k ] + ( a [ k ] - c [ k ] );

								b [ k ] += ( goal - b [ k ] ) * stiffness * 0.25f;

							}

						}

					}

					for ( int32_t j = 1; j < knots; j++ )
						sim_collide ( world, chain + j * 3, was.data ( ) + ( s * knots + j ) * 3, thickness, 0.3f );

				}

		}

		float* write = out.data.data ( ) + static_cast < size_t > ( f ) * static_cast < size_t > ( out.stride );

		for ( int32_t i = 0; i < out.stride; i++ )
			write [ i ] = p [ static_cast < size_t > ( i ) ];

	}

	return true;

}