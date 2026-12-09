#include "assets/simulate/smoke/smoke.h"
#include "assets/simulate/forces/forces.h"
#include "assets/simulate/deform/deform.h"
#include "assets/simulate/display/display.h"
#include "base/math/math.h"

float assets::grid_sample ( const float* field, const int32_t* size, float x, float y, float z ) {

	x = base::clamp ( x, 0.0f, static_cast < float > ( size [ 0 ] - 1 ) );
	y = base::clamp ( y, 0.0f, static_cast < float > ( size [ 1 ] - 1 ) );
	z = base::clamp ( z, 0.0f, static_cast < float > ( size [ 2 ] - 1 ) );

	int32_t x0 = base::min ( static_cast < int32_t > ( x ), size [ 0 ] - 2 < 0 ? 0 : size [ 0 ] - 2 );
	int32_t y0 = base::min ( static_cast < int32_t > ( y ), size [ 1 ] - 2 < 0 ? 0 : size [ 1 ] - 2 );
	int32_t z0 = base::min ( static_cast < int32_t > ( z ), size [ 2 ] - 2 < 0 ? 0 : size [ 2 ] - 2 );
	int32_t x1 = base::min ( x0 + 1, size [ 0 ] - 1 );
	int32_t y1 = base::min ( y0 + 1, size [ 1 ] - 1 );
	int32_t z1 = base::min ( z0 + 1, size [ 2 ] - 1 );
	float fx = x - static_cast < float > ( x0 );
	float fy = y - static_cast < float > ( y0 );
	float fz = z - static_cast < float > ( z0 );

	auto at = [ & ] ( int32_t i, int32_t j, int32_t k ) { return field [ ( k * size [ 1 ] + j ) * size [ 0 ] + i ]; };

	float c00 = at ( x0, y0, z0 ) * ( 1.0f - fx ) + at ( x1, y0, z0 ) * fx;
	float c10 = at ( x0, y1, z0 ) * ( 1.0f - fx ) + at ( x1, y1, z0 ) * fx;
	float c01 = at ( x0, y0, z1 ) * ( 1.0f - fx ) + at ( x1, y0, z1 ) * fx;
	float c11 = at ( x0, y1, z1 ) * ( 1.0f - fx ) + at ( x1, y1, z1 ) * fx;

	return ( c00 * ( 1.0f - fy ) + c10 * fy ) * ( 1.0f - fz ) + ( c01 * ( 1.0f - fy ) + c11 * fy ) * fz;

}

