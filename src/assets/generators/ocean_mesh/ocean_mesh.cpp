#include "assets/generators/ocean_mesh/ocean_mesh.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

int32_t assets::ocean_grid_size ( float wanted ) {

	int32_t grid = ocean_grid_low;

	while ( grid < ocean_grid_high && static_cast < float > ( grid ) < wanted )
		grid *= 2;

	return grid;

}

void assets::ocean_fft ( float* re, float* im, int32_t n, int32_t stride ) {

	for ( int32_t i = 1, j = 0; i < n; i++ ) {

		int32_t bit = n >> 1;

		for ( ; j & bit; bit >>= 1 )
			j ^= bit;

		j ^= bit;

		if ( i < j ) {

			float swap_re = re [ i * stride ];
			float swap_im = im [ i * stride ];

			re [ i * stride ] = re [ j * stride ];
			im [ i * stride ] = im [ j * stride ];
			re [ j * stride ] = swap_re;
			im [ j * stride ] = swap_im;

		}

	}

	for ( int32_t length = 2; length <= n; length <<= 1 ) {

		float angle = 2.0f * math::pi / static_cast < float > ( length );
		float step_re = math::cos ( angle );
		float step_im = math::sin ( angle );

		for ( int32_t first = 0; first < n; first += length ) {

			float turn_re = 1.0f;
			float turn_im = 0.0f;

			for ( int32_t k = 0; k < length / 2; k++ ) {

				int32_t a = ( first + k ) * stride;
				int32_t b = ( first + k + length / 2 ) * stride;
				float odd_re = re [ b ] * turn_re - im [ b ] * turn_im;
				float odd_im = re [ b ] * turn_im + im [ b ] * turn_re;

				re [ b ] = re [ a ] - odd_re;
				im [ b ] = im [ a ] - odd_im;
				re [ a ] += odd_re;
				im [ a ] += odd_im;

				float next_re = turn_re * step_re - turn_im * step_im;

				turn_im = turn_re * step_im + turn_im * step_re;
				turn_re = next_re;

			}

		}

	}

}

void assets::ocean_fft_2d ( base::list < float >& re, base::list < float >& im, int32_t n ) {

	for ( int32_t row = 0; row < n; row++ )
		ocean_fft ( re.data ( ) + row * n, im.data ( ) + row * n, n, 1 );

	for ( int32_t column = 0; column < n; column++ )
		ocean_fft ( re.data ( ) + column, im.data ( ) + column, n, n );

}

float assets::ocean_gauss ( uint32_t& state ) {

	auto next = [ & ] ( ) {

		state = state * 1664525u + 1013904223u;

		return ( static_cast < float > ( state >> 8 ) + 0.5f ) / 16777216.0f;

	};

	float u = next ( );
	float v = next ( );

	return math::sqrt ( -2.0f * math::log ( u ) ) * math::cos ( 2.0f * math::pi * v );

}

void assets::ocean_spectrum ( const ocean_settings& settings, base::list < float >& h0_re, base::list < float >& h0_im, float& scale ) {

	int32_t n = settings.grid;
	float wind = base::max ( settings.wind, 0.1f ) * ocean_units_per_meter;
	float reach = wind * wind / ocean_gravity;
	float small = reach / 1000.0f;
	float wind_x = math::cos ( settings.direction * math::pi / 180.0f );
	float wind_y = math::sin ( settings.direction * math::pi / 180.0f );
	uint32_t state = settings.seed * 2654435761u + 12345u;
	double energy = 0.0;

	h0_re.fill ( static_cast < size_t > ( n * n ), 0.0f );
	h0_im.fill ( static_cast < size_t > ( n * n ), 0.0f );

	for ( int32_t my = 0; my < n; my++ )
		for ( int32_t mx = 0; mx < n; mx++ ) {

			float gauss_re = ocean_gauss ( state );
			float gauss_im = ocean_gauss ( state );
			float kx = 2.0f * math::pi * static_cast < float > ( mx < n / 2 ? mx : mx - n ) / settings.size;
			float ky = 2.0f * math::pi * static_cast < float > ( my < n / 2 ? my : my - n ) / settings.size;
			float k = math::sqrt ( kx * kx + ky * ky );

			if ( k < 1e-6f )
				continue;

			float along = ( kx * wind_x + ky * wind_y ) / k;
			float power = math::exp ( -1.0f / ( k * reach * k * reach ) ) / ( k * k * k * k ) * along * along * math::exp ( -k * k * small * small );

			if ( along < 0.0f )
				power *= 0.07f;

			float amplitude = math::sqrt ( power * 0.5f );
			size_t at = static_cast < size_t > ( my * n + mx );

			h0_re [ at ] = gauss_re * amplitude;
			h0_im [ at ] = gauss_im * amplitude;
			energy += static_cast < double > ( h0_re [ at ] ) * h0_re [ at ] + static_cast < double > ( h0_im [ at ] ) * h0_im [ at ];

		}

	scale = energy > 0.0 ? settings.height / static_cast < float > ( math::sqrt ( static_cast < float > ( 2.0 * energy ) ) ) : 0.0f;

}

