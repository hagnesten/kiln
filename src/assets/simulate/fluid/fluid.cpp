#include "assets/simulate/fluid/fluid.h"
#include "assets/simulate/forces/forces.h"
#include "assets/simulate/emit/emit.h"
#include "assets/simulate/deform/deform.h"
#include "base/math/math.h"

uint32_t assets::fluid_cell_hash ( int32_t x, int32_t y, int32_t z ) {

	uint32_t h = static_cast < uint32_t > ( x ) * 73856093u ^ static_cast < uint32_t > ( y ) * 19349663u ^ static_cast < uint32_t > ( z ) * 83492791u;

	return h & ( fluid_hash_room - 1 );

}

bool assets::mesh_contains ( const mod_mesh& mesh, const float* point ) {

	int32_t crossings = 0;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		const float* a = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t ) ] * 3;
		const float* b = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t + 1 ) ] * 3;
		const float* c = mesh.positions.data ( ) + mesh.triangles [ static_cast < size_t > ( t + 2 ) ] * 3;
		float e1 [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float e2 [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float direction [ 3 ] = { 0.5773f, 0.5774f, 0.5772f };
		float p [ 3 ] = { direction [ 1 ] * e2 [ 2 ] - direction [ 2 ] * e2 [ 1 ], direction [ 2 ] * e2 [ 0 ] - direction [ 0 ] * e2 [ 2 ], direction [ 0 ] * e2 [ 1 ] - direction [ 1 ] * e2 [ 0 ] };
		float det = e1 [ 0 ] * p [ 0 ] + e1 [ 1 ] * p [ 1 ] + e1 [ 2 ] * p [ 2 ];

		if ( math::abs ( det ) < 1e-12f )
			continue;

		float inv = 1.0f / det;
		float s [ 3 ] = { point [ 0 ] - a [ 0 ], point [ 1 ] - a [ 1 ], point [ 2 ] - a [ 2 ] };
		float u = ( s [ 0 ] * p [ 0 ] + s [ 1 ] * p [ 1 ] + s [ 2 ] * p [ 2 ] ) * inv;

		if ( u < 0.0f || u > 1.0f )
			continue;

		float q [ 3 ] = { s [ 1 ] * e1 [ 2 ] - s [ 2 ] * e1 [ 1 ], s [ 2 ] * e1 [ 0 ] - s [ 0 ] * e1 [ 2 ], s [ 0 ] * e1 [ 1 ] - s [ 1 ] * e1 [ 0 ] };
		float v = ( direction [ 0 ] * q [ 0 ] + direction [ 1 ] * q [ 1 ] + direction [ 2 ] * q [ 2 ] ) * inv;

		if ( v < 0.0f || u + v > 1.0f )
			continue;

		if ( ( e2 [ 0 ] * q [ 0 ] + e2 [ 1 ] * q [ 1 ] + e2 [ 2 ] * q [ 2 ] ) * inv > 0.0f )
			crossings++;

	}

	return ( crossings & 1 ) == 1;

}

