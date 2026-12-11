#include "render/line_art/line_art.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void render::line_art_edges ( const trace_buffers& buffers, const line_art_settings& settings, base::list < uint8_t >& kinds, line_art_report& report ) {

	int32_t width = buffers.width;
	int32_t height = buffers.height;
	size_t pixels = static_cast < size_t > ( width ) * static_cast < size_t > ( height );
	bool has_ids = buffers.ids.count ( ) == static_cast < int32_t > ( pixels );
	const base::list < float >& faces = buffers.facets.count ( ) == static_cast < int32_t > ( pixels * 3 ) ? buffers.facets : buffers.normal;
	float crease_cos = math::cos ( base::clamp ( settings.crease_angle, 1.0f, 179.0f ) * 0.0174532925f );

	report = line_art_report ( );
	kinds.clear ( );
	kinds.fill ( pixels, 0 );

	if ( buffers.depth.count ( ) != static_cast < int32_t > ( pixels ) || buffers.normal.count ( ) != static_cast < int32_t > ( pixels * 3 ) )
		return;

	auto solid = [ & ] ( size_t at ) {

		return buffers.depth [ at ] > 0.0f && ( !has_ids || buffers.ids [ at ] >= 0 );

	};

	auto mark = [ & ] ( size_t at, uint8_t kind ) {

		if ( !kinds [ at ] )
			kinds [ at ] = kind;

	};

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ ) {

			size_t p = static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x );

			for ( int32_t side = 0; side < 4; side++ ) {

				int32_t qx = x + ( side == 0 || side == 2 ? 1 : ( side == 3 ? -1 : 0 ) );
				int32_t qy = y + ( side == 0 ? 0 : 1 );
				bool diagonal = side >= 2;

				if ( qx < 0 )
					continue;

				if ( qx >= width || qy >= height )
					continue;

				size_t q = static_cast < size_t > ( qy ) * static_cast < size_t > ( width ) + static_cast < size_t > ( qx );
				bool sp = solid ( p );
				bool sq = solid ( q );

				if ( !sp && !sq )
					continue;

				if ( sp != sq ) {

					if ( settings.silhouette )
						mark ( sp ? p : q, 1 );

					continue;

				}

				float dp = buffers.depth [ p ];
				float dq = buffers.depth [ q ];

				if ( math::abs ( dp - dq ) > settings.depth_gap * base::min ( dp, dq ) * ( diagonal ? 1.41f : 1.0f ) ) {

					if ( settings.silhouette )
						mark ( dp < dq ? p : q, 1 );

					continue;

				}

				if ( diagonal )
					continue;

				if ( has_ids && buffers.ids [ p ] != buffers.ids [ q ] ) {

					if ( settings.border )
						mark ( p, 3 );

					continue;

				}

				if ( !settings.crease )
					continue;

				const float* np = faces.data ( ) + p * 3;
				const float* nq = faces.data ( ) + q * 3;
				float lp = math::sqrt ( np [ 0 ] * np [ 0 ] + np [ 1 ] * np [ 1 ] + np [ 2 ] * np [ 2 ] );
				float lq = math::sqrt ( nq [ 0 ] * nq [ 0 ] + nq [ 1 ] * nq [ 1 ] + nq [ 2 ] * nq [ 2 ] );

				if ( lp < 1e-4f || lq < 1e-4f )
					continue;

				if ( ( np [ 0 ] * nq [ 0 ] + np [ 1 ] * nq [ 1 ] + np [ 2 ] * nq [ 2 ] ) / ( lp * lq ) < crease_cos )
					mark ( p, 2 );

			}

		}

	for ( uint8_t kind : kinds ) {

		report.silhouette += kind == 1 ? 1 : 0;
		report.crease += kind == 2 ? 1 : 0;
		report.border += kind == 3 ? 1 : 0;

	}

}

