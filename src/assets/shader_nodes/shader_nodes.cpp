#include "assets/shader_nodes/shader_nodes.h"
#include "base/math/math.h"
#include "base/utility/utility.h"

const assets::node_kind_info assets::shader_kinds [ shader_kind_count ] = {
	{ L"coordinates", L"Where the surface is: mode 0 position, 1 UV, 2 normal, times a scale", 0, true, { L"mode", L"scale" }, { 0.0f, 0.1f } },
	{ L"value", L"One number for every point", 0, true, { L"value" }, { 0.5f } },
	{ L"color", L"One color for every point", 0, true, { L"red", L"green", L"blue" }, { 0.8f, 0.3f, 0.2f } },
	{ L"checker", L"Alternating squares of two colors", 3, true, { L"scale", L"first", L"second" }, { 4.0f, 0.9f, 0.1f }, { L"vector", L"first", L"second" } },
	{ L"noise", L"Cloudy random gray, with more fine detail as detail rises", 1, true, { L"scale", L"detail", L"roughness" }, { 4.0f, 4.0f, 0.5f }, { L"vector" } },
	{ L"wave", L"Bands along an axis: 0 x, 1 y, 2 z, 3 rings; distortion bends them with noise", 1, true, { L"scale", L"distortion", L"axis" }, { 4.0f, 0.0f, 0.0f }, { L"vector" } },
	{ L"gradient", L"Black to white along an axis (0 x, 1 y, 2 z) from low to high", 1, true, { L"axis", L"low", L"high" }, { 2.0f, -1.0f, 1.0f }, { L"vector" } },
	{ L"voronoi", L"Cells around random points: mode 0 distance to the nearest, 1 a color per cell", 1, true, { L"scale", L"mode" }, { 4.0f, 0.0f }, { L"vector" } },
	{ L"ramp", L"Turns a number into a color between a low and a high color", 1, true, { L"low red", L"low green", L"low blue", L"high red", L"high green", L"high blue" }, { 0.05f, 0.08f, 0.2f, 0.95f, 0.55f, 0.15f }, { L"factor" } },
	{ L"mix", L"Joins two colors by a factor: mode 0 mix, 1 add, 2 multiply, 3 screen", 3, true, { L"factor", L"mode" }, { 0.5f, 0.0f }, { L"factor", L"first", L"second" } },
	{ L"math", L"Per channel: mode 0 add, 1 subtract, 2 multiply, 3 divide, 4 power, 5 minimum, 6 maximum, 7 greater than", 2, true, { L"mode", L"first", L"second" }, { 2.0f, 0.5f, 0.5f }, { L"first", L"second" } },
	{ L"facing", L"Bright where the surface turns away from the camera, for rims and edges", 0, true, { L"power" }, { 2.0f } },
	{ L"mapping", L"Moves and stretches a vector before textures read it: offset x y z, then scale x y z", 1, true, { L"offset x", L"offset y", L"offset z", L"scale x", L"scale y", L"scale z" }, { 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f }, { L"vector" } },
	{ L"bump", L"Fakes small dents and ridges from a height: plug a texture into height and this into the output's normal", 1, true, { L"strength", L"distance" }, { 1.0f, 0.1f }, { L"height" } },
	{ L"output", L"The material: color, roughness, metallic, emission and normal; an open input keeps the material's own value", 5, false, { L"glow" }, { 1.0f }, { L"color", L"roughness", L"metallic", L"emission", L"normal" } },
	{ L"image", L"One of the material's picture files wrapped onto the surface by its UVs, or by a linked vector, repeated scale times; picture picks which, from 0, and each image node can show its own; pick the .png or .jpg file below", 1, true, { L"scale", L"picture" }, { 1.0f, 0.0f }, { L"vector" } }
};

int32_t assets::shader_picture_slot ( float value, int32_t count ) {

	if ( count < 1 )
		return -1;

	return base::clamp ( static_cast < int32_t > ( value + 0.5f ), 0, count - 1 );

}

