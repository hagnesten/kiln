#pragma once

#include "assets/mesh_topology/mesh_topology.h"

namespace assets {

	bool read_resource_refs ( const base::list < uint8_t >& raw, base::list < base::text >& out );

	int32_t refs_block ( const editable_doc& doc );

	bool set_call_material ( editable_doc& doc, const topology_call& call, const wchar_t* material, base::text& problem );

}