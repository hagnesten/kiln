#include "assets/usd_io/usd_io.h"
#include "assets/stl_io/stl_io.h"
#include "assets/text_out/text_out.h"
#include "assets/import_corners/import_corners.h"

const char* assets::usd_array ( const char* from, const char* end, const char* name, base::list < double >& out, usd_spread& spread ) {

	out.clear ( );
	spread = usd_spread::VERTEX;

	int32_t length = 0;

	while ( name [ length ] )
		length++;

	const char* at = from;

	for ( ; ; ) {

		at = find_text ( at, end, name );

		if ( !at )
			return nullptr;

		const char* after = at + length;
		bool word_start = at == from || at [ -1 ] == ' ' || at [ -1 ] == '\t';

		while ( after < end && ( *after == ' ' || *after == '\t' ) )
			after++;

		if ( word_start && after < end && *after == '=' )
			break;

		at += length;

	}

	const char* open = at;

	while ( open < end && *open != '[' && *open != '\n' )
		open++;

	if ( open >= end || *open != '[' )
		return nullptr;

	const char* close = open;

	while ( close < end && *close != ']' )
		close++;

	double value = 0.0;

	for ( const char* scan = open + 1; scan < close && scan_real ( scan, close, value ); )
		out.push ( value );

	const char* meta = close + 1;

	while ( meta < end && ( *meta == ' ' || *meta == '\t' ) )
		meta++;

	if ( meta < end && *meta == '(' ) {

		const char* stop = meta;
		int32_t depth = 0;

		for ( ; stop < end; stop++ ) {

			depth += *stop == '(' ? 1 : *stop == ')' ? -1 : 0;

			if ( depth == 0 )
				break;

		}

		if ( find_text ( meta, stop, "faceVarying" ) )
			spread = usd_spread::FACE_VARYING;
		else if ( find_text ( meta, stop, "\"uniform\"" ) )
			spread = usd_spread::UNIFORM;
		else if ( find_text ( meta, stop, "\"constant\"" ) )
			spread = usd_spread::CONSTANT;

	}

	return close;

}

bool assets::read_usda ( const uint8_t* data, uint64_t size, import_mesh& out ) {

	out = import_mesh ( );

	const char* begin = reinterpret_cast < const char* > ( data );
	const char* end = begin + size;

	if ( size < 8 || !find_text ( begin, begin + 8, "#usda" ) )
		return false;

	bool z_up = false;
	double meters = 0.01;
	const char* axis = find_text ( begin, end, "upAxis" );
	const char* unit = find_text ( begin, end, "metersPerUnit" );

	if ( axis ) {

		const char* quote = find_text ( axis, end, "\"" );

		z_up = quote && quote + 1 < end && quote [ 1 ] == 'Z';

	}

	if ( unit ) {

		const char* at = unit + 13;
		double parsed = 0.0;

		if ( scan_real ( at, end, parsed ) && parsed > 0.0 )
			meters = parsed;

	}

	float scale = static_cast < float > ( meters / 0.0254 );
	base::list < import_corner > corners;
	bool all_normals = true;
	bool all_uvs = true;

	for ( const char* at = find_text ( begin, end, "def Mesh" ); at; at = find_text ( at + 8, end, "def Mesh" ) ) {

		const char* open = at;

		while ( open < end && *open != '{' )
			open++;

		const char* close = open;
		int32_t depth = 0;

		for ( ; close < end; close++ ) {

			depth += *close == '{' ? 1 : *close == '}' ? -1 : 0;

			if ( depth == 0 )
				break;

		}

		if ( close >= end )
			break;

		base::list < double > counts;
		base::list < double > indices;
		base::list < double > points;
		base::list < double > normals;
		base::list < double > uvs;
		base::list < double > uv_indices;
		usd_spread ignored = usd_spread::VERTEX;
		usd_spread normal_spread = usd_spread::VERTEX;
		usd_spread uv_spread = usd_spread::VERTEX;

		usd_array ( open, close, "faceVertexCounts", counts, ignored );
		usd_array ( open, close, "faceVertexIndices", indices, ignored );
		usd_array ( open, close, "points", points, ignored );

		bool has_normals = usd_array ( open, close, "normals", normals, normal_spread ) != nullptr;
		bool has_uvs = usd_array ( open, close, "primvars:st", uvs, uv_spread ) != nullptr;

		if ( !has_normals )
			has_normals = usd_array ( open, close, "primvars:normals", normals, normal_spread ) != nullptr;

		usd_array ( open, close, "primvars:st:indices", uv_indices, ignored );
		all_normals = all_normals && has_normals;
		all_uvs = all_uvs && has_uvs;

		int32_t point_count = points.count ( ) / 3;
		int32_t cursor = 0;

		for ( int32_t face = 0; face < counts.count ( ); face++ ) {

			int32_t n = static_cast < int32_t > ( counts [ static_cast < size_t > ( face ) ] );

			if ( n < 0 || cursor + n > indices.count ( ) )
				break;

			auto corner = [ & ] ( int32_t k ) {

				import_corner made;
				int32_t slot = cursor + k;
				int32_t point = static_cast < int32_t > ( indices [ static_cast < size_t > ( slot ) ] );

				for ( int32_t a = 0; a < 3 && point >= 0 && point < point_count; a++ )
					made.values [ a ] = static_cast < float > ( points [ static_cast < size_t > ( point * 3 + a ) ] ) * scale;

				auto pick = [ & ] ( usd_spread spread ) {

					return spread == usd_spread::FACE_VARYING ? slot : spread == usd_spread::UNIFORM ? face : spread == usd_spread::CONSTANT ? 0 : point;

				};

				if ( has_normals ) {

					int32_t which = pick ( normal_spread );

					for ( int32_t a = 0; a < 3 && which >= 0 && which * 3 + a < normals.count ( ); a++ )
						made.values [ 3 + a ] = static_cast < float > ( normals [ static_cast < size_t > ( which * 3 + a ) ] );

				}

				if ( has_uvs ) {

					int32_t which = pick ( uv_spread );

					if ( !uv_indices.empty ( ) && which >= 0 && which < uv_indices.count ( ) )
						which = static_cast < int32_t > ( uv_indices [ static_cast < size_t > ( which ) ] );

					for ( int32_t a = 0; a < 2 && which >= 0 && which * 2 + a < uvs.count ( ); a++ )
						made.values [ 6 + a ] = static_cast < float > ( uvs [ static_cast < size_t > ( which * 2 + a ) ] );

					made.values [ 7 ] = 1.0f - made.values [ 7 ];

				}

				if ( !z_up )
					y_up_corner ( made );

				corners.push ( made );

			};

			for ( int32_t k = 1; k + 1 < n; k++ ) {

				corner ( 0 );
				corner ( k );
				corner ( k + 1 );

			}

			cursor += n;

		}

		at = close;

	}

	if ( corners.empty ( ) )
		return false;

	corners_to_mesh ( corners, all_normals, all_uvs, out );

	return !out.triangles.empty ( );

}

