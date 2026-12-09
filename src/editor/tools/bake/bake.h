#pragma once

#include "editor/core/core.h"
#include "render/trace/bake/bake.h"

namespace models {

	constexpr int32_t bake_default_size = 1024;

	constexpr int32_t bake_default_samples = 48;

	bool bake_high_from_mesh ( const assets::model_mesh& mesh, int32_t want_mesh, int32_t want_call, render::trace_scene& out );

	void bake_vmat_text ( const wchar_t* material, base::writer& out );

	bool bake_texture_path ( const wchar_t* material, const wchar_t* kind, base::writer& out );

	void rgba_to_bgra ( const base::list < uint8_t >& rgba, base::list < uint8_t >& out );

}