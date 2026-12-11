#pragma once

#include "base/list/list.h"
#include "base/types/types.h"

namespace assets {

	constexpr int32_t track_least_shared = 12;

	constexpr int32_t track_ransac_rounds = 300;

	constexpr double track_inlier_pixels = 2.0;

	constexpr double track_outlier_pixels = 6.0;

	constexpr int32_t track_refine_rounds = 6;

	struct track_mark {

		float x = 0.0f;
		float y = 0.0f;
		bool seen = false;

	};

	struct track_path {

		base::list < track_mark > marks;

	};

	struct track_pose {

		double turn [ 9 ] = { 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0 };
		double shift [ 3 ] = { };
		bool solved = false;

	};

	struct track_solution {

		base::list < track_pose > cameras;
		base::list < double > points;
		base::list < uint8_t > placed;
		double focal = 0.0;
		double center [ 2 ] = { };
		double error = 0.0;
		int32_t solved = 0;
		int32_t first_key = 0;
		int32_t second_key = 0;

	};

	bool track_solve ( const base::list < track_path >& paths, int32_t frames, int32_t width, int32_t height, double focal, track_solution& out, const wchar_t*& problem );

	void track_eigen ( double* matrix, int32_t size, double* values, double* vectors );

	bool track_linear ( double* matrix, double* right, int32_t size );

	bool track_essential ( const double* first, const double* second, const int32_t* picks, int32_t count, double* essential );

	double track_sampson ( const double* essential, const double* a, const double* b );

	bool track_triangulate ( const track_pose& first, const track_pose& second, const double* a, const double* b, double* point );

	void track_project ( const track_pose& pose, const double* point, double* out, double& depth );

	void track_rotate ( const double* turn_vector, double* matrix );

	bool track_refine_camera ( const track_solution& solution, const base::list < track_path >& paths, int32_t frame, track_pose& pose );

	bool track_refine_point ( const track_solution& solution, const base::list < track_path >& paths, int32_t path, double* point );

	double track_error ( const track_solution& solution, const base::list < track_path >& paths, int32_t& count );

	void track_center ( const track_pose& pose, double* out );

	void track_ray ( const track_solution& solution, const track_mark& mark, double* out );

	int32_t track_place_points ( track_solution& solution, const base::list < track_path >& paths );

}