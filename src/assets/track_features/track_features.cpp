#include "assets/track_features/track_features.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/utility/utility.h"

void assets::track_from_bgra ( const uint8_t* bgra, int32_t width, int32_t height, track_image& out ) {

	out.width = width;
	out.height = height;
	out.gray.resize_raw ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) );

	for ( size_t i = 0; i < out.gray.size ( ); i++ )
		out.gray [ i ] = ( static_cast < float > ( bgra [ i * 4 ] ) * 0.114f + static_cast < float > ( bgra [ i * 4 + 1 ] ) * 0.587f + static_cast < float > ( bgra [ i * 4 + 2 ] ) * 0.299f ) / 255.0f;

}

void assets::track_build ( const track_image& image, track_pyramid& out ) {

	out.levels [ 0 ] = image;
	out.count = 1;

	for ( int32_t level = 1; level < track_levels; level++ ) {

		const track_image& above = out.levels [ level - 1 ];
		track_image& made = out.levels [ level ];

		if ( above.width < 32 || above.height < 32 )
			break;

		made.width = above.width / 2;
		made.height = above.height / 2;
		made.gray.resize_raw ( static_cast < size_t > ( made.width ) * static_cast < size_t > ( made.height ) );

		for ( int32_t y = 0; y < made.height; y++ )
			for ( int32_t x = 0; x < made.width; x++ ) {

				size_t at = static_cast < size_t > ( y * 2 ) * static_cast < size_t > ( above.width ) + static_cast < size_t > ( x * 2 );

				made.gray [ static_cast < size_t > ( y ) * static_cast < size_t > ( made.width ) + static_cast < size_t > ( x ) ] = ( above.gray [ at ] + above.gray [ at + 1 ] + above.gray [ at + static_cast < size_t > ( above.width ) ] + above.gray [ at + static_cast < size_t > ( above.width ) + 1 ] ) * 0.25f;

			}

		out.count = level + 1;

	}

}

float assets::track_sample ( const track_image& image, float x, float y ) {

	x = base::clamp ( x, 0.0f, static_cast < float > ( image.width - 1 ) );
	y = base::clamp ( y, 0.0f, static_cast < float > ( image.height - 1 ) );

	int32_t x0 = base::min ( static_cast < int32_t > ( x ), image.width - 2 );
	int32_t y0 = base::min ( static_cast < int32_t > ( y ), image.height - 2 );

	x0 = base::max ( x0, 0 );
	y0 = base::max ( y0, 0 );

	float tx = x - static_cast < float > ( x0 );
	float ty = y - static_cast < float > ( y0 );
	const float* row = image.gray.data ( ) + static_cast < size_t > ( y0 ) * static_cast < size_t > ( image.width ) + static_cast < size_t > ( x0 );
	const float* next = row + image.width;

	return ( row [ 0 ] * ( 1.0f - tx ) + row [ 1 ] * tx ) * ( 1.0f - ty ) + ( next [ 0 ] * ( 1.0f - tx ) + next [ 1 ] * tx ) * ty;

}

bool assets::track_masked ( const base::list < track_mask >& masks, int32_t width, int32_t height, float x, float y ) {

	float u = x / static_cast < float > ( base::max ( width, 1 ) );
	float v = y / static_cast < float > ( base::max ( height, 1 ) );

	for ( const track_mask& mask : masks )
		if ( u >= mask.low [ 0 ] && u <= mask.high [ 0 ] && v >= mask.low [ 1 ] && v <= mask.high [ 1 ] )
			return true;

	return false;

}

