#include "assets/track_solve/track_solve.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

void assets::track_eigen ( double* matrix, int32_t size, double* values, double* vectors ) {

	for ( int32_t r = 0; r < size; r++ )
		for ( int32_t c = 0; c < size; c++ )
			vectors [ r * size + c ] = r == c ? 1.0 : 0.0;

	for ( int32_t sweep = 0; sweep < 60; sweep++ ) {

		double off = 0.0;

		for ( int32_t r = 0; r < size; r++ )
			for ( int32_t c = r + 1; c < size; c++ )
				off += matrix [ r * size + c ] * matrix [ r * size + c ];

		if ( off < 1e-28 )
			break;

		for ( int32_t p = 0; p < size; p++ )
			for ( int32_t q = p + 1; q < size; q++ ) {

				double apq = matrix [ p * size + q ];

				if ( apq > -1e-300 && apq < 1e-300 )
					continue;

				double theta = ( matrix [ q * size + q ] - matrix [ p * size + p ] ) / ( 2.0 * apq );
				double t = ( theta >= 0.0 ? 1.0 : -1.0 ) / ( ( theta >= 0.0 ? theta : -theta ) + math::sqrt ( theta * theta + 1.0 ) );
				double c = 1.0 / math::sqrt ( t * t + 1.0 );
				double s = t * c;

				for ( int32_t k = 0; k < size; k++ ) {

					double kp = matrix [ k * size + p ];
					double kq = matrix [ k * size + q ];

					matrix [ k * size + p ] = c * kp - s * kq;
					matrix [ k * size + q ] = s * kp + c * kq;

				}

				for ( int32_t k = 0; k < size; k++ ) {

					double pk = matrix [ p * size + k ];
					double qk = matrix [ q * size + k ];

					matrix [ p * size + k ] = c * pk - s * qk;
					matrix [ q * size + k ] = s * pk + c * qk;

				}

				for ( int32_t k = 0; k < size; k++ ) {

					double kp = vectors [ k * size + p ];
					double kq = vectors [ k * size + q ];

					vectors [ k * size + p ] = c * kp - s * kq;
					vectors [ k * size + q ] = s * kp + c * kq;

				}

			}

	}

	for ( int32_t i = 0; i < size; i++ )
		values [ i ] = matrix [ i * size + i ];

}

bool assets::track_linear ( double* matrix, double* right, int32_t size ) {

	for ( int32_t column = 0; column < size; column++ ) {

		int32_t pivot = column;
		double most = matrix [ column * size + column ] < 0.0 ? -matrix [ column * size + column ] : matrix [ column * size + column ];

		for ( int32_t row = column + 1; row < size; row++ ) {

			double value = matrix [ row * size + column ] < 0.0 ? -matrix [ row * size + column ] : matrix [ row * size + column ];

			if ( value > most ) {

				most = value;
				pivot = row;

			}

		}

		if ( most < 1e-14 )
			return false;

		if ( pivot != column ) {

			for ( int32_t k = 0; k < size; k++ ) {

				double held = matrix [ column * size + k ];

				matrix [ column * size + k ] = matrix [ pivot * size + k ];
				matrix [ pivot * size + k ] = held;

			}

			double held = right [ column ];

			right [ column ] = right [ pivot ];
			right [ pivot ] = held;

		}

		for ( int32_t row = column + 1; row < size; row++ ) {

			double factor = matrix [ row * size + column ] / matrix [ column * size + column ];

			for ( int32_t k = column; k < size; k++ )
				matrix [ row * size + k ] -= factor * matrix [ column * size + k ];

			right [ row ] -= factor * right [ column ];

		}

	}

	for ( int32_t row = size - 1; row >= 0; row-- ) {

		double sum = right [ row ];

		for ( int32_t k = row + 1; k < size; k++ )
			sum -= matrix [ row * size + k ] * right [ k ];

		right [ row ] = sum / matrix [ row * size + row ];

	}

	return true;

}

void assets::track_rotate ( const double* turn_vector, double* matrix ) {

	double x = turn_vector [ 0 ];
	double y = turn_vector [ 1 ];
	double z = turn_vector [ 2 ];
	double squared = x * x + y * y + z * z;
	double angle = math::sqrt ( squared );
	double a = 1.0 - squared / 6.0;
	double b = 0.5 - squared / 24.0;

	if ( angle > 0.05 ) {

		a = static_cast < double > ( math::sin ( static_cast < float > ( angle ) ) ) / angle;
		b = ( 1.0 - static_cast < double > ( math::cos ( static_cast < float > ( angle ) ) ) ) / squared;

	}

	matrix [ 0 ] = 1.0 - b * ( y * y + z * z );
	matrix [ 1 ] = b * x * y - a * z;
	matrix [ 2 ] = b * x * z + a * y;
	matrix [ 3 ] = b * x * y + a * z;
	matrix [ 4 ] = 1.0 - b * ( x * x + z * z );
	matrix [ 5 ] = b * y * z - a * x;
	matrix [ 6 ] = b * x * z - a * y;
	matrix [ 7 ] = b * y * z + a * x;
	matrix [ 8 ] = 1.0 - b * ( x * x + y * y );

}

