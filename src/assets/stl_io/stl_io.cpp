#include "assets/stl_io/stl_io.h"
#include "assets/modifiers/basic/basic.h"
#include "base/strings/strings.h"
#include "base/math/math.h"

int32_t assets::lod_triangles ( const model_mesh& mesh, base::list < uint32_t >& out ) {

	out.clear ( );

	for ( const model_part& part : mesh.parts ) {

		if ( !( part.lod_mask & 1u ) )
			continue;

		for ( uint32_t i = 0; i < part.index_count; i++ )
			out.push ( mesh.indices [ static_cast < size_t > ( part.first_index + i ) ] );

	}

	return out.count ( ) / 3;

}

void assets::weld_import ( import_mesh& mesh ) {

	mod_mesh plain;

	plain.positions = mesh.positions;
	plain.triangles = mesh.triangles;
	weld_mesh ( plain, 1e-6f );
	mesh.positions = plain.positions;
	mesh.triangles = plain.triangles;
	mesh.normals.clear ( );
	mesh.uvs.clear ( );

}

bool assets::read_stl ( const uint8_t* data, uint64_t size, import_mesh& out ) {

	out = import_mesh ( );

	if ( !data || size < 15 )
		return false;

	bool text = size >= 6 && data [ 0 ] == 's' && data [ 1 ] == 'o' && data [ 2 ] == 'l' && data [ 3 ] == 'i' && data [ 4 ] == 'd';

	if ( size >= static_cast < uint64_t > ( stl_header_bytes + 4 ) ) {

		uint32_t count = static_cast < uint32_t > ( data [ 80 ] ) | static_cast < uint32_t > ( data [ 81 ] ) << 8 | static_cast < uint32_t > ( data [ 82 ] ) << 16 | static_cast < uint32_t > ( data [ 83 ] ) << 24;

		if ( static_cast < uint64_t > ( stl_header_bytes ) + 4 + static_cast < uint64_t > ( count ) * stl_triangle_bytes == size )
			text = false;

	}

	if ( !text ) {

		uint32_t count = static_cast < uint32_t > ( data [ 80 ] ) | static_cast < uint32_t > ( data [ 81 ] ) << 8 | static_cast < uint32_t > ( data [ 82 ] ) << 16 | static_cast < uint32_t > ( data [ 83 ] ) << 24;

		if ( static_cast < uint64_t > ( stl_header_bytes ) + 4 + static_cast < uint64_t > ( count ) * stl_triangle_bytes > size )
			return false;

		for ( uint32_t t = 0; t < count; t++ ) {

			const uint8_t* at = data + stl_header_bytes + 4 + static_cast < uint64_t > ( t ) * stl_triangle_bytes + 12;

			for ( int32_t c = 0; c < 9; c++ ) {

				float value = 0.0f;
				uint8_t* bytes = reinterpret_cast < uint8_t* > ( &value );

				for ( int32_t b = 0; b < 4; b++ )
					bytes [ b ] = at [ c * 4 + b ];

				out.positions.push ( value );

			}

			for ( int32_t c = 0; c < 3; c++ )
				out.triangles.push ( t * 3 + static_cast < uint32_t > ( c ) );

		}

	} else {

		const char* at = reinterpret_cast < const char* > ( data );
		const char* end = at + size;
		int32_t corners = 0;

		while ( at < end ) {

			while ( at < end && ( *at == ' ' || *at == '\t' || *at == '\r' || *at == '\n' ) )
				at++;

			if ( end - at >= 6 && at [ 0 ] == 'v' && at [ 1 ] == 'e' && at [ 2 ] == 'r' && at [ 3 ] == 't' && at [ 4 ] == 'e' && at [ 5 ] == 'x' ) {

				at += 6;

				for ( int32_t c = 0; c < 3; c++ ) {

					wchar_t piece [ 48 ] = { };
					int32_t n = 0;
					double value = 0.0;

					while ( at < end && ( *at == ' ' || *at == '\t' ) )
						at++;

					while ( at < end && *at != ' ' && *at != '\t' && *at != '\r' && *at != '\n' && n < 47 )
						piece [ n++ ] = static_cast < wchar_t > ( *at++ );

					base::parse_real ( piece, value );
					out.positions.push ( static_cast < float > ( value ) );

				}

				out.triangles.push ( static_cast < uint32_t > ( corners++ ) );

			}

			while ( at < end && *at != '\n' )
				at++;

		}

		while ( out.triangles.count ( ) % 3 )
			out.triangles.remove_at ( static_cast < size_t > ( out.triangles.count ( ) - 1 ) );

	}

	if ( out.triangles.empty ( ) )
		return false;

	weld_import ( out );

	return !out.triangles.empty ( );

}

void assets::write_stl ( const model_mesh& mesh, base::list < uint8_t >& out ) {

	base::list < uint32_t > triangles;
	int32_t count = lod_triangles ( mesh, triangles );

	out.clear ( );
	out.fill ( static_cast < size_t > ( stl_header_bytes ), 0 );

	const char* title = "Kiln binary STL, z up";

	for ( int32_t i = 0; title [ i ]; i++ )
		out [ static_cast < size_t > ( i ) ] = static_cast < uint8_t > ( title [ i ] );

	for ( int32_t b = 0; b < 4; b++ )
		out.push ( static_cast < uint8_t > ( static_cast < uint32_t > ( count ) >> ( b * 8 ) ) );

	auto put = [ & ] ( float value ) {

		const uint8_t* bytes = reinterpret_cast < const uint8_t* > ( &value );

		for ( int32_t b = 0; b < 4; b++ )
			out.push ( bytes [ b ] );

	};

	for ( int32_t t = 0; t < count; t++ ) {

		float corners [ 3 ] [ 3 ];

		for ( int32_t c = 0; c < 3; c++ ) {

			uint32_t index = triangles [ static_cast < size_t > ( t * 3 + c ) ];
			const float* view = index < static_cast < uint32_t > ( mesh.vertices.count ( ) ) ? mesh.vertices [ index ].position : nullptr;
			float zero [ 3 ] = { };

			view_to_source ( view ? view : zero, corners [ c ] );

		}

		float u [ 3 ] = { corners [ 1 ] [ 0 ] - corners [ 0 ] [ 0 ], corners [ 1 ] [ 1 ] - corners [ 0 ] [ 1 ], corners [ 1 ] [ 2 ] - corners [ 0 ] [ 2 ] };
		float v [ 3 ] = { corners [ 2 ] [ 0 ] - corners [ 0 ] [ 0 ], corners [ 2 ] [ 1 ] - corners [ 0 ] [ 1 ], corners [ 2 ] [ 2 ] - corners [ 0 ] [ 2 ] };
		float n [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
		float length = n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ];
		float scale = length > 1e-24f ? 1.0f / math::sqrt ( length ) : 0.0f;

		for ( float value : n )
			put ( value * scale );

		for ( int32_t c = 0; c < 3; c++ )
			for ( int32_t k = 0; k < 3; k++ )
				put ( corners [ c ] [ k ] );

		out.push ( 0 );
		out.push ( 0 );

	}

}