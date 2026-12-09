#include "assets/ply_io/ply_io.h"
#include "base/strings/strings.h"

int32_t assets::ply_type ( const char* name ) {

	const char* names [ 16 ] = { "char", "int8", "uchar", "uint8", "short", "int16", "ushort", "uint16", "int", "int32", "uint", "uint32", "float", "float32", "double", "float64" };

	for ( int32_t i = 0; i < 16; i++ )
		if ( base::same_text ( name, names [ i ] ) )
			return i / 2 + 1;

	return 0;

}

int32_t assets::ply_type_size ( int32_t type ) {

	const int32_t sizes [ 9 ] = { 0, 1, 1, 2, 2, 4, 4, 4, 8 };

	return type >= 0 && type <= 8 ? sizes [ type ] : 0;

}

bool assets::read_ply ( const uint8_t* data, uint64_t size, import_mesh& out ) {

	out = import_mesh ( );

	if ( !data || size < 10 || data [ 0 ] != 'p' || data [ 1 ] != 'l' || data [ 2 ] != 'y' )
		return false;

	base::list < ply_element > elements;
	uint64_t at = 0;
	int32_t format = 0;

	while ( at < size ) {

		char line [ 256 ] = { };
		int32_t n = 0;

		while ( at < size && data [ at ] != '\n' && n < 255 ) {

			if ( data [ at ] != '\r' )
				line [ n++ ] = static_cast < char > ( data [ at ] );

			at++;

		}

		at++;

		char words [ 5 ] [ 32 ] = { };
		int32_t count = 0;

		for ( const char* p = line; *p && count < 5; ) {

			int32_t w = 0;

			while ( *p == ' ' )
				p++;

			while ( *p && *p != ' ' && w < 31 )
				words [ count ] [ w++ ] = *p++;

			if ( w )
				count++;

		}

		if ( !count )
			continue;

		if ( base::same_text ( words [ 0 ], "format" ) )
			format = base::same_text ( words [ 1 ], "ascii" ) ? 1 : base::same_text ( words [ 1 ], "binary_little_endian" ) ? 2 : base::same_text ( words [ 1 ], "binary_big_endian" ) ? 3 : 0;
		else if ( base::same_text ( words [ 0 ], "element" ) && count >= 3 ) {

			ply_element& made = elements.emplace ( );
			int64_t number = 0;

			for ( int32_t c = 0; c < 31 && words [ 1 ] [ c ]; c++ )
				made.name [ c ] = words [ 1 ] [ c ];

			for ( const char* p = words [ 2 ]; *p >= '0' && *p <= '9'; p++ )
				number = number * 10 + ( *p - '0' );

			made.count = number;

		} else if ( base::same_text ( words [ 0 ], "property" ) && !elements.empty ( ) ) {

			ply_element& owner = elements [ static_cast < size_t > ( elements.count ( ) - 1 ) ];

			if ( owner.property_count >= ply_property_room )
				continue;

			ply_property& property = owner.properties [ owner.property_count++ ];
			const char* name = words [ count - 1 ];

			property.list = base::same_text ( words [ 1 ], "list" );
			property.count_type = property.list ? ply_type ( words [ 2 ] ) : 0;
			property.type = ply_type ( property.list ? words [ 3 ] : words [ 1 ] );

			for ( int32_t c = 0; c < 31 && name [ c ]; c++ )
				property.name [ c ] = name [ c ];

		} else if ( base::same_text ( words [ 0 ], "end_header" ) )
			break;

	}

	if ( !format )
		return false;

	auto read_value = [ & ] ( int32_t type, double& value ) -> bool {

		if ( format == 1 ) {

			wchar_t piece [ 48 ] = { };
			int32_t n = 0;

			while ( at < size && ( data [ at ] == ' ' || data [ at ] == '\n' || data [ at ] == '\r' || data [ at ] == '\t' ) )
				at++;

			while ( at < size && data [ at ] != ' ' && data [ at ] != '\n' && data [ at ] != '\r' && data [ at ] != '\t' && n < 47 )
				piece [ n++ ] = static_cast < wchar_t > ( data [ at++ ] );

			return n && base::parse_real ( piece, value );

		}

		int32_t bytes = ply_type_size ( type );

		if ( !bytes || at + static_cast < uint64_t > ( bytes ) > size )
			return false;

		uint8_t raw [ 8 ] = { };

		for ( int32_t b = 0; b < bytes; b++ )
			raw [ format == 3 ? bytes - 1 - b : b ] = data [ at + static_cast < uint64_t > ( b ) ];

		at += static_cast < uint64_t > ( bytes );

		switch ( type ) {

			case 1: value = static_cast < double > ( static_cast < int8_t > ( raw [ 0 ] ) ); break;
			case 2: value = static_cast < double > ( raw [ 0 ] ); break;
			case 3: value = static_cast < double > ( static_cast < int16_t > ( raw [ 0 ] | raw [ 1 ] << 8 ) ); break;
			case 4: value = static_cast < double > ( static_cast < uint16_t > ( raw [ 0 ] | raw [ 1 ] << 8 ) ); break;
			case 5: value = static_cast < double > ( static_cast < int32_t > ( static_cast < uint32_t > ( raw [ 0 ] ) | static_cast < uint32_t > ( raw [ 1 ] ) << 8 | static_cast < uint32_t > ( raw [ 2 ] ) << 16 | static_cast < uint32_t > ( raw [ 3 ] ) << 24 ) ); break;
			case 6: value = static_cast < double > ( static_cast < uint32_t > ( raw [ 0 ] ) | static_cast < uint32_t > ( raw [ 1 ] ) << 8 | static_cast < uint32_t > ( raw [ 2 ] ) << 16 | static_cast < uint32_t > ( raw [ 3 ] ) << 24 ); break;
			case 7: { float f = 0.0f; uint8_t* p = reinterpret_cast < uint8_t* > ( &f ); for ( int32_t b = 0; b < 4; b++ ) p [ b ] = raw [ b ]; value = static_cast < double > ( f ); break; }
			case 8: { double d = 0.0; uint8_t* p = reinterpret_cast < uint8_t* > ( &d ); for ( int32_t b = 0; b < 8; b++ ) p [ b ] = raw [ b ]; value = d; break; }
			default: return false;

		}

		return true;

	};

	int32_t vertices = 0;

	for ( const ply_element& element : elements ) {

		bool is_vertex = base::same_text ( element.name, "vertex" );
		bool is_face = base::same_text ( element.name, "face" );

		for ( int64_t row = 0; row < element.count; row++ ) {

			double position [ 3 ] = { };
			double normal [ 3 ] = { };
			double uv [ 2 ] = { };
			bool has_normal = false;
			bool has_uv = false;

			for ( int32_t p = 0; p < element.property_count; p++ ) {

				const ply_property& property = element.properties [ p ];
				double value = 0.0;

				if ( property.list ) {

					double length = 0.0;

					if ( !read_value ( property.count_type, length ) || length < 0.0 )
						return false;

					uint32_t corners [ ply_face_room ];
					int32_t total = static_cast < int32_t > ( length );

					for ( int32_t k = 0; k < total; k++ ) {

						if ( !read_value ( property.type, value ) )
							return false;

						if ( k < ply_face_room )
							corners [ k ] = static_cast < uint32_t > ( value );

					}

					bool indices = base::same_text ( property.name, "vertex_indices" ) || base::same_text ( property.name, "vertex_index" );

					for ( int32_t k = 1; is_face && indices && k + 1 < base::min ( total, ply_face_room ); k++ ) {

						out.triangles.push ( corners [ 0 ] );
						out.triangles.push ( corners [ k ] );
						out.triangles.push ( corners [ k + 1 ] );

					}

					continue;

				}

				if ( !read_value ( property.type, value ) )
					return false;

				if ( !is_vertex )
					continue;

				const char* name = property.name;

				if ( base::same_text ( name, "x" ) ) position [ 0 ] = value;
				else if ( base::same_text ( name, "y" ) ) position [ 1 ] = value;
				else if ( base::same_text ( name, "z" ) ) position [ 2 ] = value;
				else if ( base::same_text ( name, "nx" ) ) { normal [ 0 ] = value; has_normal = true; }
				else if ( base::same_text ( name, "ny" ) ) normal [ 1 ] = value;
				else if ( base::same_text ( name, "nz" ) ) normal [ 2 ] = value;
				else if ( base::same_text ( name, "s" ) || base::same_text ( name, "u" ) || base::same_text ( name, "texture_u" ) ) { uv [ 0 ] = value; has_uv = true; }
				else if ( base::same_text ( name, "t" ) || base::same_text ( name, "v" ) || base::same_text ( name, "texture_v" ) ) uv [ 1 ] = value;

			}

			if ( !is_vertex )
				continue;

			out.positions.push ( static_cast < float > ( position [ 0 ] ) );
			out.positions.push ( static_cast < float > ( -position [ 2 ] ) );
			out.positions.push ( static_cast < float > ( position [ 1 ] ) );

			if ( has_normal ) {

				out.normals.push ( static_cast < float > ( normal [ 0 ] ) );
				out.normals.push ( static_cast < float > ( -normal [ 2 ] ) );
				out.normals.push ( static_cast < float > ( normal [ 1 ] ) );

			}

			if ( has_uv ) {

				out.uvs.push ( static_cast < float > ( uv [ 0 ] ) );
				out.uvs.push ( static_cast < float > ( 1.0 - uv [ 1 ] ) );

			}

			vertices++;

		}

	}

	if ( out.normals.count ( ) != vertices * 3 )
		out.normals.clear ( );

	if ( out.uvs.count ( ) != vertices * 2 )
		out.uvs.clear ( );

	for ( uint32_t index : out.triangles )
		if ( index >= static_cast < uint32_t > ( vertices ) )
			return false;

	return vertices > 0 && !out.triangles.empty ( );

}

