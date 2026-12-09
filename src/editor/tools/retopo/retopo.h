#pragma once

#include "editor/core/core.h"
#include "editor/shared/doc_history/doc_history.h"
#include "assets/quad_remesh/quad_remesh.h"
#include "assets/shrinkwrap/shrinkwrap.h"

namespace models {

	bool quad_remesh_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const assets::quad_settings& settings, doc_history::doc_step* step, assets::quad_report& out, base::text& problem );

	bool shrinkwrap_doc ( assets::editable_doc& doc, int32_t mesh, int32_t call, const render::trace_scene& target, float offset, doc_history::doc_step* step, assets::shrinkwrap_report& out, base::text& problem );

}