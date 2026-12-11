#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	constexpr int32_t paint_layer_limit = 16;

	struct paint_layer {

		base::text name;
		base::list < float > rgb;
		base::list < float > alpha;
		float opacity = 1.0f;
		bool visible = true;

	};

	struct paint_stack {

		int32_t canvas = -1;
		base::list < paint_layer > layers;
		base::list < float > bottom;
		int32_t active = -1;

	};

	void composite_layers ( const base::list < float >& bottom, const base::list < paint_layer >& layers, base::list < float >& out );

}