int32_t assets::split_pictures ( const wchar_t* paths, base::list < base::text >& out ) {

	out.clear ( );

	for ( const wchar_t* at = paths ? paths : L""; *at && out.count ( ) < shader_picture_limit; ) {

		const wchar_t* end = at;

		while ( *end && *end != L'|' )
			end++;

		int32_t length = static_cast < int32_t > ( end - at );
		wchar_t piece [ 520 ] = { };

		for ( int32_t i = 0; i < length && i < 519; i++ )
			piece [ i ] = at [ i ];

		out.push ( base::text ( piece ) );
		at = *end ? end + 1 : end;

	}

	while ( !out.empty ( ) && out.back ( ).empty ( ) )
		out.pop ( );

	return out.count ( );

}

void assets::join_pictures ( const base::list < base::text >& paths, base::text& out ) {

	int32_t used = paths.count ( );

	while ( used > 0 && paths [ static_cast < size_t > ( used - 1 ) ].empty ( ) )
		used--;

	wchar_t joined [ 4200 ] = { };
	int32_t n = 0;

	for ( int32_t p = 0; p < used; p++ ) {

		if ( p && n < 4199 )
			joined [ n++ ] = L'|';

		for ( const wchar_t* c = paths [ static_cast < size_t > ( p ) ].get ( ) ? paths [ static_cast < size_t > ( p ) ].get ( ) : L""; *c && n < 4199; c++ )
			joined [ n++ ] = *c;

	}

	out = base::text ( joined );

}

void assets::shader_picture_from ( const uint8_t* bgra, int32_t width, int32_t height, shader_picture& out ) {

	out = shader_picture ( );

	if ( !bgra || width < 1 || height < 1 )
		return;

	out.width = width;
	out.height = height;
	out.colors.resize ( static_cast < size_t > ( width ) * static_cast < size_t > ( height ) * 3 );

	for ( size_t i = 0; i < static_cast < size_t > ( width ) * static_cast < size_t > ( height ); i++ )
		for ( size_t k = 0; k < 3; k++ ) {

			float stored = static_cast < float > ( bgra [ i * 4 + ( 2 - k ) ] ) / 255.0f;

			out.colors [ i * 3 + k ] = math::pow ( stored, 2.2f );

		}

}

void assets::shader_sample ( const shader_picture& picture, float u, float v, float* out ) {

	if ( picture.width < 1 || picture.height < 1 || picture.colors.count ( ) < picture.width * picture.height * 3 ) {

		out [ 0 ] = 1.0f;
		out [ 1 ] = 0.0f;
		out [ 2 ] = 1.0f;

		return;

	}

	float x = ( u - math::floor ( u ) ) * static_cast < float > ( picture.width ) - 0.5f;
	float y = ( 1.0f - ( v - math::floor ( v ) ) ) * static_cast < float > ( picture.height ) - 0.5f;
	float fx = math::floor ( x );
	float fy = math::floor ( y );
	int32_t x0 = ( static_cast < int32_t > ( fx ) % picture.width + picture.width ) % picture.width;
	int32_t y0 = ( static_cast < int32_t > ( fy ) % picture.height + picture.height ) % picture.height;
	int32_t x1 = ( x0 + 1 ) % picture.width;
	int32_t y1 = ( y0 + 1 ) % picture.height;
	float tx = x - fx;
	float ty = y - fy;

	for ( int32_t k = 0; k < 3; k++ ) {

		float top = math::lerp ( picture.colors [ static_cast < size_t > ( ( y0 * picture.width + x0 ) * 3 + k ) ], picture.colors [ static_cast < size_t > ( ( y0 * picture.width + x1 ) * 3 + k ) ], tx );
		float low = math::lerp ( picture.colors [ static_cast < size_t > ( ( y1 * picture.width + x0 ) * 3 + k ) ], picture.colors [ static_cast < size_t > ( ( y1 * picture.width + x1 ) * 3 + k ) ], tx );

		out [ k ] = math::lerp ( top, low, ty );

	}

}