void render::line_art_cover ( int32_t width, int32_t height, const base::list < uint8_t >& kinds, float thickness, base::list < float >& cover ) {

	size_t pixels = static_cast < size_t > ( width ) * static_cast < size_t > ( height );
	float radius = base::clamp ( thickness, 0.5f, line_art_thickest ) * 0.5f;
	int32_t reach = static_cast < int32_t > ( math::ceil ( radius + 1.0f ) );

	cover.clear ( );
	cover.fill ( pixels, 0.0f );

	for ( int32_t y = 0; y < height; y++ )
		for ( int32_t x = 0; x < width; x++ ) {

			if ( !kinds [ static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x ) ] )
				continue;

			for ( int32_t dy = -reach; dy <= reach; dy++ )
				for ( int32_t dx = -reach; dx <= reach; dx++ ) {

					int32_t tx = x + dx;
					int32_t ty = y + dy;

					if ( tx < 0 || ty < 0 || tx >= width || ty >= height )
						continue;

					float distance = math::sqrt ( static_cast < float > ( dx * dx + dy * dy ) );
					float amount = base::clamp ( radius + 0.5f - distance, 0.0f, 1.0f );
					float& slot = cover [ static_cast < size_t > ( ty ) * static_cast < size_t > ( width ) + static_cast < size_t > ( tx ) ];

					slot = base::max ( slot, amount );

				}

		}

}

bool render::line_art_pixels ( const trace_buffers& buffers, const line_art_settings& settings, base::list < uint8_t >& bgra, line_art_report& report ) {

	size_t pixels = static_cast < size_t > ( buffers.width ) * static_cast < size_t > ( buffers.height );

	if ( bgra.count ( ) != static_cast < int32_t > ( pixels * 4 ) )
		return false;

	base::list < uint8_t > kinds;
	base::list < float > cover;

	line_art_edges ( buffers, settings, kinds, report );
	line_art_cover ( buffers.width, buffers.height, kinds, settings.thickness, cover );

	float paper = base::clamp ( settings.paper, 0.0f, 1.0f );
	float ink [ 3 ] = { settings.color [ 2 ], settings.color [ 1 ], settings.color [ 0 ] };

	for ( size_t i = 0; i < pixels; i++ ) {

		float amount = cover [ i ];

		report.inked += amount > 0.5f ? 1 : 0;

		for ( int32_t k = 0; k < 3; k++ ) {

			float value = static_cast < float > ( bgra [ i * 4 + static_cast < size_t > ( k ) ] ) / 255.0f;

			value += ( 1.0f - value ) * paper;
			value += ( base::clamp ( ink [ k ], 0.0f, 1.0f ) - value ) * amount;
			bgra [ i * 4 + static_cast < size_t > ( k ) ] = static_cast < uint8_t > ( base::clamp ( value, 0.0f, 1.0f ) * 255.0f + 0.5f );

		}

	}

	return true;

}

bool render::line_art_linear ( trace_buffers& buffers, const line_art_settings& settings, line_art_report& report ) {

	size_t pixels = static_cast < size_t > ( buffers.width ) * static_cast < size_t > ( buffers.height );

	if ( buffers.color.count ( ) != static_cast < int32_t > ( pixels * 3 ) )
		return false;

	base::list < uint8_t > kinds;
	base::list < float > cover;

	line_art_edges ( buffers, settings, kinds, report );
	line_art_cover ( buffers.width, buffers.height, kinds, settings.thickness, cover );

	float paper = base::clamp ( settings.paper, 0.0f, 1.0f );

	for ( size_t i = 0; i < pixels; i++ )
		for ( int32_t k = 0; k < 3; k++ ) {

			float& value = buffers.color [ i * 3 + static_cast < size_t > ( k ) ];
			float ink = base::clamp ( settings.color [ k ], 0.0f, 1.0f );

			value += ( 1.0f - value ) * paper;
			value += ( ink * ink - value ) * cover [ i ];

		}

	return true;

}