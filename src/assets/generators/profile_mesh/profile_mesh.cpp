#include "assets/generators/profile_mesh/profile_mesh.h"
#include "assets/fracture/fracture.h"
#include "assets/modifiers/basic/basic.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

const wchar_t* const assets::profile_shape_names [ profile_shape_count ] = { L"square", L"star", L"diamond", L"gear", L"half" };

bool assets::profile_shape ( const wchar_t* name, base::list < float >& out ) {

	out.clear ( );

	if ( !name || !*name )
		return false;

	auto point = [ & ] ( float x, float y ) {

		out.push ( x );
		out.push ( y );

	};

	if ( base::same_text ( name, L"square" ) ) {

		point ( -1.0f, -1.0f );
		point ( 1.0f, -1.0f );
		point ( 1.0f, 1.0f );
		point ( -1.0f, 1.0f );

	} else if ( base::same_text ( name, L"diamond" ) ) {

		point ( 0.0f, -1.0f );
		point ( 1.0f, 0.0f );
		point ( 0.0f, 1.0f );
		point ( -1.0f, 0.0f );

	} else if ( base::same_text ( name, L"star" ) ) {

		for ( int32_t i = 0; i < 10; i++ ) {

			float angle = 6.2831853f * static_cast < float > ( i ) / 10.0f + 1.5707963f;
			float reach = i % 2 ? 0.45f : 1.0f;

			point ( math::cos ( angle ) * reach, math::sin ( angle ) * reach );

		}

	} else if ( base::same_text ( name, L"gear" ) ) {

		for ( int32_t i = 0; i < 48; i++ ) {

			float angle = 6.2831853f * static_cast < float > ( i ) / 48.0f;
			float reach = ( i / 3 ) % 2 ? 0.78f : 1.0f;

			point ( math::cos ( angle ) * reach, math::sin ( angle ) * reach );

		}

	} else if ( base::same_text ( name, L"half" ) ) {

		for ( int32_t i = 0; i <= 12; i++ ) {

			float angle = 3.1415927f * static_cast < float > ( i ) / 12.0f;

			point ( math::cos ( angle ), math::sin ( angle ) );

		}

	} else
		return false;

	return true;

}