void assets::shader_default_graph ( node_graph& graph ) {

	graph = node_graph ( );
	graph_add ( graph, shader_kinds, shader_kind_count, static_cast < int32_t > ( shader_kind::OUTPUT ), 420.0f, 40.0f );

}

bool assets::shader_compile ( const node_graph& graph, shader_program& out ) {

	out = shader_program ( );

	int32_t output = -1;

	for ( int32_t n = 0; n < graph.nodes.count ( ) && output < 0; n++ )
		if ( graph.nodes [ static_cast < size_t > ( n ) ].kind == static_cast < int32_t > ( shader_kind::OUTPUT ) )
			output = n;

	if ( output < 0 )
		return false;

	base::list < int32_t > placed;
	base::list < int32_t > state;
	base::list < int32_t > stack;

	placed.resize ( graph.nodes.count ( ) );
	state.resize ( graph.nodes.count ( ) );

	for ( int32_t n = 0; n < graph.nodes.count ( ); n++ ) {

		placed [ static_cast < size_t > ( n ) ] = -1;
		state [ static_cast < size_t > ( n ) ] = 0;

	}

	stack.push ( output );

	while ( !stack.empty ( ) ) {

		int32_t n = stack [ stack.count ( ) - 1 ];
		const graph_node& node = graph.nodes [ static_cast < size_t > ( n ) ];
		const node_kind_info& info = shader_kinds [ node.kind ];

		if ( state [ static_cast < size_t > ( n ) ] == 0 ) {

			state [ static_cast < size_t > ( n ) ] = 1;

			for ( int32_t s = 0; s < info.inputs; s++ ) {

				int32_t from = graph_source ( graph, n, s );

				if ( from >= 0 && state [ static_cast < size_t > ( from ) ] == 0 )
					stack.push ( from );
				else if ( from >= 0 && state [ static_cast < size_t > ( from ) ] == 1 )
					return false;

			}

			continue;

		}

		stack.pop ( );

		if ( state [ static_cast < size_t > ( n ) ] == 2 )
			continue;

		state [ static_cast < size_t > ( n ) ] = 2;

		if ( out.steps.count ( ) >= shader_program_limit )
			return false;

		shader_step& step = out.steps.emplace ( );

		step.kind = node.kind;

		for ( int32_t f = 0; f < node_value_count; f++ )
			step.values [ f ] = node.values [ f ];

		for ( int32_t s = 0; s < info.inputs; s++ ) {

			int32_t from = graph_source ( graph, n, s );

			step.inputs [ s ] = from >= 0 ? placed [ static_cast < size_t > ( from ) ] : -1;

		}

		placed [ static_cast < size_t > ( n ) ] = out.steps.count ( ) - 1;

	}

	out.output = placed [ static_cast < size_t > ( output ) ];

	return out.output >= 0;

}

uint32_t assets::shader_hash ( int32_t x, int32_t y, int32_t z, uint32_t seed ) {

	uint32_t h = static_cast < uint32_t > ( x ) * 0x8da6b343u ^ static_cast < uint32_t > ( y ) * 0xd8163841u ^ static_cast < uint32_t > ( z ) * 0xcb1ab31fu ^ seed * 0x27d4eb2du;

	h ^= h >> 15;
	h *= 0x2c1b3c6du;
	h ^= h >> 12;
	h *= 0x297a2d39u;
	h ^= h >> 15;

	return h;

}

float assets::shader_unit ( uint32_t h ) {

	return static_cast < float > ( h & 0xffffffu ) / 16777215.0f;

}

