#include "assets/collada_io/collada_io.h"
#include "assets/stl_io/stl_io.h"
#include "assets/text_out/text_out.h"
#include "assets/import_corners/import_corners.h"
#include "base/strings/strings.h"

bool assets::read_collada ( const uint8_t* data, uint64_t size, import_mesh& out ) {

	out = import_mesh ( );

	const char* begin = reinterpret_cast < const char* > ( data );
	const char* end = begin + size;

	if ( !find_text ( begin, end, "<COLLADA" ) )
		return false;

	double meter = 1.0;
	bool z_up = false;
	char value [ collada_name_room ];
	const char* unit = find_text ( begin, end, "<unit" );
	const char* axis = find_text ( begin, end, "<up_axis>" );

	if ( unit && attribute_text ( unit, end, "meter", value, collada_name_room ) ) {

		const char* at = value;
		double parsed = 1.0;

		if ( scan_real ( at, value + base::text_length ( value ), parsed ) && parsed > 0.0 )
			meter = parsed;

	}

	if ( axis && axis + 13 < end && axis [ 9 ] == 'Z' )
		z_up = true;

	float scale = static_cast < float > ( meter / 0.0254 );
	base::list < float > pool;
	base::list < collada_source > sources;

	for ( const char* at = find_text ( begin, end, "<source" ); at; at = find_text ( at + 7, end, "<source" ) ) {

		const char* close = find_text ( at, end, "</source>" );
		const char* array = close ? find_text ( at, close, "<float_array" ) : nullptr;

		if ( !close || !array )
			continue;

		collada_source& made = sources.emplace ( );
		const char* numbers = array;

		attribute_text ( at, end, "id", made.id, collada_name_room );

		while ( numbers < close && *numbers != '>' )
			numbers++;

		const char* stop = find_text ( numbers, close, "</float_array>" );
		double parsed = 0.0;

		made.first = pool.count ( );

		for ( const char* scan = numbers + 1; stop && scan < stop && scan_real ( scan, stop, parsed ); )
			pool.push ( static_cast < float > ( parsed ) );

		made.count = pool.count ( ) - made.first;

		const char* accessor = find_text ( array, close, "<accessor" );

		if ( accessor && attribute_text ( accessor, close, "stride", value, collada_name_room ) ) {

			const char* scan = value;

			if ( scan_real ( scan, value + base::text_length ( value ), parsed ) && parsed >= 1.0 )
				made.stride = static_cast < int32_t > ( parsed );

		}

	}

	auto source_of = [ & ] ( const char* id ) {

		const char* name = id [ 0 ] == '#' ? id + 1 : id;

		for ( int32_t s = 0; s < sources.count ( ); s++ )
			if ( base::same_text ( sources [ static_cast < size_t > ( s ) ].id, name ) )
				return s;

		return -1;

	};

	auto vertices_source = [ & ] ( const char* id, const char* semantic ) {

		const char* name = id [ 0 ] == '#' ? id + 1 : id;

		for ( const char* at = find_text ( begin, end, "<vertices" ); at; at = find_text ( at + 9, end, "<vertices" ) ) {

			char found [ collada_name_room ];

			attribute_text ( at, end, "id", found, collada_name_room );

			if ( !base::same_text ( found, name ) )
				continue;

			const char* close = find_text ( at, end, "</vertices>" );

			for ( const char* input = find_text ( at, close, "<input" ); input && close; input = find_text ( input + 6, close, "<input" ) ) {

				char kind [ 24 ];
				char from [ collada_name_room ];

				attribute_text ( input, close, "semantic", kind, 24 );
				attribute_text ( input, close, "source", from, collada_name_room );

				if ( base::same_text ( kind, semantic ) )
					return source_of ( from );

			}

		}

		return -1;

	};

	base::list < import_corner > corners;
	bool all_normals = true;
	bool all_uvs = true;
	const char* kinds [ 3 ] = { "<triangles", "<polylist", "<polygons" };
	const char* closers [ 3 ] = { "</triangles>", "</polylist>", "</polygons>" };

	for ( int32_t kind = 0; kind < 3; kind++ )
		for ( const char* at = find_text ( begin, end, kinds [ kind ] ); at; at = find_text ( at + 9, end, kinds [ kind ] ) ) {

			const char* close = find_text ( at, end, closers [ kind ] );

			if ( !close )
				break;

			collada_input inputs [ collada_input_room ];
			int32_t input_count = 0;
			int32_t stride = 1;
			int32_t position = -1;
			int32_t position_offset = 0;
			int32_t normal = -1;
			int32_t normal_offset = 0;
			int32_t uv = -1;
			int32_t uv_offset = 0;
			const char* first_p = find_text ( at, close, "<p>" );

			for ( const char* input = find_text ( at, close, "<input" ); input && ( !first_p || input < first_p ) && input_count < collada_input_room; input = find_text ( input + 6, close, "<input" ) ) {

				collada_input& made = inputs [ input_count++ ];
				double parsed = 0.0;

				attribute_text ( input, close, "semantic", made.semantic, 24 );
				attribute_text ( input, close, "source", made.source, collada_name_room );

				if ( attribute_text ( input, close, "offset", value, collada_name_room ) ) {

					const char* scan = value;

					if ( scan_real ( scan, value + base::text_length ( value ), parsed ) )
						made.offset = static_cast < int32_t > ( parsed );

				}

				stride = base::max ( stride, made.offset + 1 );

				if ( base::same_text ( made.semantic, "VERTEX" ) ) {

					position = vertices_source ( made.source, "POSITION" );
					position_offset = made.offset;

					int32_t inner = vertices_source ( made.source, "NORMAL" );

					if ( inner >= 0 && normal < 0 ) {

						normal = inner;
						normal_offset = made.offset;

					}

					inner = vertices_source ( made.source, "TEXCOORD" );

					if ( inner >= 0 && uv < 0 ) {

						uv = inner;
						uv_offset = made.offset;

					}

				} else if ( base::same_text ( made.semantic, "NORMAL" ) && normal < 0 ) {

					normal = source_of ( made.source );
					normal_offset = made.offset;

				} else if ( base::same_text ( made.semantic, "TEXCOORD" ) && uv < 0 ) {

					uv = source_of ( made.source );
					uv_offset = made.offset;

				}

			}

			if ( position < 0 )
				continue;

			all_normals = all_normals && normal >= 0;
			all_uvs = all_uvs && uv >= 0;

			base::list < int32_t > counts;
			const char* vcount = find_text ( at, close, "<vcount>" );

			if ( vcount ) {

				const char* stop = find_text ( vcount, close, "</vcount>" );
				double parsed = 0.0;

				for ( const char* scan = vcount + 8; stop && scan < stop && scan_real ( scan, stop, parsed ); )
					counts.push ( static_cast < int32_t > ( parsed ) );

			}

			int32_t polygon = 0;

			for ( const char* p = first_p; p; p = find_text ( p + 3, close, "<p>" ) ) {

				const char* stop = find_text ( p, close, "</p>" );
				base::list < int32_t > indices;
				double parsed = 0.0;

				for ( const char* scan = p + 3; stop && scan < stop && scan_real ( scan, stop, parsed ); )
					indices.push ( static_cast < int32_t > ( parsed ) );

				int32_t total = indices.count ( ) / stride;
				int32_t cursor = 0;

				auto corner = [ & ] ( int32_t c ) {

					import_corner made;
					const int32_t* row = indices.data ( ) + c * stride;
					const collada_source& ps = sources [ static_cast < size_t > ( position ) ];
					int32_t pi = row [ position_offset ];

					for ( int32_t k = 0; k < 3 && pi >= 0 && ( pi * ps.stride + k ) < ps.count; k++ )
						made.values [ k ] = pool [ static_cast < size_t > ( ps.first + pi * ps.stride + k ) ] * scale;

					if ( normal >= 0 ) {

						const collada_source& ns = sources [ static_cast < size_t > ( normal ) ];
						int32_t ni = row [ normal_offset ];

						for ( int32_t k = 0; k < 3 && ni >= 0 && ( ni * ns.stride + k ) < ns.count; k++ )
							made.values [ 3 + k ] = pool [ static_cast < size_t > ( ns.first + ni * ns.stride + k ) ];

					}

					if ( uv >= 0 ) {

						const collada_source& us = sources [ static_cast < size_t > ( uv ) ];
						int32_t ti = row [ uv_offset ];

						for ( int32_t k = 0; k < 2 && ti >= 0 && ( ti * us.stride + k ) < us.count; k++ )
							made.values [ 6 + k ] = pool [ static_cast < size_t > ( us.first + ti * us.stride + k ) ];

						made.values [ 7 ] = 1.0f - made.values [ 7 ];

					}

					if ( !z_up )
						y_up_corner ( made );

					corners.push ( made );

				};

				auto polygon_fan = [ & ] ( int32_t from, int32_t n ) {

					for ( int32_t k = 1; k + 1 < n; k++ ) {

						corner ( from );
						corner ( from + k );
						corner ( from + k + 1 );

					}

				};

				if ( kind == 0 )
					for ( int32_t c = 0; c + 2 < total; c += 3 )
						polygon_fan ( c, 3 );
				else if ( kind == 1 )
					for ( ; polygon < counts.count ( ) && cursor + counts [ static_cast < size_t > ( polygon ) ] <= total; polygon++ ) {

						polygon_fan ( cursor, counts [ static_cast < size_t > ( polygon ) ] );
						cursor += counts [ static_cast < size_t > ( polygon ) ];

					}
				else
					polygon_fan ( 0, total );

				if ( kind != 2 )
					break;

			}

		}

	if ( corners.empty ( ) )
		return false;

	corners_to_mesh ( corners, all_normals, all_uvs, out );

	return !out.triangles.empty ( );

}