bool assets::smoke_bake ( const sim_settings& settings, const mod_mesh& mesh, const sim_world& world, int32_t frames, sim_cache& out ) {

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

	int32_t resolution = base::clamp ( static_cast < int32_t > ( settings.values [ 0 ] ), 8, smoke_resolution_limit );
	float density_rate = base::max ( settings.values [ 1 ], 0.0f );
	float heat_rate = base::max ( settings.values [ 2 ], 0.0f );
	float buoyancy = settings.values [ 3 ];
	float fade = base::clamp ( settings.values [ 4 ], 0.0f, 1.0f );
	float tall = base::max ( settings.values [ 5 ], ( high [ 2 ] - low [ 2 ] ) * 2.0f );
	float wide = base::max ( base::max ( high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ] ) * 2.5f, tall * 0.5f );
	float cell = tall / static_cast < float > ( resolution );
	int32_t size [ 3 ] = { base::clamp ( static_cast < int32_t > ( wide / cell ) + 1, 4, smoke_resolution_limit ), 0, resolution };

	size [ 1 ] = size [ 0 ];

	float origin [ 3 ] = { ( low [ 0 ] + high [ 0 ] ) * 0.5f - size [ 0 ] * cell * 0.5f, ( low [ 1 ] + high [ 1 ] ) * 0.5f - size [ 1 ] * cell * 0.5f, low [ 2 ] - cell };
	int32_t cells = size [ 0 ] * size [ 1 ] * size [ 2 ];

	frames = base::min ( frames, base::min ( sim_frame_limit, sim_float_limit / ( cells * 2 ) ) );

	if ( frames <= 0 )
		return false;

	out.frames = frames;
	out.stride = cells;

	for ( int32_t k = 0; k < 3; k++ ) {

		out.grid [ k ] = size [ k ];
		out.bounds [ k ] = origin [ k ];
		out.bounds [ 3 + k ] = origin [ k ] + size [ k ] * cell;

	}

	out.data.resize ( static_cast < size_t > ( frames ) * static_cast < size_t > ( cells ) );
	out.heat.resize ( static_cast < size_t > ( frames ) * static_cast < size_t > ( cells ) );

	base::list < float > density;
	base::list < float > heat;
	base::list < float > velocity [ 3 ];
	base::list < float > scratch;
	base::list < float > pressure;
	base::list < float > divergence;
	base::list < uint8_t > source;

	density.resize ( static_cast < size_t > ( cells ) );
	heat.resize ( static_cast < size_t > ( cells ) );
	scratch.resize ( static_cast < size_t > ( cells ) );
	pressure.resize ( static_cast < size_t > ( cells ) );
	divergence.resize ( static_cast < size_t > ( cells ) );
	source.resize ( static_cast < size_t > ( cells ) );

	for ( int32_t k = 0; k < 3; k++ )
		velocity [ k ].resize ( static_cast < size_t > ( cells ) );

	auto index = [ & ] ( int32_t i, int32_t j, int32_t k ) { return ( k * size [ 1 ] + j ) * size [ 0 ] + i; };

	for ( int32_t k = 0; k < size [ 2 ]; k++ )
		for ( int32_t j = 0; j < size [ 1 ]; j++ )
			for ( int32_t i = 0; i < size [ 0 ]; i++ ) {

				float point [ 3 ] = { origin [ 0 ] + ( i + 0.5f ) * cell, origin [ 1 ] + ( j + 0.5f ) * cell, origin [ 2 ] + ( k + 0.5f ) * cell };
				bool inside = true;

				for ( int32_t a = 0; a < 3; a++ )
					inside = inside && point [ a ] >= low [ a ] - cell * 0.5f && point [ a ] <= high [ a ] + cell * 0.5f;

				source [ static_cast < size_t > ( index ( i, j, k ) ) ] = inside ? 1 : 0;

			}

	int32_t steps = 2;
	float dt = 1.0f / world.fps / static_cast < float > ( steps );

	auto advect = [ & ] ( base::list < float >& field ) {

		for ( int32_t k = 0; k < size [ 2 ]; k++ )
			for ( int32_t j = 0; j < size [ 1 ]; j++ )
				for ( int32_t i = 0; i < size [ 0 ]; i++ ) {

					int32_t at = index ( i, j, k );
					float back [ 3 ] = { static_cast < float > ( i ) - velocity [ 0 ] [ static_cast < size_t > ( at ) ] * dt / cell, static_cast < float > ( j ) - velocity [ 1 ] [ static_cast < size_t > ( at ) ] * dt / cell, static_cast < float > ( k ) - velocity [ 2 ] [ static_cast < size_t > ( at ) ] * dt / cell };

					scratch [ static_cast < size_t > ( at ) ] = grid_sample ( field.data ( ), size, back [ 0 ], back [ 1 ], back [ 2 ] );

				}

		field.swap ( scratch );

	};

	for ( int32_t f = 0; f < frames; f++ ) {

		for ( int32_t step = 0; f > 0 && step < steps; step++ ) {

			float time = ( static_cast < float > ( f - 1 ) + static_cast < float > ( step ) / static_cast < float > ( steps ) ) / world.fps;

			for ( int32_t c = 0; c < cells; c++ )
				if ( source [ static_cast < size_t > ( c ) ] ) {

					density [ static_cast < size_t > ( c ) ] = base::max ( density [ static_cast < size_t > ( c ) ], density_rate );
					heat [ static_cast < size_t > ( c ) ] = base::max ( heat [ static_cast < size_t > ( c ) ], heat_rate );

				}

			for ( int32_t k = 0; k < size [ 2 ]; k++ )
				for ( int32_t j = 0; j < size [ 1 ]; j++ )
					for ( int32_t i = 0; i < size [ 0 ]; i++ ) {

						int32_t at = index ( i, j, k );
						float point [ 3 ] = { origin [ 0 ] + ( i + 0.5f ) * cell, origin [ 1 ] + ( j + 0.5f ) * cell, origin [ 2 ] + ( k + 0.5f ) * cell };
						float force [ 3 ];

						field_force ( world, point, time, force );
						force [ 2 ] += world.gravity;
						force [ 2 ] += buoyancy * heat [ static_cast < size_t > ( at ) ] - buoyancy * 0.1f * density [ static_cast < size_t > ( at ) ];

						for ( int32_t a = 0; a < 3; a++ )
							velocity [ a ] [ static_cast < size_t > ( at ) ] += force [ a ] * dt;

					}

			for ( int32_t a = 0; a < 3; a++ )
				advect ( velocity [ a ] );

			for ( int32_t k = 0; k < size [ 2 ]; k++ )
				for ( int32_t j = 0; j < size [ 1 ]; j++ )
					for ( int32_t i = 0; i < size [ 0 ]; i++ ) {

						auto read = [ & ] ( int32_t a, int32_t x, int32_t y, int32_t z ) {

							if ( x < 0 || y < 0 || z < 0 || x >= size [ 0 ] || y >= size [ 1 ] || z >= size [ 2 ] )
								return a == 2 && z < 0 ? 0.0f : velocity [ a ] [ static_cast < size_t > ( index ( base::clamp ( x, 0, size [ 0 ] - 1 ), base::clamp ( y, 0, size [ 1 ] - 1 ), base::clamp ( z, 0, size [ 2 ] - 1 ) ) ) ];

							return velocity [ a ] [ static_cast < size_t > ( index ( x, y, z ) ) ];

						};

						divergence [ static_cast < size_t > ( index ( i, j, k ) ) ] = ( read ( 0, i + 1, j, k ) - read ( 0, i - 1, j, k ) + read ( 1, i, j + 1, k ) - read ( 1, i, j - 1, k ) + read ( 2, i, j, k + 1 ) - read ( 2, i, j, k - 1 ) ) * 0.5f;
						pressure [ static_cast < size_t > ( index ( i, j, k ) ) ] = 0.0f;

					}

			for ( int32_t pass = 0; pass < smoke_pressure_passes; pass++ ) {

				for ( int32_t k = 0; k < size [ 2 ]; k++ )
					for ( int32_t j = 0; j < size [ 1 ]; j++ )
						for ( int32_t i = 0; i < size [ 0 ]; i++ ) {

							auto p = [ & ] ( int32_t x, int32_t y, int32_t z ) {

								if ( z < 0 )
									return pressure [ static_cast < size_t > ( index ( x, y, 0 ) ) ];

								if ( x < 0 || y < 0 || x >= size [ 0 ] || y >= size [ 1 ] || z >= size [ 2 ] )
									return 0.0f;

								return pressure [ static_cast < size_t > ( index ( x, y, z ) ) ];

							};

							scratch [ static_cast < size_t > ( index ( i, j, k ) ) ] = ( p ( i - 1, j, k ) + p ( i + 1, j, k ) + p ( i, j - 1, k ) + p ( i, j + 1, k ) + p ( i, j, k - 1 ) + p ( i, j, k + 1 ) - divergence [ static_cast < size_t > ( index ( i, j, k ) ) ] ) / 6.0f;

						}

				pressure.swap ( scratch );

			}

			for ( int32_t k = 0; k < size [ 2 ]; k++ )
				for ( int32_t j = 0; j < size [ 1 ]; j++ )
					for ( int32_t i = 0; i < size [ 0 ]; i++ ) {

						auto p = [ & ] ( int32_t x, int32_t y, int32_t z ) {

							return pressure [ static_cast < size_t > ( index ( base::clamp ( x, 0, size [ 0 ] - 1 ), base::clamp ( y, 0, size [ 1 ] - 1 ), base::clamp ( z, 0, size [ 2 ] - 1 ) ) ) ];

						};

						int32_t at = index ( i, j, k );

						velocity [ 0 ] [ static_cast < size_t > ( at ) ] -= ( p ( i + 1, j, k ) - p ( i - 1, j, k ) ) * 0.5f;
						velocity [ 1 ] [ static_cast < size_t > ( at ) ] -= ( p ( i, j + 1, k ) - p ( i, j - 1, k ) ) * 0.5f;
						velocity [ 2 ] [ static_cast < size_t > ( at ) ] -= ( p ( i, j, k + 1 ) - p ( i, j, k - 1 ) ) * 0.5f;

						if ( k == 0 && velocity [ 2 ] [ static_cast < size_t > ( at ) ] < 0.0f )
							velocity [ 2 ] [ static_cast < size_t > ( at ) ] = 0.0f;

					}

			advect ( density );
			advect ( heat );

			for ( int32_t c = 0; c < cells; c++ ) {

				density [ static_cast < size_t > ( c ) ] *= 1.0f - fade;
				heat [ static_cast < size_t > ( c ) ] *= 1.0f - fade * 4.0f;

			}

		}

		float* write = out.data.data ( ) + static_cast < size_t > ( f ) * static_cast < size_t > ( cells );
		float* warm = out.heat.data ( ) + static_cast < size_t > ( f ) * static_cast < size_t > ( cells );

		for ( int32_t c = 0; c < cells; c++ ) {

			write [ c ] = density [ static_cast < size_t > ( c ) ];
			warm [ c ] = heat [ static_cast < size_t > ( c ) ];

		}

	}

	return true;

}