float assets::shader_noise ( float x, float y, float z ) {

	float fx = math::floor ( x );
	float fy = math::floor ( y );
	float fz = math::floor ( z );
	int32_t ix = static_cast < int32_t > ( fx );
	int32_t iy = static_cast < int32_t > ( fy );
	int32_t iz = static_cast < int32_t > ( fz );
	float tx = x - fx;
	float ty = y - fy;
	float tz = z - fz;

	tx = tx * tx * tx * ( tx * ( tx * 6.0f - 15.0f ) + 10.0f );
	ty = ty * ty * ty * ( ty * ( ty * 6.0f - 15.0f ) + 10.0f );
	tz = tz * tz * tz * ( tz * ( tz * 6.0f - 15.0f ) + 10.0f );

	float corner [ 8 ];

	for ( int32_t c = 0; c < 8; c++ )
		corner [ c ] = shader_unit ( shader_hash ( ix + ( c & 1 ), iy + ( ( c >> 1 ) & 1 ), iz + ( ( c >> 2 ) & 1 ), 7u ) );

	float a = math::lerp ( math::lerp ( corner [ 0 ], corner [ 1 ], tx ), math::lerp ( corner [ 2 ], corner [ 3 ], tx ), ty );
	float b = math::lerp ( math::lerp ( corner [ 4 ], corner [ 5 ], tx ), math::lerp ( corner [ 6 ], corner [ 7 ], tx ), ty );

	return math::lerp ( a, b, tz );

}

float assets::shader_fractal ( const float* p, float scale, float detail, float roughness ) {

	int32_t octaves = base::max ( 1, base::min ( 8, static_cast < int32_t > ( detail ) ) );
	float sum = 0.0f;
	float weight = 1.0f;
	float total = 0.0f;
	float frequency = scale;

	for ( int32_t o = 0; o < octaves; o++ ) {

		sum += shader_noise ( p [ 0 ] * frequency + static_cast < float > ( o ) * 17.3f, p [ 1 ] * frequency, p [ 2 ] * frequency ) * weight;
		total += weight;
		weight *= base::max ( 0.0f, base::min ( 1.0f, roughness ) );
		frequency *= 2.0f;

	}

	return total > 0.0f ? sum / total : 0.0f;

}

float assets::shader_gray ( const float* value ) {

	return ( value [ 0 ] + value [ 1 ] + value [ 2 ] ) / 3.0f;

}

