#include "assets/compositor/compositor.h"
#include "base/math/math.h"

const assets::node_kind_info assets::comp_kinds [ comp_kind_count ] = {
	{ L"render", L"The rendered image", 0, true, { }, { } },
	{ L"albedo", L"The surface colors without light", 0, true, { }, { } },
	{ L"depth", L"Distance from the camera as gray, white at far", 0, true, { L"far" }, { 200.0f } },
	{ L"blur", L"Softens the image by a radius in pixels", 1, true, { L"radius" }, { 4.0f }, { L"image" } },
	{ L"glare", L"Bright parts bleed light around them", 1, true, { L"threshold", L"strength", L"radius" }, { 1.0f, 0.6f, 12.0f }, { L"image" } },
	{ L"exposure", L"Brighter or darker by stops", 1, true, { L"stops" }, { 0.0f }, { L"image" } },
	{ L"color_balance", L"Lift the shadows, bend the mid-tones, gain the highlights, and saturation", 1, true, { L"lift", L"gamma", L"gain", L"saturation" }, { 0.0f, 1.0f, 1.0f, 1.0f }, { L"image" } },
	{ L"vignette", L"Darkens toward the corners", 1, true, { L"amount", L"softness" }, { 0.4f, 0.5f }, { L"image" } },
	{ L"invert", L"Turns colors into their opposites", 1, true, { }, { }, { L"image" } },
	{ L"mix", L"Joins two images: mode 0 mix, 1 add, 2 multiply, 3 screen", 2, true, { L"mode", L"factor" }, { 0.0f, 0.5f }, { L"first", L"second" } },
	{ L"fog", L"Fades far surfaces into a color by depth", 1, true, { L"density", L"red", L"green", L"blue" }, { 0.01f, 0.7f, 0.75f, 0.8f }, { L"image" } },
	{ L"output", L"What is saved as the render", 1, false, { }, { }, { L"image" } },
	{ L"lens", L"Bends the picture like a lens: distortion above 0 bulges it into a barrel, below 0 pinches it; dispersion splits red and blue at the edges", 1, true, { L"distortion", L"dispersion" }, { 0.1f, 0.0f }, { L"image" } },
	{ L"key", L"Cuts out a color, such as a green screen: where the first image is within the tolerance of the key color the second shows through, fading over the softness", 2, true, { L"red", L"green", L"blue", L"tolerance", L"softness" }, { 0.0f, 1.0f, 0.0f, 0.3f, 0.1f }, { L"image", L"behind" } },
	{ L"spill", L"Takes the key color's light off the edges and surfaces it spilled onto: the key's strongest channel is held to the average of the other two, scaled by the amount", 1, true, { L"red", L"green", L"blue", L"amount" }, { 0.0f, 1.0f, 0.0f, 1.0f }, { L"image" } }
};

void assets::comp_remove_spill ( float* pixel, const float* key, float amount ) {

	int32_t main = 0;

	for ( int32_t k = 1; k < 3; k++ )
		if ( key [ k ] > key [ main ] )
			main = k;

	float limit = ( pixel [ ( main + 1 ) % 3 ] + pixel [ ( main + 2 ) % 3 ] ) * 0.5f;
	float spill = base::max ( pixel [ main ] - limit, 0.0f );

	pixel [ main ] -= spill * base::clamp ( amount, 0.0f, 1.0f );

}

void assets::comp_default_graph ( node_graph& graph ) {

	graph = node_graph ( );

	int32_t render = graph_add ( graph, comp_kinds, comp_kind_count, static_cast < int32_t > ( comp_kind::RENDER ), 40.0f, 60.0f );
	int32_t output = graph_add ( graph, comp_kinds, comp_kind_count, static_cast < int32_t > ( comp_kind::OUTPUT ), 420.0f, 60.0f );

	graph_connect ( graph, comp_kinds, render, output, 0 );

}

