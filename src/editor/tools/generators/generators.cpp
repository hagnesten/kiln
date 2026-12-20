#include "editor/tools/generators/generators.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/modifiers/modifiers.h"
#include "assets/generators/curve_mesh/curve_mesh.h"
#include "assets/generators/meta_mesh/meta_mesh.h"
#include "assets/generators/outline_mesh/outline_mesh.h"
#include "editor/tools/ocean/ocean.h"
#include "assets/generators/profile_mesh/profile_mesh.h"
#include "render/software/software.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

const models::generator_info models::generator_infos [ generator_kind_count ] = {
	{ L"none", L"An ordinary mesh object", { }, { } },
	{ L"curve", L"A smooth tube along control points: mode 0 passes through them, 1 follows a B-spline, 2 is a Bezier curve whose points each carry two tangent handles; radius 0 gives a flat ribbon of width 0", { L"radius", L"sides", L"resolution", L"closed", L"mode", L"taper" }, { 1.0f, 8.0f, 12.0f, 0.0f, 0.0f, 1.0f } },
	{ L"nurbs", L"A smooth NURBS surface over a grid of control points, columns by rows; a fourth number per point is its weight", { L"columns", L"rows", L"resolution", L"degree" }, { 4.0f, 4.0f, 24.0f, 3.0f } },
	{ L"text", L"Solid 3D lettering in the interface font", { L"size", L"depth", L"steps", L"spacing" }, { 10.0f, 2.0f, 4.0f, 0.0f } },
	{ L"metaball", L"Blobs that melt into each other; each ball is x y z radius, and a negative radius carves", { L"threshold", L"cell" }, { 1.0f, 0.5f } },
	{ L"ocean", L"A tiling patch of deep-water waves from a wind spectrum, moving with the scene time; size is the patch width in units, grid the cells per side (16 to 256), wind in meters per second, choppiness sharpens the crests, height is the average wave height in units and seed picks another sea", { L"size", L"grid", L"wind", L"choppiness", L"height", L"seed" }, { 400.0f, 64.0f, 12.0f, 1.0f, 4.0f, 1.0f } }
};

int32_t models::find_generator_kind ( const wchar_t* name ) {

	for ( int32_t k = 0; name && k < generator_kind_count; k++ )
		if ( base::same_text ( name, generator_infos [ k ].name ) )
			return k;

	return -1;

}

void models::generator_defaults ( generator_kind kind, base::list < float >& points ) {

	points.clear ( );

	if ( kind == generator_kind::CURVE ) {

		for ( int32_t i = 0; i < 6; i++ ) {

			float angle = static_cast < float > ( i ) * 1.2f;

			points.push ( math::cos ( angle ) * 10.0f );
			points.push ( math::sin ( angle ) * 10.0f );
			points.push ( static_cast < float > ( i ) * 4.0f );

		}

	} else if ( kind == generator_kind::NURBS ) {

		for ( int32_t j = 0; j < 4; j++ )
			for ( int32_t i = 0; i < 4; i++ ) {

				points.push ( ( static_cast < float > ( i ) - 1.5f ) * 8.0f );
				points.push ( ( static_cast < float > ( j ) - 1.5f ) * 8.0f );
				points.push ( ( i == 1 || i == 2 ) && ( j == 1 || j == 2 ) ? 10.0f : 0.0f );

			}

	} else if ( kind == generator_kind::METABALL ) {

		const float balls [ 12 ] = { 0.0f, 0.0f, 6.0f, 5.0f, 7.0f, 0.0f, 6.0f, 4.0f, -3.0f, 5.0f, 9.0f, 3.5f };

		for ( float value : balls )
			points.push ( value );

	}

}

