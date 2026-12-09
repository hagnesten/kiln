#include "assets/paint_layers/paint_layers.h"
#include "base/utility/utility.h"

void assets::composite_layers ( const base::list < float >& bottom, const base::list < paint_layer >& layers, base::list < float >& out ) {

	out = bottom;

	size_t texels = bottom.size ( ) / 3;

	for ( const paint_layer& layer : layers ) {

		if ( !layer.visible || layer.opacity <= 0.0f || layer.rgb.size ( ) != texels * 3 || layer.alpha.size ( ) != texels )
			continue;

		for ( size_t i = 0; i < texels; i++ ) {

			float a = layer.alpha [ i ] * layer.opacity;

			if ( a <= 0.0f )
				continue;

			for ( size_t k = 0; k < 3; k++ )
				out [ i * 3 + k ] += ( layer.rgb [ i * 3 + k ] - out [ i * 3 + k ] ) * base::min ( a, 1.0f );

		}

	}

}