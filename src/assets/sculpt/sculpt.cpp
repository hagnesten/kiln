#include "assets/sculpt/sculpt.h"
#include "base/sort/sort.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

const wchar_t* const assets::sculpt_brush_names [ sculpt_brush_count ] = { L"draw", L"clay", L"inflate", L"smooth", L"flatten", L"pinch", L"crease", L"grab", L"scrape", L"layer", L"blob", L"snake_hook", L"thumb", L"rotate", L"elastic", L"pose", L"boundary", L"cloth", L"multiplane", L"fill", L"mask", L"face_set" };

const wchar_t* const assets::sculpt_brush_abouts [ sculpt_brush_count ] = {
	L"Raises the surface under the brush; Shift digs in",
	L"Builds up flat layers like adding clay",
	L"Swells the surface outward along its own normals",
	L"Evens out bumps by averaging each point with its neighbors",
	L"Presses the surface onto its average plane",
	L"Pulls the surface toward the brush center to sharpen ridges",
	L"Cuts a sharp groove that also pinches inward",
	L"Drags the surface with the pointer",
	L"Shaves off what stands above the average plane",
	L"Raises a flat layer that never goes higher than the strength",
	L"Pushes out a rounded blob",
	L"Pulls a long tendril out of the surface, following the stroke",
	L"Slides the surface sideways along itself without lifting it",
	L"Twists the surface around the brush center",
	L"Grabs with a soft, rubbery falloff",
	L"Bends the area like a joint, toward the drag",
	L"Moves only the open edges of the mesh",
	L"Drags the surface like cloth, smoothing as it goes",
	L"Carves a crisp edge where two planes meet",
	L"Fills hollows up to the average plane",
	L"Paints a mask that protects the surface from other brushes; Shift erases it",
	L"Paints a face set; with face set only on, brushes stay inside the set under the pointer"
};

const wchar_t* const assets::sculpt_alpha_names [ sculpt_alpha_count ] = { L"none", L"noise", L"square", L"ring", L"stripes", L"dots", L"image" };

const wchar_t* const assets::sculpt_method_names [ sculpt_method_count ] = { L"space", L"dots", L"airbrush", L"line", L"anchored" };

bool assets::parse_sculpt_brush ( const wchar_t* name, sculpt_brush& out ) {

	int32_t found = parse_sculpt_name ( name, sculpt_brush_names, sculpt_brush_count );

	if ( found < 0 )
		return false;

	out = static_cast < sculpt_brush > ( found );

	return true;

}

int32_t assets::parse_sculpt_name ( const wchar_t* name, const wchar_t* const* names, int32_t count ) {

	for ( int32_t k = 0; name && k < count; k++ )
		if ( base::same_text ( name, names [ k ] ) )
			return k;

	return -1;

}

int32_t assets::sculpt_symmetry ( const sculpt_settings& settings ) {

	int32_t axes = settings.symmetry & 7;

	if ( settings.mirror >= 0 && settings.mirror < 3 )
		axes |= 1 << settings.mirror;

	return axes;

}

void assets::sculpt_mirror_copy ( const sculpt_settings& settings, int32_t axes, const float* center, sculpt_settings& out, float* moved_center ) {

	out = settings;

	for ( int32_t k = 0; k < 3; k++ ) {

		bool flip = ( axes >> k ) & 1;

		moved_center [ k ] = flip ? -center [ k ] : center [ k ];
		out.delta [ k ] = flip ? -settings.delta [ k ] : settings.delta [ k ];

	}

}

float assets::sculpt_alpha_image ( const float* pixels, int32_t width, int32_t height, float u, float v ) {

	if ( !pixels || width < 1 || height < 1 || u < -1.0f || u > 1.0f || v < -1.0f || v > 1.0f )
		return pixels ? 0.0f : 1.0f;

	float x = ( u * 0.5f + 0.5f ) * static_cast < float > ( width - 1 );
	float y = ( 0.5f - v * 0.5f ) * static_cast < float > ( height - 1 );
	int32_t x0 = base::clamp ( static_cast < int32_t > ( math::floor ( x ) ), 0, width - 1 );
	int32_t y0 = base::clamp ( static_cast < int32_t > ( math::floor ( y ) ), 0, height - 1 );
	int32_t x1 = base::min ( x0 + 1, width - 1 );
	int32_t y1 = base::min ( y0 + 1, height - 1 );
	float fx = base::clamp ( x - static_cast < float > ( x0 ), 0.0f, 1.0f );
	float fy = base::clamp ( y - static_cast < float > ( y0 ), 0.0f, 1.0f );
	float top = pixels [ y0 * width + x0 ] + ( pixels [ y0 * width + x1 ] - pixels [ y0 * width + x0 ] ) * fx;
	float bottom = pixels [ y1 * width + x0 ] + ( pixels [ y1 * width + x1 ] - pixels [ y1 * width + x0 ] ) * fx;

	return top + ( bottom - top ) * fy;

}

