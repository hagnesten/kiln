#pragma once

#include "assets/sculpt/sculpt.h"

namespace assets {

	constexpr int32_t sculpt_grid_cells = 96;

	struct sculpt_session {

		topology_mesh mesh;
		sculpt_surface surface;
		base::list < float > start;
		base::list < uint8_t > touched;
		base::list < int32_t > triangle_start;
		base::list < int32_t > triangles_of;
		base::list < uint64_t > cell_keys;
		base::list < int32_t > cell_order;
		base::list < float > grid_positions;
		base::list < int32_t > stamps;
		int32_t stamp = 0;
		float low [ 3 ] = { };
		float cell = 1.0f;
		float drift = 0.0f;
		int32_t dabs = 0;
		bool ready = false;

	};

	uint64_t sculpt_cell_key ( int64_t x, int64_t y, int64_t z );

	void sculpt_session_grid ( sculpt_session& session );

	bool begin_sculpt_session ( const topology_mesh& mesh, sculpt_session& out );

	void sculpt_session_query ( const sculpt_session& session, const float* center, float radius, base::list < int32_t >& out );

	int32_t sculpt_session_dab ( sculpt_session& session, const sculpt_settings& settings, const float* center, base::list < int32_t >& changed );

	void sculpt_session_result ( const sculpt_session& session, base::list < float >& moved, base::list < uint8_t >& touched_vertices );

}