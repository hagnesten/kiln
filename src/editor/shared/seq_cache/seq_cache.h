#pragma once

#include "base/text/text.h"
#include "loader/images/images.h"

namespace models {

	struct seq_cached {

		base::text path;
		loader::picture picture;
		bool loaded = false;

	};

}