void models::flatten_contour ( const render::outline& shape, int32_t first, int32_t last, int32_t steps, float scale, float shift, base::list < float >& out ) {

	int32_t count = last - first + 1;

	if ( count < 2 )
		return;

	auto point = [ & ] ( int32_t i ) { return shape.points [ static_cast < size_t > ( first + ( ( i % count ) + count ) % count ) ]; };

	int32_t start = 0;

	while ( start < count && !point ( start ).on )
		start++;

	float px = 0.0f;
	float py = 0.0f;

	if ( start == count ) {

		px = ( point ( 0 ).x + point ( 1 ).x ) * 0.5f;
		py = ( point ( 0 ).y + point ( 1 ).y ) * 0.5f;
		start = 0;

	} else {

		px = point ( start ).x;
		py = point ( start ).y;

	}

	auto emit = [ & ] ( float x, float y ) {

		out.push ( x * scale + shift );
		out.push ( y * scale );

	};

	emit ( px, py );

	for ( int32_t k = 1; k <= count; k++ ) {

		render::outline_point current = point ( start + k );

		if ( current.on ) {

			emit ( current.x, current.y );
			px = current.x;
			py = current.y;

			continue;

		}

		render::outline_point next = point ( start + k + 1 );
		float ex = next.on ? next.x : ( current.x + next.x ) * 0.5f;
		float ey = next.on ? next.y : ( current.y + next.y ) * 0.5f;

		for ( int32_t s = 1; s <= steps; s++ ) {

			float t = static_cast < float > ( s ) / static_cast < float > ( steps );
			float u = 1.0f - t;

			emit ( u * u * px + 2.0f * u * t * current.x + t * t * ex, u * u * py + 2.0f * u * t * current.y + t * t * ey );

		}

		px = ex;
		py = ey;

		if ( next.on && k < count )
			k++;

	}

}

render::typeface* models::editor::text_face ( int32_t slot, const wchar_t* fonts ) {

	if ( slot > 0 && fonts && *fonts ) {

		const wchar_t* at = fonts;
		wchar_t path [ 520 ] = { };

		for ( int32_t k = 1; *at && k <= slot; k++ ) {

			int32_t n = 0;

			while ( *at == L';' || *at == L'|' || *at == L' ' )
				at++;

			while ( *at && *at != L';' && *at != L'|' && n < 519 )
				path [ n++ ] = *at++;

			path [ n ] = 0;

			if ( k < slot )
				path [ 0 ] = 0;

		}

		while ( path [ 0 ] ) {

			int32_t n = base::text_length ( path );

			if ( n == 0 || path [ n - 1 ] != L' ' )
				break;

			path [ n - 1 ] = 0;

		}

		if ( path [ 0 ] ) {

			for ( int32_t f = 0; f < model_font_paths.count ( ); f++ )
				if ( base::same_text ( model_font_paths [ static_cast < size_t > ( f ) ].get ( ), path ) )
					return model_fonts [ static_cast < size_t > ( f ) ].loaded ( ) ? &model_fonts [ static_cast < size_t > ( f ) ] : text_face ( 0, nullptr );

			model_font_paths.push ( base::text ( path ) );

			render::typeface& made = model_fonts.emplace ( );

			made.load ( path );

			return made.loaded ( ) ? &made : text_face ( 0, nullptr );

		}

	}

	if ( !model_text_face_tried ) {

		model_text_face_tried = true;

#if defined ( _WIN32 )
		const wchar_t* windows_fonts [ 3 ] = { L"C:\\Windows\\Fonts\\segoeui.ttf", L"C:\\Windows\\Fonts\\arial.ttf", L"C:\\Windows\\Fonts\\tahoma.ttf" };

		for ( const wchar_t* font : windows_fonts )
			if ( !model_text_face.loaded ( ) )
				model_text_face.load ( font );
#else
		wchar_t path [ 600 ] = { };

		if ( render::find_font ( render::software_regular_names, 8, path, 600 ) )
			model_text_face.load ( path );
#endif

	}

	return model_text_face.loaded ( ) ? &model_text_face : nullptr;

}