bool assets::ocean_field ( const ocean_settings& settings, base::list < float >& heights, base::list < float >& shift_x, base::list < float >& shift_y ) {

	int32_t n = settings.grid;

	if ( n < ocean_grid_low || n > ocean_grid_high || ( n & ( n - 1 ) ) || settings.size <= 0.0f )
		return false;

	base::list < float > h0_re;
	base::list < float > h0_im;
	float scale = 0.0f;

	ocean_spectrum ( settings, h0_re, h0_im, scale );

	base::list < float > h_re;
	base::list < float > h_im;
	base::list < float > x_re;
	base::list < float > x_im;
	base::list < float > y_re;
	base::list < float > y_im;

	h_re.fill ( static_cast < size_t > ( n * n ), 0.0f );
	h_im = h_re;
	x_re = h_re;
	x_im = h_re;
	y_re = h_re;
	y_im = h_re;

	for ( int32_t my = 0; my < n; my++ )
		for ( int32_t mx = 0; mx < n; mx++ ) {

			float kx = 2.0f * math::pi * static_cast < float > ( mx < n / 2 ? mx : mx - n ) / settings.size;
			float ky = 2.0f * math::pi * static_cast < float > ( my < n / 2 ? my : my - n ) / settings.size;
			float k = math::sqrt ( kx * kx + ky * ky );
			float omega = math::sqrt ( ocean_gravity * k ) * settings.seconds;
			float c = math::cos ( omega );
			float s = math::sin ( omega );
			size_t at = static_cast < size_t > ( my * n + mx );
			size_t mirror = static_cast < size_t > ( ( ( n - my ) % n ) * n + ( n - mx ) % n );
			float a_re = h0_re [ at ];
			float a_im = h0_im [ at ];
			float b_re = h0_re [ mirror ];
			float b_im = -h0_im [ mirror ];
			float re = ( a_re * c - a_im * s ) + ( b_re * c + b_im * s );
			float im = ( a_re * s + a_im * c ) + ( b_im * c - b_re * s );

			h_re [ at ] = re * scale;
			h_im [ at ] = im * scale;

			if ( k > 1e-6f ) {

				x_re [ at ] = im * scale * kx / k;
				x_im [ at ] = -re * scale * kx / k;
				y_re [ at ] = im * scale * ky / k;
				y_im [ at ] = -re * scale * ky / k;

			}

		}

	ocean_fft_2d ( h_re, h_im, n );
	ocean_fft_2d ( x_re, x_im, n );
	ocean_fft_2d ( y_re, y_im, n );
	heights = static_cast < base::list < float >&& > ( h_re );
	shift_x = static_cast < base::list < float >&& > ( x_re );
	shift_y = static_cast < base::list < float >&& > ( y_re );

	return true;

}

bool assets::ocean_mesh ( const ocean_settings& settings, mod_mesh& out ) {

	base::list < float > heights;
	base::list < float > shift_x;
	base::list < float > shift_y;

	out = mod_mesh ( );

	if ( !ocean_field ( settings, heights, shift_x, shift_y ) )
		return false;

	int32_t n = settings.grid;
	int32_t side = n + 1;
	float cell = settings.size / static_cast < float > ( n );

	for ( int32_t j = 0; j < side; j++ )
		for ( int32_t i = 0; i < side; i++ ) {

			size_t at = static_cast < size_t > ( ( j % n ) * n + ( i % n ) );

			out.positions.push ( static_cast < float > ( i ) * cell - settings.size * 0.5f - settings.choppiness * shift_x [ at ] );
			out.positions.push ( static_cast < float > ( j ) * cell - settings.size * 0.5f - settings.choppiness * shift_y [ at ] );
			out.positions.push ( heights [ at ] );
			out.uvs.push ( static_cast < float > ( i ) / static_cast < float > ( n ) );
			out.uvs.push ( static_cast < float > ( j ) / static_cast < float > ( n ) );

		}

	out.normals.fill ( out.positions.size ( ), 0.0f );

	for ( int32_t j = 0; j < side; j++ )
		for ( int32_t i = 0; i < side; i++ ) {

			int32_t left = j * side + base::max ( i - 1, 0 );
			int32_t right = j * side + base::min ( i + 1, n );
			int32_t down = base::max ( j - 1, 0 ) * side + i;
			int32_t up = base::min ( j + 1, n ) * side + i;
			float du [ 3 ];
			float dv [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				du [ k ] = out.positions [ static_cast < size_t > ( right * 3 + k ) ] - out.positions [ static_cast < size_t > ( left * 3 + k ) ];
				dv [ k ] = out.positions [ static_cast < size_t > ( up * 3 + k ) ] - out.positions [ static_cast < size_t > ( down * 3 + k ) ];

			}

			float normal [ 3 ] = { du [ 1 ] * dv [ 2 ] - du [ 2 ] * dv [ 1 ], du [ 2 ] * dv [ 0 ] - du [ 0 ] * dv [ 2 ], du [ 0 ] * dv [ 1 ] - du [ 1 ] * dv [ 0 ] };
			float length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

			for ( int32_t k = 0; k < 3; k++ )
				out.normals [ static_cast < size_t > ( ( j * side + i ) * 3 + k ) ] = length > 1e-12f ? normal [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

		}

	for ( int32_t j = 0; j < n; j++ )
		for ( int32_t i = 0; i < n; i++ ) {

			uint32_t a = static_cast < uint32_t > ( j * side + i );
			uint32_t b = a + 1;
			uint32_t c = a + static_cast < uint32_t > ( side );
			uint32_t d = c + 1;

			out.triangles.push ( a );
			out.triangles.push ( b );
			out.triangles.push ( d );
			out.triangles.push ( a );
			out.triangles.push ( d );
			out.triangles.push ( c );

		}

	return true;

}