float assets::sculpt_alpha_value ( sculpt_alpha alpha, float u, float v ) {

	float r = math::sqrt ( u * u + v * v );

	switch ( alpha ) {

		case sculpt_alpha::noise: {

			float x = u * 3.0f + 7.0f;
			float y = v * 3.0f + 3.0f;
			int32_t ix = static_cast < int32_t > ( math::floor ( x ) );
			int32_t iy = static_cast < int32_t > ( math::floor ( y ) );
			float fx = x - static_cast < float > ( ix );
			float fy = y - static_cast < float > ( iy );

			auto hash = [ ] ( int32_t a, int32_t b ) {

				uint32_t h = static_cast < uint32_t > ( a ) * 374761393u + static_cast < uint32_t > ( b ) * 668265263u;

				h = ( h ^ ( h >> 13 ) ) * 1274126177u;

				return static_cast < float > ( ( h ^ ( h >> 16 ) ) & 0xFFFFu ) / 65535.0f;

			};

			float sx = fx * fx * ( 3.0f - 2.0f * fx );
			float sy = fy * fy * ( 3.0f - 2.0f * fy );
			float top = hash ( ix, iy ) + ( hash ( ix + 1, iy ) - hash ( ix, iy ) ) * sx;
			float bottom = hash ( ix, iy + 1 ) + ( hash ( ix + 1, iy + 1 ) - hash ( ix, iy + 1 ) ) * sx;

			return top + ( bottom - top ) * sy;

		}

		case sculpt_alpha::square:
			return base::max ( math::abs ( u ), math::abs ( v ) ) < 0.7f ? 1.0f : base::clamp ( ( 1.0f - base::max ( math::abs ( u ), math::abs ( v ) ) ) / 0.3f, 0.0f, 1.0f );

		case sculpt_alpha::ring:
			return base::clamp ( 1.0f - math::abs ( r - 0.6f ) * 4.0f, 0.0f, 1.0f );

		case sculpt_alpha::stripes:
			return 0.5f + 0.5f * math::sin ( u * 12.0f );

		case sculpt_alpha::dots: {

			float cu = u * 3.0f - math::floor ( u * 3.0f ) - 0.5f;
			float cv = v * 3.0f - math::floor ( v * 3.0f ) - 0.5f;

			return base::clamp ( 1.0f - math::sqrt ( cu * cu + cv * cv ) * 3.0f, 0.0f, 1.0f );

		}

		default:
			return 1.0f;

	}

}

void assets::sculpt_stroke_dabs ( const base::list < float >& points, const sculpt_settings& settings, base::list < float >& dabs, base::list < float >& radii ) {

	dabs.clear ( );
	radii.clear ( );

	int32_t count = points.count ( ) / 3;

	if ( !count )
		return;

	auto push = [ & ] ( const float* p, float radius ) {

		if ( dabs.count ( ) / 3 >= sculpt_dab_limit )
			return;

		for ( int32_t k = 0; k < 3; k++ )
			dabs.push ( p [ k ] );

		radii.push ( radius );

	};

	const float* first = points.data ( );
	const float* last = points.data ( ) + ( count - 1 ) * 3;

	if ( settings.method == sculpt_method::anchored ) {

		float d [ 3 ] = { last [ 0 ] - first [ 0 ], last [ 1 ] - first [ 1 ], last [ 2 ] - first [ 2 ] };
		float reach = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

		push ( first, count > 1 && reach > 1e-4f ? reach : settings.radius );

		return;

	}

	if ( settings.method == sculpt_method::dots || settings.method == sculpt_method::airbrush ) {

		int32_t repeat = settings.method == sculpt_method::airbrush ? 3 : 1;

		for ( int32_t i = 0; i < count; i++ )
			for ( int32_t r = 0; r < repeat; r++ )
				push ( points.data ( ) + i * 3, settings.radius );

		return;

	}

	float step = base::max ( settings.radius * base::max ( settings.spacing, 0.01f ), 1e-4f );
	int32_t stops = settings.method == sculpt_method::line ? 2 : count;

	push ( first, settings.radius );

	for ( int32_t i = 1; i < stops; i++ ) {

		const float* a = settings.method == sculpt_method::line ? first : points.data ( ) + ( i - 1 ) * 3;
		const float* b = settings.method == sculpt_method::line ? last : points.data ( ) + i * 3;
		float span = math::sqrt ( ( b [ 0 ] - a [ 0 ] ) * ( b [ 0 ] - a [ 0 ] ) + ( b [ 1 ] - a [ 1 ] ) * ( b [ 1 ] - a [ 1 ] ) + ( b [ 2 ] - a [ 2 ] ) * ( b [ 2 ] - a [ 2 ] ) );
		int32_t pieces = base::max ( 1, static_cast < int32_t > ( math::ceil ( span / step ) ) );

		for ( int32_t s = 1; s <= pieces; s++ ) {

			float t = static_cast < float > ( s ) / static_cast < float > ( pieces );
			float p [ 3 ] = { a [ 0 ] + ( b [ 0 ] - a [ 0 ] ) * t, a [ 1 ] + ( b [ 1 ] - a [ 1 ] ) * t, a [ 2 ] + ( b [ 2 ] - a [ 2 ] ) * t };

			push ( p, settings.radius );

		}

	}

}