bool models::editor::text_letters ( const wchar_t* text, float size, int32_t steps, const wchar_t* fonts, const wchar_t* letter_fonts, base::list < text_letter >& out ) {

	out.clear ( );

	float pen = 0.0f;
	uint16_t previous = 0;
	render::typeface* previous_face = nullptr;
	int32_t index = 0;
	int32_t slots = letter_fonts ? base::text_length ( letter_fonts ) : 0;

	for ( const wchar_t* at = text ? text : L""; *at; at++, index++ ) {

		int32_t slot = index < slots && letter_fonts [ index ] >= L'0' && letter_fonts [ index ] <= L'9' ? static_cast < int32_t > ( letter_fonts [ index ] - L'0' ) : 0;
		render::typeface* face = text_face ( slot, fonts );

		if ( !face )
			return false;

		float scale = size / base::max ( face->cap > 0.0f ? face->cap : face->units * 0.7f, 1.0f );
		uint16_t glyph = face->glyph_index ( static_cast < uint32_t > ( *at ) );
		render::outline shape;
		text_letter& letter = out.emplace ( );

		if ( previous && previous_face == face )
			pen += face->kerning ( previous, glyph ) * scale;

		float advance = face->advance ( glyph ) * scale;

		if ( face->glyph_outline ( glyph, shape ) ) {

			int32_t first = 0;

			for ( int32_t end : shape.ends ) {

				flatten_contour ( shape, first, end, steps, scale, pen, letter.points );
				letter.ends.push ( letter.points.count ( ) / 2 - 1 );
				first = end + 1;

			}

		}

		letter.center = pen + advance * 0.5f;
		letter.width = advance;
		pen += advance;
		previous = glyph;
		previous_face = face;

	}

	return !out.empty ( );

}

bool models::editor::text_outline ( const wchar_t* text, float size, int32_t steps, base::list < float >& points, base::list < int32_t >& ends ) {

	base::list < text_letter > letters;

	points.clear ( );
	ends.clear ( );

	if ( !text_letters ( text, size, steps, nullptr, nullptr, letters ) )
		return false;

	for ( const text_letter& letter : letters ) {

		int32_t offset = points.count ( ) / 2;

		for ( float value : letter.points )
			points.push ( value );

		for ( int32_t end : letter.ends )
			ends.push ( end + offset );

	}

	return !ends.empty ( );

}

void models::place_letters ( const base::list < text_letter >& letters, float depth, const base::list < float >& path, assets::mod_mesh& out ) {

	out = assets::mod_mesh ( );

	int32_t count = path.count ( ) / 3;
	base::list < float > lengths;

	if ( count < 2 )
		return;

	lengths.push ( 0.0f );

	for ( int32_t i = 1; i < count; i++ ) {

		const float* a = path.data ( ) + ( i - 1 ) * 3;
		const float* b = path.data ( ) + i * 3;

		lengths.push ( lengths.back ( ) + math::sqrt ( ( b [ 0 ] - a [ 0 ] ) * ( b [ 0 ] - a [ 0 ] ) + ( b [ 1 ] - a [ 1 ] ) * ( b [ 1 ] - a [ 1 ] ) + ( b [ 2 ] - a [ 2 ] ) * ( b [ 2 ] - a [ 2 ] ) ) );

	}

	for ( const text_letter& letter : letters ) {

		assets::mod_mesh made;

		if ( letter.ends.empty ( ) || !assets::outline_mesh ( letter.points, letter.ends, depth, made ) )
			continue;

		float s = letter.center;
		int32_t segment = 1;

		while ( segment < count - 1 && lengths [ static_cast < size_t > ( segment ) ] < s )
			segment++;

		float span = base::max ( lengths [ static_cast < size_t > ( segment ) ] - lengths [ static_cast < size_t > ( segment - 1 ) ], 1e-6f );
		float t = ( s - lengths [ static_cast < size_t > ( segment - 1 ) ] ) / span;
		const float* a = path.data ( ) + ( segment - 1 ) * 3;
		const float* b = path.data ( ) + segment * 3;
		float at [ 3 ] = { a [ 0 ] + ( b [ 0 ] - a [ 0 ] ) * t, a [ 1 ] + ( b [ 1 ] - a [ 1 ] ) * t, a [ 2 ] + ( b [ 2 ] - a [ 2 ] ) * t };
		float along [ 3 ] = { ( b [ 0 ] - a [ 0 ] ) / span, ( b [ 1 ] - a [ 1 ] ) / span, ( b [ 2 ] - a [ 2 ] ) / span };
		float up [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float lift = along [ 2 ];

		if ( math::abs ( lift ) > 0.95f ) {

			up [ 0 ] = 0.0f;
			up [ 1 ] = 1.0f;
			up [ 2 ] = 0.0f;
			lift = along [ 1 ];

		}

		for ( int32_t k = 0; k < 3; k++ )
			up [ k ] -= along [ k ] * lift;

		float up_length = base::max ( math::sqrt ( up [ 0 ] * up [ 0 ] + up [ 1 ] * up [ 1 ] + up [ 2 ] * up [ 2 ] ), 1e-6f );

		for ( int32_t k = 0; k < 3; k++ )
			up [ k ] /= up_length;

		float side [ 3 ] = { along [ 1 ] * up [ 2 ] - along [ 2 ] * up [ 1 ], along [ 2 ] * up [ 0 ] - along [ 0 ] * up [ 2 ], along [ 0 ] * up [ 1 ] - along [ 1 ] * up [ 0 ] };
		uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );
		bool normals = made.normals.count ( ) == made.positions.count ( );

		for ( int32_t v = 0; v + 2 < made.positions.count ( ); v += 3 ) {

			float x = made.positions [ static_cast < size_t > ( v ) ] - letter.center;
			float y = depth - made.positions [ static_cast < size_t > ( v + 1 ) ];
			float z = made.positions [ static_cast < size_t > ( v + 2 ) ];

			for ( int32_t k = 0; k < 3; k++ )
				out.positions.push ( at [ k ] + along [ k ] * x + side [ k ] * y + up [ k ] * z );

			if ( normals ) {

				float nx = made.normals [ static_cast < size_t > ( v ) ];
				float ny = -made.normals [ static_cast < size_t > ( v + 1 ) ];
				float nz = made.normals [ static_cast < size_t > ( v + 2 ) ];

				for ( int32_t k = 0; k < 3; k++ )
					out.normals.push ( along [ k ] * nx + side [ k ] * ny + up [ k ] * nz );

			}

		}

		for ( float uv : made.uvs )
			out.uvs.push ( uv );

		for ( uint32_t corner : made.triangles )
			out.triangles.push ( first + corner );

	}

}