void assets::track_project ( const track_pose& pose, const double* point, double* out, double& depth ) {

	double seen [ 3 ];

	for ( int32_t r = 0; r < 3; r++ )
		seen [ r ] = pose.turn [ r * 3 ] * point [ 0 ] + pose.turn [ r * 3 + 1 ] * point [ 1 ] + pose.turn [ r * 3 + 2 ] * point [ 2 ] + pose.shift [ r ];

	depth = seen [ 2 ];

	double safe = depth > 1e-9 || depth < -1e-9 ? depth : 1e-9;

	out [ 0 ] = seen [ 0 ] / safe;
	out [ 1 ] = seen [ 1 ] / safe;

}

void assets::track_center ( const track_pose& pose, double* out ) {

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = -( pose.turn [ c ] * pose.shift [ 0 ] + pose.turn [ 3 + c ] * pose.shift [ 1 ] + pose.turn [ 6 + c ] * pose.shift [ 2 ] );

}

void assets::track_ray ( const track_solution& solution, const track_mark& mark, double* out ) {

	out [ 0 ] = ( static_cast < double > ( mark.x ) - solution.center [ 0 ] ) / solution.focal;
	out [ 1 ] = ( static_cast < double > ( mark.y ) - solution.center [ 1 ] ) / solution.focal;

}

double assets::track_sampson ( const double* essential, const double* a, const double* b ) {

	double left [ 3 ];
	double right [ 3 ];
	double value = 0.0;

	for ( int32_t r = 0; r < 3; r++ ) {

		left [ r ] = essential [ r * 3 ] * a [ 0 ] + essential [ r * 3 + 1 ] * a [ 1 ] + essential [ r * 3 + 2 ];
		right [ r ] = essential [ r ] * b [ 0 ] + essential [ 3 + r ] * b [ 1 ] + essential [ 6 + r ];

	}

	value = b [ 0 ] * left [ 0 ] + b [ 1 ] * left [ 1 ] + left [ 2 ];

	double scale = left [ 0 ] * left [ 0 ] + left [ 1 ] * left [ 1 ] + right [ 0 ] * right [ 0 ] + right [ 1 ] * right [ 1 ];

	return scale > 1e-18 ? value * value / scale : 1e18;

}

bool assets::track_essential ( const double* first, const double* second, const int32_t* picks, int32_t count, double* essential ) {

	double normal [ 81 ] = { };
	double values [ 9 ];
	double vectors [ 81 ];
	int32_t least = 0;

	if ( count < 8 )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		const double* a = first + picks [ i ] * 2;
		const double* b = second + picks [ i ] * 2;
		double row [ 9 ] = { b [ 0 ] * a [ 0 ], b [ 0 ] * a [ 1 ], b [ 0 ], b [ 1 ] * a [ 0 ], b [ 1 ] * a [ 1 ], b [ 1 ], a [ 0 ], a [ 1 ], 1.0 };

		for ( int32_t r = 0; r < 9; r++ )
			for ( int32_t c = 0; c < 9; c++ )
				normal [ r * 9 + c ] += row [ r ] * row [ c ];

	}

	track_eigen ( normal, 9, values, vectors );

	for ( int32_t i = 1; i < 9; i++ )
		if ( values [ i ] < values [ least ] )
			least = i;

	double loose [ 9 ];
	double square [ 9 ] = { };
	double strengths [ 3 ];
	double turns [ 9 ];
	int32_t order [ 3 ] = { 0, 1, 2 };

	for ( int32_t i = 0; i < 9; i++ )
		loose [ i ] = vectors [ i * 9 + least ];

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t k = 0; k < 3; k++ )
				square [ r * 3 + c ] += loose [ k * 3 + r ] * loose [ k * 3 + c ];

	track_eigen ( square, 3, strengths, turns );

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t k = i + 1; k < 3; k++ )
			if ( strengths [ order [ k ] ] > strengths [ order [ i ] ] ) {

				int32_t held = order [ i ];

				order [ i ] = order [ k ];
				order [ k ] = held;

			}

	if ( strengths [ order [ 1 ] ] < 1e-18 )
		return false;

	for ( int32_t i = 0; i < 9; i++ )
		essential [ i ] = 0.0;

	for ( int32_t pick = 0; pick < 2; pick++ ) {

		double along [ 3 ] = { turns [ order [ pick ] ], turns [ 3 + order [ pick ] ], turns [ 6 + order [ pick ] ] };
		double across [ 3 ];
		double length = 0.0;

		for ( int32_t r = 0; r < 3; r++ ) {

			across [ r ] = loose [ r * 3 ] * along [ 0 ] + loose [ r * 3 + 1 ] * along [ 1 ] + loose [ r * 3 + 2 ] * along [ 2 ];
			length += across [ r ] * across [ r ];

		}

		length = math::sqrt ( length );

		if ( length < 1e-12 )
			return false;

		for ( int32_t r = 0; r < 3; r++ )
			for ( int32_t c = 0; c < 3; c++ )
				essential [ r * 3 + c ] += across [ r ] / length * along [ c ];

	}

	return true;

}