bool assets::shader_values ( const shader_program& program, const shader_point& point, float ( *values ) [ 3 ] ) {

	if ( program.output < 0 || program.output >= program.steps.count ( ) || program.steps.count ( ) > shader_program_limit )
		return false;

	for ( int32_t i = 0; i < program.steps.count ( ); i++ ) {

		const shader_step& step = program.steps [ static_cast < size_t > ( i ) ];
		const float* v = step.values;
		float* result = values [ i ];
		float position [ 3 ] = { point.position [ 0 ] * 0.1f, point.position [ 1 ] * 0.1f, point.position [ 2 ] * 0.1f };

		auto input = [ & ] ( int32_t s ) -> const float* {

			int32_t from = step.inputs [ s ];

			return from >= 0 && from < i ? values [ from ] : nullptr;

		};

		auto vector = [ & ] ( ) -> const float* {

			const float* linked = input ( 0 );

			return linked ? linked : position;

		};

		auto gray = [ & ] ( float g ) {

			result [ 0 ] = g;
			result [ 1 ] = g;
			result [ 2 ] = g;

		};

		switch ( static_cast < shader_kind > ( step.kind ) ) {

			case shader_kind::COORDINATES: {

				int32_t mode = static_cast < int32_t > ( v [ 0 ] );
				float scale = mode == 0 ? v [ 1 ] : v [ 1 ] * 10.0f;

				for ( int32_t k = 0; k < 3; k++ )
					result [ k ] = ( mode == 1 ? ( k < 2 ? point.uv [ k ] : 0.0f ) : mode == 2 ? point.normal [ k ] : point.position [ k ] ) * scale;

				break;

			}

			case shader_kind::VALUE:
				gray ( v [ 0 ] );
				break;

			case shader_kind::COLOR:
				for ( int32_t k = 0; k < 3; k++ )
					result [ k ] = v [ k ];
				break;

			case shader_kind::CHECKER: {

				const float* p = vector ( );
				int32_t cells = static_cast < int32_t > ( math::floor ( p [ 0 ] * v [ 0 ] ) ) + static_cast < int32_t > ( math::floor ( p [ 1 ] * v [ 0 ] ) ) + static_cast < int32_t > ( math::floor ( p [ 2 ] * v [ 0 ] ) );
				bool odd = ( cells & 1 ) != 0;
				const float* pick = input ( odd ? 2 : 1 );

				for ( int32_t k = 0; k < 3; k++ )
					result [ k ] = pick ? pick [ k ] : v [ odd ? 2 : 1 ];

				break;

			}

			case shader_kind::NOISE:
				gray ( shader_fractal ( vector ( ), v [ 0 ], v [ 1 ], v [ 2 ] ) );
				break;

			case shader_kind::WAVE: {

				const float* p = vector ( );
				int32_t axis = base::max ( 0, base::min ( 3, static_cast < int32_t > ( v [ 2 ] ) ) );
				float along = axis == 3 ? math::sqrt ( p [ 0 ] * p [ 0 ] + p [ 1 ] * p [ 1 ] + p [ 2 ] * p [ 2 ] ) : p [ axis ];

				if ( v [ 1 ] != 0.0f )
					along += v [ 1 ] * ( shader_fractal ( p, v [ 0 ], 3.0f, 0.5f ) - 0.5f );

				gray ( 0.5f + 0.5f * math::sin ( along * v [ 0 ] * 6.2831853f ) );
				break;

			}

			case shader_kind::GRADIENT: {

				const float* p = vector ( );
				int32_t axis = base::max ( 0, base::min ( 2, static_cast < int32_t > ( v [ 0 ] ) ) );
				float span = v [ 2 ] - v [ 1 ];

				gray ( span != 0.0f ? base::max ( 0.0f, base::min ( 1.0f, ( p [ axis ] - v [ 1 ] ) / span ) ) : 0.0f );
				break;

			}

			case shader_kind::VORONOI: {

				const float* p = vector ( );
				float q [ 3 ] = { p [ 0 ] * v [ 0 ], p [ 1 ] * v [ 0 ], p [ 2 ] * v [ 0 ] };
				int32_t cell [ 3 ] = { static_cast < int32_t > ( math::floor ( q [ 0 ] ) ), static_cast < int32_t > ( math::floor ( q [ 1 ] ) ), static_cast < int32_t > ( math::floor ( q [ 2 ] ) ) };
				float best = 1e30f;
				uint32_t owner = 0;

				for ( int32_t dz = -1; dz <= 1; dz++ )
					for ( int32_t dy = -1; dy <= 1; dy++ )
						for ( int32_t dx = -1; dx <= 1; dx++ ) {

							int32_t c [ 3 ] = { cell [ 0 ] + dx, cell [ 1 ] + dy, cell [ 2 ] + dz };
							uint32_t h = shader_hash ( c [ 0 ], c [ 1 ], c [ 2 ], 31u );
							float d [ 3 ] = { static_cast < float > ( c [ 0 ] ) + shader_unit ( h ) - q [ 0 ], static_cast < float > ( c [ 1 ] ) + shader_unit ( h * 747796405u + 1u ) - q [ 1 ], static_cast < float > ( c [ 2 ] ) + shader_unit ( h * 2891336453u + 3u ) - q [ 2 ] };
							float length = d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ];

							if ( length < best ) {

								best = length;
								owner = h;

							}

						}

				if ( static_cast < int32_t > ( v [ 1 ] ) == 1 ) {

					result [ 0 ] = shader_unit ( owner );
					result [ 1 ] = shader_unit ( owner * 1103515245u + 12345u );
					result [ 2 ] = shader_unit ( owner * 2654435761u + 7u );

				} else
					gray ( base::min ( 1.0f, math::sqrt ( best ) ) );

				break;

			}

			case shader_kind::RAMP: {

				const float* linked = input ( 0 );
				float t = base::max ( 0.0f, base::min ( 1.0f, linked ? shader_gray ( linked ) : 0.5f ) );

				for ( int32_t k = 0; k < 3; k++ )
					result [ k ] = math::lerp ( v [ k ], v [ k + 3 ], t );

				break;

			}

			case shader_kind::MIX: {

				const float* factor = input ( 0 );
				const float* a = input ( 1 );
				const float* b = input ( 2 );
				float t = base::max ( 0.0f, base::min ( 1.0f, factor ? shader_gray ( factor ) : v [ 0 ] ) );
				int32_t mode = static_cast < int32_t > ( v [ 1 ] );

				for ( int32_t k = 0; k < 3; k++ ) {

					float x = a ? a [ k ] : 0.0f;
					float y = b ? b [ k ] : 1.0f;
					float joined = mode == 1 ? x + y : mode == 2 ? x * y : mode == 3 ? 1.0f - ( 1.0f - x ) * ( 1.0f - y ) : y;

					result [ k ] = math::lerp ( x, joined, t );

				}

				break;

			}

			case shader_kind::MATH: {

				const float* a = input ( 0 );
				const float* b = input ( 1 );
				int32_t mode = static_cast < int32_t > ( v [ 0 ] );

				for ( int32_t k = 0; k < 3; k++ ) {

					float x = a ? a [ k ] : v [ 1 ];
					float y = b ? b [ k ] : v [ 2 ];
					float r = 0.0f;

					switch ( mode ) {

						case 0: r = x + y; break;
						case 1: r = x - y; break;
						case 2: r = x * y; break;
						case 3: r = y != 0.0f ? x / y : 0.0f; break;
						case 4: r = x > 0.0f ? math::pow ( x, y ) : 0.0f; break;
						case 5: r = base::min ( x, y ); break;
						case 6: r = base::max ( x, y ); break;
						default: r = x > y ? 1.0f : 0.0f; break;

					}

					result [ k ] = r;

				}

				break;

			}

			case shader_kind::FACING: {

				float facing = math::abs ( point.normal [ 0 ] * point.view [ 0 ] + point.normal [ 1 ] * point.view [ 1 ] + point.normal [ 2 ] * point.view [ 2 ] );
				float edge = base::max ( 0.0f, 1.0f - facing );

				gray ( edge > 0.0f ? math::pow ( edge, base::max ( 0.05f, v [ 0 ] ) ) : 0.0f );
				break;

			}

			case shader_kind::MAPPING: {

				const float* p = vector ( );

				for ( int32_t k = 0; k < 3; k++ )
					result [ k ] = ( p [ k ] + v [ k ] ) * v [ k + 3 ];

				break;

			}

			case shader_kind::BUMP: {

				const float* height = input ( 0 );

				gray ( height ? shader_gray ( height ) : 0.0f );
				break;

			}

			case shader_kind::IMAGE: {

				const float* linked = input ( 0 );
				float scale = v [ 0 ] != 0.0f ? v [ 0 ] : 1.0f;

				int32_t slot = shader_picture_slot ( v [ 1 ], program.pictures.count ( ) );
				shader_picture missing;

				shader_sample ( slot >= 0 ? program.pictures [ static_cast < size_t > ( slot ) ] : missing, ( linked ? linked [ 0 ] : point.uv [ 0 ] ) * scale, ( linked ? linked [ 1 ] : point.uv [ 1 ] ) * scale, result );
				break;

			}

			default:
				gray ( 0.0f );
				break;

		}

	}

	return true;

}