void assets::write_collada ( const model_mesh& mesh, base::list < uint8_t >& out ) {

	base::list < uint32_t > triangles;
	int32_t count = mesh.vertices.count ( );

	lod_triangles ( mesh, triangles );
	out.clear ( );
	put_ascii ( out, "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n<COLLADA xmlns=\"http://www.collada.org/2005/11/COLLADASchema\" version=\"1.4.1\">\n  <asset>\n    <contributor><authoring_tool>Kiln</authoring_tool></contributor>\n    <unit name=\"inch\" meter=\"0.0254\"/>\n    <up_axis>Y_UP</up_axis>\n  </asset>\n  <library_geometries>\n    <geometry id=\"mesh\" name=\"mesh\">\n      <mesh>\n" );

	const char* names [ 3 ] = { "positions", "normals", "uvs" };
	const int32_t widths [ 3 ] = { 3, 3, 2 };
	const char* params [ 3 ] = { "<param name=\"X\" type=\"float\"/><param name=\"Y\" type=\"float\"/><param name=\"Z\" type=\"float\"/>", "<param name=\"X\" type=\"float\"/><param name=\"Y\" type=\"float\"/><param name=\"Z\" type=\"float\"/>", "<param name=\"S\" type=\"float\"/><param name=\"T\" type=\"float\"/>" };

	for ( int32_t s = 0; s < 3; s++ ) {

		put_ascii ( out, "        <source id=\"mesh-" );
		put_ascii ( out, names [ s ] );
		put_ascii ( out, "\">\n          <float_array id=\"mesh-" );
		put_ascii ( out, names [ s ] );
		put_ascii ( out, "-array\" count=\"" );
		put_whole ( out, static_cast < int64_t > ( count ) * widths [ s ] );
		put_ascii ( out, "\">" );

		for ( int32_t v = 0; v < count; v++ ) {

			const model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
			const float* values = s == 0 ? vertex.position : s == 1 ? vertex.normal : vertex.uv;

			for ( int32_t k = 0; k < widths [ s ]; k++ ) {

				if ( v || k )
					out.push ( ' ' );

				put_real ( out, s == 2 && k == 1 ? 1.0f - values [ k ] : values [ k ], 6 );

			}

		}

		put_ascii ( out, "</float_array>\n          <technique_common><accessor source=\"#mesh-" );
		put_ascii ( out, names [ s ] );
		put_ascii ( out, "-array\" count=\"" );
		put_whole ( out, count );
		put_ascii ( out, "\" stride=\"" );
		put_whole ( out, widths [ s ] );
		put_ascii ( out, "\">" );
		put_ascii ( out, params [ s ] );
		put_ascii ( out, "</accessor></technique_common>\n        </source>\n" );

	}

	put_ascii ( out, "        <vertices id=\"mesh-vertices\"><input semantic=\"POSITION\" source=\"#mesh-positions\"/></vertices>\n        <triangles count=\"" );
	put_whole ( out, triangles.count ( ) / 3 );
	put_ascii ( out, "\">\n          <input semantic=\"VERTEX\" source=\"#mesh-vertices\" offset=\"0\"/>\n          <input semantic=\"NORMAL\" source=\"#mesh-normals\" offset=\"0\"/>\n          <input semantic=\"TEXCOORD\" source=\"#mesh-uvs\" offset=\"0\" set=\"0\"/>\n          <p>" );

	for ( int32_t i = 0; i < triangles.count ( ); i++ ) {

		if ( i )
			out.push ( ' ' );

		put_whole ( out, triangles [ static_cast < size_t > ( i ) ] );

	}

	put_ascii ( out, "</p>\n        </triangles>\n      </mesh>\n    </geometry>\n  </library_geometries>\n  <library_visual_scenes>\n    <visual_scene id=\"scene\" name=\"scene\">\n      <node id=\"node\" name=\"mesh\" type=\"NODE\"><instance_geometry url=\"#mesh\"/></node>\n    </visual_scene>\n  </library_visual_scenes>\n  <scene><instance_visual_scene url=\"#scene\"/></scene>\n</COLLADA>\n" );

}