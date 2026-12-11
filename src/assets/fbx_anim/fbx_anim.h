#pragma once

#include "assets/fbx_io/fbx_io.h"
#include "assets/anim/anim.h"
#include "assets/key_motion/key_motion.h"

namespace assets {

	constexpr int64_t fbx_ktime_second = 46186158000ll;

	constexpr int64_t fbx_stack_id = 7000000;

	constexpr int64_t fbx_layer_id = 7000001;

	constexpr int64_t fbx_curve_node_base = 8000000;

	constexpr int64_t fbx_curve_base = 9000000;

	void fbx_quaternion_from_euler ( const double* degrees, float* out );

	void fbx_write_animation ( const model_mesh& mesh, const base::list < bone_pose >& poses, int32_t frames, float fps, const wchar_t* name, fbx_document& out );

	float fbx_curve_value ( const fbx_document& document, int32_t curve, double seconds, float fallback );

	bool read_fbx_motion ( const fbx_document& document, float step, key_motion& out, base::text& problem );

}