bool assets::shader_run ( const shader_program& program, const shader_point& point, shader_result& out ) {

	out = shader_result ( );

	if ( program.output < 0 || program.output >= program.steps.count ( ) || program.steps.count ( ) > shader_program_limit )
		return false;

	float values [ shader_program_limit ] [ 3 ];

	if ( !shader_values ( program, point, values ) )
		return false;

	const shader_step& output = program.steps [ static_cast < size_t > ( program.output ) ];
	const float* color = output.inputs [ 0 ] >= 0 ? values [ output.inputs [ 0 ] ] : nullptr;
	const float* roughness = output.inputs [ 1 ] >= 0 ? values [ output.inputs [ 1 ] ] : nullptr;
	const float* metallic = output.inputs [ 2 ] >= 0 ? values [ output.inputs [ 2 ] ] : nullptr;
	const float* emission = output.inputs [ 3 ] >= 0 ? values [ output.inputs [ 3 ] ] : nullptr;
	int32_t bump = output.inputs [ shader_output_normal ];

	for ( int32_t k = 0; k < 3; k++ )
		out.normal [ k ] = point.normal [ k ];

	if ( color ) {

		out.has [ 0 ] = true;

		for ( int32_t k = 0; k < 3; k++ )
			out.color [ k ] = base::max ( 0.0f, color [ k ] );

	}

	if ( roughness ) {

		out.has [ 1 ] = true;
		out.roughness = base::max ( 0.0f, base::min ( 1.0f, shader_gray ( roughness ) ) );

	}

	if ( metallic ) {

		out.has [ 2 ] = true;
		out.metallic = base::max ( 0.0f, base::min ( 1.0f, shader_gray ( metallic ) ) );

	}

	if ( emission ) {

		out.has [ 3 ] = true;

		for ( int32_t k = 0; k < 3; k++ )
			out.emission [ k ] = base::max ( 0.0f, emission [ k ] * output.values [ 0 ] );

	}

	if ( bump >= 0 && program.steps [ static_cast < size_t > ( bump ) ].kind == static_cast < int32_t > ( shader_kind::BUMP ) && program.steps [ static_cast < size_t > ( bump ) ].inputs [ 0 ] >= 0 ) {

		const shader_step& step = program.steps [ static_cast < size_t > ( bump ) ];
		int32_t height = step.inputs [ 0 ];
		float distance = base::max ( step.values [ 1 ], 1e-4f );
		const float* n = point.normal;
		float side [ 3 ] = { math::abs ( n [ 0 ] ) < 0.9f ? 1.0f : 0.0f, math::abs ( n [ 0 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f };
		float first [ 3 ] = { n [ 1 ] * side [ 2 ] - n [ 2 ] * side [ 1 ], n [ 2 ] * side [ 0 ] - n [ 0 ] * side [ 2 ], n [ 0 ] * side [ 1 ] - n [ 1 ] * side [ 0 ] };
		float length = math::sqrt ( first [ 0 ] * first [ 0 ] + first [ 1 ] * first [ 1 ] + first [ 2 ] * first [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			first [ k ] /= length;

		float second [ 3 ] = { n [ 1 ] * first [ 2 ] - n [ 2 ] * first [ 1 ], n [ 2 ] * first [ 0 ] - n [ 0 ] * first [ 2 ], n [ 0 ] * first [ 1 ] - n [ 1 ] * first [ 0 ] };
		float base_height = shader_gray ( values [ height ] );
		float slope [ 2 ] = { };

		for ( int32_t axis = 0; axis < 2; axis++ ) {

			shader_point moved = point;
			float shifted [ shader_program_limit ] [ 3 ];
			const float* along = axis ? second : first;

			for ( int32_t k = 0; k < 3; k++ )
				moved.position [ k ] += along [ k ] * distance;

			if ( shader_values ( program, moved, shifted ) )
				slope [ axis ] = ( shader_gray ( shifted [ height ] ) - base_height ) / distance;

		}

		float bent [ 3 ];
		float total = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			bent [ k ] = n [ k ] - step.values [ 0 ] * ( slope [ 0 ] * first [ k ] + slope [ 1 ] * second [ k ] );
			total += bent [ k ] * bent [ k ];

		}

		if ( total > 1e-12f ) {

			out.has [ shader_output_normal ] = true;

			for ( int32_t k = 0; k < 3; k++ )
				out.normal [ k ] = bent [ k ] / math::sqrt ( total );

		}

	}

	return true;

}