bool assets::fluid_bake ( const sim_settings& settings, const mod_mesh& mesh, const sim_world& world, int32_t frames, sim_cache& out ) {

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };

	out = sim_cache ( );

	for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			low [ k ] = base::min ( low [ k ], mesh.positions [ static_cast < size_t > ( v + k ) ] );
			high [ k ] = base::max ( high [ k ], mesh.positions [ static_cast < size_t > ( v + k ) ] );

		}

	if ( low [ 0 ] > high [ 0 ] || frames <= 0 )
		return false;

	float spacing = base::max ( settings.values [ 0 ], 0.05f );
	float volume = ( high [ 0 ] - low [ 0 ] ) * ( high [ 1 ] - low [ 1 ] ) * ( high [ 2 ] - low [ 2 ] );

	while ( volume / ( spacing * spacing * spacing ) > static_cast < float > ( sim_particle_limit ) )
		spacing *= 1.1f;

	bool closed = mesh.triangles.count ( ) / 3 <= 4000;
	base::list < float > x;

	for ( float px = low [ 0 ] + spacing * 0.5f; px < high [ 0 ]; px += spacing )
		for ( float py = low [ 1 ] + spacing * 0.5f; py < high [ 1 ]; py += spacing )
			for ( float pz = low [ 2 ] + spacing * 0.5f; pz < high [ 2 ]; pz += spacing ) {

				float point [ 3 ] = { px, py, pz };

				if ( x.count ( ) / 3 >= sim_particle_limit || ( closed && !mesh_contains ( mesh, point ) ) )
					continue;

				x.push ( px );
				x.push ( py );
				x.push ( pz );

			}

	int32_t count = x.count ( ) / 3;

	if ( count == 0 )
		return false;

	float h = spacing * 2.0f;
	float h2 = h * h;
	float poly6 = 315.0f / ( 64.0f * 3.14159265f * h2 * h2 * h2 * h * h * h );
	float spiky = -45.0f / ( 3.14159265f * h2 * h2 * h2 );
	float rest = 0.0f;
	int32_t reach = 2;

	for ( int32_t i = -reach; i <= reach; i++ )
		for ( int32_t j = -reach; j <= reach; j++ )
			for ( int32_t k = -reach; k <= reach; k++ ) {

				float r2 = static_cast < float > ( i * i + j * j + k * k ) * spacing * spacing;

				if ( r2 < h2 )
					rest += poly6 * ( h2 - r2 ) * ( h2 - r2 ) * ( h2 - r2 );

			}

	float stiffness = base::clamp ( settings.values [ 1 ], 0.01f, 1.0f );
	float viscosity = base::clamp ( settings.values [ 2 ], 0.0f, 1.0f );
	float size = base::max ( settings.values [ 3 ], 0.05f ) * spacing;
	float container = base::max ( settings.values [ 4 ], 0.0f );
	float box_low [ 2 ] = { -1e30f, -1e30f };
	float box_high [ 2 ] = { 1e30f, 1e30f };

	if ( container > 0.0f )
		for ( int32_t k = 0; k < 2; k++ ) {

			float middle = ( low [ k ] + high [ k ] ) * 0.5f;
			float half = ( high [ k ] - low [ k ] ) * 0.5f * container;

			box_low [ k ] = middle - half;
			box_high [ k ] = middle + half;

		}

	frames = base::min ( frames, base::min ( sim_frame_limit, sim_float_limit / ( count * 4 ) ) );
	out.frames = frames;
	out.stride = count * 4;
	out.grid [ 0 ] = count;
	out.data.resize ( static_cast < size_t > ( frames ) * static_cast < size_t > ( out.stride ) );

	base::list < float > v;
	base::list < float > p;
	base::list < float > lambda;
	base::list < float > change;
	base::list < int32_t > head;
	base::list < int32_t > next;
	base::list < int32_t > neighbours;
	base::list < int32_t > starts;

	v.resize ( x.size ( ) );
	p.resize ( x.size ( ) );
	lambda.resize ( static_cast < size_t > ( count ) );
	change.resize ( x.size ( ) );
	next.resize ( static_cast < size_t > ( count ) );
	starts.resize ( static_cast < size_t > ( count + 1 ) );

	int32_t steps = 4;
	float dt = 1.0f / world.fps / static_cast < float > ( steps );
	float inverse_cell = 1.0f / h;

	auto cell = [ & ] ( float value ) { return static_cast < int32_t > ( math::floor ( value * inverse_cell ) ); };
	auto kernel = [ & ] ( float r2 ) { return r2 < h2 ? poly6 * ( h2 - r2 ) * ( h2 - r2 ) * ( h2 - r2 ) : 0.0f; };
	auto bound = [ & ] ( float* at, const float* was ) {

		for ( int32_t k = 0; k < 2; k++ )
			at [ k ] = base::clamp ( at [ k ], box_low [ k ] + size * 0.5f, box_high [ k ] - size * 0.5f );

		sim_collide ( world, at, was, size * 0.5f, 0.1f );

	};

	for ( int32_t f = 0; f < frames; f++ ) {

		for ( int32_t step = 0; f > 0 && step < steps; step++ ) {

			float time = ( static_cast < float > ( f - 1 ) + static_cast < float > ( step ) / static_cast < float > ( steps ) ) / world.fps;

			for ( int32_t i = 0; i < count; i++ ) {

				float force [ 3 ];

				field_force ( world, x.data ( ) + i * 3, time, force );

				for ( int32_t k = 0; k < 3; k++ ) {

					v [ static_cast < size_t > ( i * 3 + k ) ] += force [ k ] * dt;
					p [ static_cast < size_t > ( i * 3 + k ) ] = x [ static_cast < size_t > ( i * 3 + k ) ] + v [ static_cast < size_t > ( i * 3 + k ) ] * dt;

				}

				bound ( p.data ( ) + i * 3, x.data ( ) + i * 3 );

			}

			head.fill ( fluid_hash_room, -1 );

			for ( int32_t i = 0; i < count; i++ ) {

				uint32_t slot = fluid_cell_hash ( cell ( p [ static_cast < size_t > ( i * 3 ) ] ), cell ( p [ static_cast < size_t > ( i * 3 + 1 ) ] ), cell ( p [ static_cast < size_t > ( i * 3 + 2 ) ] ) );

				next [ static_cast < size_t > ( i ) ] = head [ slot ];
				head [ slot ] = i;

			}

			neighbours.clear ( );

			for ( int32_t i = 0; i < count; i++ ) {

				const float* at = p.data ( ) + i * 3;
				int32_t cx = cell ( at [ 0 ] );
				int32_t cy = cell ( at [ 1 ] );
				int32_t cz = cell ( at [ 2 ] );

				starts [ static_cast < size_t > ( i ) ] = neighbours.count ( );

				for ( int32_t a = -1; a <= 1; a++ )
					for ( int32_t b = -1; b <= 1; b++ )
						for ( int32_t c = -1; c <= 1; c++ )
							for ( int32_t j = head [ fluid_cell_hash ( cx + a, cy + b, cz + c ) ]; j >= 0; j = next [ static_cast < size_t > ( j ) ] ) {

								if ( j == i )
									continue;

								const float* other = p.data ( ) + j * 3;
								float d [ 3 ] = { at [ 0 ] - other [ 0 ], at [ 1 ] - other [ 1 ], at [ 2 ] - other [ 2 ] };

								if ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] < h2 && neighbours.count ( ) - starts [ static_cast < size_t > ( i ) ] < 64 )
									neighbours.push ( j );

							}

			}

			starts [ static_cast < size_t > ( count ) ] = neighbours.count ( );

			for ( int32_t pass = 0; pass < 3; pass++ ) {

				for ( int32_t i = 0; i < count; i++ ) {

					const float* at = p.data ( ) + i * 3;
					float density = kernel ( 0.0f );
					float gradient [ 3 ] = { };
					float sum = 0.0f;

					for ( int32_t n = starts [ static_cast < size_t > ( i ) ]; n < starts [ static_cast < size_t > ( i + 1 ) ]; n++ ) {

						const float* other = p.data ( ) + neighbours [ static_cast < size_t > ( n ) ] * 3;
						float d [ 3 ] = { at [ 0 ] - other [ 0 ], at [ 1 ] - other [ 1 ], at [ 2 ] - other [ 2 ] };
						float r2 = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];
						float r = math::sqrt ( r2 );

						density += kernel ( r2 );

						if ( r > 1e-6f ) {

							float g = spiky * ( h - r ) * ( h - r ) / r / rest;

							for ( int32_t k = 0; k < 3; k++ )
								gradient [ k ] += d [ k ] * g;

							sum += g * g * r2;

						}

					}

					float constraint = density / rest - 1.0f;

					sum += gradient [ 0 ] * gradient [ 0 ] + gradient [ 1 ] * gradient [ 1 ] + gradient [ 2 ] * gradient [ 2 ];
					lambda [ static_cast < size_t > ( i ) ] = constraint > 0.0f ? -constraint / ( sum + 1e-3f / ( h * h ) ) : 0.0f;

				}

				for ( int32_t i = 0; i < count; i++ ) {

					const float* at = p.data ( ) + i * 3;
					float* move = change.data ( ) + i * 3;

					move [ 0 ] = move [ 1 ] = move [ 2 ] = 0.0f;

					for ( int32_t n = starts [ static_cast < size_t > ( i ) ]; n < starts [ static_cast < size_t > ( i + 1 ) ]; n++ ) {

						int32_t j = neighbours [ static_cast < size_t > ( n ) ];
						const float* other = p.data ( ) + j * 3;
						float d [ 3 ] = { at [ 0 ] - other [ 0 ], at [ 1 ] - other [ 1 ], at [ 2 ] - other [ 2 ] };
						float r = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

						if ( r < 1e-6f )
							continue;

						float g = spiky * ( h - r ) * ( h - r ) / r / rest;
						float both = lambda [ static_cast < size_t > ( i ) ] + lambda [ static_cast < size_t > ( j ) ];

						for ( int32_t k = 0; k < 3; k++ )
							move [ k ] += d [ k ] * g * both * stiffness;

					}

				}

				for ( int32_t i = 0; i < count; i++ ) {

					for ( int32_t k = 0; k < 3; k++ )
						p [ static_cast < size_t > ( i * 3 + k ) ] += base::clamp ( change [ static_cast < size_t > ( i * 3 + k ) ], -spacing * 0.5f, spacing * 0.5f );

					bound ( p.data ( ) + i * 3, x.data ( ) + i * 3 );

				}

			}

			for ( int32_t i = 0; i < count; i++ )
				for ( int32_t k = 0; k < 3; k++ )
					v [ static_cast < size_t > ( i * 3 + k ) ] = ( p [ static_cast < size_t > ( i * 3 + k ) ] - x [ static_cast < size_t > ( i * 3 + k ) ] ) / dt;

			if ( viscosity > 0.0f )
				for ( int32_t i = 0; i < count; i++ ) {

					float blend [ 3 ] = { };

					for ( int32_t n = starts [ static_cast < size_t > ( i ) ]; n < starts [ static_cast < size_t > ( i + 1 ) ]; n++ ) {

						int32_t j = neighbours [ static_cast < size_t > ( n ) ];
						const float* a = p.data ( ) + i * 3;
						const float* b = p.data ( ) + j * 3;
						float d [ 3 ] = { a [ 0 ] - b [ 0 ], a [ 1 ] - b [ 1 ], a [ 2 ] - b [ 2 ] };
						float w = kernel ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] ) / rest;

						for ( int32_t k = 0; k < 3; k++ )
							blend [ k ] += ( v [ static_cast < size_t > ( j * 3 + k ) ] - v [ static_cast < size_t > ( i * 3 + k ) ] ) * w;

					}

					for ( int32_t k = 0; k < 3; k++ )
						change [ static_cast < size_t > ( i * 3 + k ) ] = blend [ k ] * viscosity;

				}

			for ( int32_t i = 0; i < count * 3; i++ ) {

				if ( viscosity > 0.0f )
					v [ static_cast < size_t > ( i ) ] += change [ static_cast < size_t > ( i ) ];

				x [ static_cast < size_t > ( i ) ] = p [ static_cast < size_t > ( i ) ];

			}

		}

		float* write = out.data.data ( ) + static_cast < size_t > ( f ) * static_cast < size_t > ( out.stride );

		for ( int32_t i = 0; i < count; i++ ) {

			for ( int32_t k = 0; k < 3; k++ )
				write [ i * 4 + k ] = x [ static_cast < size_t > ( i * 3 + k ) ];

			write [ i * 4 + 3 ] = size;

		}

	}

	return true;

}