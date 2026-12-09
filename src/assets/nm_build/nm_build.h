#pragma once

#include "assets/nm_anim/nm_anim.h"
#include "base/writer/writer.h"

namespace assets {

	constexpr float nm_default_fps = 30.0f;

	bool parse_kv3_writer ( const base::writer& text, kv3_tree& out, base::text& problem );

	uint32_t fourcc_of ( const char* name );

	void compose_nm_transform ( const nm_transform& parent, const nm_transform& local, nm_transform& out );

	bool build_nm_skeleton_doc ( const nm_skeleton& skeleton, editable_doc& out, base::text& problem );

	bool build_nm_clip_doc ( const wchar_t* skeleton_id, int32_t bones, const base::list < nm_transform >& poses, int32_t frames, float fps, editable_doc& out, base::text& problem );

}