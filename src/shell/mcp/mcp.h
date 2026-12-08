#pragma once

#include "shell/app/app.h"
#include "base/json/json.h"

namespace shell {

	constexpr const char* mcp_server_name = "kiln";

	constexpr const char* mcp_server_version = "0.1";

	constexpr const char* mcp_instructions = "Kiln is a 3D modeling studio for regular meshes and Counter-Strike 2 models. Every model_ tool works on the open model and records one undo step. Open a game archive with model_archive (or start from nothing with model_new), open a model with model_open, read it with model_outline and model_fields, build and shape it with model_body, model_subdivide, model_sculpt, model_remesh, model_paint and the mesh tools, then write it as a CS2 .vmdl_c with model_save, as source .vmdl with model_export_vmdl, into a VPK with model_save_vpk, or as glTF, OBJ, SMD or DMX with model_export_file and model_export_gltf. model_render returns a picture of the current state and model_checks lists problems before shipping.";

	void write_schema ( const char* params, json::writer& out );

	bool mcp_call ( app& owner, const char* name, const json::value* args, base::list < wchar_t >& out );

	void mcp_message ( app& owner, const json::value& message, json::writer& reply );

	bool mcp_mode ( );

}