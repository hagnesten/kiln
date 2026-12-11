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

bool assets::hair_roots ( const sim_settings& settings, const mod_mesh& emitter, base::list < float >& roots, base::list < float >& directions ) {

	surface_sampler sampler;
	base::random random;
	int32_t strands = hair_strand_count ( settings );
	float jitter = base::clamp ( settings.values [ 6 ], 0.0f, 1.0f );

	roots.clear ( );
	directions.clear ( );
	surface_prepare ( emitter, sampler );

	if ( sampler.total <= 0.0f )
		return false;

	random.seed ( 0x5EED0002ull );

	for ( int32_t s = 0; s < strands; s++ ) {

		float root [ 3 ];
		float normal [ 3 ];

		surface_point ( emitter, sampler, random, root, normal );

		for ( int32_t k = 0; k < 3; k++ )
			normal [ k ] += ( random.unit ( ) * 2.0f - 1.0f ) * jitter;

		float n = base::max ( math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] ), 1e-6f );

		for ( int32_t k = 0; k < 3; k++ ) {

			roots.push ( root [ k ] );
			directions.push ( normal [ k ] / n );

		}

	}

	return true;

}

int32_t assets::hair_strand_count ( const sim_settings& settings ) {

	return base::clamp ( static_cast < int32_t > ( settings.values [ 0 ] ), 1, sim_particle_limit );

}

int32_t assets::hair_segment_count ( const sim_settings& settings ) {

	return base::clamp ( static_cast < int32_t > ( settings.values [ 2 ] ), 1, 32 );

}

bool assets::hair_rest ( const sim_settings& settings, const mod_mesh& emitter, base::list < float >& out, base::list < float >& pieces ) {

	base::list < float > roots;
	base::list < float > normals;
	int32_t strands = hair_strand_count ( settings );
	int32_t segments = hair_segment_count ( settings );
	int32_t knots = segments + 1;
	float piece = base::max ( settings.values [ 1 ], 0.01f ) / static_cast < float > ( segments );
	bool groomed = settings.groom.count ( ) == strands * segments * 3;
	bool trimmed = settings.trim.count ( ) == strands;

	out.clear ( );
	pieces.clear ( );

	if ( !hair_roots ( settings, emitter, roots, normals ) )
		return false;

	out.fill ( static_cast < size_t > ( strands * knots * 3 ), 0.0f );

	for ( int32_t s = 0; s < strands; s++ ) {

		float own = piece * ( trimmed ? base::clamp ( settings.trim [ static_cast < size_t > ( s ) ], 0.01f, 1.0f ) : 1.0f );
		float* chain = out.data ( ) + s * knots * 3;

		pieces.push ( own );

		for ( int32_t k = 0; k < 3; k++ )
			chain [ k ] = roots [ static_cast < size_t > ( s * 3 + k ) ];

		for ( int32_t j = 1; j < knots; j++ )
			for ( int32_t k = 0; k < 3; k++ ) {

				float direction = groomed ? settings.groom [ static_cast < size_t > ( ( s * segments + j - 1 ) * 3 + k ) ] : normals [ static_cast < size_t > ( s * 3 + k ) ];

				chain [ j * 3 + k ] = chain [ ( j - 1 ) * 3 + k ] + direction * own;

			}

	}

	return true;

}

void assets::hair_store_groom ( sim_settings& settings, const base::list < float >& rest ) {

	int32_t strands = hair_strand_count ( settings );
	int32_t segments = hair_segment_count ( settings );
	int32_t knots = segments + 1;

	if ( rest.count ( ) != strands * knots * 3 )
		return;

	settings.groom.fill ( static_cast < size_t > ( strands * segments * 3 ), 0.0f );

	for ( int32_t s = 0; s < strands; s++ )
		for ( int32_t j = 1; j < knots; j++ ) {

			const float* a = rest.data ( ) + ( s * knots + j - 1 ) * 3;
			const float* b = rest.data ( ) + ( s * knots + j ) * 3;
			float d [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
			float length = base::max ( math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] ), 1e-6f );

			for ( int32_t k = 0; k < 3; k++ )
				settings.groom [ static_cast < size_t > ( ( s * segments + j - 1 ) * 3 + k ) ] = d [ k ] / length;

		}

}

