#include "assets/usdc_io/usdc_io.h"
#include "assets/abc_io/abc_io.h"
#include "assets/stl_io/stl_io.h"
#include "assets/import_corners/import_corners.h"
#include "base/math/math.h"

int32_t assets::usdc_property ( const usdc_scene& scene, int32_t prim, const char* name ) {

	if ( prim < 0 || prim >= scene.first_child.count ( ) )
		return -1;

	for ( int32_t at = scene.first_child [ static_cast < size_t > ( prim ) ]; at >= 0; at = scene.next_sibling [ static_cast < size_t > ( at ) ] ) {

		const crate_path& path = scene.file.paths [ static_cast < size_t > ( at ) ];

		if ( path.property && crate_same ( crate_token ( scene.file, static_cast < uint32_t > ( path.token ) ), name ) )
			return at;

	}

	return -1;

}

bool assets::usdc_value ( const usdc_scene& scene, int32_t path, uint64_t& rep ) {

	if ( path < 0 || path >= scene.spec_of.count ( ) || scene.spec_of [ static_cast < size_t > ( path ) ] < 0 )
		return false;

	const crate_spec& spec = scene.file.specs [ static_cast < size_t > ( scene.spec_of [ static_cast < size_t > ( path ) ] ) ];
	const crate_field* field = crate_find ( scene.file, spec, "default" );

	if ( field ) {

		rep = field->rep;

		return true;

	}

	field = crate_find ( scene.file, spec, "timeSamples" );

	return field && crate_first_sample ( scene.file, field->rep, rep );

}

bool assets::usdc_values ( const usdc_scene& scene, int32_t prim, const char* name, base::list < double >& out, int32_t& width ) {

	uint64_t rep = 0;

	out.clear ( );
	width = 0;

	return usdc_value ( scene, usdc_property ( scene, prim, name ), rep ) && crate_numbers ( scene.file, rep, out, width );

}

assets::usd_spread assets::usdc_spread ( const usdc_scene& scene, int32_t path, usd_spread fallback ) {

	if ( path < 0 || path >= scene.spec_of.count ( ) || scene.spec_of [ static_cast < size_t > ( path ) ] < 0 )
		return fallback;

	const crate_field* field = crate_find ( scene.file, scene.file.specs [ static_cast < size_t > ( scene.spec_of [ static_cast < size_t > ( path ) ] ) ], "interpolation" );
	const char* word = field ? crate_text ( scene.file, field->rep ) : nullptr;

	if ( crate_same ( word, "faceVarying" ) )
		return usd_spread::FACE_VARYING;

	if ( crate_same ( word, "uniform" ) )
		return usd_spread::UNIFORM;

	if ( crate_same ( word, "constant" ) )
		return usd_spread::CONSTANT;

	if ( crate_same ( word, "vertex" ) || crate_same ( word, "varying" ) )
		return usd_spread::VERTEX;

	return fallback;

}