void assets::track_corners ( const track_image& image, const base::list < track_mask >& masks, int32_t most, float spacing, base::list < track_corner >& out ) {

	int32_t width = image.width;
	int32_t height = image.height;
	int32_t margin = track_window + 3;
	base::list < float > products;
	base::list < float > scores;
	float best = 0.0f;

	out.clear ( );

	if ( width < margin * 3 || height < margin * 3 )
		return;

	products.fill ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 3, 0.0f );
	scores.fill ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ), 0.0f );

	for ( int32_t y = 1; y < height - 1; y++ )
		for ( int32_t x = 1; x < width - 1; x++ ) {

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x );
			float gx = ( image.gray [ at + 1 ] - image.gray [ at - 1 ] ) * 0.5f;
			float gy = ( image.gray [ at + static_cast < size_t > ( width ) ] - image.gray [ at - static_cast < size_t > ( width ) ] ) * 0.5f;

			products [ at * 3 ] = gx * gx;
			products [ at * 3 + 1 ] = gx * gy;
			products [ at * 3 + 2 ] = gy * gy;

		}

	base::list < float > rows;

	rows.fill ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 3, 0.0f );

	for ( int32_t y = 0; y < height; y++ ) {

		float run [ 3 ] = { };

		for ( int32_t x = 0; x < width; x++ ) {

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x );

			for ( int32_t k = 0; k < 3; k++ ) {

				run [ k ] += products [ at * 3 + static_cast < size_t > ( k ) ];

				if ( x >= 7 )
					run [ k ] -= products [ ( at - 7 ) * 3 + static_cast < size_t > ( k ) ];

				if ( x >= 3 )
					rows [ ( at - 3 ) * 3 + static_cast < size_t > ( k ) ] = run [ k ];

			}

		}

	}

	for ( int32_t x = 0; x < width; x++ ) {

		float run [ 3 ] = { };

		for ( int32_t y = 0; y < height; y++ ) {

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x );

			for ( int32_t k = 0; k < 3; k++ ) {

				run [ k ] += rows [ at * 3 + static_cast < size_t > ( k ) ];

				if ( y >= 7 )
					run [ k ] -= rows [ ( at - static_cast < size_t > ( 7 * width ) ) * 3 + static_cast < size_t > ( k ) ];

			}

			if ( y >= 3 ) {

				float a = run [ 0 ];
				float b = run [ 1 ];
				float c = run [ 2 ];
				float least = ( a + c ) * 0.5f - math::sqrt ( ( a - c ) * ( a - c ) * 0.25f + b * b );

				scores [ at - static_cast < size_t > ( 3 * width ) ] = least;
				best = base::max ( best, least );

			}

		}

	}

	base::list < track_corner > found;
	float floor_score = best * 0.02f;

	for ( int32_t y = margin; y < height - margin; y++ )
		for ( int32_t x = margin; x < width - margin; x++ ) {

			size_t at = static_cast < size_t > ( y ) * static_cast < size_t > ( width ) + static_cast < size_t > ( x );
			float score = scores [ at ];

			if ( score <= floor_score || score < scores [ at - 1 ] || score < scores [ at + 1 ] || score < scores [ at - static_cast < size_t > ( width ) ] || score < scores [ at + static_cast < size_t > ( width ) ] )
				continue;

			if ( track_masked ( masks, width, height, static_cast < float > ( x ), static_cast < float > ( y ) ) )
				continue;

			track_corner made;

			made.x = static_cast < float > ( x );
			made.y = static_cast < float > ( y );
			made.score = score;
			found.push ( made );

		}

	base::sort ( found.data ( ), found.count ( ), [ ] ( const track_corner& a, const track_corner& b ) {

		return a.score > b.score;

	} );

	int32_t cells_x = static_cast < int32_t > ( static_cast < float > ( width ) / base::max ( spacing, 2.0f ) ) + 1;
	int32_t cells_y = static_cast < int32_t > ( static_cast < float > ( height ) / base::max ( spacing, 2.0f ) ) + 1;
	base::list < int32_t > grid;

	grid.fill ( static_cast < size_t > ( cells_x ) * static_cast < size_t > ( cells_y ), -1 );

	for ( const track_corner& each : found ) {

		if ( out.count ( ) >= most )
			break;

		int32_t cx = static_cast < int32_t > ( each.x / base::max ( spacing, 2.0f ) );
		int32_t cy = static_cast < int32_t > ( each.y / base::max ( spacing, 2.0f ) );
		bool crowded = false;

		for ( int32_t dy = -1; dy <= 1 && !crowded; dy++ )
			for ( int32_t dx = -1; dx <= 1 && !crowded; dx++ ) {

				int32_t nx = cx + dx;
				int32_t ny = cy + dy;

				if ( nx < 0 || ny < 0 || nx >= cells_x || ny >= cells_y )
					continue;

				int32_t other = grid [ static_cast < size_t > ( ny ) * static_cast < size_t > ( cells_x ) + static_cast < size_t > ( nx ) ];

				if ( other >= 0 ) {

					const track_corner& kept = out [ static_cast < size_t > ( other ) ];

					crowded = ( kept.x - each.x ) * ( kept.x - each.x ) + ( kept.y - each.y ) * ( kept.y - each.y ) < spacing * spacing;

				}

			}

		if ( crowded )
			continue;

		grid [ static_cast < size_t > ( cy ) * static_cast < size_t > ( cells_x ) + static_cast < size_t > ( cx ) ] = out.count ( );
		out.push ( each );

	}

}