int32_t assets::hair_comb ( sim_settings& settings, const mod_mesh& emitter, const float* center, float radius, const float* delta, float strength ) {

	base::list < float > rest;
	base::list < float > pieces;

	if ( !hair_rest ( settings, emitter, rest, pieces ) || radius <= 0.0f )
		return 0;

	int32_t strands = hair_strand_count ( settings );
	int32_t knots = hair_segment_count ( settings ) + 1;
	int32_t moved = 0;

	for ( int32_t s = 0; s < strands; s++ ) {

		float* chain = rest.data ( ) + s * knots * 3;
		bool touched = false;

		for ( int32_t j = 1; j < knots; j++ ) {

			float* at = chain + j * 3;
			float d [ 3 ] = { at [ 0 ] - center [ 0 ], at [ 1 ] - center [ 1 ], at [ 2 ] - center [ 2 ] };
			float distance = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
			float goal [ 3 ] = { at [ 0 ], at [ 1 ], at [ 2 ] };

			if ( distance < radius ) {

				float t = distance / radius;
				float weight = strength * ( 1.0f - t * t ) * ( 1.0f - t * t ) * static_cast < float > ( j ) / static_cast < float > ( knots - 1 );

				for ( int32_t k = 0; k < 3; k++ )
					goal [ k ] += delta [ k ] * weight;

				touched = true;

			}

			float* before = chain + ( j - 1 ) * 3;
			float step [ 3 ] = { goal [ 0 ] - before [ 0 ], goal [ 1 ] - before [ 1 ], goal [ 2 ] - before [ 2 ] };
			float length = base::max ( math::sqrt ( step [ 0 ] * step [ 0 ] + step [ 1 ] * step [ 1 ] + step [ 2 ] * step [ 2 ] ), 1e-6f );

			for ( int32_t k = 0; k < 3; k++ )
				at [ k ] = before [ k ] + step [ k ] / length * pieces [ static_cast < size_t > ( s ) ];

		}

		moved += touched ? 1 : 0;

	}

	if ( moved )
		hair_store_groom ( settings, rest );

	return moved;

}

int32_t assets::hair_cut ( sim_settings& settings, const mod_mesh& emitter, const float* center, float radius ) {

	base::list < float > rest;
	base::list < float > pieces;

	if ( !hair_rest ( settings, emitter, rest, pieces ) || radius <= 0.0f )
		return 0;

	int32_t strands = hair_strand_count ( settings );
	int32_t segments = hair_segment_count ( settings );
	int32_t knots = segments + 1;
	int32_t cut = 0;

	if ( settings.trim.count ( ) != strands )
		settings.trim.fill ( static_cast < size_t > ( strands ), 1.0f );

	if ( settings.groom.count ( ) != strands * segments * 3 )
		hair_store_groom ( settings, rest );

	for ( int32_t s = 0; s < strands; s++ ) {

		const float* chain = rest.data ( ) + s * knots * 3;

		for ( int32_t j = 1; j < knots; j++ ) {

			const float* at = chain + j * 3;
			float d [ 3 ] = { at [ 0 ] - center [ 0 ], at [ 1 ] - center [ 1 ], at [ 2 ] - center [ 2 ] };

			if ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] >= radius * radius )
				continue;

			float keep = settings.trim [ static_cast < size_t > ( s ) ] * base::max ( static_cast < float > ( j - 1 ) + 0.5f, 0.5f ) / static_cast < float > ( segments );

			if ( keep < settings.trim [ static_cast < size_t > ( s ) ] ) {

				settings.trim [ static_cast < size_t > ( s ) ] = base::max ( keep, 0.02f );
				cut++;

			}

			break;

		}

	}

	return cut;

}

bool assets::hair_bake ( const sim_settings& settings, const mod_mesh& emitter, const sim_world& world, int32_t frames, sim_cache& out ) {

	int32_t strands = hair_strand_count ( settings );
	int32_t segments = hair_segment_count ( settings );
	float stiffness = base::clamp ( settings.values [ 3 ], 0.0f, 1.0f );
	float thickness = base::max ( settings.values [ 4 ], 0.0f );
	float damping = base::clamp ( settings.values [ 5 ], 0.0f, 1.0f );
	int32_t knots = segments + 1;
	base::list < float > p;
	base::list < float > pieces;
	base::list < float > was;

	out = sim_cache ( );

	if ( frames <= 0 || !hair_rest ( settings, emitter, p, pieces ) )
		return false;

	frames = base::max ( 1, base::min ( frames, base::min ( sim_frame_limit, sim_float_limit / ( strands * knots * 3 ) ) ) );
	out.frames = frames;
	out.stride = strands * knots * 3;
	out.grid [ 0 ] = strands;
	out.grid [ 1 ] = knots;
	out.data.resize ( static_cast < size_t > ( frames ) * static_cast < size_t > ( out.stride ) );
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

						float pull = ( span - pieces [ static_cast < size_t > ( s ) ] ) / span;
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