#include "assets/generators/curve_mesh/curve_mesh.h"
#include "assets/modifiers/basic/basic.h"
#include "base/math/math.h"

float assets::bspline_basis ( int32_t i, int32_t degree, float t, const float* knots ) {

	if ( degree == 0 )
		return ( t >= knots [ i ] && t < knots [ i + 1 ] ) || ( t == knots [ i + 1 ] && t >= 1.0f && knots [ i ] < knots [ i + 1 ] ) ? 1.0f : 0.0f;

	float left = knots [ i + degree ] - knots [ i ];
	float right = knots [ i + degree + 1 ] - knots [ i + 1 ];
	float a = left > 1e-9f ? ( t - knots [ i ] ) / left * bspline_basis ( i, degree - 1, t, knots ) : 0.0f;
	float b = right > 1e-9f ? ( knots [ i + degree + 1 ] - t ) / right * bspline_basis ( i + 1, degree - 1, t, knots ) : 0.0f;

	return a + b;

}

void assets::bspline_point ( const base::list < float >& points, int32_t degree, float t, float* out ) {

	int32_t count = points.count ( ) / 3;
	int32_t p = base::clamp ( degree, 1, count - 1 );
	base::list < float > knot_list;
	int32_t knot_count = count + p + 1;

	for ( int32_t k = 0; k < knot_count; k++ )
		knot_list.push ( k <= p ? 0.0f : k >= count ? 1.0f : static_cast < float > ( k - p ) / static_cast < float > ( count - p ) );

	const float* knots = knot_list.data ( );

	out [ 0 ] = out [ 1 ] = out [ 2 ] = 0.0f;
	t = base::clamp ( t, 0.0f, 1.0f );

	float total = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		float w = bspline_basis ( i, p, t, knots );

		total += w;

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] += points [ static_cast < size_t > ( i * 3 + k ) ] * w;

	}

	for ( int32_t k = 0; total > 1e-9f && k < 3; k++ )
		out [ k ] /= total;

}

void assets::bezier_polyline ( const base::list < float >& knots, bool closed, int32_t resolution, base::list < float >& out ) {

	out.clear ( );

	int32_t count = base::min ( knots.count ( ) / 9, curve_point_limit );

	if ( count < 2 )
		return;

	resolution = base::clamp ( resolution, 1, 64 );

	int32_t segments = closed ? count : count - 1;

	for ( int32_t s = 0; s < segments; s++ ) {

		const float* a = knots.data ( ) + static_cast < size_t > ( s ) * 9;
		const float* b = knots.data ( ) + static_cast < size_t > ( ( s + 1 ) % count ) * 9;
		const float* p0 = a + 3;
		const float* p1 = a + 6;
		const float* p2 = b;
		const float* p3 = b + 3;
		bool last = !closed && s == segments - 1;

		for ( int32_t r = 0; r < resolution + ( last ? 1 : 0 ); r++ ) {

			float t = static_cast < float > ( r ) / static_cast < float > ( resolution );
			float u = 1.0f - t;

			for ( int32_t k = 0; k < 3; k++ )
				out.push ( u * u * u * p0 [ k ] + 3.0f * u * u * t * p1 [ k ] + 3.0f * u * t * t * p2 [ k ] + t * t * t * p3 [ k ] );

		}

	}

}

void assets::bezier_from_anchors ( const base::list < float >& anchors, bool closed, base::list < float >& out ) {

	out.clear ( );

	int32_t count = anchors.count ( ) / 3;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t before = closed ? ( i - 1 + count ) % count : base::max ( i - 1, 0 );
		int32_t after = closed ? ( i + 1 ) % count : base::min ( i + 1, count - 1 );
		const float* p = anchors.data ( ) + static_cast < size_t > ( i ) * 3;
		const float* l = anchors.data ( ) + static_cast < size_t > ( before ) * 3;
		const float* r = anchors.data ( ) + static_cast < size_t > ( after ) * 3;

		for ( int32_t k = 0; k < 3; k++ )
			out.push ( p [ k ] - ( r [ k ] - l [ k ] ) / 6.0f );

		for ( int32_t k = 0; k < 3; k++ )
			out.push ( p [ k ] );

		for ( int32_t k = 0; k < 3; k++ )
			out.push ( p [ k ] + ( r [ k ] - l [ k ] ) / 6.0f );

	}

}
void assets::curve_samples ( const base::list < float >& points, bool closed, bool spline, int32_t resolution, base::list < float >& out ) {

	out.clear ( );

	int32_t count = base::min ( points.count ( ) / 3, curve_point_limit );

	if ( count < 2 )
		return;

	resolution = base::clamp ( resolution, 1, 64 );

	if ( spline && !closed ) {

		int32_t total = ( count - 1 ) * resolution;

		for ( int32_t s = 0; s <= total; s++ ) {

			float p [ 3 ];

			bspline_point ( points, 3, static_cast < float > ( s ) / static_cast < float > ( total ), p );

			for ( int32_t k = 0; k < 3; k++ )
				out.push ( p [ k ] );

		}

		return;

	}

	int32_t segments = closed ? count : count - 1;

	auto at = [ & ] ( int32_t i ) {

		if ( closed )
			i = ( i % count + count ) % count;
		else
			i = base::clamp ( i, 0, count - 1 );

		return points.data ( ) + i * 3;

	};

	for ( int32_t s = 0; s < segments; s++ )
		for ( int32_t r = 0; r < resolution || ( !closed && s == segments - 1 && r == resolution ); r++ ) {

			float t = static_cast < float > ( r ) / static_cast < float > ( resolution );
			const float* p0 = at ( s - 1 );
			const float* p1 = at ( s );
			const float* p2 = at ( s + 1 );
			const float* p3 = at ( s + 2 );
			float t2 = t * t;
			float t3 = t2 * t;

			for ( int32_t k = 0; k < 3; k++ )
				out.push ( 0.5f * ( 2.0f * p1 [ k ] + ( -p0 [ k ] + p2 [ k ] ) * t + ( 2.0f * p0 [ k ] - 5.0f * p1 [ k ] + 4.0f * p2 [ k ] - p3 [ k ] ) * t2 + ( -p0 [ k ] + 3.0f * p1 [ k ] - 3.0f * p2 [ k ] + p3 [ k ] ) * t3 ) );

			if ( r == resolution )
				break;

		}

}

