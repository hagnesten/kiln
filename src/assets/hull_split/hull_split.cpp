#include "assets/hull_split/hull_split.h"
#include "base/math/math.h"

int32_t assets::hull_half_edges ( const float* points, int32_t count ) {

	hull_result hull;

	if ( !build_hull ( points, count, hull ) )
		return -1;

	prepare_hull ( points, hull );

	int32_t total = 0;

	for ( const hull_face& face : hull.faces )
		total += face.corners.count ( );

	return total;

}

bool assets::hull_fits ( const float* points, int32_t count ) {

	hull_result hull;
	hull_mesh mesh;

	if ( !build_hull ( points, count, hull ) )
		return false;

	prepare_hull ( points, hull );

	return build_hull_mesh ( points, hull, mesh );

}

bool assets::clip_hull_points ( const float* points, int32_t count, const double* normal, double offset, base::list < float >& below, base::list < float >& above ) {

	below.clear ( );
	above.clear ( );

	hull_result hull;

	if ( !build_hull ( points, count, hull ) )
		return false;

	double epsilon = hull_epsilon ( points, count );
	auto distance = [ & ] ( int32_t point ) {

		return static_cast < double > ( points [ point * 3 ] ) * normal [ 0 ] + static_cast < double > ( points [ point * 3 + 1 ] ) * normal [ 1 ] + static_cast < double > ( points [ point * 3 + 2 ] ) * normal [ 2 ] - offset;

	};

	auto push = [ & ] ( base::list < float >& side, const float* value ) {

		for ( int32_t k = 0; k < 3; k++ )
			side.push ( value [ k ] );

	};

	for ( int32_t point : hull.used ) {

		double d = distance ( point );

		if ( d <= epsilon )
			push ( below, points + point * 3 );

		if ( d >= -epsilon )
			push ( above, points + point * 3 );

	}

	for ( const hull_face& face : hull.faces ) {

		int32_t n = face.corners.count ( );

		for ( int32_t i = 0; i < n; i++ ) {

			int32_t a = face.corners [ static_cast < size_t > ( i ) ];
			int32_t b = face.corners [ static_cast < size_t > ( ( i + 1 ) % n ) ];

			if ( a > b )
				continue;

			double da = distance ( a );
			double db = distance ( b );

			if ( !( ( da < -epsilon && db > epsilon ) || ( da > epsilon && db < -epsilon ) ) )
				continue;

			double t = da / ( da - db );
			float cut [ 3 ];

			for ( int32_t k = 0; k < 3; k++ )
				cut [ k ] = static_cast < float > ( static_cast < double > ( points [ a * 3 + k ] ) + t * ( static_cast < double > ( points [ b * 3 + k ] ) - static_cast < double > ( points [ a * 3 + k ] ) ) );

			push ( below, cut );
			push ( above, cut );

		}

	}

	return below.count ( ) >= 12 && above.count ( ) >= 12 && below.count ( ) < count * 3 + 3 * 256 && above.count ( ) < count * 3 + 3 * 256;

}

bool assets::split_hull ( const float* points, int32_t count, base::list < hull_piece >& pieces, int32_t depth ) {

	if ( hull_fits ( points, count ) ) {

		hull_piece& piece = pieces.emplace ( );

		for ( int32_t k = 0; k < count * 3; k++ )
			piece.points.push ( points [ k ] );

		return true;

	}

	if ( depth >= hull_split_depth )
		return false;

	hull_result hull;

	if ( !build_hull ( points, count, hull ) || hull.used.count ( ) < 4 )
		return false;

	double low [ 3 ] = { 1e300, 1e300, 1e300 };
	double high [ 3 ] = { -1e300, -1e300, -1e300 };
	double mean [ 3 ] = { };

	for ( int32_t point : hull.used )
		for ( int32_t k = 0; k < 3; k++ ) {

			double value = points [ point * 3 + k ];

			low [ k ] = base::min ( low [ k ], value );
			high [ k ] = base::max ( high [ k ], value );
			mean [ k ] += value / static_cast < double > ( hull.used.count ( ) );

		}

	int32_t order [ 3 ] = { 0, 1, 2 };

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t j = i + 1; j < 3; j++ )
			if ( high [ order [ j ] ] - low [ order [ j ] ] > high [ order [ i ] ] - low [ order [ i ] ] ) {

				int32_t swap = order [ i ];

				order [ i ] = order [ j ];
				order [ j ] = swap;

			}

	for ( int32_t attempt = 0; attempt < 3; attempt++ ) {

		int32_t axis = order [ attempt ];
		double normal [ 3 ] = { };
		base::list < float > below;
		base::list < float > above;

		normal [ axis ] = 1.0;

		if ( !clip_hull_points ( points, count, normal, mean [ axis ], below, above ) )
			continue;

		int32_t kept = pieces.count ( );

		if ( split_hull ( below.data ( ), below.count ( ) / 3, pieces, depth + 1 ) && split_hull ( above.data ( ), above.count ( ) / 3, pieces, depth + 1 ) )
			return true;

		while ( pieces.count ( ) > kept )
			pieces.pop ( );

	}

	return false;

}

bool assets::store_split_hull ( kv3_tree& tree, int32_t hull_item, const float* points, int32_t count, int32_t& written ) {

	written = 0;

	if ( hull_item < 0 )
		return false;

	int32_t entry = tree.items [ static_cast < size_t > ( hull_item ) ].parent;
	int32_t list = entry >= 0 ? tree.items [ static_cast < size_t > ( entry ) ].parent : -1;
	base::list < hull_piece > pieces;

	if ( list < 0 || tree.items [ static_cast < size_t > ( list ) ].kind != kv3_kind::ARRAY || !split_hull ( points, count, pieces ) || pieces.empty ( ) )
		return false;

	kv3_tree before = tree;
	int32_t position = tree_position ( tree, entry );

	if ( !write_hull ( tree, hull_item, pieces [ 0 ].points.data ( ), pieces [ 0 ].points.count ( ) / 3 ) ) {

		tree = before;

		return false;

	}

	for ( int32_t k = 1; k < pieces.count ( ); k++ ) {

		kv3_tree source = tree;
		int32_t copy = tree_clone ( source, entry, tree, list, position + k );
		int32_t hull = tree_child ( tree, copy, L"m_Hull" );

		if ( hull < 0 || !write_hull ( tree, hull, pieces [ static_cast < size_t > ( k ) ].points.data ( ), pieces [ static_cast < size_t > ( k ) ].points.count ( ) / 3 ) ) {

			tree = before;

			return false;

		}

	}

	written = pieces.count ( );

	return true;

}