void assets::path_frames ( const base::list < float >& path, bool closed, base::list < float >& tangents, base::list < float >& normals, base::list < float >& binormals ) {

	int32_t count = path.count ( ) / 3;
	float normal [ 3 ] = { 0.0f, 0.0f, 1.0f };

	tangents.clear ( );
	normals.clear ( );
	binormals.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		const float* a = path.data ( ) + ( closed ? ( i - 1 + count ) % count : base::max ( i - 1, 0 ) ) * 3;
		const float* b = path.data ( ) + ( closed ? ( i + 1 ) % count : base::min ( i + 1, count - 1 ) ) * 3;
		float tangent [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float length = base::max ( math::sqrt ( tangent [ 0 ] * tangent [ 0 ] + tangent [ 1 ] * tangent [ 1 ] + tangent [ 2 ] * tangent [ 2 ] ), 1e-9f );

		for ( int32_t k = 0; k < 3; k++ )
			tangent [ k ] /= length;

		if ( i == 0 ) {

			float up [ 3 ] = { 0.0f, 0.0f, 1.0f };
			float along = tangent [ 2 ];

			if ( math::abs ( along ) > 0.95f ) {

				up [ 0 ] = 1.0f;
				up [ 2 ] = 0.0f;
				along = tangent [ 0 ];

			}

			for ( int32_t k = 0; k < 3; k++ )
				normal [ k ] = up [ k ] - tangent [ k ] * along;

		} else {

			float along = normal [ 0 ] * tangent [ 0 ] + normal [ 1 ] * tangent [ 1 ] + normal [ 2 ] * tangent [ 2 ];

			for ( int32_t k = 0; k < 3; k++ )
				normal [ k ] -= tangent [ k ] * along;

		}

		float size = base::max ( math::sqrt ( normal [ 0 ] * normal [ 0 ] + normal [ 1 ] * normal [ 1 ] + normal [ 2 ] * normal [ 2 ] ), 1e-9f );

		for ( int32_t k = 0; k < 3; k++ )
			normal [ k ] /= size;

		float binormal [ 3 ] = { tangent [ 1 ] * normal [ 2 ] - tangent [ 2 ] * normal [ 1 ], tangent [ 2 ] * normal [ 0 ] - tangent [ 0 ] * normal [ 2 ], tangent [ 0 ] * normal [ 1 ] - tangent [ 1 ] * normal [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ ) {

			tangents.push ( tangent [ k ] );
			normals.push ( normal [ k ] );
			binormals.push ( binormal [ k ] );

		}

	}

}

bool assets::curve_sweep ( const base::list < float >& path, const base::list < float >& profile, bool closed, float scale, float taper, mod_mesh& out ) {

	out = mod_mesh ( );

	int32_t count = path.count ( ) / 3;
	int32_t corners = profile.count ( ) / 2;

	if ( count < 2 || corners < 2 )
		return false;

	base::list < float > tangents;
	base::list < float > normals;
	base::list < float > binormals;

	path_frames ( path, closed, tangents, normals, binormals );

	for ( int32_t i = 0; i < count; i++ ) {

		float share = static_cast < float > ( i ) / static_cast < float > ( count - 1 );
		float here = scale * ( 1.0f + ( taper - 1.0f ) * share );

		for ( int32_t c = 0; c < corners; c++ ) {

			float x = profile [ static_cast < size_t > ( c * 2 ) ];
			float y = profile [ static_cast < size_t > ( c * 2 + 1 ) ];

			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( path [ static_cast < size_t > ( i * 3 + k ) ] + ( normals [ static_cast < size_t > ( i * 3 + k ) ] * x + binormals [ static_cast < size_t > ( i * 3 + k ) ] * y ) * here );

			out.uvs.push ( static_cast < float > ( c ) / static_cast < float > ( corners ) );
			out.uvs.push ( share );

		}

	}

	int32_t rings = closed ? count : count - 1;

	for ( int32_t i = 0; i < rings; i++ )
		for ( int32_t c = 0; c < corners; c++ ) {

			uint32_t a = static_cast < uint32_t > ( i * corners + c );
			uint32_t b = static_cast < uint32_t > ( i * corners + ( c + 1 ) % corners );
			uint32_t d = static_cast < uint32_t > ( ( ( i + 1 ) % count ) * corners + ( c + 1 ) % corners );
			uint32_t e = static_cast < uint32_t > ( ( ( i + 1 ) % count ) * corners + c );

			out.triangles.push ( a );
			out.triangles.push ( b );
			out.triangles.push ( d );
			out.triangles.push ( a );
			out.triangles.push ( d );
			out.triangles.push ( e );

		}

	if ( !closed && corners >= 3 ) {

		base::list < int32_t > ears;
		float area = 0.0f;

		for ( int32_t c = 0; c < corners; c++ ) {

			int32_t next = ( c + 1 ) % corners;

			area += profile [ static_cast < size_t > ( c * 2 ) ] * profile [ static_cast < size_t > ( next * 2 + 1 ) ] - profile [ static_cast < size_t > ( next * 2 ) ] * profile [ static_cast < size_t > ( c * 2 + 1 ) ];

		}

		if ( area >= 0.0f )
			ear_clip ( profile, ears );
		else {

			base::list < float > flipped;

			for ( int32_t c = corners - 1; c >= 0; c-- ) {

				flipped.push ( profile [ static_cast < size_t > ( c * 2 ) ] );
				flipped.push ( profile [ static_cast < size_t > ( c * 2 + 1 ) ] );

			}

			ear_clip ( flipped, ears );

			for ( int32_t& ear : ears )
				ear = corners - 1 - ear;

		}

		for ( int32_t end = 0; end < 2; end++ ) {

			uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );
			int32_t ring = end ? count - 1 : 0;

			for ( int32_t c = 0; c < corners; c++ ) {

				for ( int32_t k = 0; k < 3; k++ )
					out.positions.push ( out.positions [ static_cast < size_t > ( ( ring * corners + c ) * 3 + k ) ] );

				out.uvs.push ( profile [ static_cast < size_t > ( c * 2 ) ] * 0.5f + 0.5f );
				out.uvs.push ( profile [ static_cast < size_t > ( c * 2 + 1 ) ] * 0.5f + 0.5f );

			}

			for ( int32_t t = 0; t + 2 < ears.count ( ); t += 3 ) {

				out.triangles.push ( first + static_cast < uint32_t > ( ears [ static_cast < size_t > ( t ) ] ) );
				out.triangles.push ( first + static_cast < uint32_t > ( ears [ static_cast < size_t > ( end ? t + 1 : t + 2 ) ] ) );
				out.triangles.push ( first + static_cast < uint32_t > ( ears [ static_cast < size_t > ( end ? t + 2 : t + 1 ) ] ) );

			}

		}

	}

	mesh_normals ( out );

	return true;

}