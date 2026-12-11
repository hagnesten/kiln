#pragma once

#include "assets/modifiers/modifier_types/modifier_types.h"

namespace assets {

	constexpr int32_t fracture_piece_limit = 64;

	struct cut_edge {

		uint64_t key = 0;
		uint32_t vertex = 0;

	};

	struct cut_segment {

		uint32_t from = 0;
		uint32_t to = 0;

	};

	struct fracture_piece {

		mod_mesh mesh;
		float center [ 3 ] = { };
		float volume = 0.0f;

	};

	void position_ids ( const mod_mesh& mesh, base::list < int32_t >& out );

	uint32_t cut_vertex ( mod_mesh& out, base::list < cut_edge >& made, const mod_mesh& in, uint32_t a, uint32_t b, const float* da, const int32_t* ids );

	bool ear_clip ( const base::list < float >& flat, base::list < int32_t >& out );

	bool clip_mesh_plane ( const mod_mesh& in, const float* normal, float offset, mod_mesh& out );

	float mesh_volume ( const mod_mesh& mesh, float* center );

	int32_t open_edges ( const mod_mesh& mesh );

	void fracture_seeds ( const mod_mesh& mesh, int32_t count, uint32_t seed, base::list < float >& out );

	bool fracture_mesh ( const mod_mesh& mesh, const base::list < float >& seeds, base::list < fracture_piece >& out );

}