bool assets::usdc_local ( const usdc_scene& scene, int32_t prim, double* matrix ) {

	uint64_t rep = 0;
	base::list < uint32_t > order;
	bool inherits = true;

	abc_identity ( matrix );

	if ( !usdc_value ( scene, usdc_property ( scene, prim, "xformOpOrder" ), rep ) || !crate_tokens ( scene.file, rep, order ) )
		return true;

	for ( uint32_t token : order ) {

		const char* name = crate_token ( scene.file, token );
		bool inverted = crate_starts ( name, "!invert!" );
		base::list < double > values;
		int32_t width = 0;
		double made [ 16 ];

		if ( crate_same ( name, "!resetXformStack!" ) ) {

			inherits = false;

			continue;

		}

		if ( inverted )
			name += 8;

		if ( !crate_starts ( name, "xformOp:" ) || !usdc_values ( scene, prim, name, values, width ) )
			continue;

		const char* kind = name + 8;

		abc_identity ( made );

		if ( crate_starts ( kind, "transform" ) && values.count ( ) >= 16 ) {

			for ( int32_t i = 0; i < 16; i++ )
				made [ i ] = values [ static_cast < size_t > ( i ) ];

		} else if ( crate_starts ( kind, "translate" ) && values.count ( ) >= 3 ) {

			made [ 12 ] = values [ 0 ];
			made [ 13 ] = values [ 1 ];
			made [ 14 ] = values [ 2 ];

		} else if ( crate_starts ( kind, "scale" ) && values.count ( ) >= 3 ) {

			made [ 0 ] = values [ 0 ];
			made [ 5 ] = values [ 1 ];
			made [ 10 ] = values [ 2 ];

		} else if ( crate_starts ( kind, "orient" ) && values.count ( ) >= 4 ) {

			double x = values [ 0 ];
			double y = values [ 1 ];
			double z = values [ 2 ];
			double w = values [ 3 ];

			made [ 0 ] = 1.0 - 2.0 * ( y * y + z * z );
			made [ 1 ] = 2.0 * ( x * y + w * z );
			made [ 2 ] = 2.0 * ( x * z - w * y );
			made [ 4 ] = 2.0 * ( x * y - w * z );
			made [ 5 ] = 1.0 - 2.0 * ( x * x + z * z );
			made [ 6 ] = 2.0 * ( y * z + w * x );
			made [ 8 ] = 2.0 * ( x * z + w * y );
			made [ 9 ] = 2.0 * ( y * z - w * x );
			made [ 10 ] = 1.0 - 2.0 * ( x * x + y * y );

		} else if ( crate_starts ( kind, "rotate" ) && !values.empty ( ) ) {

			const char* letters = kind + 6;
			int32_t count = 0;

			while ( letters [ count ] == 'X' || letters [ count ] == 'Y' || letters [ count ] == 'Z' )
				count++;

			for ( int32_t i = 0; i < count && i < 3; i++ ) {

				int32_t which = letters [ i ] - 'X';
				double axis [ 3 ] = { which == 0 ? 1.0 : 0.0, which == 1 ? 1.0 : 0.0, which == 2 ? 1.0 : 0.0 };
				double degrees = count == 1 ? values [ 0 ] : ( which < values.count ( ) ? values [ static_cast < size_t > ( which ) ] : 0.0 );
				double turn [ 16 ];

				abc_rotation ( axis, degrees, turn );
				abc_multiply ( made, turn, made );

			}

		} else
			continue;

		if ( inverted && !abc_invert ( made, made ) )
			continue;

		abc_multiply ( made, matrix, matrix );

	}

	return inherits;

}

void assets::usdc_world ( const usdc_scene& scene, int32_t prim, double* matrix ) {

	abc_identity ( matrix );

	for ( int32_t at = prim, depth = 0; at >= 0 && depth < 256; depth++ ) {

		double local [ 16 ];
		bool inherits = usdc_local ( scene, at, local );

		abc_multiply ( matrix, local, matrix );

		if ( !inherits )
			break;

		at = scene.file.paths [ static_cast < size_t > ( at ) ].parent;

	}

}