bool models::editor::generator_path ( int32_t object, const scene_matrix& into, base::list < float >& out ) {

	out.clear ( );

	if ( object < 0 || object >= model_objects.count ( ) )
		return false;

	const scene_generator& curve = model_objects [ static_cast < size_t > ( object ) ].generator;

	if ( curve.kind != generator_kind::CURVE )
		return false;

	base::list < float > points = curve.points;
	base::list < float > local;
	scene_matrix world;
	const float* v = curve.values;

	if ( points.empty ( ) )
		generator_defaults ( curve.kind, points );

	if ( v [ 4 ] > 1.5f ) {

		base::list < float > knots;

		if ( points.count ( ) % 9 == 0 && points.count ( ) >= 18 )
			knots = points;
		else
			assets::bezier_from_anchors ( points, v [ 3 ] > 0.5f, knots );

		assets::bezier_polyline ( knots, v [ 3 ] > 0.5f, base::max ( static_cast < int32_t > ( v [ 2 ] ), 2 ), local );

	} else
		assets::curve_samples ( points, v [ 3 ] > 0.5f, v [ 4 ] > 0.5f, base::max ( static_cast < int32_t > ( v [ 2 ] ), 2 ), local );

	scene_world ( scene_ref { scene_kind::OBJECT, object }, world );

	for ( int32_t i = 0; i + 2 < local.count ( ); i += 3 ) {

		float there [ 3 ];
		float here [ 3 ];

		matrix_point ( world, local.data ( ) + i, there );
		matrix_point ( into, there, here );

		for ( int32_t k = 0; k < 3; k++ )
			out.push ( here [ k ] );

	}

	return out.count ( ) >= 6;

}