void assets::write_ply ( const model_mesh& mesh, base::list < uint8_t >& out ) {

	base::list < uint32_t > triangles;
	int32_t faces = 0;

	for ( const model_part& part : mesh.parts )
		if ( part.lod_mask & 1u )
			for ( uint32_t i = 0; i < part.index_count; i++ )
				triangles.push ( mesh.indices [ static_cast < size_t > ( part.first_index + i ) ] );

	faces = triangles.count ( ) / 3;

	char header [ 512 ] = { };
	int32_t n = 0;
	auto text = [ & ] ( const char* value ) {

		for ( const char* p = value; *p && n < 511; p++ )
			header [ n++ ] = *p;

	};
	auto number = [ & ] ( int64_t value ) {

		char digits [ 24 ] = { };
		int32_t d = 0;

		do {

			digits [ d++ ] = static_cast < char > ( '0' + value % 10 );
			value /= 10;

		} while ( value && d < 23 );

		while ( d > 0 && n < 511 )
			header [ n++ ] = digits [ --d ];

	};

	text ( "ply\nformat binary_little_endian 1.0\ncomment Kiln, y up\nelement vertex " );
	number ( mesh.vertices.count ( ) );
	text ( "\nproperty float x\nproperty float y\nproperty float z\nproperty float nx\nproperty float ny\nproperty float nz\nproperty float s\nproperty float t\nelement face " );
	number ( faces );
	text ( "\nproperty list uchar int vertex_indices\nend_header\n" );

	out.clear ( );

	for ( int32_t i = 0; i < n; i++ )
		out.push ( static_cast < uint8_t > ( header [ i ] ) );

	auto put = [ & ] ( const void* value, int32_t bytes ) {

		const uint8_t* p = static_cast < const uint8_t* > ( value );

		for ( int32_t b = 0; b < bytes; b++ )
			out.push ( p [ b ] );

	};

	for ( const model_vertex& vertex : mesh.vertices ) {

		float flipped = 1.0f - vertex.uv [ 1 ];

		put ( vertex.position, 12 );
		put ( vertex.normal, 12 );
		put ( &vertex.uv [ 0 ], 4 );
		put ( &flipped, 4 );

	}

	for ( int32_t f = 0; f < faces; f++ ) {

		uint8_t three = 3;

		put ( &three, 1 );

		for ( int32_t c = 0; c < 3; c++ ) {

			int32_t index = static_cast < int32_t > ( triangles [ static_cast < size_t > ( f * 3 + c ) ] );

			put ( &index, 4 );

		}

	}

}