bool assets::curve_tube ( const base::list < float >& points, float radius, int32_t sides, int32_t resolution, bool closed, bool spline, float taper, mod_mesh& out ) {

	out = mod_mesh ( );

	base::list < float > path;

	curve_samples ( points, closed, spline, resolution, path );

	int32_t count = path.count ( ) / 3;

	if ( count < 2 )
		return false;

	sides = base::clamp ( sides, 2, 64 );

	float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };

	for ( int32_t i = 0; i < count; i++ ) {

		const float* p = path.data ( ) + i * 3;
		const float* a = path.data ( ) + base::max ( i - 1, 0 ) * 3;
		const float* b = path.data ( ) + base::min ( i + 1, count - 1 ) * 3;

		if ( closed ) {

			a = path.data ( ) + ( ( i - 1 + count ) % count ) * 3;
			b = path.data ( ) + ( ( i + 1 ) % count ) * 3;

		}

		float tangent [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float length = math::sqrt ( tangent [ 0 ] * tangent [ 0 ] + tangent [ 1 ] * tangent [ 1 ] + tangent [ 2 ] * tangent [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			tangent [ k ] /= base::max ( length, 1e-9f );

		if ( i == 0 ) {

			float helper [ 3 ] = { math::abs ( tangent [ 2 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f, math::abs ( tangent [ 2 ] ) < 0.9f ? 1.0f : 0.0f };
			float side [ 3 ] = { helper [ 1 ] * tangent [ 2 ] - helper [ 2 ] * tangent [ 1 ], helper [ 2 ] * tangent [ 0 ] - helper [ 0 ] * tangent [ 2 ], helper [ 0 ] * tangent [ 1 ] - helper [ 1 ] * tangent [ 0 ] };

			normal [ 0 ] = tangent [ 1 ] * side [ 2 ] - tangent [ 2 ] * side [ 1 ];
			normal [ 1 ] = tangent [ 2 ] * side [ 0 ] - tangent [ 0 ] * side [ 2 ];
			normal [ 2 ] = tangent [ 0 ] * side [ 1 ] - tangent [ 1 ] * side [ 0 ];

		} else {

			float along = normal [ 0 ] * tangent [ 0 ] + normal [ 1 ] * tangent [ 1 ] + normal [ 2 ] * tangent [ 2 ];

			for ( int32_t k = 0; k < 3; k++ )
				normal [ k ] -= tangent [ k ] * along;

		}

		float normal_length = math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			normal [ k ] /= base::max ( normal_length, 1e-9f );

		float binormal [ 3 ] = { tangent [ 1 ] * normal [ 2 ] - tangent [ 2 ] * normal [ 1 ], tangent [ 2 ] * normal [ 0 ] - tangent [ 0 ] * normal [ 2 ], tangent [ 0 ] * normal [ 1 ] - tangent [ 1 ] * normal [ 0 ] };
		float share = count > 1 ? static_cast < float > ( i ) / static_cast < float > ( count - 1 ) : 0.0f;
		float here = radius * ( 1.0f + ( taper - 1.0f ) * share );

		for ( int32_t s = 0; s < sides; s++ ) {

			float angle = 6.2831853f * static_cast < float > ( s ) / static_cast < float > ( sides );
			float c = math::cos ( angle );
			float n = math::sin ( angle );

			for ( int32_t k = 0; k < 3; k++ ) {

				float direction = normal [ k ] * c + binormal [ k ] * n;

				out.positions.push ( p [ k ] + direction * here );
				out.normals.push ( direction );

			}

			out.uvs.push ( static_cast < float > ( s ) / static_cast < float > ( sides ) );
			out.uvs.push ( share );

		}

	}

	int32_t rings = closed ? count : count - 1;

	for ( int32_t i = 0; i < rings; i++ )
		for ( int32_t s = 0; s < sides; s++ ) {

			uint32_t a = static_cast < uint32_t > ( i * sides + s );
			uint32_t b = static_cast < uint32_t > ( i * sides + ( s + 1 ) % sides );
			uint32_t c = static_cast < uint32_t > ( ( ( i + 1 ) % count ) * sides + s );
			uint32_t d = static_cast < uint32_t > ( ( ( i + 1 ) % count ) * sides + ( s + 1 ) % sides );

			out.triangles.push ( a );
			out.triangles.push ( b );
			out.triangles.push ( d );
			out.triangles.push ( a );
			out.triangles.push ( d );
			out.triangles.push ( c );

		}

	if ( !closed ) {

		for ( int32_t end = 0; end < 2; end++ ) {

			int32_t ring = end ? count - 1 : 0;
			uint32_t center = static_cast < uint32_t > ( out.positions.count ( ) / 3 );
			const float* p = path.data ( ) + ring * 3;

			for ( int32_t k = 0; k < 3; k++ ) {

				out.positions.push ( p [ k ] );
				out.normals.push ( 0.0f );

			}

			out.uvs.push ( 0.5f );
			out.uvs.push ( end ? 1.0f : 0.0f );

			for ( int32_t s = 0; s < sides; s++ ) {

				uint32_t a = static_cast < uint32_t > ( ring * sides + s );
				uint32_t b = static_cast < uint32_t > ( ring * sides + ( s + 1 ) % sides );

				out.triangles.push ( center );
				out.triangles.push ( end ? a : b );
				out.triangles.push ( end ? b : a );

			}

		}

		mesh_normals ( out );

	}

	return true;

}

bool assets::nurbs_surface ( const base::list < float >& grid, const base::list < float >& weights, int32_t columns, int32_t rows, int32_t degree, int32_t resolution, mod_mesh& out ) {

	out = mod_mesh ( );

	if ( columns < 2 || rows < 2 || grid.count ( ) < columns * rows * 3 )
		return false;

	int32_t du = base::clamp ( degree, 1, columns - 1 );
	int32_t dv = base::clamp ( degree, 1, rows - 1 );
	float knots_u [ 72 ];
	float knots_v [ 72 ];

	columns = base::min ( columns, 64 );
	rows = base::min ( rows, 64 );
	resolution = base::clamp ( resolution, 2, 128 );

	for ( int32_t k = 0; k < columns + du + 1; k++ )
		knots_u [ k ] = k <= du ? 0.0f : k >= columns ? 1.0f : static_cast < float > ( k - du ) / static_cast < float > ( columns - du );

	for ( int32_t k = 0; k < rows + dv + 1; k++ )
		knots_v [ k ] = k <= dv ? 0.0f : k >= rows ? 1.0f : static_cast < float > ( k - dv ) / static_cast < float > ( rows - dv );

	for ( int32_t j = 0; j <= resolution; j++ )
		for ( int32_t i = 0; i <= resolution; i++ ) {

			float u = static_cast < float > ( i ) / static_cast < float > ( resolution );
			float v = static_cast < float > ( j ) / static_cast < float > ( resolution );
			float point [ 3 ] = { };
			float total = 0.0f;

			for ( int32_t b = 0; b < rows; b++ ) {

				float nv = bspline_basis ( b, dv, v, knots_v );

				if ( nv == 0.0f )
					continue;

				for ( int32_t a = 0; a < columns; a++ ) {

					float nu = bspline_basis ( a, du, u, knots_u );
					int32_t index = b * columns + a;
					float w = nu * nv * ( index < weights.count ( ) ? weights [ static_cast < size_t > ( index ) ] : 1.0f );

					if ( w == 0.0f )
						continue;

					total += w;

					for ( int32_t k = 0; k < 3; k++ )
						point [ k ] += grid [ static_cast < size_t > ( index * 3 + k ) ] * w;

				}

			}

			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( total > 1e-9f ? point [ k ] / total : 0.0f );

			out.uvs.push ( u );
			out.uvs.push ( v );

		}

	int32_t side = resolution + 1;

	for ( int32_t j = 0; j < resolution; j++ )
		for ( int32_t i = 0; i < resolution; i++ ) {

			uint32_t a = static_cast < uint32_t > ( j * side + i );

			out.triangles.push ( a );
			out.triangles.push ( a + 1 );
			out.triangles.push ( a + static_cast < uint32_t > ( side ) + 1 );
			out.triangles.push ( a );
			out.triangles.push ( a + static_cast < uint32_t > ( side ) + 1 );
			out.triangles.push ( a + static_cast < uint32_t > ( side ) );

		}

	mesh_normals ( out );

	return true;

}