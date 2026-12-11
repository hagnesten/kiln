#pragma once

#include "assets/vmdl/vmdl.h"

namespace assets {

	constexpr int32_t tint_stride = 7;

	constexpr float tint_snap = 4096.0f;

	uint64_t tint_key ( const float* position );

	bool tint_same ( const float* a, const float* b );

	constexpr int32_t tint_fill_passes = 16;

	void fill_new_tints ( model_mesh& mesh, base::list < uint8_t >& known );

	void apply_vertex_tints ( const base::list < float >& tints, model_mesh& mesh );

	void capture_vertex_tints ( const model_mesh& mesh, base::list < float >& out );

	int32_t count_tinted ( const model_mesh& mesh );

}