bool assets::track_triangulate ( const track_pose& first, const track_pose& second, const double* a, const double* b, double* point ) {

	double normal [ 16 ] = { };
	double values [ 4 ];
	double vectors [ 16 ];
	const track_pose* poses [ 2 ] = { &first, &second };
	const double* seen [ 2 ] = { a, b };
	int32_t least = 0;

	for ( int32_t view = 0; view < 2; view++ ) {

		const track_pose& pose = *poses [ view ];

		for ( int32_t axis = 0; axis < 2; axis++ ) {

			double row [ 4 ];

			for ( int32_t c = 0; c < 3; c++ )
				row [ c ] = seen [ view ] [ axis ] * pose.turn [ 6 + c ] - pose.turn [ axis * 3 + c ];

			row [ 3 ] = seen [ view ] [ axis ] * pose.shift [ 2 ] - pose.shift [ axis ];

			for ( int32_t r = 0; r < 4; r++ )
				for ( int32_t c = 0; c < 4; c++ )
					normal [ r * 4 + c ] += row [ r ] * row [ c ];

		}

	}

	track_eigen ( normal, 4, values, vectors );

	for ( int32_t i = 1; i < 4; i++ )
		if ( values [ i ] < values [ least ] )
			least = i;

	double scale = vectors [ 12 + least ];

	if ( scale > -1e-12 && scale < 1e-12 )
		return false;

	for ( int32_t k = 0; k < 3; k++ )
		point [ k ] = vectors [ k * 4 + least ] / scale;

	double shown [ 2 ];
	double depth_a = 0.0;
	double depth_b = 0.0;

	track_project ( first, point, shown, depth_a );
	track_project ( second, point, shown, depth_b );

	return depth_a > 1e-6 && depth_b > 1e-6;

}

bool assets::track_refine_camera ( const track_solution& solution, const base::list < track_path >& paths, int32_t frame, track_pose& pose ) {

	for ( int32_t round = 0; round < 12; round++ ) {

		double normal [ 36 ] = { };
		double right [ 6 ] = { };
		int32_t used = 0;

		for ( int32_t p = 0; p < paths.count ( ); p++ ) {

			if ( !solution.placed [ static_cast < size_t > ( p ) ] || frame >= paths [ static_cast < size_t > ( p ) ].marks.count ( ) || !paths [ static_cast < size_t > ( p ) ].marks [ static_cast < size_t > ( frame ) ].seen )
				continue;

			const double* point = solution.points.data ( ) + static_cast < size_t > ( p ) * 3;
			double turned [ 3 ];
			double seen [ 3 ];
			double target [ 2 ];

			for ( int32_t r = 0; r < 3; r++ ) {

				turned [ r ] = pose.turn [ r * 3 ] * point [ 0 ] + pose.turn [ r * 3 + 1 ] * point [ 1 ] + pose.turn [ r * 3 + 2 ] * point [ 2 ];
				seen [ r ] = turned [ r ] + pose.shift [ r ];

			}

			if ( seen [ 2 ] < 1e-6 )
				continue;

			track_ray ( solution, paths [ static_cast < size_t > ( p ) ].marks [ static_cast < size_t > ( frame ) ], target );

			double miss [ 2 ] = { solution.focal * ( seen [ 0 ] / seen [ 2 ] - target [ 0 ] ), solution.focal * ( seen [ 1 ] / seen [ 2 ] - target [ 1 ] ) };
			double size = math::sqrt ( miss [ 0 ] * miss [ 0 ] + miss [ 1 ] * miss [ 1 ] );
			double weight = size > 3.0 ? 3.0 / size : 1.0;
			double scale = solution.focal / seen [ 2 ];
			double image [ 2 ] [ 3 ] = { { scale, 0.0, -scale * seen [ 0 ] / seen [ 2 ] }, { 0.0, scale, -scale * seen [ 1 ] / seen [ 2 ] } };
			double moves [ 3 ] [ 6 ] = { { 0.0, turned [ 2 ], -turned [ 1 ], 1.0, 0.0, 0.0 }, { -turned [ 2 ], 0.0, turned [ 0 ], 0.0, 1.0, 0.0 }, { turned [ 1 ], -turned [ 0 ], 0.0, 0.0, 0.0, 1.0 } };

			if ( round > 2 && size > track_outlier_pixels * 3.0 )
				continue;

			for ( int32_t axis = 0; axis < 2; axis++ ) {

				double row [ 6 ];

				for ( int32_t k = 0; k < 6; k++ )
					row [ k ] = image [ axis ] [ 0 ] * moves [ 0 ] [ k ] + image [ axis ] [ 1 ] * moves [ 1 ] [ k ] + image [ axis ] [ 2 ] * moves [ 2 ] [ k ];

				for ( int32_t r = 0; r < 6; r++ ) {

					for ( int32_t c = 0; c < 6; c++ )
						normal [ r * 6 + c ] += weight * row [ r ] * row [ c ];

					right [ r ] -= weight * row [ r ] * miss [ axis ];

				}

			}

			used++;

		}

		if ( used < 6 )
			return false;

		for ( int32_t k = 0; k < 6; k++ )
			normal [ k * 6 + k ] *= 1.0 + 1e-6;

		if ( !track_linear ( normal, right, 6 ) )
			return false;

		double delta [ 9 ];
		double next [ 9 ];
		double moved = 0.0;

		track_rotate ( right, delta );

		for ( int32_t r = 0; r < 3; r++ )
			for ( int32_t c = 0; c < 3; c++ )
				next [ r * 3 + c ] = delta [ r * 3 ] * pose.turn [ c ] + delta [ r * 3 + 1 ] * pose.turn [ 3 + c ] + delta [ r * 3 + 2 ] * pose.turn [ 6 + c ];

		for ( int32_t i = 0; i < 9; i++ )
			pose.turn [ i ] = next [ i ];

		for ( int32_t k = 0; k < 3; k++ ) {

			pose.shift [ k ] += right [ 3 + k ];
			moved += right [ k ] * right [ k ] + right [ 3 + k ] * right [ 3 + k ];

		}

		if ( moved < 1e-20 )
			break;

	}

	return true;

}