bool models::editor::generator_mesh ( int32_t object, assets::mod_mesh& out, uint64_t* key ) {

	scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	const scene_generator& generator = item.generator;
	base::list < float > points;
	int32_t stride = generator.kind == generator_kind::METABALL ? 4 : 3;
	scene_matrix world;
	scene_matrix inverse;
	bool named = generator.kind != generator_kind::TEXT && !generator.source.empty ( );

	scene_world ( scene_ref { scene_kind::OBJECT, object }, world );
	matrix_invert ( world, inverse );

	if ( named ) {

		for ( const wchar_t* at = generator.source.get ( ); *at; ) {

			wchar_t name [ 128 ] = { };
			int32_t n = 0;

			while ( *at == L' ' || *at == L',' )
				at++;

			while ( *at && *at != L',' && n < 127 )
				name [ n++ ] = *at++;

			while ( n > 0 && name [ n - 1 ] == L' ' )
				name [ --n ] = 0;

			scene_ref ref = scene_find ( name );

			if ( ref.kind == scene_kind::NONE || ( ref.kind == scene_kind::OBJECT && ref.index == object ) )
				continue;

			float there [ 3 ];
			float local [ 3 ];

			scene_world_point ( ref, there );
			matrix_point ( inverse, there, local );

			for ( int32_t k = 0; k < 3; k++ )
				points.push ( local [ k ] );

			if ( stride == 4 ) {

				float* size = scene_property ( ref, L"scale" );

				points.push ( size ? *size * 5.0f : 5.0f );

			}

		}

	} else
		points = generator.points;

	if ( points.empty ( ) && generator.kind != generator_kind::TEXT )
		generator_defaults ( generator.kind, points );

	base::list < float > follow_path;
	base::list < float > profile;

	if ( generator.kind == generator_kind::TEXT && !generator.follow.empty ( ) ) {

		scene_ref path_ref = scene_find ( generator.follow.get ( ) );

		if ( path_ref.kind == scene_kind::OBJECT && path_ref.index != object )
			generator_path ( path_ref.index, inverse, follow_path );

	}

	if ( generator.kind == generator_kind::CURVE && !generator.profile.empty ( ) ) {

		if ( assets::profile_shape ( generator.profile.get ( ), profile ) ) {

			for ( float& value : profile )
				value *= generator.values [ 0 ];

		} else {

			scene_ref shape_ref = scene_find ( generator.profile.get ( ) );

			if ( shape_ref.kind == scene_kind::OBJECT && shape_ref.index != object && model_objects [ static_cast < size_t > ( shape_ref.index ) ].generator.kind == generator_kind::CURVE ) {

				base::list < float > shape_points = model_objects [ static_cast < size_t > ( shape_ref.index ) ].generator.points;

				if ( shape_points.empty ( ) )
					generator_defaults ( generator_kind::CURVE, shape_points );

				for ( int32_t i = 0; i + 2 < shape_points.count ( ); i += 3 ) {

					profile.push ( shape_points [ static_cast < size_t > ( i ) ] );
					profile.push ( shape_points [ static_cast < size_t > ( i + 1 ) ] );

				}

			}

		}

	}

	if ( key ) {

		const base::text* words [ 4 ] = { &generator.profile, &generator.follow, &generator.fonts, &generator.letter_fonts };

		for ( const base::text* word : words )
			if ( !word->empty ( ) )
				hash_bytes ( *key, word->get ( ), static_cast < size_t > ( word->size ( ) ) * sizeof ( wchar_t ) );

		hash_bytes ( *key, follow_path.data ( ), static_cast < size_t > ( follow_path.count ( ) ) * sizeof ( float ) );
		hash_bytes ( *key, profile.data ( ), static_cast < size_t > ( profile.count ( ) ) * sizeof ( float ) );

		int32_t kind = static_cast < int32_t > ( generator.kind );

		hash_bytes ( *key, &kind, sizeof ( kind ) );
		hash_bytes ( *key, generator.values, sizeof ( generator.values ) );
		hash_bytes ( *key, points.data ( ), static_cast < size_t > ( points.count ( ) ) * sizeof ( float ) );

		if ( generator.kind == generator_kind::TEXT )
			hash_bytes ( *key, generator.source.get ( ), static_cast < size_t > ( generator.source.size ( ) ) * sizeof ( wchar_t ) );

		if ( generator.kind == generator_kind::OCEAN ) {

			float seconds = model_scene_time / base::max ( model_scene_fps, 1.0f );

			hash_bytes ( *key, &seconds, sizeof ( seconds ) );

		}

		return true;

	}

	return build_generated ( generator, points, out, follow_path.empty ( ) ? nullptr : &follow_path, profile.empty ( ) ? nullptr : &profile );

}