bool assets::read_usdc ( const uint8_t* data, uint64_t size, import_mesh& out, base::text& problem ) {

	usdc_scene scene;
	const wchar_t* why = nullptr;

	out = import_mesh ( );

	if ( !crate_open ( data, size, scene.file, why ) ) {

		problem = base::text ( why ? why : L"not a readable binary USD file" );

		return false;

	}

	const crate_file& file = scene.file;
	int32_t paths = file.paths.count ( );
	bool z_up = false;
	double meters = 0.01;

	scene.spec_of.fill ( static_cast < size_t > ( paths ), -1 );
	scene.first_child.fill ( static_cast < size_t > ( paths ), -1 );
	scene.next_sibling.fill ( static_cast < size_t > ( paths ), -1 );

	for ( int32_t s = 0; s < file.specs.count ( ); s++ )
		scene.spec_of [ file.specs [ static_cast < size_t > ( s ) ].path ] = s;

	for ( int32_t p = paths - 1; p >= 0; p-- ) {

		int32_t parent = file.paths [ static_cast < size_t > ( p ) ].parent;

		if ( parent < 0 || parent >= paths || parent == p )
			continue;

		scene.next_sibling [ static_cast < size_t > ( p ) ] = scene.first_child [ static_cast < size_t > ( parent ) ];
		scene.first_child [ static_cast < size_t > ( parent ) ] = p;

	}

	for ( const crate_spec& spec : file.specs ) {

		if ( spec.type != static_cast < uint32_t > ( crate_spec_type::PSEUDO_ROOT ) )
			continue;

		const crate_field* axis = crate_find ( file, spec, "upAxis" );
		const crate_field* unit = crate_find ( file, spec, "metersPerUnit" );
		double parsed = 0.0;

		if ( axis )
			z_up = crate_same ( crate_text ( file, axis->rep ), "Z" );

		if ( unit && crate_number ( file, unit->rep, parsed ) && parsed > 0.0 )
			meters = parsed;

	}

	float scale = static_cast < float > ( meters / 0.0254 );
	base::list < import_corner > corners;
	bool all_normals = true;
	bool all_uvs = true;

	for ( const crate_spec& spec : file.specs ) {

		if ( spec.type != static_cast < uint32_t > ( crate_spec_type::PRIM ) )
			continue;

		const crate_field* kind = crate_find ( file, spec, "typeName" );

		if ( !kind || !crate_same ( crate_text ( file, kind->rep ), "Mesh" ) )
			continue;

		int32_t prim = static_cast < int32_t > ( spec.path );
		base::list < double > counts;
		base::list < double > indices;
		base::list < double > points;
		base::list < double > normals;
		base::list < double > uvs;
		base::list < double > uv_indices;
		int32_t width = 0;
		double world [ 16 ];
		uint64_t rep = 0;

		if ( !usdc_values ( scene, prim, "points", points, width ) || width != 3 || !usdc_values ( scene, prim, "faceVertexIndices", indices, width ) )
			continue;

		if ( !usdc_values ( scene, prim, "faceVertexCounts", counts, width ) )
			continue;

		int32_t normal_at = usdc_property ( scene, prim, "primvars:normals" );

		if ( normal_at < 0 )
			normal_at = usdc_property ( scene, prim, "normals" );

		int32_t uv_at = usdc_property ( scene, prim, "primvars:st" );

		for ( int32_t at = scene.first_child [ static_cast < size_t > ( prim ) ]; at >= 0 && uv_at < 0; at = scene.next_sibling [ static_cast < size_t > ( at ) ] ) {

			if ( !file.paths [ static_cast < size_t > ( at ) ].property || scene.spec_of [ static_cast < size_t > ( at ) ] < 0 )
				continue;

			const crate_field* typed = crate_find ( file, file.specs [ static_cast < size_t > ( scene.spec_of [ static_cast < size_t > ( at ) ] ) ], "typeName" );

			if ( typed && crate_same ( crate_text ( file, typed->rep ), "texCoord2f[]" ) )
				uv_at = at;

		}

		bool has_normals = usdc_value ( scene, normal_at, rep ) && crate_numbers ( file, rep, normals, width ) && width == 3 && !normals.empty ( );
		bool has_uvs = usdc_value ( scene, uv_at, rep ) && crate_numbers ( file, rep, uvs, width ) && width == 2 && !uvs.empty ( );
		usd_spread normal_spread = usdc_spread ( scene, normal_at, usd_spread::VERTEX );
		usd_spread uv_spread = usdc_spread ( scene, uv_at, usd_spread::VERTEX );
		bool left_handed = false;

		if ( has_uvs ) {

			base::list < char > name;
			const char* base_name = crate_token ( file, static_cast < uint32_t > ( file.paths [ static_cast < size_t > ( uv_at ) ].token ) );

			for ( int32_t i = 0; base_name [ i ]; i++ )
				name.push ( base_name [ i ] );

			for ( const char* tail = ":indices"; *tail; tail++ )
				name.push ( *tail );

			name.push ( 0 );
			usdc_values ( scene, prim, name.data ( ), uv_indices, width );

		}

		if ( usdc_value ( scene, usdc_property ( scene, prim, "orientation" ), rep ) )
			left_handed = crate_same ( crate_text ( file, rep ), "leftHanded" );

		usdc_world ( scene, prim, world );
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
				float local [ 3 ] = { };

				for ( int32_t a = 0; a < 3 && point >= 0 && point < point_count; a++ )
					local [ a ] = static_cast < float > ( points [ static_cast < size_t > ( point * 3 + a ) ] );

				abc_transform ( world, local, made.values );

				for ( int32_t a = 0; a < 3; a++ )
					made.values [ a ] *= scale;

				auto pick = [ & ] ( usd_spread spread ) {

					return spread == usd_spread::FACE_VARYING ? slot : spread == usd_spread::UNIFORM ? face : spread == usd_spread::CONSTANT ? 0 : point;

				};

				if ( has_normals ) {

					int32_t which = pick ( normal_spread );
					float direction [ 3 ] = { 0.0f, 1.0f, 0.0f };
					float ahead [ 3 ];
					float origin [ 3 ];
					const float zero [ 3 ] = { 0.0f, 0.0f, 0.0f };

					for ( int32_t a = 0; a < 3 && which >= 0 && which * 3 + a < normals.count ( ); a++ )
						direction [ a ] = static_cast < float > ( normals [ static_cast < size_t > ( which * 3 + a ) ] );

					abc_transform ( world, direction, ahead );
					abc_transform ( world, zero, origin );

					float length = math::sqrt ( ( ahead [ 0 ] - origin [ 0 ] ) * ( ahead [ 0 ] - origin [ 0 ] ) + ( ahead [ 1 ] - origin [ 1 ] ) * ( ahead [ 1 ] - origin [ 1 ] ) + ( ahead [ 2 ] - origin [ 2 ] ) * ( ahead [ 2 ] - origin [ 2 ] ) );

					for ( int32_t a = 0; a < 3; a++ )
						made.values [ 3 + a ] = length > 1e-9f ? ( ahead [ a ] - origin [ a ] ) / length : direction [ a ];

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
				corner ( left_handed ? k + 1 : k );
				corner ( left_handed ? k : k + 1 );

			}

			cursor += n;

		}

	}

	if ( corners.empty ( ) ) {

		problem = base::text ( L"the binary USD file has no Mesh with faces" );

		return false;

	}

	corners_to_mesh ( corners, all_normals, all_uvs, out );

	return !out.triangles.empty ( );

}