bool assets::track_refine_point ( const track_solution& solution, const base::list < track_path >& paths, int32_t path, double* point ) {

	const track_path& marks = paths [ static_cast < size_t > ( path ) ];

	for ( int32_t round = 0; round < 6; round++ ) {

		double normal [ 9 ] = { };
		double right [ 3 ] = { };
		int32_t used = 0;

		for ( int32_t frame = 0; frame < marks.marks.count ( ) && frame < solution.cameras.count ( ); frame++ ) {

			const track_pose& pose = solution.cameras [ static_cast < size_t > ( frame ) ];

			if ( !pose.solved || !marks.marks [ static_cast < size_t > ( frame ) ].seen )
				continue;

			double seen [ 3 ];
			double target [ 2 ];

			for ( int32_t r = 0; r < 3; r++ )
				seen [ r ] = pose.turn [ r * 3 ] * point [ 0 ] + pose.turn [ r * 3 + 1 ] * point [ 1 ] + pose.turn [ r * 3 + 2 ] * point [ 2 ] + pose.shift [ r ];

			if ( seen [ 2 ] < 1e-6 )
				continue;

			track_ray ( solution, marks.marks [ static_cast < size_t > ( frame ) ], target );

			double miss [ 2 ] = { solution.focal * ( seen [ 0 ] / seen [ 2 ] - target [ 0 ] ), solution.focal * ( seen [ 1 ] / seen [ 2 ] - target [ 1 ] ) };
			double size = math::sqrt ( miss [ 0 ] * miss [ 0 ] + miss [ 1 ] * miss [ 1 ] );
			double weight = size > 3.0 ? 3.0 / size : 1.0;
			double scale = solution.focal / seen [ 2 ];
			double image [ 2 ] [ 3 ] = { { scale, 0.0, -scale * seen [ 0 ] / seen [ 2 ] }, { 0.0, scale, -scale * seen [ 1 ] / seen [ 2 ] } };

			for ( int32_t axis = 0; axis < 2; axis++ ) {

				double row [ 3 ];

				for ( int32_t k = 0; k < 3; k++ )
					row [ k ] = image [ axis ] [ 0 ] * pose.turn [ k ] + image [ axis ] [ 1 ] * pose.turn [ 3 + k ] + image [ axis ] [ 2 ] * pose.turn [ 6 + k ];

				for ( int32_t r = 0; r < 3; r++ ) {

					for ( int32_t c = 0; c < 3; c++ )
						normal [ r * 3 + c ] += weight * row [ r ] * row [ c ];

					right [ r ] -= weight * row [ r ] * miss [ axis ];

				}

			}

			used++;

		}

		if ( used < 2 )
			return false;

		for ( int32_t k = 0; k < 3; k++ )
			normal [ k * 3 + k ] *= 1.0 + 1e-6;

		if ( !track_linear ( normal, right, 3 ) )
			return false;

		for ( int32_t k = 0; k < 3; k++ )
			point [ k ] += right [ k ];

	}

	return true;

}

