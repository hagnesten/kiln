#pragma once

#include "assets/usd_crate/usd_crate.h"
#include "assets/usd_io/usd_io.h"
#include "assets/vmdl/vmdl.h"
#include "assets/mesh_import/mesh_import.h"

namespace assets {

	struct usdc_scene {

		crate_file file;
		base::list < int32_t > spec_of;
		base::list < int32_t > first_child;
		base::list < int32_t > next_sibling;

	};

	bool read_usdc ( const uint8_t* data, uint64_t size, import_mesh& out, base::text& problem );

	bool read_usdz ( const uint8_t* data, uint64_t size, import_mesh& out, base::text& problem );

	void write_usdc ( const model_mesh& mesh, base::list < uint8_t >& out );

	int32_t usdc_property ( const usdc_scene& scene, int32_t prim, const char* name );

	bool usdc_value ( const usdc_scene& scene, int32_t path, uint64_t& rep );

	bool usdc_values ( const usdc_scene& scene, int32_t prim, const char* name, base::list < double >& out, int32_t& width );

	usd_spread usdc_spread ( const usdc_scene& scene, int32_t path, usd_spread fallback );

	bool usdc_local ( const usdc_scene& scene, int32_t prim, double* matrix );

	void usdc_world ( const usdc_scene& scene, int32_t prim, double* matrix );

}