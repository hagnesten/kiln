#pragma once

#include "assets/node_graph/node_graph.h"

namespace assets {

	enum class comp_kind : int32_t {

		RENDER,
		ALBEDO,
		DEPTH,
		BLUR,
		GLARE,
		EXPOSURE,
		COLOR_BALANCE,
		VIGNETTE,
		INVERT,
		MIX,
		FOG,
		OUTPUT,
		LENS,
		KEY,
		SPILL

	};

	constexpr int32_t comp_kind_count = 15;

	void comp_remove_spill ( float* pixel, const float* key, float amount );

	extern const node_kind_info comp_kinds [ comp_kind_count ];

	struct comp_input {

		int32_t width = 0;
		int32_t height = 0;
		const float* color = nullptr;
		const float* albedo = nullptr;
		const float* depth = nullptr;

	};

	void comp_default_graph ( node_graph& graph );

	void comp_blur ( base::list < float >& image, int32_t width, int32_t height, int32_t radius );

	bool comp_evaluate ( const node_graph& graph, const comp_input& input, base::list < float >& out );

}