bool models::editor::build_generated ( const scene_generator& generator, const base::list < float >& points, assets::mod_mesh& out, const base::list < float >* follow, const base::list < float >* profile ) {

	const float* v = generator.values;

	switch ( generator.kind ) {

		case generator_kind::CURVE: {

			if ( profile && profile->count ( ) >= 4 ) {

				base::list < float > path;

				if ( v [ 4 ] > 1.5f ) {

					base::list < float > knots;

					if ( points.count ( ) % 9 == 0 && points.count ( ) >= 18 )
						knots = points;
					else
						assets::bezier_from_anchors ( points, v [ 3 ] > 0.5f, knots );

					assets::bezier_polyline ( knots, v [ 3 ] > 0.5f, static_cast < int32_t > ( v [ 2 ] ), path );

				} else
					assets::curve_samples ( points, v [ 3 ] > 0.5f, v [ 4 ] > 0.5f, static_cast < int32_t > ( v [ 2 ] ), path );

				return assets::curve_sweep ( path, *profile, v [ 3 ] > 0.5f, 1.0f, v [ 5 ], out );

			}

			if ( v [ 4 ] > 1.5f ) {

				base::list < float > knots;
				base::list < float > path;

				if ( points.count ( ) % 9 == 0 && points.count ( ) >= 18 )
					knots = points;
				else
					assets::bezier_from_anchors ( points, v [ 3 ] > 0.5f, knots );

				assets::bezier_polyline ( knots, v [ 3 ] > 0.5f, static_cast < int32_t > ( v [ 2 ] ), path );

				return assets::curve_tube ( path, v [ 0 ], static_cast < int32_t > ( v [ 1 ] ), 1, v [ 3 ] > 0.5f, false, v [ 5 ], out );

			}

			return assets::curve_tube ( points, v [ 0 ], static_cast < int32_t > ( v [ 1 ] ), static_cast < int32_t > ( v [ 2 ] ), v [ 3 ] > 0.5f, v [ 4 ] > 0.5f, v [ 5 ], out );

		}

		case generator_kind::NURBS: {

			int32_t columns = base::max ( static_cast < int32_t > ( v [ 0 ] ), 2 );
			int32_t rows = base::max ( static_cast < int32_t > ( v [ 1 ] ), 2 );
			base::list < float > grid;
			base::list < float > weights;
			bool weighted = points.count ( ) == columns * rows * 4;

			for ( int32_t i = 0; i < columns * rows; i++ ) {

				int32_t width = weighted ? 4 : 3;

				for ( int32_t k = 0; k < 3; k++ )
					grid.push ( i * width + k < points.count ( ) ? points [ static_cast < size_t > ( i * width + k ) ] : 0.0f );

				weights.push ( weighted ? points [ static_cast < size_t > ( i * 4 + 3 ) ] : 1.0f );

			}

			return assets::nurbs_surface ( grid, weights, columns, rows, static_cast < int32_t > ( v [ 3 ] ), static_cast < int32_t > ( v [ 2 ] ), out );

		}

		case generator_kind::TEXT: {

			base::list < float > outline;
			base::list < int32_t > ends;
			base::list < text_letter > letters;

			if ( !text_letters ( generator.source.get ( ), v [ 0 ], base::clamp ( static_cast < int32_t > ( v [ 2 ] ), 1, 16 ), generator.fonts.get ( ), generator.letter_fonts.get ( ), letters ) )
				return false;

			for ( int32_t l = 0; l < letters.count ( ) && v [ 3 ] != 0.0f; l++ )
				for ( int32_t i = 0; i + 1 < letters [ static_cast < size_t > ( l ) ].points.count ( ); i += 2 ) {

					letters [ static_cast < size_t > ( l ) ].points [ static_cast < size_t > ( i ) ] += v [ 3 ] * static_cast < float > ( l );

					if ( i == 0 )
						letters [ static_cast < size_t > ( l ) ].center += v [ 3 ] * static_cast < float > ( l );

				}

			if ( follow && follow->count ( ) >= 6 ) {

				place_letters ( letters, base::max ( v [ 1 ], 0.0f ), *follow, out );

				return !out.triangles.empty ( );

			}

			for ( const text_letter& letter : letters ) {

				int32_t offset = outline.count ( ) / 2;

				for ( float value : letter.points )
					outline.push ( value );

				for ( int32_t end : letter.ends )
					ends.push ( end + offset );

			}

			if ( ends.empty ( ) )
				return false;

			return assets::outline_mesh ( outline, ends, base::max ( v [ 1 ], 0.0f ), out );

		}

		case generator_kind::METABALL:
			return assets::metaball_mesh ( points, v [ 0 ], v [ 1 ], out );

		case generator_kind::OCEAN: {

			assets::ocean_settings sea;

			ocean_settings_of ( generator, model_scene_time / base::max ( model_scene_fps, 1.0f ), sea );

			return assets::ocean_mesh ( sea, out );

		}

		default:
			return false;

	}

}

