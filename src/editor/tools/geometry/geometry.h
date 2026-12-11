#pragma once

#include "editor/core/core.h"
#include "editor/shared/doc_history/doc_history.h"
#include "assets/mesh_ops/mesh_ops.h"

namespace models {

	constexpr int32_t geometry_op_count = 26;

	constexpr int32_t geometry_coarsen_op = 25;

	constexpr int32_t geometry_degenerate_op = 22;

	constexpr int32_t geometry_symmetrize_op = 23;

	constexpr int32_t geometry_snap_symmetry_op = 24;

	constexpr float symmetrize_plane_share = 0.001f;

	constexpr float symmetrize_match_share = 0.05f;

	constexpr int32_t geometry_sharp_op = 20;

	constexpr int32_t geometry_refine_op = 21;

	constexpr int32_t geometry_poke_op = 13;

	constexpr int32_t geometry_collapse_op = 14;

	constexpr int32_t geometry_dissolve_op = 15;

	constexpr int32_t geometry_connect_op = 16;

	constexpr int32_t geometry_spin_op = 17;

	constexpr int32_t geometry_rip_op = 18;

	constexpr int32_t geometry_slide_op = 19;

	constexpr int32_t geometry_gridfill_op = 12;

	constexpr int32_t geometry_bevel_op = 2;

	constexpr int32_t geometry_weld_op = 4;

	constexpr int32_t geometry_classic_count = 9;

	constexpr int32_t geometry_loopcut_op = 9;

	constexpr int32_t geometry_fill_op = 10;

	constexpr int32_t geometry_knife_op = 11;

	constexpr int32_t geometry_normals_op = 8;

	extern const wchar_t* const geometry_op_names [ geometry_op_count ];

	struct geometry_target {

		int32_t mesh = -1;
		int32_t call = -1;
		base::list < uint8_t > vertices;
		base::list < uint8_t > faces;

	};

	struct geometry_added {

		int32_t mesh = -1;
		int32_t buffer = -1;
		int32_t first = 0;
		int32_t count = 0;

	};

	int32_t geometry_op_index ( const wchar_t* name );

	double geometry_default_amount ( const wchar_t* name );

	int32_t run_geometry_op ( int32_t op, const assets::topology_mesh& mesh, const geometry_target& target, float amount, float depth, assets::topology_edit& out, base::text& problem, int32_t segments = 1 );

	uint64_t symmetrize_cell ( const float* source, float cell, int32_t dx, int32_t dy, int32_t dz );

	int32_t symmetrize_positions ( const assets::model_mesh& mesh, const base::list < int32_t >& selection, int32_t axis, bool backward, base::list < float >& view_out );

	int32_t geometry_doc (assets::editable_doc& doc, const base::list < vertex_span >& spans, const base::list < int32_t >& selection, int32_t op, float amount, float depth, doc_history::doc_step* step, base::list < geometry_added >& added, base::text& problem, int32_t segments = 1 );

}