bool assets::build_sculpt_surface ( const topology_mesh& mesh, sculpt_surface& out ) {

	out = sculpt_surface ( );

	int32_t count = mesh.vertex_count;

	if ( count <= 0 || mesh.triangles.count ( ) < 3 )
		return false;

	base::list < uint8_t > used;
	base::list < int32_t > order;

	used.fill ( static_cast < size_t > ( count ), 0 );

	for ( uint32_t corner : mesh.triangles ) {

		if ( corner >= static_cast < uint32_t > ( count ) )
			return false;

		if ( !used [ corner ] )
			order.push ( static_cast < int32_t > ( corner ) );

		used [ corner ] = 1;

	}

	const float* p = mesh.positions.data ( );

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ )
			if ( p [ a * 3 + k ] != p [ b * 3 + k ] )
				return p [ a * 3 + k ] < p [ b * 3 + k ];

		return a < b;

	} );

	out.weld.fill ( static_cast < size_t > ( count ), -1 );

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		int32_t v = order [ static_cast < size_t > ( i ) ];
		int32_t u = i > 0 ? order [ static_cast < size_t > ( i - 1 ) ] : -1;
		bool same = u >= 0 && p [ v * 3 ] == p [ u * 3 ] && p [ v * 3 + 1 ] == p [ u * 3 + 1 ] && p [ v * 3 + 2 ] == p [ u * 3 + 2 ];

		if ( !same ) {

			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( p [ v * 3 + k ] );

			out.first_vertex.push ( i );
			out.welds++;

		}

		out.weld [ static_cast < size_t > ( v ) ] = out.welds - 1;
		out.members.push ( v );

	}

	out.first_vertex.push ( order.count ( ) );

	base::list < uint64_t > edges;

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 )
		for ( int32_t k = 0; k < 3; k++ ) {

			uint64_t a = static_cast < uint64_t > ( out.weld [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ] );
			uint64_t b = static_cast < uint64_t > ( out.weld [ mesh.triangles [ static_cast < size_t > ( t + ( k + 1 ) % 3 ) ] ] );

			if ( a == b )
				continue;

			edges.push ( ( a << 32 ) | b );
			edges.push ( ( b << 32 ) | a );

		}

	base::sort ( edges.data ( ), edges.count ( ), [ ] ( uint64_t a, uint64_t b ) {

		return a < b;

	} );

	out.neighbor_start.fill ( static_cast < size_t > ( out.welds ) + 1, 0 );

	uint64_t last = ~0ull;

	for ( uint64_t edge : edges ) {

		if ( edge == last )
			continue;

		last = edge;
		out.neighbors.push ( static_cast < int32_t > ( edge & 0xFFFFFFFFull ) );
		out.neighbor_start [ static_cast < size_t > ( edge >> 32 ) + 1 ]++;

	}

	for ( int32_t w = 0; w < out.welds; w++ )
		out.neighbor_start [ static_cast < size_t > ( w ) + 1 ] += out.neighbor_start [ static_cast < size_t > ( w ) ];

	base::list < uint64_t > undirected;

	for ( uint64_t edge : edges ) {

		uint64_t a = edge >> 32;
		uint64_t b = edge & 0xFFFFFFFFull;

		if ( a < b )
			undirected.push ( edge );

	}

	out.mask.fill ( static_cast < size_t > ( out.welds ), 0.0f );
	out.face_set.fill ( static_cast < size_t > ( out.welds ), 0 );
	out.boundary.fill ( static_cast < size_t > ( out.welds ), 0 );

	for ( int32_t i = 0; i < undirected.count ( ); ) {

		int32_t j = i;

		while ( j < undirected.count ( ) && undirected [ static_cast < size_t > ( j ) ] == undirected [ static_cast < size_t > ( i ) ] )
			j++;

		if ( j - i == 1 ) {

			out.boundary [ static_cast < size_t > ( undirected [ static_cast < size_t > ( i ) ] >> 32 ) ] = 1;
			out.boundary [ static_cast < size_t > ( undirected [ static_cast < size_t > ( i ) ] & 0xFFFFFFFFull ) ] = 1;

		}

		i = j;

	}

	sculpt_normals ( mesh, out );

	return true;

}