void assets::write_usda ( const model_mesh& mesh, base::list < uint8_t >& out ) {

	base::list < uint32_t > triangles;
	int32_t count = mesh.vertices.count ( );

	lod_triangles ( mesh, triangles );
	out.clear ( );
	put_ascii ( out, "#usda 1.0\n(\n    defaultPrim = \"Kiln\"\n    metersPerUnit = 0.0254\n    upAxis = \"Y\"\n)\n\ndef Xform \"Kiln\"\n{\n    def Mesh \"mesh\"\n    {\n        uniform token subdivisionScheme = \"none\"\n        int[] faceVertexCounts = [" );

	for ( int32_t f = 0; f < triangles.count ( ) / 3; f++ )
		put_ascii ( out, f ? ", 3" : "3" );

	put_ascii ( out, "]\n        int[] faceVertexIndices = [" );

	for ( int32_t i = 0; i < triangles.count ( ); i++ ) {

		if ( i )
			put_ascii ( out, ", " );

		put_whole ( out, triangles [ static_cast < size_t > ( i ) ] );

	}

	const char* heads [ 3 ] = { "]\n        point3f[] points = [", "]\n        normal3f[] normals = [", "] (\n            interpolation = \"vertex\"\n        )\n        texCoord2f[] primvars:st = [" };

	for ( int32_t s = 0; s < 3; s++ ) {

		put_ascii ( out, heads [ s ] );

		for ( int32_t v = 0; v < count; v++ ) {

			const model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
			const float* values = s == 0 ? vertex.position : s == 1 ? vertex.normal : vertex.uv;
			int32_t width = s == 2 ? 2 : 3;

			put_ascii ( out, v ? ", (" : "(" );

			for ( int32_t k = 0; k < width; k++ ) {

				if ( k )
					put_ascii ( out, ", " );

				put_real ( out, s == 2 && k == 1 ? 1.0f - values [ k ] : values [ k ], 6 );

			}

			put_ascii ( out, ")" );

		}

	}

	put_ascii ( out, "] (\n            interpolation = \"vertex\"\n        )\n    }\n}\n" );

}