bool assets::track_flow ( const track_pyramid& from, const track_pyramid& to, float x, float y, float& out_x, float& out_y ) {

	int32_t levels = base::min ( from.count, to.count );
	float shift_x = 0.0f;
	float shift_y = 0.0f;

	if ( levels < 1 )
		return false;

	for ( int32_t level = levels - 1; level >= 0; level-- ) {

		const track_image& a = from.levels [ level ];
		const track_image& b = to.levels [ level ];
		float scale = 1.0f / static_cast < float > ( 1 << level );
		float px = x * scale;
		float py = y * scale;
		float patch [ ( track_window * 2 + 1 ) * ( track_window * 2 + 1 ) ];
		float slope_x [ ( track_window * 2 + 1 ) * ( track_window * 2 + 1 ) ];
		float slope_y [ ( track_window * 2 + 1 ) * ( track_window * 2 + 1 ) ];
		float gxx = 0.0f;
		float gxy = 0.0f;
		float gyy = 0.0f;
		int32_t slot = 0;

		if ( px < 1.0f || py < 1.0f || px > static_cast < float > ( a.width - 2 ) || py > static_cast < float > ( a.height - 2 ) )
			return false;

		for ( int32_t dy = -track_window; dy <= track_window; dy++ )
			for ( int32_t dx = -track_window; dx <= track_window; dx++ ) {

				float sx = px + static_cast < float > ( dx );
				float sy = py + static_cast < float > ( dy );

				patch [ slot ] = track_sample ( a, sx, sy );
				slope_x [ slot ] = ( track_sample ( a, sx + 1.0f, sy ) - track_sample ( a, sx - 1.0f, sy ) ) * 0.5f;
				slope_y [ slot ] = ( track_sample ( a, sx, sy + 1.0f ) - track_sample ( a, sx, sy - 1.0f ) ) * 0.5f;
				gxx += slope_x [ slot ] * slope_x [ slot ];
				gxy += slope_x [ slot ] * slope_y [ slot ];
				gyy += slope_y [ slot ] * slope_y [ slot ];
				slot++;

			}

		float determinant = gxx * gyy - gxy * gxy;

		if ( determinant < 1e-9f ) {

			if ( level == 0 )
				return false;

			shift_x *= 2.0f;
			shift_y *= 2.0f;

			continue;

		}

		for ( int32_t step = 0; step < track_steps; step++ ) {

			float bx = 0.0f;
			float by = 0.0f;

			slot = 0;

			for ( int32_t dy = -track_window; dy <= track_window; dy++ )
				for ( int32_t dx = -track_window; dx <= track_window; dx++ ) {

					float difference = track_sample ( b, px + shift_x + static_cast < float > ( dx ), py + shift_y + static_cast < float > ( dy ) ) - patch [ slot ];

					bx += difference * slope_x [ slot ];
					by += difference * slope_y [ slot ];
					slot++;

				}

			float move_x = -( gyy * bx - gxy * by ) / determinant;
			float move_y = -( gxx * by - gxy * bx ) / determinant;

			shift_x += move_x;
			shift_y += move_y;

			if ( move_x * move_x + move_y * move_y < 0.0004f )
				break;

		}

		if ( level > 0 ) {

			shift_x *= 2.0f;
			shift_y *= 2.0f;

		}

	}

	out_x = x + shift_x;
	out_y = y + shift_y;

	const track_image& last = to.levels [ 0 ];
	float edge = static_cast < float > ( track_window + 1 );

	return math::finite ( out_x ) && math::finite ( out_y ) && out_x >= edge && out_y >= edge && out_x < static_cast < float > ( last.width ) - edge && out_y < static_cast < float > ( last.height ) - edge;

}

bool assets::track_step ( const track_pyramid& from, const track_pyramid& to, float x, float y, float& out_x, float& out_y ) {

	float back_x = 0.0f;
	float back_y = 0.0f;

	if ( !track_flow ( from, to, x, y, out_x, out_y ) || !track_flow ( to, from, out_x, out_y, back_x, back_y ) )
		return false;

	return ( back_x - x ) * ( back_x - x ) + ( back_y - y ) * ( back_y - y ) <= track_return_limit * track_return_limit;

}