void assets::sculpt_normals ( const topology_mesh& mesh, sculpt_surface& surface ) {

	surface.normals.fill ( static_cast < size_t > ( surface.welds ) * 3, 0.0f );

	for ( int32_t t = 0; t + 2 < mesh.triangles.count ( ); t += 3 ) {

		int32_t w [ 3 ];

		for ( int32_t k = 0; k < 3; k++ )
			w [ k ] = surface.weld [ mesh.triangles [ static_cast < size_t > ( t + k ) ] ];

		const float* a = surface.positions.data ( ) + static_cast < size_t > ( w [ 0 ] ) * 3;
		const float* b = surface.positions.data ( ) + static_cast < size_t > ( w [ 1 ] ) * 3;
		const float* c = surface.positions.data ( ) + static_cast < size_t > ( w [ 2 ] ) * 3;
		float u [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float v [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float n [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ )
			for ( int32_t j = 0; j < 3; j++ )
				surface.normals [ static_cast < size_t > ( w [ k ] ) * 3 + j ] += n [ j ];

	}

	for ( int32_t w = 0; w < surface.welds; w++ ) {

		float* n = surface.normals.data ( ) + static_cast < size_t > ( w ) * 3;
		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		for ( int32_t k = 0; k < 3; k++ )
			n [ k ] = length > 1e-12f ? n [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

	}

}

void assets::sculpt_dab ( sculpt_surface& surface, const base::list < float >& start, const sculpt_settings& settings, const float* center, base::list < uint8_t >& touched, const base::list < int32_t >* candidates ) {

	float radius = base::max ( settings.radius, 1e-4f );
	float sign = settings.subtract ? -1.0f : 1.0f;
	base::list < int32_t > inside;
	base::list < float > falloff;
	float area_normal [ 3 ] = { };
	float area_center [ 3 ] = { };
	float total = 0.0f;
	float facing [ 3 ] = { };
	float nearest = radius * radius;
	bool front = settings.front_only && settings.brush != sculpt_brush::grab && settings.brush != sculpt_brush::smooth;

	int32_t scan = candidates ? candidates->count ( ) : surface.welds;

	for ( int32_t c = 0; front && c < scan; c++ ) {

		int32_t w = candidates ? ( *candidates ) [ static_cast < size_t > ( c ) ] : c;
		const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
		float d2 = ( p [ 0 ] - center [ 0 ] ) * ( p [ 0 ] - center [ 0 ] ) + ( p [ 1 ] - center [ 1 ] ) * ( p [ 1 ] - center [ 1 ] ) + ( p [ 2 ] - center [ 2 ] ) * ( p [ 2 ] - center [ 2 ] );

		if ( d2 < nearest ) {

			nearest = d2;

			for ( int32_t k = 0; k < 3; k++ )
				facing [ k ] = surface.normals [ static_cast < size_t > ( w ) * 3 + k ];

		}

	}

	front = front && ( facing [ 0 ] != 0.0f || facing [ 1 ] != 0.0f || facing [ 2 ] != 0.0f );

	int32_t wanted_set = -1;
	bool masked = surface.mask.count ( ) == surface.welds;
	bool sets = surface.face_set.count ( ) == surface.welds;

	if ( settings.face_set_only && sets && settings.brush != sculpt_brush::face_set ) {

		float closest = 1e30f;

		for ( int32_t c = 0; c < scan; c++ ) {

			int32_t w = candidates ? ( *candidates ) [ static_cast < size_t > ( c ) ] : c;
			const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
			float d2 = ( p [ 0 ] - center [ 0 ] ) * ( p [ 0 ] - center [ 0 ] ) + ( p [ 1 ] - center [ 1 ] ) * ( p [ 1 ] - center [ 1 ] ) + ( p [ 2 ] - center [ 2 ] ) * ( p [ 2 ] - center [ 2 ] );

			if ( d2 < closest ) {

				closest = d2;
				wanted_set = surface.face_set [ static_cast < size_t > ( w ) ];

			}

		}

	}

	for ( int32_t c = 0; c < scan; c++ ) {

		int32_t w = candidates ? ( *candidates ) [ static_cast < size_t > ( c ) ] : c;
		const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
		float dx = p [ 0 ] - center [ 0 ];
		float dy = p [ 1 ] - center [ 1 ];
		float dz = p [ 2 ] - center [ 2 ];
		float d2 = ( dx * dx + dy * dy + dz * dz ) / ( radius * radius );

		if ( d2 >= 1.0f )
			continue;

		if ( wanted_set >= 0 && surface.face_set [ static_cast < size_t > ( w ) ] != wanted_set )
			continue;

		if ( settings.brush == sculpt_brush::boundary && ( surface.boundary.count ( ) != surface.welds || !surface.boundary [ static_cast < size_t > ( w ) ] ) )
			continue;

		const float* own = surface.normals.data ( ) + static_cast < size_t > ( w ) * 3;

		if ( front && own [ 0 ] * facing [ 0 ] + own [ 1 ] * facing [ 1 ] + own [ 2 ] * facing [ 2 ] <= 0.0f )
			continue;

		float f = ( 1.0f - d2 ) * ( 1.0f - d2 );

		if ( settings.brush == sculpt_brush::elastic ) {

			float soft = 1.0f + 3.0f * d2;

			f = ( 1.0f / ( soft * math::sqrt ( soft ) ) - 0.125f ) / 0.875f;

		}

		if ( masked && settings.brush != sculpt_brush::mask && settings.brush != sculpt_brush::face_set )
			f *= 1.0f - base::clamp ( surface.mask [ static_cast < size_t > ( w ) ], 0.0f, 1.0f );

		if ( f <= 0.0f && settings.brush != sculpt_brush::mask )
			continue;

		inside.push ( w );
		falloff.push ( f );
		total += f;

		for ( int32_t k = 0; k < 3; k++ ) {

			area_normal [ k ] += surface.normals [ static_cast < size_t > ( w ) * 3 + k ] * f;
			area_center [ k ] += p [ k ] * f;

		}

	}

	if ( inside.empty ( ) || total <= 0.0f )
		return;

	float length = math::sqrt ( area_normal [ 0 ] * area_normal [ 0 ] + area_normal [ 1 ] * area_normal [ 1 ] + area_normal [ 2 ] * area_normal [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ ) {

		area_normal [ k ] = length > 1e-12f ? area_normal [ k ] / length : ( k == 2 ? 1.0f : 0.0f );
		area_center [ k ] /= total;

	}

	float lift = radius * 0.15f * settings.strength;
	base::list < float > moves;
	float helper [ 3 ] = { math::abs ( area_normal [ 2 ] ) < 0.9f ? 0.0f : 1.0f, 0.0f, math::abs ( area_normal [ 2 ] ) < 0.9f ? 1.0f : 0.0f };
	float tangent [ 3 ] = { helper [ 1 ] * area_normal [ 2 ] - helper [ 2 ] * area_normal [ 1 ], helper [ 2 ] * area_normal [ 0 ] - helper [ 0 ] * area_normal [ 2 ], helper [ 0 ] * area_normal [ 1 ] - helper [ 1 ] * area_normal [ 0 ] };
	float tangent_length = math::sqrt ( tangent [ 0 ] * tangent [ 0 ] + tangent [ 1 ] * tangent [ 1 ] + tangent [ 2 ] * tangent [ 2 ] );

	for ( int32_t k = 0; k < 3; k++ )
		tangent [ k ] /= base::max ( tangent_length, 1e-9f );

	float bitangent [ 3 ] = { area_normal [ 1 ] * tangent [ 2 ] - area_normal [ 2 ] * tangent [ 1 ], area_normal [ 2 ] * tangent [ 0 ] - area_normal [ 0 ] * tangent [ 2 ], area_normal [ 0 ] * tangent [ 1 ] - area_normal [ 1 ] * tangent [ 0 ] };
	float delta_length = math::sqrt ( settings.delta [ 0 ] * settings.delta [ 0 ] + settings.delta [ 1 ] * settings.delta [ 1 ] + settings.delta [ 2 ] * settings.delta [ 2 ] );
	float hinge [ 3 ] = { area_normal [ 1 ] * settings.delta [ 2 ] - area_normal [ 2 ] * settings.delta [ 1 ], area_normal [ 2 ] * settings.delta [ 0 ] - area_normal [ 0 ] * settings.delta [ 2 ], area_normal [ 0 ] * settings.delta [ 1 ] - area_normal [ 1 ] * settings.delta [ 0 ] };
	float hinge_length = math::sqrt ( hinge [ 0 ] * hinge [ 0 ] + hinge [ 1 ] * hinge [ 1 ] + hinge [ 2 ] * hinge [ 2 ] );
	float scale = base::max ( settings.alpha_scale, 0.05f );

	moves.fill ( static_cast < size_t > ( inside.count ( ) ) * 3, 0.0f );

	auto turn_about = [ ] ( const float* point, const float* pivot, const float* axis, float angle, float* out ) {

		float r [ 3 ] = { point [ 0 ] - pivot [ 0 ], point [ 1 ] - pivot [ 1 ], point [ 2 ] - pivot [ 2 ] };
		float c = math::cos ( angle );
		float s = math::sin ( angle );
		float along = r [ 0 ] * axis [ 0 ] + r [ 1 ] * axis [ 1 ] + r [ 2 ] * axis [ 2 ];
		float cross [ 3 ] = { axis [ 1 ] * r [ 2 ] - axis [ 2 ] * r [ 1 ], axis [ 2 ] * r [ 0 ] - axis [ 0 ] * r [ 2 ], axis [ 0 ] * r [ 1 ] - axis [ 1 ] * r [ 0 ] };

		for ( int32_t k = 0; k < 3; k++ )
			out [ k ] = pivot [ k ] + r [ k ] * c + cross [ k ] * s + axis [ k ] * along * ( 1.0f - c );

	};

	for ( int32_t i = 0; i < inside.count ( ); i++ ) {

		int32_t w = inside [ static_cast < size_t > ( i ) ];
		float f = falloff [ static_cast < size_t > ( i ) ];
		const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;

		if ( settings.alpha != sculpt_alpha::none ) {

			float r [ 3 ] = { p [ 0 ] - center [ 0 ], p [ 1 ] - center [ 1 ], p [ 2 ] - center [ 2 ] };
			float u = ( r [ 0 ] * tangent [ 0 ] + r [ 1 ] * tangent [ 1 ] + r [ 2 ] * tangent [ 2 ] ) / radius / scale;
			float v = ( r [ 0 ] * bitangent [ 0 ] + r [ 1 ] * bitangent [ 1 ] + r [ 2 ] * bitangent [ 2 ] ) / radius / scale;

			f *= settings.alpha == sculpt_alpha::image ? sculpt_alpha_image ( settings.alpha_pixels, settings.alpha_width, settings.alpha_height, u, v ) : sculpt_alpha_value ( settings.alpha, u, v );

		}
		const float* n = surface.normals.data ( ) + static_cast < size_t > ( w ) * 3;
		float* d = moves.data ( ) + static_cast < size_t > ( i ) * 3;
		float height = ( p [ 0 ] - area_center [ 0 ] ) * area_normal [ 0 ] + ( p [ 1 ] - area_center [ 1 ] ) * area_normal [ 1 ] + ( p [ 2 ] - area_center [ 2 ] ) * area_normal [ 2 ];
		float toward [ 3 ] = { center [ 0 ] - p [ 0 ], center [ 1 ] - p [ 1 ], center [ 2 ] - p [ 2 ] };
		float along = toward [ 0 ] * area_normal [ 0 ] + toward [ 1 ] * area_normal [ 1 ] + toward [ 2 ] * area_normal [ 2 ];

		for ( int32_t k = 0; k < 3; k++ )
			toward [ k ] -= area_normal [ k ] * along;

		switch ( settings.brush ) {

			case sculpt_brush::draw:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = area_normal [ k ] * lift * f * sign;

				break;

			case sculpt_brush::inflate:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = n [ k ] * lift * 0.6f * f * sign;

				break;

			case sculpt_brush::blob: {

				float out [ 3 ] = { p [ 0 ] - center [ 0 ], p [ 1 ] - center [ 1 ], p [ 2 ] - center [ 2 ] };
				float size = math::sqrt ( out [ 0 ] * out [ 0 ] + out [ 1 ] * out [ 1 ] + out [ 2 ] * out [ 2 ] );

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = ( size > 1e-9f ? out [ k ] / size * 0.5f : 0.0f ) * lift * f * sign + area_normal [ k ] * lift * 0.5f * f * sign;

				break;

			}

			case sculpt_brush::smooth: {

				int32_t from = surface.neighbor_start [ static_cast < size_t > ( w ) ];
				int32_t to = surface.neighbor_start [ static_cast < size_t > ( w ) + 1 ];

				if ( to <= from )
					break;

				float average [ 3 ] = { };

				for ( int32_t j = from; j < to; j++ )
					for ( int32_t k = 0; k < 3; k++ )
						average [ k ] += surface.positions [ static_cast < size_t > ( surface.neighbors [ static_cast < size_t > ( j ) ] ) * 3 + k ];

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = ( average [ k ] / static_cast < float > ( to - from ) - p [ k ] ) * base::min ( settings.strength, 1.0f ) * f;

				break;

			}

			case sculpt_brush::flatten:
			case sculpt_brush::scrape: {

				if ( settings.brush == sculpt_brush::scrape && height * sign <= 0.0f )
					break;

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = -area_normal [ k ] * height * base::min ( settings.strength, 1.0f ) * f;

				break;

			}

			case sculpt_brush::clay: {

				float gap = height - lift * sign;

				if ( gap * sign >= 0.0f )
					break;

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = -area_normal [ k ] * gap * base::min ( settings.strength * 2.0f, 1.0f ) * f;

				break;

			}

			case sculpt_brush::pinch:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = toward [ k ] * base::min ( settings.strength, 1.0f ) * 0.5f * f * sign;

				break;

			case sculpt_brush::crease:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = -area_normal [ k ] * lift * f * sign + toward [ k ] * base::min ( settings.strength, 1.0f ) * 0.3f * f;

				break;

			case sculpt_brush::grab:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = settings.delta [ k ] * f;

				break;

			case sculpt_brush::layer: {

				const float* origin = start.data ( ) + static_cast < size_t > ( w ) * 3;
				float risen = ( p [ 0 ] - origin [ 0 ] ) * area_normal [ 0 ] + ( p [ 1 ] - origin [ 1 ] ) * area_normal [ 1 ] + ( p [ 2 ] - origin [ 2 ] ) * area_normal [ 2 ];
				float target = lift * sign * f;

				if ( ( sign > 0.0f && risen >= target ) || ( sign < 0.0f && risen <= target ) )
					break;

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = area_normal [ k ] * ( target - risen ) * 0.5f;

				break;

			}

			case sculpt_brush::snake_hook:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = settings.delta [ k ] * f + toward [ k ] * base::min ( settings.strength, 1.0f ) * 0.2f * f;

				break;

			case sculpt_brush::thumb: {

				float up = settings.delta [ 0 ] * area_normal [ 0 ] + settings.delta [ 1 ] * area_normal [ 1 ] + settings.delta [ 2 ] * area_normal [ 2 ];

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = ( settings.delta [ k ] - area_normal [ k ] * up ) * f;

				break;

			}

			case sculpt_brush::rotate: {

				float turned [ 3 ];

				turn_about ( p, center, area_normal, settings.strength * 0.6f * f * sign, turned );

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = turned [ k ] - p [ k ];

				break;

			}

			case sculpt_brush::elastic:
			case sculpt_brush::boundary:

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = delta_length > 0.0f ? settings.delta [ k ] * f : area_normal [ k ] * lift * f * sign;

				break;

			case sculpt_brush::pose: {

				if ( hinge_length < 1e-9f || delta_length < 1e-9f )
					break;

				float axis [ 3 ] = { hinge [ 0 ] / hinge_length, hinge [ 1 ] / hinge_length, hinge [ 2 ] / hinge_length };
				float pivot [ 3 ] = { center [ 0 ] - area_normal [ 0 ] * radius * 0.5f, center [ 1 ] - area_normal [ 1 ] * radius * 0.5f, center [ 2 ] - area_normal [ 2 ] * radius * 0.5f };
				float turned [ 3 ];

				turn_about ( p, pivot, axis, delta_length / radius * f, turned );

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = turned [ k ] - p [ k ];

				break;

			}

			case sculpt_brush::cloth: {

				int32_t from = surface.neighbor_start [ static_cast < size_t > ( w ) ];
				int32_t to = surface.neighbor_start [ static_cast < size_t > ( w ) + 1 ];
				float average [ 3 ] = { p [ 0 ], p [ 1 ], p [ 2 ] };

				if ( to > from ) {

					average [ 0 ] = average [ 1 ] = average [ 2 ] = 0.0f;

					for ( int32_t j = from; j < to; j++ )
						for ( int32_t k = 0; k < 3; k++ )
							average [ k ] += surface.positions [ static_cast < size_t > ( surface.neighbors [ static_cast < size_t > ( j ) ] ) * 3 + k ] / static_cast < float > ( to - from );

				}

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = settings.delta [ k ] * f + ( average [ k ] - p [ k ] ) * 0.3f * f;

				break;

			}

			case sculpt_brush::multiplane: {

				float side = ( p [ 0 ] - area_center [ 0 ] ) * tangent [ 0 ] + ( p [ 1 ] - area_center [ 1 ] ) * tangent [ 1 ] + ( p [ 2 ] - area_center [ 2 ] ) * tangent [ 2 ];
				float slope = side >= 0.0f ? -0.5f : 0.5f;
				float plane [ 3 ] = { area_normal [ 0 ] + tangent [ 0 ] * slope * sign, area_normal [ 1 ] + tangent [ 1 ] * slope * sign, area_normal [ 2 ] + tangent [ 2 ] * slope * sign };
				float plane_length = math::sqrt ( plane [ 0 ] * plane [ 0 ] + plane [ 1 ] * plane [ 1 ] + plane [ 2 ] * plane [ 2 ] );
				float ridge [ 3 ] = { area_center [ 0 ] + area_normal [ 0 ] * lift * sign, area_center [ 1 ] + area_normal [ 1 ] * lift * sign, area_center [ 2 ] + area_normal [ 2 ] * lift * sign };
				float off = 0.0f;

				for ( int32_t k = 0; k < 3; k++ ) {

					plane [ k ] /= base::max ( plane_length, 1e-9f );
					off += ( p [ k ] - ridge [ k ] ) * plane [ k ];

				}

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = -plane [ k ] * off * base::min ( settings.strength, 1.0f ) * f;

				break;

			}

			case sculpt_brush::fill: {

				if ( height * sign >= 0.0f )
					break;

				for ( int32_t k = 0; k < 3; k++ )
					d [ k ] = -area_normal [ k ] * height * base::min ( settings.strength, 1.0f ) * f;

				break;

			}

			case sculpt_brush::mask: {

				if ( surface.mask.count ( ) == surface.welds )
					surface.mask [ static_cast < size_t > ( w ) ] = base::clamp ( surface.mask [ static_cast < size_t > ( w ) ] + settings.strength * f * sign, 0.0f, 1.0f );

				break;

			}

			case sculpt_brush::face_set: {

				if ( surface.face_set.count ( ) == surface.welds && f > 0.25f )
					surface.face_set [ static_cast < size_t > ( w ) ] = settings.face_set_value;

				break;

			}

		}

	}

	for ( int32_t i = 0; i < inside.count ( ); i++ ) {

		int32_t w = inside [ static_cast < size_t > ( i ) ];
		float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
		const float* d = moves.data ( ) + static_cast < size_t > ( i ) * 3;

		if ( d [ 0 ] == 0.0f && d [ 1 ] == 0.0f && d [ 2 ] == 0.0f )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			p [ k ] += d [ k ];

		touched [ static_cast < size_t > ( w ) ] = 1;

	}

}

bool assets::sculpt_stroke ( const topology_mesh& mesh, const base::list < float >& points, const sculpt_settings& settings, base::list < float >& moved, base::list < uint8_t >& touched, sculpt_report& report, base::list < float >* mask, base::list < int32_t >* sets ) {

	report = sculpt_report ( );

	sculpt_surface surface;

	if ( points.count ( ) < 3 || !build_sculpt_surface ( mesh, surface ) )
		return false;

	base::list < float > start = surface.positions;
	base::list < uint8_t > weld_touched;
	base::list < float > dabs;
	base::list < float > snapped = points;
	float reach = settings.radius * 4.0f;

	for ( int32_t i = 0; i + 2 < snapped.count ( ); i += 3 ) {

		float* q = snapped.data ( ) + static_cast < size_t > ( i );
		float best = reach * reach;
		int32_t nearest = -1;

		for ( int32_t w = 0; w < surface.welds; w++ ) {

			const float* p = surface.positions.data ( ) + static_cast < size_t > ( w ) * 3;
			float d2 = ( p [ 0 ] - q [ 0 ] ) * ( p [ 0 ] - q [ 0 ] ) + ( p [ 1 ] - q [ 1 ] ) * ( p [ 1 ] - q [ 1 ] ) + ( p [ 2 ] - q [ 2 ] ) * ( p [ 2 ] - q [ 2 ] );

			if ( d2 < best ) {

				best = d2;
				nearest = w;

			}

		}

		for ( int32_t k = 0; nearest >= 0 && k < 3; k++ )
			q [ k ] = surface.positions [ static_cast < size_t > ( nearest ) * 3 + k ];

	}
	base::list < float > radii;
	int32_t axes = sculpt_symmetry ( settings );

	weld_touched.fill ( static_cast < size_t > ( surface.welds ), 0 );
	sculpt_stroke_dabs ( snapped, settings, dabs, radii );

	for ( int32_t v = 0; v < mesh.vertex_count; v++ ) {

		int32_t w = surface.weld [ static_cast < size_t > ( v ) ];

		if ( w < 0 )
			continue;

		if ( mask && v < mask->count ( ) )
			surface.mask [ static_cast < size_t > ( w ) ] = base::max ( surface.mask [ static_cast < size_t > ( w ) ], ( *mask ) [ static_cast < size_t > ( v ) ] );

		if ( sets && v < sets->count ( ) )
			surface.face_set [ static_cast < size_t > ( w ) ] = ( *sets ) [ static_cast < size_t > ( v ) ];

	}

	for ( int32_t i = 0; i + 2 < dabs.count ( ); i += 3 ) {

		sculpt_settings here = settings;

		here.radius = radii [ static_cast < size_t > ( i / 3 ) ];

		for ( int32_t copy = 0; copy < 8; copy++ ) {

			if ( copy & ~axes )
				continue;

			sculpt_settings mirrored;
			float center [ 3 ];

			sculpt_mirror_copy ( here, copy, dabs.data ( ) + static_cast < size_t > ( i ), mirrored, center );
			sculpt_dab ( surface, start, mirrored, center, weld_touched );
			report.dabs++;

		}

		sculpt_normals ( mesh, surface );

	}

	for ( int32_t v = 0; v < mesh.vertex_count; v++ ) {

		int32_t w = surface.weld [ static_cast < size_t > ( v ) ];

		if ( w < 0 )
			continue;

		if ( mask && v < mask->count ( ) )
			( *mask ) [ static_cast < size_t > ( v ) ] = surface.mask [ static_cast < size_t > ( w ) ];

		if ( sets && v < sets->count ( ) )
			( *sets ) [ static_cast < size_t > ( v ) ] = surface.face_set [ static_cast < size_t > ( w ) ];

	}

	moved = mesh.positions;
	touched.fill ( static_cast < size_t > ( mesh.vertex_count ), 0 );

	for ( int32_t w = 0; w < surface.welds; w++ ) {

		if ( !weld_touched [ static_cast < size_t > ( w ) ] )
			continue;

		report.touched++;

		float move = 0.0f;

		for ( int32_t k = 0; k < 3; k++ ) {

			float delta = surface.positions [ static_cast < size_t > ( w ) * 3 + k ] - start [ static_cast < size_t > ( w ) * 3 + k ];

			move += delta * delta;

		}

		report.largest_move = base::max ( report.largest_move, math::sqrt ( move ) );

		for ( int32_t m = surface.first_vertex [ static_cast < size_t > ( w ) ]; m < surface.first_vertex [ static_cast < size_t > ( w ) + 1 ]; m++ ) {

			int32_t v = surface.members [ static_cast < size_t > ( m ) ];

			for ( int32_t k = 0; k < 3; k++ )
				moved [ static_cast < size_t > ( v ) * 3 + k ] = surface.positions [ static_cast < size_t > ( w ) * 3 + k ];

			touched [ static_cast < size_t > ( v ) ] = 1;

		}

	}

	return report.dabs > 0;

}