double assets::track_error ( const track_solution& solution, const base::list < track_path >& paths, int32_t& count ) {

	double sum = 0.0;

	count = 0;

	for ( int32_t p = 0; p < paths.count ( ); p++ ) {

		if ( !solution.placed [ static_cast < size_t > ( p ) ] )
			continue;

		const track_path& marks = paths [ static_cast < size_t > ( p ) ];

		for ( int32_t frame = 0; frame < marks.marks.count ( ) && frame < solution.cameras.count ( ); frame++ ) {

			const track_pose& pose = solution.cameras [ static_cast < size_t > ( frame ) ];
			double shown [ 2 ];
			double target [ 2 ];
			double depth = 0.0;

			if ( !pose.solved || !marks.marks [ static_cast < size_t > ( frame ) ].seen )
				continue;

			track_project ( pose, solution.points.data ( ) + static_cast < size_t > ( p ) * 3, shown, depth );
			track_ray ( solution, marks.marks [ static_cast < size_t > ( frame ) ], target );

			double dx = solution.focal * ( shown [ 0 ] - target [ 0 ] );
			double dy = solution.focal * ( shown [ 1 ] - target [ 1 ] );
			double squared = dx * dx + dy * dy;

			if ( depth <= 0.0 || squared > track_outlier_pixels * track_outlier_pixels * 16.0 )
				continue;

			sum += squared;
			count++;

		}

	}

	return count > 0 ? math::sqrt ( sum / static_cast < double > ( count ) ) : 0.0;

}

int32_t assets::track_place_points ( track_solution& solution, const base::list < track_path >& paths ) {

	int32_t added = 0;

	for ( int32_t p = 0; p < paths.count ( ); p++ ) {

		if ( solution.placed [ static_cast < size_t > ( p ) ] )
			continue;

		const track_path& marks = paths [ static_cast < size_t > ( p ) ];
		int32_t first = -1;
		int32_t last = -1;

		for ( int32_t frame = 0; frame < marks.marks.count ( ) && frame < solution.cameras.count ( ); frame++ )
			if ( marks.marks [ static_cast < size_t > ( frame ) ].seen && solution.cameras [ static_cast < size_t > ( frame ) ].solved ) {

				if ( first < 0 )
					first = frame;

				last = frame;

			}

		if ( first < 0 || last <= first )
			continue;

		const track_pose& a = solution.cameras [ static_cast < size_t > ( first ) ];
		const track_pose& b = solution.cameras [ static_cast < size_t > ( last ) ];
		double ray_a [ 2 ];
		double ray_b [ 2 ];
		double point [ 3 ];
		double center_a [ 3 ];
		double center_b [ 3 ];

		track_ray ( solution, marks.marks [ static_cast < size_t > ( first ) ], ray_a );
		track_ray ( solution, marks.marks [ static_cast < size_t > ( last ) ], ray_b );

		if ( !track_triangulate ( a, b, ray_a, ray_b, point ) )
			continue;

		track_center ( a, center_a );
		track_center ( b, center_b );

		double to_a [ 3 ] = { center_a [ 0 ] - point [ 0 ], center_a [ 1 ] - point [ 1 ], center_a [ 2 ] - point [ 2 ] };
		double to_b [ 3 ] = { center_b [ 0 ] - point [ 0 ], center_b [ 1 ] - point [ 1 ], center_b [ 2 ] - point [ 2 ] };
		double length_a = math::sqrt ( to_a [ 0 ] * to_a [ 0 ] + to_a [ 1 ] * to_a [ 1 ] + to_a [ 2 ] * to_a [ 2 ] );
		double length_b = math::sqrt ( to_b [ 0 ] * to_b [ 0 ] + to_b [ 1 ] * to_b [ 1 ] + to_b [ 2 ] * to_b [ 2 ] );
		double cosine = ( to_a [ 0 ] * to_b [ 0 ] + to_a [ 1 ] * to_b [ 1 ] + to_a [ 2 ] * to_b [ 2 ] ) / base::max ( length_a * length_b, 1e-12 );
		double shown [ 2 ];
		double depth = 0.0;

		if ( cosine > 0.99995 )
			continue;

		track_project ( a, point, shown, depth );

		double miss_a = solution.focal * math::sqrt ( ( shown [ 0 ] - ray_a [ 0 ] ) * ( shown [ 0 ] - ray_a [ 0 ] ) + ( shown [ 1 ] - ray_a [ 1 ] ) * ( shown [ 1 ] - ray_a [ 1 ] ) );

		track_project ( b, point, shown, depth );

		double miss_b = solution.focal * math::sqrt ( ( shown [ 0 ] - ray_b [ 0 ] ) * ( shown [ 0 ] - ray_b [ 0 ] ) + ( shown [ 1 ] - ray_b [ 1 ] ) * ( shown [ 1 ] - ray_b [ 1 ] ) );

		if ( miss_a > track_outlier_pixels || miss_b > track_outlier_pixels )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			solution.points [ static_cast < size_t > ( p ) * 3 + static_cast < size_t > ( k ) ] = point [ k ];

		solution.placed [ static_cast < size_t > ( p ) ] = 1;
		added++;

	}

	return added;

}