bool models::editor::model_generate ( const wchar_t* op, const wchar_t* name, const wchar_t* kind, const wchar_t* source, const wchar_t* values, const wchar_t* points, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"kinds";

	if ( base::same_text ( verb, L"kinds" ) ) {

		note.add ( L"Generated objects:" );

		for ( int32_t k = 1; k < generator_kind_count; k++ ) {

			note.add ( L"\n" ).add ( generator_infos [ k ].name ).add ( L": " ).add ( generator_infos [ k ].about ).add ( L". Values:" );

			for ( int32_t f = 0; f < generator_value_count && generator_infos [ k ].fields [ f ]; f++ )
				note.add ( L" " ).add ( generator_infos [ k ].fields [ f ] ).add ( L" " ).fixed ( generator_infos [ k ].defaults [ f ], 1 );

		}

		note.add ( L"\nsource is the text for text, or a comma list of empties to use as control points (or balls); points gives numbers instead." );

		return true;

	}

	scene_ref ref = scene_find ( name );
	base::writer fresh;

	if ( base::same_text ( verb, L"add" ) && ( !name || !*name ) && find_generator_kind ( kind ) > 0 ) {

		for ( int32_t n = 1; n < 1000; n++ ) {

			fresh.clear ( );
			fresh.add ( generator_infos [ find_generator_kind ( kind ) ].name ).add ( L"_" ).number ( n );

			if ( scene_find ( fresh.text ( ) ).kind == scene_kind::NONE )
				break;

		}

		name = fresh.text ( );
		ref = scene_find ( name );

	}

	if ( base::same_text ( verb, L"add" ) ) {

		int32_t found = find_generator_kind ( kind );

		if ( found <= 0 || !name || !*name || ref.kind != scene_kind::NONE ) {

			note.add ( found <= 0 ? L"Kinds: curve, nurbs, text, metaball, ocean." : L"Give a new, unused object name." );

			return false;

		}

		scene_object made;

		made.name = base::text ( name );
		made.path = base::text ( L"generated" );
		made.generator.kind = static_cast < generator_kind > ( found );

		for ( int32_t k = 0; k < 3; k++ )
			made.position [ k ] = model_cursor_point [ k ];

		for ( int32_t k = 0; k < generator_value_count; k++ )
			made.generator.values [ k ] = generator_infos [ found ].defaults [ k ];

		model_objects.push ( made );
		ref = scene_find ( name );
		verb = L"set";
		kind = nullptr;

	}

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Give a scene object name." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];

	if ( base::same_text ( verb, L"convert" ) ) {

		assets::mod_mesh made;

		if ( item.generator.kind == generator_kind::NONE || !generator_mesh ( ref.index, made, nullptr ) ) {

			note.add ( L"Nothing to convert." );

			return false;

		}

		item.positions = made.positions;
		item.normals = made.normals;
		item.uvs = made.uvs;
		item.triangles = made.triangles;
		item.generator = scene_generator ( );
		model_scene_revision++;
		note.add ( item.name.get ( ) ).add ( L" is now a plain mesh with " ).number ( made.triangles.count ( ) / 3 ).add ( L" triangles" );

		return true;

	}

	if ( base::same_text ( verb, L"bezier" ) ) {

		if ( item.generator.kind != generator_kind::CURVE || !item.generator.source.empty ( ) ) {

			note.add ( L"Only a curve with its own control points turns into a Bezier curve." );

			return false;

		}

		if ( item.generator.points.empty ( ) )
			generator_defaults ( item.generator.kind, item.generator.points );

		if ( item.generator.values [ 4 ] < 1.5f ) {

			base::list < float > knots;

			assets::bezier_from_anchors ( item.generator.points, item.generator.values [ 3 ] > 0.5f, knots );
			item.generator.points = knots;
			item.generator.values [ 4 ] = 2.0f;

		}

		model_object_caches.clear ( );
		model_scene_revision++;
		note.add ( item.name.get ( ) ).add ( L" is a Bezier curve: each point has two tangent handles that bend the curve on either side" );

		return true;

	}
	if ( base::same_text ( verb, L"point" ) ) {

		float read [ 4 ] = { -1.0f, 0.0f, 0.0f, 0.0f };
		int32_t given = 0;

		for ( const wchar_t* at = values ? values : L""; *at && given < 4; ) {

			wchar_t piece [ 48 ] = { };
			int32_t n = 0;
			double parsed = 0.0;

			while ( *at == L' ' || *at == L',' )
				at++;

			while ( *at && *at != L' ' && *at != L',' && n < 47 )
				piece [ n++ ] = *at++;

			if ( n && base::parse_real ( piece, parsed ) )
				read [ given++ ] = static_cast < float > ( parsed );

		}

		if ( item.generator.points.empty ( ) )
			generator_defaults ( item.generator.kind, item.generator.points );

		int32_t stride = item.generator.kind == generator_kind::METABALL ? 4 : ( item.generator.kind == generator_kind::NURBS && item.generator.points.count ( ) == base::max ( static_cast < int32_t > ( item.generator.values [ 0 ] ), 2 ) * base::max ( static_cast < int32_t > ( item.generator.values [ 1 ] ), 2 ) * 4 ? 4 : 3 );
		int32_t handle = static_cast < int32_t > ( read [ 0 ] );

		if ( given < 4 || handle < 0 || ( handle + 1 ) * stride > item.generator.points.count ( ) || !item.generator.source.empty ( ) ) {

			note.add ( L"Give values as point number then x y z in the object's own units; points that follow named items move with those items instead." );

			return false;

		}

		for ( int32_t k = 0; k < 3; k++ )
			item.generator.points [ static_cast < size_t > ( handle * stride + k ) ] = read [ k + 1 ];

		model_object_caches.clear ( );
		model_scene_revision++;
		note.add ( L"Moved control point " ).number ( handle ).add ( L" of " ).add ( item.name.get ( ) );

		return true;

	}
	if ( !base::same_text ( verb, L"set" ) ) {

		note.add ( L"Generate ops: kinds, add, set, point, bezier, convert." );

		return false;

	}

	if ( kind && *kind ) {

		int32_t found = find_generator_kind ( kind );

		if ( found < 0 ) {

			note.add ( L"Kinds: none, curve, nurbs, text, metaball." );

			return false;

		}

		if ( found != static_cast < int32_t > ( item.generator.kind ) )
			for ( int32_t k = 0; k < generator_value_count; k++ )
				item.generator.values [ k ] = generator_infos [ found ].defaults [ k ];

		item.generator.kind = static_cast < generator_kind > ( found );

	}

	if ( source )
		item.generator.source = base::text ( source );

	if ( points ) {

		item.generator.points.clear ( );

		for ( const wchar_t* at = points; *at; ) {

			wchar_t piece [ 48 ] = { };
			int32_t n = 0;
			double parsed = 0.0;

			while ( *at == L' ' || *at == L',' || *at == L';' )
				at++;

			while ( *at && *at != L' ' && *at != L',' && *at != L';' && n < 47 )
				piece [ n++ ] = *at++;

			if ( n && base::parse_real ( piece, parsed ) )
				item.generator.points.push ( static_cast < float > ( parsed ) );

		}

	}

	if ( values && *values ) {

		int32_t read = 0;
		float numbers [ generator_value_count ] = { };

		for ( const wchar_t* at = values; *at && read < generator_value_count; ) {

			wchar_t piece [ 48 ] = { };
			int32_t n = 0;
			double parsed = 0.0;

			while ( *at == L' ' || *at == L',' )
				at++;

			while ( *at && *at != L' ' && *at != L',' && n < 47 )
				piece [ n++ ] = *at++;

			if ( n && base::parse_real ( piece, parsed ) )
				numbers [ read++ ] = static_cast < float > ( parsed );

		}

		for ( int32_t k = 0; k < read; k++ )
			item.generator.values [ k ] = numbers [ k ];

	}

	model_scene_revision++;

	assets::mod_mesh check;
	bool built = item.generator.kind == generator_kind::NONE || generator_mesh ( ref.index, check, nullptr );

	note.add ( item.name.get ( ) ).add ( L" is a " ).add ( generator_infos [ static_cast < int32_t > ( item.generator.kind ) ].name );

	if ( item.generator.kind != generator_kind::NONE )
		note.add ( built ? L" with " : L" that could not be built" ).number ( built ? check.triangles.count ( ) / 3 : 0 ).add ( built ? L" triangles" : L"" );

	return built;

}