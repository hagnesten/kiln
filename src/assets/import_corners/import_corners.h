#pragma once

#include "assets/mesh_import/mesh_import.h"

namespace assets {

	struct import_corner {

		float values [ 8 ] = { };

	};

	void corners_to_mesh ( base::list < import_corner >& corners, bool normals, bool uvs, import_mesh& out );

	void y_up_corner ( import_corner& corner );

}