bool assets::read_usdz ( const uint8_t* data, uint64_t size, import_mesh& out, base::text& problem ) {

	uint64_t at = 0;

	while ( data && at + 30 <= size && data [ at ] == 'P' && data [ at + 1 ] == 'K' && data [ at + 2 ] == 3 && data [ at + 3 ] == 4 ) {

		uint32_t method = data [ at + 8 ] | ( data [ at + 9 ] << 8 );
		uint64_t packed = crate_get32 ( data + at + 18 );
		uint64_t name_size = data [ at + 26 ] | ( data [ at + 27 ] << 8 );
		uint64_t extra_size = data [ at + 28 ] | ( data [ at + 29 ] << 8 );
		uint64_t start = at + 30 + name_size + extra_size;

		if ( start > size || packed > size - start )
			break;

		if ( method == 0 && crate_is ( data + start, packed ) )
			return read_usdc ( data + start, packed, out, problem );

		if ( method == 0 && packed >= 8 && read_usda ( data + start, packed, out ) )
			return true;

		at = start + packed;

	}

	problem = base::text ( L"the .usdz holds no readable USD layer with a Mesh" );

	return false;

}

void assets::write_usdc ( const model_mesh& mesh, base::list < uint8_t >& out ) {

	crate_writer writer;
	base::list < uint32_t > triangles;
	base::list < int32_t > counts;
	base::list < int32_t > indices;
	base::list < float > points;
	base::list < float > normals;
	base::list < float > uvs;

	lod_triangles ( mesh, triangles );

	for ( int32_t t = 0; t < triangles.count ( ) / 3; t++ )
		counts.push ( 3 );

	for ( uint32_t each : triangles )
		indices.push ( static_cast < int32_t > ( each ) );

	for ( const model_vertex& vertex : mesh.vertices ) {

		for ( int32_t a = 0; a < 3; a++ ) {

			points.push ( vertex.position [ a ] );
			normals.push ( vertex.normal [ a ] );

		}

		uvs.push ( vertex.uv [ 0 ] );
		uvs.push ( 1.0f - vertex.uv [ 1 ] );

	}

	crate_begin ( writer );

	int32_t top = crate_add_path ( writer, 0, "Kiln", false );
	int32_t shape = crate_add_path ( writer, top, "mesh", false );
	const char* names [ 6 ] = { "faceVertexCounts", "faceVertexIndices", "points", "normals", "primvars:st", "subdivisionScheme" };
	const char* types [ 6 ] = { "int[]", "int[]", "point3f[]", "normal3f[]", "texCoord2f[]", "token" };
	int32_t attributes [ 6 ];
	uint32_t name_tokens [ 6 ];
	uint64_t values [ 6 ];
	uint32_t top_token = crate_add_token ( writer, "Kiln" );
	uint32_t shape_token = crate_add_token ( writer, "mesh" );

	for ( int32_t i = 0; i < 6; i++ ) {

		attributes [ i ] = crate_add_path ( writer, shape, names [ i ], true );
		name_tokens [ i ] = crate_add_token ( writer, names [ i ] );

	}

	values [ 0 ] = crate_rep_ints ( writer, counts.data ( ), static_cast < uint64_t > ( counts.count ( ) ) );
	values [ 1 ] = crate_rep_ints ( writer, indices.data ( ), static_cast < uint64_t > ( indices.count ( ) ) );
	values [ 2 ] = crate_rep_floats ( writer, crate_type::VEC3F, points.data ( ), static_cast < uint64_t > ( points.count ( ) / 3 ), 3 );
	values [ 3 ] = crate_rep_floats ( writer, crate_type::VEC3F, normals.data ( ), static_cast < uint64_t > ( normals.count ( ) / 3 ), 3 );
	values [ 4 ] = crate_rep_floats ( writer, crate_type::VEC2F, uvs.data ( ), static_cast < uint64_t > ( uvs.count ( ) / 2 ), 2 );
	values [ 5 ] = crate_rep_token ( writer, "none" );

	uint64_t unit = crate_rep_double ( writer, 0.0254 );
	uint64_t top_children = crate_rep_tokens ( writer, &top_token, 1 );
	uint64_t shape_children = crate_rep_tokens ( writer, &shape_token, 1 );
	uint64_t properties = crate_rep_tokens ( writer, name_tokens, 6 );

	crate_begin_spec ( writer, 0, crate_spec_type::PSEUDO_ROOT );
	crate_add_field ( writer, "defaultPrim", crate_rep_token ( writer, "Kiln" ) );
	crate_add_field ( writer, "metersPerUnit", unit );
	crate_add_field ( writer, "upAxis", crate_rep_token ( writer, "Y" ) );
	crate_add_field ( writer, "primChildren", top_children );
	crate_end_spec ( writer );
	crate_begin_spec ( writer, top, crate_spec_type::PRIM );
	crate_add_field ( writer, "specifier", crate_rep_small ( crate_type::SPECIFIER, 0 ) );
	crate_add_field ( writer, "typeName", crate_rep_token ( writer, "Xform" ) );
	crate_add_field ( writer, "primChildren", shape_children );
	crate_end_spec ( writer );
	crate_begin_spec ( writer, shape, crate_spec_type::PRIM );
	crate_add_field ( writer, "specifier", crate_rep_small ( crate_type::SPECIFIER, 0 ) );
	crate_add_field ( writer, "typeName", crate_rep_token ( writer, "Mesh" ) );
	crate_add_field ( writer, "properties", properties );
	crate_end_spec ( writer );

	for ( int32_t i = 0; i < 6; i++ ) {

		crate_begin_spec ( writer, attributes [ i ], crate_spec_type::ATTRIBUTE );
		crate_add_field ( writer, "typeName", crate_rep_token ( writer, types [ i ] ) );

		if ( i == 5 )
			crate_add_field ( writer, "variability", crate_rep_small ( crate_type::VARIABILITY, 1 ) );

		crate_add_field ( writer, "default", values [ i ] );

		if ( i == 3 || i == 4 )
			crate_add_field ( writer, "interpolation", crate_rep_token ( writer, "vertex" ) );

		crate_end_spec ( writer );

	}

	crate_finish ( writer );
	out.swap ( writer.bytes );

}