void assets::comp_blur ( base::list < float >& image, int32_t width, int32_t height, int32_t radius ) {

	if ( radius <= 0 || width <= 0 || height <= 0 )
		return;

	base::list < float > temp;

	temp.resize ( image.count ( ) );

	for ( int32_t pass = 0; pass < 3; pass++ ) {

		for ( int32_t y = 0; y < height; y++ )
			for ( int32_t k = 0; k < 3; k++ ) {

				double sum = 0.0;
				int32_t count = 0;

				for ( int32_t x = -radius; x <= radius; x++ )
					if ( x >= 0 && x < width ) {

						sum += image [ static_cast < size_t > ( ( y * width + x ) * 3 + k ) ];
						count++;

					}

				for ( int32_t x = 0; x < width; x++ ) {

					temp [ static_cast < size_t > ( ( y * width + x ) * 3 + k ) ] = static_cast < float > ( sum / base::max ( count, 1 ) );

					int32_t leave = x - radius;
					int32_t enter = x + radius + 1;

					if ( leave >= 0 ) {

						sum -= image [ static_cast < size_t > ( ( y * width + leave ) * 3 + k ) ];
						count--;

					}

					if ( enter < width ) {

						sum += image [ static_cast < size_t > ( ( y * width + enter ) * 3 + k ) ];
						count++;

					}

				}

			}

		for ( int32_t x = 0; x < width; x++ )
			for ( int32_t k = 0; k < 3; k++ ) {

				double sum = 0.0;
				int32_t count = 0;

				for ( int32_t y = -radius; y <= radius; y++ )
					if ( y >= 0 && y < height ) {

						sum += temp [ static_cast < size_t > ( ( y * width + x ) * 3 + k ) ];
						count++;

					}

				for ( int32_t y = 0; y < height; y++ ) {

					image [ static_cast < size_t > ( ( y * width + x ) * 3 + k ) ] = static_cast < float > ( sum / base::max ( count, 1 ) );

					int32_t leave = y - radius;
					int32_t enter = y + radius + 1;

					if ( leave >= 0 ) {

						sum -= temp [ static_cast < size_t > ( ( leave * width + x ) * 3 + k ) ];
						count--;

					}

					if ( enter < height ) {

						sum += temp [ static_cast < size_t > ( ( enter * width + x ) * 3 + k ) ];
						count++;

					}

				}

			}

	}

}