bool assets::track_solve ( const base::list < track_path >& paths, int32_t frames, int32_t width, int32_t height, double focal, track_solution& out, const wchar_t*& problem ) {

	out = track_solution ( );
	problem = nullptr;

	if ( frames < 2 || paths.count ( ) < track_least_shared || focal <= 1.0 || width < 8 || height < 8 ) {

		problem = L"camera solving needs at least two frames and twelve tracked features";

		return false;

	}

	out.cameras.resize ( static_cast < size_t > ( frames ) );
	out.points.fill ( static_cast < size_t > ( paths.count ( ) ) * 3, 0.0 );
	out.placed.fill ( static_cast < size_t > ( paths.count ( ) ), 0 );
	out.focal = focal;
	out.center [ 0 ] = static_cast < double > ( width ) * 0.5;
	out.center [ 1 ] = static_cast < double > ( height ) * 0.5;

	auto seen = [ & ] ( int32_t path, int32_t frame ) {

		const track_path& marks = paths [ static_cast < size_t > ( path ) ];

		return frame < marks.marks.count ( ) && marks.marks [ static_cast < size_t > ( frame ) ].seen;

	};

	int32_t first_key = 0;
	int32_t most_seen = -1;

	for ( int32_t frame = 0; frame < frames; frame++ ) {

		int32_t count = 0;

		for ( int32_t p = 0; p < paths.count ( ); p++ )
			count += seen ( p, frame ) ? 1 : 0;

		if ( count > most_seen && frame < frames / 2 + 1 ) {

			most_seen = count;
			first_key = frame;

		}

	}

	int32_t second_key = -1;
	double best_score = 0.0;

	for ( int32_t frame = 0; frame < frames; frame++ ) {

		if ( frame == first_key )
			continue;

		int32_t shared = 0;
		double moved = 0.0;

		for ( int32_t p = 0; p < paths.count ( ); p++ )
			if ( seen ( p, first_key ) && seen ( p, frame ) ) {

				const track_mark& a = paths [ static_cast < size_t > ( p ) ].marks [ static_cast < size_t > ( first_key ) ];
				const track_mark& b = paths [ static_cast < size_t > ( p ) ].marks [ static_cast < size_t > ( frame ) ];

				moved += math::sqrt ( static_cast < double > ( ( a.x - b.x ) * ( a.x - b.x ) + ( a.y - b.y ) * ( a.y - b.y ) ) );
				shared++;

			}

		if ( shared < track_least_shared )
			continue;

		double score = moved / static_cast < double > ( shared ) * base::min ( 1.0, static_cast < double > ( shared ) / 30.0 );

		if ( score > best_score ) {

			best_score = score;
			second_key = frame;

		}

	}

	if ( second_key < 0 || best_score < static_cast < double > ( width ) * 0.01 ) {

		problem = L"the features barely move between frames; the camera needs to travel sideways for a solve";

		return false;

	}

	base::list < int32_t > shared;
	base::list < double > rays_a;
	base::list < double > rays_b;

	for ( int32_t p = 0; p < paths.count ( ); p++ )
		if ( seen ( p, first_key ) && seen ( p, second_key ) ) {

			double a [ 2 ];
			double b [ 2 ];

			track_ray ( out, paths [ static_cast < size_t > ( p ) ].marks [ static_cast < size_t > ( first_key ) ], a );
			track_ray ( out, paths [ static_cast < size_t > ( p ) ].marks [ static_cast < size_t > ( second_key ) ], b );
			shared.push ( p );
			rays_a.push ( a [ 0 ] );
			rays_a.push ( a [ 1 ] );
			rays_b.push ( b [ 0 ] );
			rays_b.push ( b [ 1 ] );

		}

	int32_t pairs = shared.count ( );
	double limit = ( track_inlier_pixels / focal ) * ( track_inlier_pixels / focal );
	double best [ 9 ] = { };
	int32_t best_inliers = 0;
	uint64_t state = 0x2545F4914F6CDD1Dull;
	base::list < int32_t > all;

	for ( int32_t i = 0; i < pairs; i++ )
		all.push ( i );

	for ( int32_t round = 0; round < track_ransac_rounds; round++ ) {

		int32_t picks [ 8 ];
		double essential [ 9 ];
		int32_t inliers = 0;

		for ( int32_t k = 0; k < 8; k++ ) {

			bool fresh = false;

			while ( !fresh ) {

				state = state * 6364136223846793005ull + 1442695040888963407ull;
				picks [ k ] = static_cast < int32_t > ( ( state >> 33 ) % static_cast < uint64_t > ( pairs ) );
				fresh = true;

				for ( int32_t before = 0; before < k; before++ )
					fresh = fresh && picks [ before ] != picks [ k ];

			}

		}

		if ( !track_essential ( rays_a.data ( ), rays_b.data ( ), round == 0 ? all.data ( ) : picks, round == 0 ? pairs : 8, essential ) )
			continue;

		for ( int32_t i = 0; i < pairs; i++ )
			inliers += track_sampson ( essential, rays_a.data ( ) + i * 2, rays_b.data ( ) + i * 2 ) < limit ? 1 : 0;

		if ( inliers > best_inliers ) {

			best_inliers = inliers;

			for ( int32_t i = 0; i < 9; i++ )
				best [ i ] = essential [ i ];

		}

	}

	if ( best_inliers < 8 ) {

		problem = L"the tracked features do not agree on one camera move; track more features or mask moving objects";

		return false;

	}

	base::list < int32_t > agreeing;

	for ( int32_t i = 0; i < pairs; i++ )
		if ( track_sampson ( best, rays_a.data ( ) + i * 2, rays_b.data ( ) + i * 2 ) < limit )
			agreeing.push ( i );

	track_essential ( rays_a.data ( ), rays_b.data ( ), agreeing.data ( ), agreeing.count ( ), best );

	double square [ 9 ] = { };
	double strengths [ 3 ];
	double turns [ 9 ];
	int32_t order [ 3 ] = { 0, 1, 2 };

	for ( int32_t r = 0; r < 3; r++ )
		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t k = 0; k < 3; k++ )
				square [ r * 3 + c ] += best [ k * 3 + r ] * best [ k * 3 + c ];

	track_eigen ( square, 3, strengths, turns );

	for ( int32_t i = 0; i < 3; i++ )
		for ( int32_t k = i + 1; k < 3; k++ )
			if ( strengths [ order [ k ] ] > strengths [ order [ i ] ] ) {

				int32_t held = order [ i ];

				order [ i ] = order [ k ];
				order [ k ] = held;

			}

	double v1 [ 3 ] = { turns [ order [ 0 ] ], turns [ 3 + order [ 0 ] ], turns [ 6 + order [ 0 ] ] };
	double v2 [ 3 ] = { turns [ order [ 1 ] ], turns [ 3 + order [ 1 ] ], turns [ 6 + order [ 1 ] ] };
	double v3 [ 3 ] = { v1 [ 1 ] * v2 [ 2 ] - v1 [ 2 ] * v2 [ 1 ], v1 [ 2 ] * v2 [ 0 ] - v1 [ 0 ] * v2 [ 2 ], v1 [ 0 ] * v2 [ 1 ] - v1 [ 1 ] * v2 [ 0 ] };
	double u1 [ 3 ];
	double u2 [ 3 ];
	double length_1 = 0.0;
	double length_2 = 0.0;

	for ( int32_t r = 0; r < 3; r++ ) {

		u1 [ r ] = best [ r * 3 ] * v1 [ 0 ] + best [ r * 3 + 1 ] * v1 [ 1 ] + best [ r * 3 + 2 ] * v1 [ 2 ];
		u2 [ r ] = best [ r * 3 ] * v2 [ 0 ] + best [ r * 3 + 1 ] * v2 [ 1 ] + best [ r * 3 + 2 ] * v2 [ 2 ];
		length_1 += u1 [ r ] * u1 [ r ];
		length_2 += u2 [ r ] * u2 [ r ];

	}

	length_1 = math::sqrt ( length_1 );
	length_2 = math::sqrt ( length_2 );

	if ( length_1 < 1e-12 || length_2 < 1e-12 ) {

		problem = L"the camera move between the two key frames could not be read";

		return false;

	}

	for ( int32_t r = 0; r < 3; r++ ) {

		u1 [ r ] /= length_1;
		u2 [ r ] /= length_2;

	}

	double u3 [ 3 ] = { u1 [ 1 ] * u2 [ 2 ] - u1 [ 2 ] * u2 [ 1 ], u1 [ 2 ] * u2 [ 0 ] - u1 [ 0 ] * u2 [ 2 ], u1 [ 0 ] * u2 [ 1 ] - u1 [ 1 ] * u2 [ 0 ] };
	track_pose origin;
	track_pose chosen;
	int32_t chosen_front = -1;

	origin.solved = true;

	for ( int32_t option = 0; option < 4; option++ ) {

		track_pose candidate;
		double sign = option < 2 ? 1.0 : -1.0;
		double flip = option % 2 == 0 ? 1.0 : -1.0;
		int32_t front = 0;

		for ( int32_t r = 0; r < 3; r++ ) {

			for ( int32_t c = 0; c < 3; c++ )
				candidate.turn [ r * 3 + c ] = flip * ( u2 [ r ] * v1 [ c ] - u1 [ r ] * v2 [ c ] ) + u3 [ r ] * v3 [ c ];

			candidate.shift [ r ] = sign * u3 [ r ];

		}

		candidate.solved = true;

		for ( int32_t i : agreeing ) {

			double point [ 3 ];

			front += track_triangulate ( origin, candidate, rays_a.data ( ) + i * 2, rays_b.data ( ) + i * 2, point ) ? 1 : 0;

		}

		if ( front > chosen_front ) {

			chosen_front = front;
			chosen = candidate;

		}

	}

	if ( chosen_front < 8 ) {

		problem = L"too few features end up in front of both key frames; the solve would not be reliable";

		return false;

	}

	out.cameras [ static_cast < size_t > ( first_key ) ] = origin;
	out.cameras [ static_cast < size_t > ( second_key ) ] = chosen;
	out.first_key = first_key;
	out.second_key = second_key;

	for ( int32_t i : agreeing ) {

		double point [ 3 ];
		int32_t p = shared [ static_cast < size_t > ( i ) ];

		if ( !track_triangulate ( origin, chosen, rays_a.data ( ) + i * 2, rays_b.data ( ) + i * 2, point ) )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			out.points [ static_cast < size_t > ( p ) * 3 + static_cast < size_t > ( k ) ] = point [ k ];

		out.placed [ static_cast < size_t > ( p ) ] = 1;

	}

	auto frame_error = [ & ] ( int32_t frame, const track_pose& pose, int32_t& used ) {

		double sum = 0.0;

		used = 0;

		for ( int32_t p = 0; p < paths.count ( ); p++ ) {

			if ( !out.placed [ static_cast < size_t > ( p ) ] || !seen ( p, frame ) )
				continue;

			double shown [ 2 ];
			double target [ 2 ];
			double depth = 0.0;

			track_project ( pose, out.points.data ( ) + static_cast < size_t > ( p ) * 3, shown, depth );
			track_ray ( out, paths [ static_cast < size_t > ( p ) ].marks [ static_cast < size_t > ( frame ) ], target );

			double squared = focal * focal * ( ( shown [ 0 ] - target [ 0 ] ) * ( shown [ 0 ] - target [ 0 ] ) + ( shown [ 1 ] - target [ 1 ] ) * ( shown [ 1 ] - target [ 1 ] ) );

			if ( depth <= 0.0 )
				squared = 1e6;

			sum += base::min ( squared, 1e6 );
			used++;

		}

		return used > 0 ? math::sqrt ( sum / static_cast < double > ( used ) ) : 1e9;

	};

	for ( int32_t sweep = 0; sweep < frames + 2; sweep++ ) {

		bool grew = false;

		for ( int32_t frame = 0; frame < frames; frame++ ) {

			if ( out.cameras [ static_cast < size_t > ( frame ) ].solved )
				continue;

			int32_t neighbor = -1;

			for ( int32_t reach = 1; reach < frames && neighbor < 0; reach++ ) {

				if ( frame - reach >= 0 && out.cameras [ static_cast < size_t > ( frame - reach ) ].solved )
					neighbor = frame - reach;
				else if ( frame + reach < frames && out.cameras [ static_cast < size_t > ( frame + reach ) ].solved )
					neighbor = frame + reach;

				if ( reach > 2 && neighbor < 0 )
					break;

			}

			if ( neighbor < 0 )
				continue;

			track_pose guess = out.cameras [ static_cast < size_t > ( neighbor ) ];
			int32_t used = 0;

			if ( !track_refine_camera ( out, paths, frame, guess ) || frame_error ( frame, guess, used ) > track_outlier_pixels || used < 6 )
				continue;

			guess.solved = true;
			out.cameras [ static_cast < size_t > ( frame ) ] = guess;
			track_place_points ( out, paths );
			grew = true;

		}

		if ( !grew )
			break;

	}

	for ( int32_t round = 0; round < track_refine_rounds; round++ ) {

		for ( int32_t p = 0; p < paths.count ( ); p++ )
			if ( out.placed [ static_cast < size_t > ( p ) ] )
				track_refine_point ( out, paths, p, out.points.data ( ) + static_cast < size_t > ( p ) * 3 );

		for ( int32_t frame = 0; frame < frames; frame++ )
			if ( out.cameras [ static_cast < size_t > ( frame ) ].solved && frame != first_key ) {

				track_pose refined = out.cameras [ static_cast < size_t > ( frame ) ];

				if ( track_refine_camera ( out, paths, frame, refined ) )
					out.cameras [ static_cast < size_t > ( frame ) ] = refined;

			}

		track_place_points ( out, paths );

	}

	int32_t counted = 0;

	out.error = track_error ( out, paths, counted );
	out.solved = 0;

	for ( const track_pose& pose : out.cameras )
		out.solved += pose.solved ? 1 : 0;

	if ( out.solved < 2 || counted < track_least_shared ) {

		problem = L"only the two key frames could be solved";

		return false;

	}

	return true;

}