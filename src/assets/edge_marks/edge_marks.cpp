#include "assets/edge_marks/edge_marks.h"
#include "base/math/math.h"

int32_t assets::find_edge_mark ( const base::list < float >& marks, const float* a, const float* b ) {

	auto close_to = [ ] ( const float* p, const float* q ) {

		return math::abs ( p [ 0 ] - q [ 0 ] ) <= edge_mark_tolerance && math::abs ( p [ 1 ] - q [ 1 ] ) <= edge_mark_tolerance && math::abs ( p [ 2 ] - q [ 2 ] ) <= edge_mark_tolerance;

	};

	for ( int32_t m = 0; m + edge_mark_stride <= marks.count ( ); m += edge_mark_stride ) {

		const float* first = marks.data ( ) + m;
		const float* second = first + 3;

		if ( ( close_to ( first, a ) && close_to ( second, b ) ) || ( close_to ( first, b ) && close_to ( second, a ) ) )
			return m / edge_mark_stride;

	}

	return -1;

}

float assets::edge_mark_value ( const base::list < float >& marks, const float* a, const float* b, int32_t slot ) {

	if ( marks.empty ( ) )
		return 0.0f;

	int32_t found = find_edge_mark ( marks, a, b );

	return found >= 0 ? marks [ static_cast < size_t > ( found * edge_mark_stride + slot ) ] : 0.0f;

}

void assets::set_edge_mark ( base::list < float >& marks, const float* a, const float* b, int32_t slot, float value ) {

	int32_t found = find_edge_mark ( marks, a, b );
	float clamped = base::clamp ( value, 0.0f, 1.0f );

	if ( found < 0 ) {

		if ( clamped <= 0.0f )
			return;

		for ( int32_t k = 0; k < 3; k++ )
			marks.push ( a [ k ] );

		for ( int32_t k = 0; k < 3; k++ )
			marks.push ( b [ k ] );

		marks.push ( slot == edge_mark_crease ? clamped : 0.0f );
		marks.push ( slot == edge_mark_bevel ? clamped : 0.0f );

		return;

	}

	size_t at = static_cast < size_t > ( found * edge_mark_stride );

	marks [ at + static_cast < size_t > ( slot ) ] = clamped;

	if ( marks [ at + edge_mark_crease ] > 0.0f || marks [ at + edge_mark_bevel ] > 0.0f )
		return;

	for ( int32_t k = edge_mark_stride - 1; k >= 0; k-- )
		marks.remove_at ( at + static_cast < size_t > ( k ) );

}

int32_t assets::count_edge_marks ( const base::list < float >& marks, int32_t slot ) {

	int32_t count = 0;

	for ( int32_t m = 0; m + edge_mark_stride <= marks.count ( ); m += edge_mark_stride )
		count += marks [ static_cast < size_t > ( m + slot ) ] > 0.0f ? 1 : 0;

	return count;

}

bool assets::any_edge_mark ( const base::list < float >& marks, int32_t slot ) {

	return count_edge_marks ( marks, slot ) > 0;

}