#pragma once

#include "assets/mesh_topology/mesh_topology.h"
#include "assets/mesh_edit/mesh_edit.h"

namespace assets {

	struct compact_report {

		int32_t removed = 0;
		int32_t kept = 0;

	};

	bool compact_vertex_buffer ( editable_doc& doc, int32_t mesh, int32_t vertex_buffer, base::list < int32_t >& raw_blocks, compact_report& report, base::text& problem );

}