float assets::smoke_sample ( const sim_cache& cache, int32_t frame, const float* point, float* heat ) {

	if ( cache.frames <= 0 || cache.heat.empty ( ) )
		return 0.0f;

	frame = base::clamp ( frame, 0, cache.frames - 1 );

	float local [ 3 ];

	for ( int32_t k = 0; k < 3; k++ ) {

		float span = cache.bounds [ 3 + k ] - cache.bounds [ k ];

		local [ k ] = ( point [ k ] - cache.bounds [ k ] ) / span * static_cast < float > ( cache.grid [ k ] ) - 0.5f;

		if ( point [ k ] < cache.bounds [ k ] || point [ k ] > cache.bounds [ 3 + k ] ) {

			if ( heat )
				*heat = 0.0f;

			return 0.0f;

		}

	}

	size_t offset = static_cast < size_t > ( frame ) * static_cast < size_t > ( cache.stride );

	if ( heat )
		*heat = grid_sample ( cache.heat.data ( ) + offset, cache.grid, local [ 0 ], local [ 1 ], local [ 2 ] );

	return grid_sample ( cache.data.data ( ) + offset, cache.grid, local [ 0 ], local [ 1 ], local [ 2 ] );

}

void assets::smoke_shapes ( const sim_cache& cache, int32_t frame, mod_mesh& out ) {

	if ( cache.frames <= 0 || cache.heat.empty ( ) )
		return;

	frame = base::clamp ( frame, 0, cache.frames - 1 );

	const float* read = cache.data.data ( ) + static_cast < size_t > ( frame ) * static_cast < size_t > ( cache.stride );
	float cell = ( cache.bounds [ 3 ] - cache.bounds [ 0 ] ) / static_cast < float > ( cache.grid [ 0 ] );
	int32_t dense = 0;

	for ( int32_t c = 0; c < cache.stride; c++ )
		if ( read [ c ] > 0.08f )
			dense++;

	int32_t skip = base::max ( 1, ( dense + smoke_shape_limit - 1 ) / smoke_shape_limit );
	int32_t seen = 0;

	for ( int32_t k = 0; k < cache.grid [ 2 ]; k++ )
		for ( int32_t j = 0; j < cache.grid [ 1 ]; j++ )
			for ( int32_t i = 0; i < cache.grid [ 0 ]; i++ ) {

				float value = read [ ( k * cache.grid [ 1 ] + j ) * cache.grid [ 0 ] + i ];

				if ( value <= 0.08f || seen++ % skip )
					continue;

				float center [ 3 ] = { cache.bounds [ 0 ] + ( i + 0.5f ) * cell, cache.bounds [ 1 ] + ( j + 0.5f ) * cell, cache.bounds [ 2 ] + ( k + 0.5f ) * cell };

				append_octahedron ( out, center, cell * 0.6f * base::min ( value, 1.0f ) * static_cast < float > ( skip > 1 ? 2 : 1 ) );

			}

}