bool assets::comp_evaluate ( const node_graph& graph, const comp_input& input, base::list < float >& out ) {

	size_t pixels = static_cast < size_t > ( input.width ) * static_cast < size_t > ( input.height );

	out.clear ( );

	if ( !input.color || !pixels )
		return false;

	int32_t output = -1;

	for ( int32_t n = 0; n < graph.nodes.count ( ) && output < 0; n++ )
		if ( graph.nodes [ static_cast < size_t > ( n ) ].kind == static_cast < int32_t > ( comp_kind::OUTPUT ) )
			output = n;

	if ( output < 0 ) {

		out.resize ( pixels * 3 );

		for ( size_t i = 0; i < pixels * 3; i++ )
			out [ i ] = input.color [ i ];

		return true;

	}

	base::list < base::list < float > > images;
	base::list < uint8_t > done;

	images.resize ( static_cast < size_t > ( graph.nodes.count ( ) ) );
	done.fill ( static_cast < size_t > ( graph.nodes.count ( ) ), 0 );

	auto render_color = [ & ] ( base::list < float >& into ) {

		into.resize ( pixels * 3 );

		for ( size_t i = 0; i < pixels * 3; i++ )
			into [ i ] = input.color [ i ];

	};

	auto evaluate = [ & ] ( auto& self, int32_t node, int32_t depth ) -> const base::list < float >& {

		base::list < float >& image = images [ static_cast < size_t > ( node ) ];

		if ( done [ static_cast < size_t > ( node ) ] || depth > node_graph_limit )
			return image;

		done [ static_cast < size_t > ( node ) ] = 1;

		const graph_node& item = graph.nodes [ static_cast < size_t > ( node ) ];
		const float* v = item.values;
		comp_kind kind = static_cast < comp_kind > ( item.kind );

		auto take = [ & ] ( int32_t socket, base::list < float >& into ) {

			int32_t from = graph_source ( graph, node, socket );

			if ( from >= 0 )
				into = self ( self, from, depth + 1 );
			else if ( socket == 0 )
				render_color ( into );
			else
				into.fill ( pixels * 3, 0.0f );

			if ( into.count ( ) != pixels * 3 )
				into.fill ( pixels * 3, 0.0f );

		};

		switch ( kind ) {

			case comp_kind::RENDER:
				render_color ( image );
				break;

			case comp_kind::ALBEDO:

				image.resize ( pixels * 3 );

				for ( size_t i = 0; i < pixels * 3; i++ )
					image [ i ] = input.albedo ? input.albedo [ i ] : 0.0f;

				break;

			case comp_kind::DEPTH:

				image.resize ( pixels * 3 );

				for ( size_t i = 0; i < pixels; i++ ) {

					float d = input.depth ? base::clamp ( input.depth [ i ] / base::max ( v [ 0 ], 1e-3f ), 0.0f, 1.0f ) : 0.0f;

					image [ i * 3 ] = image [ i * 3 + 1 ] = image [ i * 3 + 2 ] = d;

				}

				break;

			case comp_kind::BLUR:

				take ( 0, image );
				comp_blur ( image, input.width, input.height, static_cast < int32_t > ( base::clamp ( v [ 0 ], 0.0f, 256.0f ) ) );

				break;

			case comp_kind::GLARE: {

				take ( 0, image );

				base::list < float > bright;

				bright.resize ( pixels * 3 );

				for ( size_t i = 0; i < pixels * 3; i++ )
					bright [ i ] = base::max ( image [ i ] - v [ 0 ], 0.0f );

				comp_blur ( bright, input.width, input.height, static_cast < int32_t > ( base::clamp ( v [ 2 ], 1.0f, 256.0f ) ) );

				for ( size_t i = 0; i < pixels * 3; i++ )
					image [ i ] += bright [ i ] * v [ 1 ];

				break;

			}

			case comp_kind::EXPOSURE: {

				take ( 0, image );

				float scale = math::pow ( 2.0f, v [ 0 ] );

				for ( float& value : image )
					value *= scale;

				break;

			}

			case comp_kind::COLOR_BALANCE:

				take ( 0, image );

				for ( size_t i = 0; i < pixels; i++ ) {

					float* p = image.data ( ) + i * 3;
					float gray = p [ 0 ] * 0.2126f + p [ 1 ] * 0.7152f + p [ 2 ] * 0.0722f;

					for ( int32_t k = 0; k < 3; k++ ) {

						float value = gray + ( p [ k ] - gray ) * v [ 3 ];
						float lifted = value * v [ 2 ] + v [ 0 ] * ( 1.0f - base::clamp ( value, 0.0f, 1.0f ) );

						p [ k ] = lifted > 0.0f ? math::pow ( lifted, 1.0f / base::max ( v [ 1 ], 0.01f ) ) : lifted;

					}

				}

				break;

			case comp_kind::VIGNETTE: {

				take ( 0, image );

				float half_w = static_cast < float > ( input.width ) * 0.5f;
				float half_h = static_cast < float > ( input.height ) * 0.5f;
				float corner = math::sqrt ( half_w * half_w + half_h * half_h );

				for ( int32_t y = 0; y < input.height; y++ )
					for ( int32_t x = 0; x < input.width; x++ ) {

						float dx = static_cast < float > ( x ) + 0.5f - half_w;
						float dy = static_cast < float > ( y ) + 0.5f - half_h;
						float r = math::sqrt ( dx * dx + dy * dy ) / corner;
						float start = 1.0f - base::clamp ( v [ 1 ], 0.01f, 1.0f );
						float t = base::clamp ( ( r - start ) / base::max ( 1.0f - start, 1e-3f ), 0.0f, 1.0f );
						float shade = 1.0f - v [ 0 ] * t * t * ( 3.0f - 2.0f * t );

						for ( int32_t k = 0; k < 3; k++ )
							image [ static_cast < size_t > ( ( y * input.width + x ) * 3 + k ) ] *= shade;

					}

				break;

			}

			case comp_kind::INVERT:

				take ( 0, image );

				for ( float& value : image )
					value = 1.0f - value;

				break;

			case comp_kind::MIX: {

				base::list < float > other;

				take ( 0, image );
				take ( 1, other );

				int32_t mode = static_cast < int32_t > ( v [ 0 ] );
				float factor = base::clamp ( v [ 1 ], 0.0f, 1.0f );

				for ( size_t i = 0; i < pixels * 3; i++ ) {

					float a = image [ i ];
					float b = other [ i ];
					float joined = mode == 1 ? a + b : mode == 2 ? a * b : mode == 3 ? 1.0f - ( 1.0f - a ) * ( 1.0f - b ) : b;

					image [ i ] = a + ( joined - a ) * factor;

				}

				break;

			}

			case comp_kind::FOG:

				take ( 0, image );

				for ( size_t i = 0; i < pixels && input.depth; i++ ) {

					float amount = 1.0f - math::exp ( -base::max ( v [ 0 ], 0.0f ) * base::max ( input.depth [ i ], 0.0f ) );

					for ( int32_t k = 0; k < 3; k++ )
						image [ i * 3 + static_cast < size_t > ( k ) ] += ( v [ 1 + k ] - image [ i * 3 + static_cast < size_t > ( k ) ] ) * amount;

				}

				break;

			case comp_kind::OUTPUT:
				take ( 0, image );
				break;

			case comp_kind::LENS: {

				base::list < float > source;

				take ( 0, source );
				image.resize ( pixels * 3 );

				float half_w = static_cast < float > ( input.width ) * 0.5f;
				float half_h = static_cast < float > ( input.height ) * 0.5f;
				float reach = half_w * half_w + half_h * half_h;

				for ( int32_t y = 0; y < input.height; y++ )
					for ( int32_t x = 0; x < input.width; x++ ) {

						float dx = static_cast < float > ( x ) + 0.5f - half_w;
						float dy = static_cast < float > ( y ) + 0.5f - half_h;
						float r2 = ( dx * dx + dy * dy ) / reach;

						for ( int32_t k = 0; k < 3; k++ ) {

							float bend = 1.0f + ( v [ 0 ] + v [ 1 ] * static_cast < float > ( 1 - k ) ) * r2;
							float sx = base::clamp ( half_w + dx * bend - 0.5f, 0.0f, static_cast < float > ( input.width - 1 ) );
							float sy = base::clamp ( half_h + dy * bend - 0.5f, 0.0f, static_cast < float > ( input.height - 1 ) );
							int32_t x0 = static_cast < int32_t > ( sx );
							int32_t y0 = static_cast < int32_t > ( sy );
							int32_t x1 = base::min ( x0 + 1, input.width - 1 );
							int32_t y1 = base::min ( y0 + 1, input.height - 1 );
							float fx = sx - static_cast < float > ( x0 );
							float fy = sy - static_cast < float > ( y0 );
							float top = source [ static_cast < size_t > ( ( y0 * input.width + x0 ) * 3 + k ) ] * ( 1.0f - fx ) + source [ static_cast < size_t > ( ( y0 * input.width + x1 ) * 3 + k ) ] * fx;
							float low = source [ static_cast < size_t > ( ( y1 * input.width + x0 ) * 3 + k ) ] * ( 1.0f - fx ) + source [ static_cast < size_t > ( ( y1 * input.width + x1 ) * 3 + k ) ] * fx;

							image [ static_cast < size_t > ( ( y * input.width + x ) * 3 + k ) ] = top * ( 1.0f - fy ) + low * fy;

						}

					}

				break;

			}

			case comp_kind::KEY: {

				base::list < float > behind;

				take ( 0, image );
				take ( 1, behind );

				float edge = base::max ( v [ 3 ], 0.0f );
				float soft = base::max ( v [ 4 ], 1e-4f );

				for ( size_t i = 0; i < pixels; i++ ) {

					float* p = image.data ( ) + i * 3;
					float d [ 3 ] = { p [ 0 ] - v [ 0 ], p [ 1 ] - v [ 1 ], p [ 2 ] - v [ 2 ] };
					float away = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );
					float t = base::clamp ( ( away - edge ) / soft, 0.0f, 1.0f );
					float keep = t * t * ( 3.0f - 2.0f * t );

					for ( size_t k = 0; k < 3; k++ )
						p [ k ] = behind [ i * 3 + k ] + ( p [ k ] - behind [ i * 3 + k ] ) * keep;

				}

				break;

			}

			case comp_kind::SPILL:

				take ( 0, image );

				for ( size_t i = 0; i < pixels; i++ )
					comp_remove_spill ( image.data ( ) + i * 3, v, v [ 3 ] );

				break;

		}

		return image;

	};

	out = evaluate ( evaluate, output, 0 );

	return out.count ( ) == pixels * 3;

}