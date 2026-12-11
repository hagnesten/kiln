#include "assets/abc_io/abc_io.h"
#include "assets/stl_io/stl_io.h"
#include "assets/import_corners/import_corners.h"
#include "base/math/math.h"

void assets::abc_identity ( double* matrix ) {

	for ( int32_t i = 0; i < 16; i++ )
		matrix [ i ] = i % 5 == 0 ? 1.0 : 0.0;

}

void assets::abc_multiply ( const double* first, const double* then, double* out ) {

	double made [ 16 ];

	for ( int32_t r = 0; r < 4; r++ )
		for ( int32_t c = 0; c < 4; c++ ) {

			double sum = 0.0;

			for ( int32_t k = 0; k < 4; k++ )
				sum += first [ r * 4 + k ] * then [ k * 4 + c ];

			made [ r * 4 + c ] = sum;

		}

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = made [ i ];

}

void assets::abc_rotation ( const double* axis, double degrees, double* matrix ) {

	double length = math::sqrt ( axis [ 0 ] * axis [ 0 ] + axis [ 1 ] * axis [ 1 ] + axis [ 2 ] * axis [ 2 ] );

	abc_identity ( matrix );

	if ( length <= 0.0000001 )
		return;

	float angle = static_cast < float > ( degrees * 0.017453292519943295 );
	double s = math::sin ( angle );
	double c = math::cos ( angle );
	double t = 1.0 - c;
	double x = axis [ 0 ] / length;
	double y = axis [ 1 ] / length;
	double z = axis [ 2 ] / length;

	matrix [ 0 ] = t * x * x + c;
	matrix [ 1 ] = t * x * y + s * z;
	matrix [ 2 ] = t * x * z - s * y;
	matrix [ 4 ] = t * x * y - s * z;
	matrix [ 5 ] = t * y * y + c;
	matrix [ 6 ] = t * y * z + s * x;
	matrix [ 8 ] = t * x * z + s * y;
	matrix [ 9 ] = t * y * z - s * x;
	matrix [ 10 ] = t * z * z + c;

}

bool assets::abc_invert ( const double* matrix, double* out ) {

	const double* m = matrix;
	double determinant = m [ 0 ] * ( m [ 5 ] * m [ 10 ] - m [ 6 ] * m [ 9 ] ) - m [ 1 ] * ( m [ 4 ] * m [ 10 ] - m [ 6 ] * m [ 8 ] ) + m [ 2 ] * ( m [ 4 ] * m [ 9 ] - m [ 5 ] * m [ 8 ] );
	double made [ 16 ];

	if ( determinant > -1e-18 && determinant < 1e-18 )
		return false;

	abc_identity ( made );
	made [ 0 ] = ( m [ 5 ] * m [ 10 ] - m [ 6 ] * m [ 9 ] ) / determinant;
	made [ 1 ] = ( m [ 2 ] * m [ 9 ] - m [ 1 ] * m [ 10 ] ) / determinant;
	made [ 2 ] = ( m [ 1 ] * m [ 6 ] - m [ 2 ] * m [ 5 ] ) / determinant;
	made [ 4 ] = ( m [ 6 ] * m [ 8 ] - m [ 4 ] * m [ 10 ] ) / determinant;
	made [ 5 ] = ( m [ 0 ] * m [ 10 ] - m [ 2 ] * m [ 8 ] ) / determinant;
	made [ 6 ] = ( m [ 2 ] * m [ 4 ] - m [ 0 ] * m [ 6 ] ) / determinant;
	made [ 8 ] = ( m [ 4 ] * m [ 9 ] - m [ 5 ] * m [ 8 ] ) / determinant;
	made [ 9 ] = ( m [ 1 ] * m [ 8 ] - m [ 0 ] * m [ 9 ] ) / determinant;
	made [ 10 ] = ( m [ 0 ] * m [ 5 ] - m [ 1 ] * m [ 4 ] ) / determinant;

	for ( int32_t c = 0; c < 3; c++ )
		made [ 12 + c ] = -( m [ 12 ] * made [ c ] + m [ 13 ] * made [ 4 + c ] + m [ 14 ] * made [ 8 + c ] );

	for ( int32_t i = 0; i < 16; i++ )
		out [ i ] = made [ i ];

	return true;

}

void assets::abc_transform ( const double* matrix, const float* point, float* out ) {

	double made [ 3 ];

	for ( int32_t c = 0; c < 3; c++ )
		made [ c ] = point [ 0 ] * matrix [ c ] + point [ 1 ] * matrix [ 4 + c ] + point [ 2 ] * matrix [ 8 + c ] + matrix [ 12 + c ];

	for ( int32_t c = 0; c < 3; c++ )
		out [ c ] = static_cast < float > ( made [ c ] );

}

void assets::abc_look_at ( const float* eye, const float* target, double* matrix ) {

	float back [ 3 ] = { eye [ 0 ] - target [ 0 ], eye [ 1 ] - target [ 1 ], eye [ 2 ] - target [ 2 ] };
	float length = math::sqrt ( back [ 0 ] * back [ 0 ] + back [ 1 ] * back [ 1 ] + back [ 2 ] * back [ 2 ] );

	if ( length < 0.000001f ) {

		back [ 0 ] = 0.0f;
		back [ 1 ] = 0.0f;
		back [ 2 ] = 1.0f;
		length = 1.0f;

	}

	for ( float& each : back )
		each /= length;

	float up [ 3 ] = { 0.0f, 1.0f, 0.0f };

	if ( back [ 1 ] > 0.999f || back [ 1 ] < -0.999f ) {

		up [ 1 ] = 0.0f;
		up [ 2 ] = -1.0f;

	}

	float right [ 3 ] = { up [ 1 ] * back [ 2 ] - up [ 2 ] * back [ 1 ], up [ 2 ] * back [ 0 ] - up [ 0 ] * back [ 2 ], up [ 0 ] * back [ 1 ] - up [ 1 ] * back [ 0 ] };
	float wide = math::sqrt ( right [ 0 ] * right [ 0 ] + right [ 1 ] * right [ 1 ] + right [ 2 ] * right [ 2 ] );

	for ( float& each : right )
		each /= wide > 0.000001f ? wide : 1.0f;

	float above [ 3 ] = { back [ 1 ] * right [ 2 ] - back [ 2 ] * right [ 1 ], back [ 2 ] * right [ 0 ] - back [ 0 ] * right [ 2 ], back [ 0 ] * right [ 1 ] - back [ 1 ] * right [ 0 ] };

	abc_identity ( matrix );

	for ( int32_t c = 0; c < 3; c++ ) {

		matrix [ c ] = right [ c ];
		matrix [ 4 + c ] = above [ c ];
		matrix [ 8 + c ] = back [ c ];
		matrix [ 12 + c ] = eye [ c ];

	}

}

void assets::abc_put32 ( base::list < uint8_t >& out, uint32_t value ) {

	for ( int32_t i = 0; i < 4; i++ )
		out.push ( static_cast < uint8_t > ( value >> ( i * 8 ) ) );

}

void assets::abc_put_text ( base::list < uint8_t >& out, const char* text ) {

	uint32_t length = 0;

	while ( text [ length ] )
		length++;

	abc_put32 ( out, length );

	for ( uint32_t i = 0; i < length; i++ )
		out.push ( static_cast < uint8_t > ( text [ i ] ) );

}

void assets::abc_key ( const uint8_t* bytes, uint64_t size, uint8_t* key ) {

	uint64_t low = 0xCBF29CE484222325ull;
	uint64_t high = 0x84222325CBF29CE4ull ^ size;

	for ( uint64_t i = 0; i < size; i++ ) {

		low = ( low ^ bytes [ i ] ) * 0x100000001B3ull;
		high = ( high + bytes [ i ] + ( low >> 29 ) ) * 0x9E3779B97F4A7C15ull;

	}

	for ( int32_t i = 0; i < 8; i++ ) {

		key [ i ] = static_cast < uint8_t > ( low >> ( i * 8 ) );
		key [ 8 + i ] = static_cast < uint8_t > ( high >> ( i * 8 ) );

	}

}

uint64_t assets::abc_write_sample ( ogawa_writer& writer, const uint8_t* bytes, uint64_t size ) {

	uint8_t key [ abc_key_size ];
	uint64_t at = static_cast < uint64_t > ( writer.bytes.count ( ) );

	abc_key ( bytes, size, key );
	ogawa_put64 ( writer.bytes, size + abc_key_size );

	for ( uint8_t each : key )
		writer.bytes.push ( each );

	size_t from = writer.bytes.size ( );

	writer.bytes.resize_raw ( from + static_cast < size_t > ( size ) );

	for ( uint64_t i = 0; i < size; i++ )
		writer.bytes [ from + static_cast < size_t > ( i ) ] = bytes [ i ];

	return at | ogawa_data_bit;

}

void assets::abc_add_header ( base::list < uint8_t >& out, const char* name, int32_t type, abc_pod pod, int32_t extent, uint32_t samples, uint32_t time_index, const char* meta ) {

	bool has_meta = meta && meta [ 0 ];
	uint32_t info = static_cast < uint32_t > ( type ) | ( 2u << 2 );

	if ( type != 0 ) {

		info |= static_cast < uint32_t > ( pod ) << 4;
		info |= static_cast < uint32_t > ( extent ) << 12;
		info |= 0x400u;

		if ( time_index )
			info |= 0x100u;

		if ( samples <= 1 )
			info |= 0x800u;

	}

	if ( has_meta )
		info |= 0xFFu << 20;

	abc_put32 ( out, info );

	if ( type != 0 ) {

		abc_put32 ( out, samples );

		if ( time_index )
			abc_put32 ( out, time_index );

	}

	abc_put_text ( out, name );

	if ( has_meta )
		abc_put_text ( out, meta );

}

void assets::abc_add_scalar ( ogawa_writer& writer, abc_headers& parent, const char* name, abc_pod pod, int32_t extent, const uint8_t* bytes, uint64_t sample_size, uint32_t samples, uint32_t time_index, const char* meta ) {

	base::list < uint64_t > children;

	for ( uint32_t s = 0; s < samples; s++ )
		children.push ( abc_write_sample ( writer, bytes + sample_size * s, sample_size ) );

	parent.children.push ( ogawa_add_group ( writer, children ) );
	abc_add_header ( parent.bytes, name, 1, pod, extent, samples, samples > 1 ? time_index : 0, meta );

}

void assets::abc_add_array ( ogawa_writer& writer, abc_headers& parent, const char* name, abc_pod pod, int32_t extent, const uint8_t* bytes, uint64_t sample_size, uint32_t samples, uint32_t time_index, const char* meta ) {

	base::list < uint64_t > children;

	for ( uint32_t s = 0; s < samples; s++ ) {

		children.push ( abc_write_sample ( writer, bytes + sample_size * s, sample_size ) );
		children.push ( ogawa_data_bit );

	}

	parent.children.push ( ogawa_add_group ( writer, children ) );
	abc_add_header ( parent.bytes, name, 2, pod, extent, samples, samples > 1 ? time_index : 0, meta );

}

uint64_t assets::abc_close_compound ( ogawa_writer& writer, abc_headers& inner ) {

	if ( inner.children.empty ( ) )
		return 0;

	inner.children.push ( ogawa_add_data ( writer, inner.bytes.data ( ), static_cast < uint64_t > ( inner.bytes.count ( ) ) ) );

	return ogawa_add_group ( writer, inner.children );

}

void assets::abc_add_compound ( ogawa_writer& writer, abc_headers& parent, const char* name, abc_headers& inner, const char* meta ) {

	parent.children.push ( abc_close_compound ( writer, inner ) );
	abc_add_header ( parent.bytes, name, 0, abc_pod::BOOLEAN, 0, 0, 0, meta );

}

void assets::abc_add_child ( abc_headers& parent, const char* name, const char* meta, uint64_t group ) {

	parent.children.push ( group );
	abc_put_text ( parent.bytes, name );

	if ( meta && meta [ 0 ] ) {

		parent.bytes.push ( 0xFF );
		abc_put_text ( parent.bytes, meta );

	} else
		parent.bytes.push ( 0 );

}

uint64_t assets::abc_close_object ( ogawa_writer& writer, uint64_t properties, abc_headers& children ) {

	base::list < uint64_t > all;

	all.push ( properties );

	for ( uint64_t child : children.children )
		all.push ( child );

	for ( int32_t i = 0; i < 32; i++ )
		children.bytes.push ( 0 );

	all.push ( ogawa_add_data ( writer, children.bytes.data ( ), static_cast < uint64_t > ( children.bytes.count ( ) ) ) );

	return ogawa_add_group ( writer, all );

}

uint64_t assets::abc_write_xform ( ogawa_writer& writer, const base::list < double >& matrices, int32_t samples, abc_headers& children ) {

	abc_headers xform;
	abc_headers properties;
	double still [ 16 ];
	uint8_t yes = 1;
	uint8_t op = 0x30;
	bool given = samples >= 1 && matrices.count ( ) >= samples * 16;
	uint32_t count = given ? static_cast < uint32_t > ( samples ) : 1u;

	abc_identity ( still );
	abc_add_scalar ( writer, xform, ".inherits", abc_pod::BOOLEAN, 1, &yes, 1, 1, 0, "" );
	abc_add_scalar ( writer, xform, ".ops", abc_pod::UINT8, 1, &op, 1, 1, 0, "" );
	abc_add_scalar ( writer, xform, ".vals", abc_pod::FLOAT64, 16, reinterpret_cast < const uint8_t* > ( given ? matrices.data ( ) : still ), 128, count, 1, "" );
	abc_add_scalar ( writer, xform, ".isNotConstantIdentity", abc_pod::BOOLEAN, 1, &yes, 1, 1, 0, "" );

	if ( count > 1 ) {

		uint32_t channels [ 16 ];

		for ( uint32_t i = 0; i < 16; i++ )
			channels [ i ] = i;

		abc_add_array ( writer, xform, ".animChans", abc_pod::UINT32, 1, reinterpret_cast < const uint8_t* > ( channels ), 64, 1, 0, "" );

	}

	abc_add_compound ( writer, properties, ".xform", xform, "schema=AbcGeom_Xform_v3" );

	return abc_close_object ( writer, abc_close_compound ( writer, properties ), children );

}

void assets::abc_narrow ( const base::text& name, const char* fallback, int32_t index, base::list < char >& out ) {

	const wchar_t* from = name.get ( );

	out.clear ( );

	for ( int32_t i = 0; from && from [ i ] && i < 120; i++ ) {

		wchar_t c = from [ i ];
		bool plain = ( c >= L'a' && c <= L'z' ) || ( c >= L'A' && c <= L'Z' ) || ( c >= L'0' && c <= L'9' ) || c == L'_';

		out.push ( plain ? static_cast < char > ( c ) : '_' );

	}

	if ( out.empty ( ) ) {

		for ( int32_t i = 0; fallback [ i ]; i++ )
			out.push ( fallback [ i ] );

		if ( index >= 100 )
			out.push ( static_cast < char > ( '0' + index / 100 % 10 ) );

		if ( index >= 10 )
			out.push ( static_cast < char > ( '0' + index / 10 % 10 ) );

		out.push ( static_cast < char > ( '0' + index % 10 ) );

	}

	out.push ( 0 );

}

int32_t assets::abc_corner_slot ( abc_scope scope, const base::list < uint32_t >& indices, int32_t slot, int32_t point, int32_t face ) {

	int32_t which = scope == abc_scope::FACE_VARYING ? slot : scope == abc_scope::UNIFORM ? face : scope == abc_scope::CONSTANT ? 0 : point;

	if ( !indices.empty ( ) )
		which = which >= 0 && which < indices.count ( ) ? static_cast < int32_t > ( indices [ static_cast < size_t > ( which ) ] ) : -1;

	return which;

}

void assets::write_abc ( const abc_scene& scene, base::list < uint8_t >& out ) {

	ogawa_writer writer;
	abc_headers top;
	uint32_t most = 1;

	ogawa_begin ( writer );

	for ( int32_t m = 0; m < scene.meshes.count ( ); m++ ) {

		const abc_mesh& mesh = scene.meshes [ static_cast < size_t > ( m ) ];
		abc_headers geom;
		abc_headers properties;
		abc_headers none;
		abc_headers shapes;
		base::list < char > name;
		base::list < char > shape_name;
		int32_t points = mesh.positions.count ( ) / 3;
		bool moving = mesh.samples > 1 && mesh.frames.count ( ) >= mesh.samples * points * 3;
		uint32_t samples = moving ? static_cast < uint32_t > ( mesh.samples ) : 1u;
		double bounds [ 6 ] = { };

		for ( int32_t v = 0; v < points; v++ )
			for ( int32_t a = 0; a < 3; a++ ) {

				double value = mesh.positions [ static_cast < size_t > ( v * 3 + a ) ];

				if ( v == 0 || value < bounds [ a ] )
					bounds [ a ] = value;

				if ( v == 0 || value > bounds [ 3 + a ] )
					bounds [ 3 + a ] = value;

			}

		most = base::max ( most, base::max ( samples, static_cast < uint32_t > ( base::max ( mesh.matrix_samples, 1 ) ) ) );
		abc_add_scalar ( writer, geom, ".selfBnds", abc_pod::FLOAT64, 6, reinterpret_cast < const uint8_t* > ( bounds ), 48, 1, 0, "interpretation=box" );
		abc_add_array ( writer, geom, "P", abc_pod::FLOAT32, 3, reinterpret_cast < const uint8_t* > ( moving ? mesh.frames.data ( ) : mesh.positions.data ( ) ), static_cast < uint64_t > ( points ) * 12, samples, 1, "geoScope=vtx;interpretation=point" );
		abc_add_array ( writer, geom, ".faceIndices", abc_pod::INT32, 1, reinterpret_cast < const uint8_t* > ( mesh.face_indices.data ( ) ), static_cast < uint64_t > ( mesh.face_indices.count ( ) ) * 4, 1, 0, "" );
		abc_add_array ( writer, geom, ".faceCounts", abc_pod::INT32, 1, reinterpret_cast < const uint8_t* > ( mesh.face_counts.data ( ) ), static_cast < uint64_t > ( mesh.face_counts.count ( ) ) * 4, 1, 0, "" );

		for ( int32_t pass = 0; pass < 2; pass++ ) {

			const base::list < float >& values = pass == 0 ? mesh.uvs : mesh.normals;
			abc_scope scope = pass == 0 ? mesh.uv_scope : mesh.normal_scope;
			int32_t width = pass == 0 ? 2 : 3;
			base::list < uint32_t > plain;
			base::list < float > spread;
			int32_t cursor = 0;

			if ( values.empty ( ) )
				continue;

			for ( int32_t face = 0; face < mesh.face_counts.count ( ); face++ ) {

				int32_t n = mesh.face_counts [ static_cast < size_t > ( face ) ];

				for ( int32_t k = 0; k < n && cursor + k < mesh.face_indices.count ( ); k++ ) {

					int32_t which = abc_corner_slot ( scope, pass == 0 ? mesh.uv_indices : plain, cursor + k, mesh.face_indices [ static_cast < size_t > ( cursor + k ) ], face );

					for ( int32_t a = 0; a < width; a++ )
						spread.push ( which >= 0 && which * width + a < values.count ( ) ? values [ static_cast < size_t > ( which * width + a ) ] : 0.0f );

				}

				cursor += n;

			}

			abc_add_array ( writer, geom, pass == 0 ? "uv" : "N", abc_pod::FLOAT32, width, reinterpret_cast < const uint8_t* > ( spread.data ( ) ), static_cast < uint64_t > ( spread.count ( ) ) * 4, 1, 0, pass == 0 ? "geoScope=fvr;interpretation=vector;isGeomParam=true;podExtent=2;podName=float32_t" : "geoScope=fvr;interpretation=normal;isGeomParam=true;podExtent=3;podName=float32_t" );

		}

		abc_add_compound ( writer, properties, ".geom", geom, "schema=AbcGeom_PolyMesh_v1;schemaBaseType=AbcGeom_GeomBase_v1" );

		uint64_t shape = abc_close_object ( writer, abc_close_compound ( writer, properties ), none );

		abc_narrow ( mesh.name, "mesh", m, name );
		shape_name = name;
		shape_name.pop ( );

		for ( const char* tail = "Shape"; *tail; tail++ )
			shape_name.push ( *tail );

		shape_name.push ( 0 );
		abc_add_child ( shapes, shape_name.data ( ), "schema=AbcGeom_PolyMesh_v1;schemaBaseType=AbcGeom_GeomBase_v1;schemaObjTitle=AbcGeom_PolyMesh_v1:.geom", shape );
		abc_add_child ( top, name.data ( ), "schema=AbcGeom_Xform_v3;schemaObjTitle=AbcGeom_Xform_v3:.xform", abc_write_xform ( writer, mesh.matrices, mesh.matrix_samples, shapes ) );

	}

	for ( int32_t c = 0; c < scene.cameras.count ( ); c++ ) {

		const abc_camera& camera = scene.cameras [ static_cast < size_t > ( c ) ];
		abc_headers geom;
		abc_headers properties;
		abc_headers none;
		abc_headers shapes;
		base::list < char > name;
		base::list < char > shape_name;
		double core [ 16 ] = { camera.focal, camera.aperture_wide, 0.0, camera.aperture_tall, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 5.6, 5.0, 0.0, 0.020833333333333332, camera.near_clip, camera.far_clip };

		most = base::max ( most, static_cast < uint32_t > ( base::max ( camera.matrix_samples, 1 ) ) );
		abc_add_scalar ( writer, geom, ".core", abc_pod::FLOAT64, 16, reinterpret_cast < const uint8_t* > ( core ), 128, 1, 0, "" );
		abc_add_compound ( writer, properties, ".geom", geom, "schema=AbcGeom_Camera_v1" );

		uint64_t shape = abc_close_object ( writer, abc_close_compound ( writer, properties ), none );

		abc_narrow ( camera.name, "camera", c, name );
		shape_name = name;
		shape_name.pop ( );

		for ( const char* tail = "Shape"; *tail; tail++ )
			shape_name.push ( *tail );

		shape_name.push ( 0 );
		abc_add_child ( shapes, shape_name.data ( ), "schema=AbcGeom_Camera_v1;schemaObjTitle=AbcGeom_Camera_v1:.geom", shape );
		abc_add_child ( top, name.data ( ), "schema=AbcGeom_Xform_v3;schemaObjTitle=AbcGeom_Xform_v3:.xform", abc_write_xform ( writer, camera.matrices, camera.matrix_samples, shapes ) );

	}

	base::list < uint64_t > root;
	base::list < uint8_t > times;
	int32_t file_version = 0;
	int32_t library = abc_library_version;
	const char* about = "_ai_AlembicVersion=Alembic 1.7.5;_ai_Application=Kiln";
	uint32_t about_length = 0;
	double one = 1.0;
	double zero = 0.0;

	while ( about [ about_length ] )
		about_length++;

	root.push ( ogawa_add_data ( writer, reinterpret_cast < const uint8_t* > ( &file_version ), 4 ) );
	root.push ( ogawa_add_data ( writer, reinterpret_cast < const uint8_t* > ( &library ), 4 ) );
	root.push ( abc_close_object ( writer, 0, top ) );
	root.push ( ogawa_add_data ( writer, reinterpret_cast < const uint8_t* > ( about ), about_length ) );

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		const double* cycle = pass == 0 ? &one : &scene.step;
		const double* first = pass == 0 ? &zero : &scene.start;

		abc_put32 ( times, most );

		for ( int32_t i = 0; i < 8; i++ )
			times.push ( reinterpret_cast < const uint8_t* > ( cycle ) [ i ] );

		abc_put32 ( times, 1 );

		for ( int32_t i = 0; i < 8; i++ )
			times.push ( reinterpret_cast < const uint8_t* > ( first ) [ i ] );

	}

	root.push ( ogawa_add_data ( writer, times.data ( ), static_cast < uint64_t > ( times.count ( ) ) ) );
	root.push ( ogawa_data_bit );
	ogawa_finish ( writer, ogawa_add_group ( writer, root ) );
	out.swap ( writer.bytes );

}

void assets::abc_from_model ( const model_mesh& mesh, const char* name, abc_scene& out ) {

	abc_mesh made;
	base::list < uint32_t > triangles;
	base::list < wchar_t > wide;

	lod_triangles ( mesh, triangles );

	for ( int32_t i = 0; name && name [ i ]; i++ )
		wide.push ( static_cast < wchar_t > ( name [ i ] ) );

	wide.push ( 0 );
	made.name = base::text ( wide.data ( ) );

	for ( const model_vertex& vertex : mesh.vertices )
		for ( int32_t a = 0; a < 3; a++ )
			made.positions.push ( vertex.position [ a ] );

	for ( int32_t t = 0; t + 2 < triangles.count ( ); t += 3 ) {

		const int32_t order [ 3 ] = { 0, 2, 1 };

		made.face_counts.push ( 3 );

		for ( int32_t k : order ) {

			uint32_t index = triangles [ static_cast < size_t > ( t + k ) ];
			const model_vertex& vertex = mesh.vertices [ index ];

			made.face_indices.push ( static_cast < int32_t > ( index ) );
			made.uvs.push ( vertex.uv [ 0 ] );
			made.uvs.push ( 1.0f - vertex.uv [ 1 ] );

			for ( int32_t a = 0; a < 3; a++ )
				made.normals.push ( vertex.normal [ a ] );

		}

	}

	made.matrices.resize ( 16 );
	abc_identity ( made.matrices.data ( ) );
	out.meshes.push ( static_cast < abc_mesh&& > ( made ) );

}

bool assets::abc_meta_has ( const wchar_t* meta, const wchar_t* word ) {

	if ( !meta || !word )
		return false;

	for ( int32_t i = 0; meta [ i ]; i++ ) {

		int32_t k = 0;

		while ( word [ k ] && meta [ i + k ] == word [ k ] )
			k++;

		if ( !word [ k ] )
			return true;

	}

	return false;

}

assets::abc_scope assets::abc_scope_of ( const wchar_t* meta, abc_scope fallback ) {

	if ( abc_meta_has ( meta, L"geoScope=fvr" ) )
		return abc_scope::FACE_VARYING;

	if ( abc_meta_has ( meta, L"geoScope=vtx" ) || abc_meta_has ( meta, L"geoScope=var" ) )
		return abc_scope::VERTEX;

	if ( abc_meta_has ( meta, L"geoScope=uni" ) )
		return abc_scope::UNIFORM;

	if ( abc_meta_has ( meta, L"geoScope=con" ) )
		return abc_scope::CONSTANT;

	return fallback;

}

base::text assets::abc_wide ( const uint8_t* bytes, uint64_t length ) {

	base::list < wchar_t > wide;

	for ( uint64_t i = 0; i < length; i++ )
		wide.push ( static_cast < wchar_t > ( bytes [ i ] ) );

	wide.push ( 0 );

	return base::text ( wide.data ( ) );

}

bool assets::abc_compound ( const abc_reader& reader, uint64_t group, base::list < abc_property >& out ) {

	base::list < uint64_t > children;
	const uint8_t* bytes = nullptr;
	uint64_t size = 0;

	out.clear ( );

	if ( !ogawa_children ( reader.file, group, children ) )
		return false;

	if ( children.empty ( ) )
		return true;

	if ( !ogawa_data ( reader.file, children.back ( ), bytes, size ) )
		return false;

	uint64_t at = 0;
	bool sound = true;

	auto take = [ & ] ( int32_t width ) {

		uint32_t value = 0;

		if ( at + static_cast < uint64_t > ( width ) > size ) {

			sound = false;
			at = size;

			return value;

		}

		for ( int32_t i = 0; i < width; i++ )
			value |= static_cast < uint32_t > ( bytes [ at + static_cast < uint64_t > ( i ) ] ) << ( i * 8 );

		at += static_cast < uint64_t > ( width );

		return value;

	};

	for ( int32_t index = 0; at < size && index < children.count ( ) - 1; index++ ) {

		abc_property made;
		uint32_t info = take ( 4 );
		uint32_t hint = ( info >> 2 ) & 3u;
		int32_t width = hint == 0 ? 1 : hint == 1 ? 2 : 4;

		made.type = static_cast < int32_t > ( info & 3u );
		made.child = children [ static_cast < size_t > ( index ) ];

		if ( made.type != 0 ) {

			made.pod = static_cast < int32_t > ( ( info >> 4 ) & 0xFu );
			made.extent = static_cast < int32_t > ( ( info >> 12 ) & 0xFFu );
			made.samples = take ( width );

			if ( info & 0x200u ) {

				made.first_changed = take ( width );
				made.last_changed = take ( width );

			} else if ( info & 0x800u ) {

				made.first_changed = 0;
				made.last_changed = 0;

			} else {

				made.first_changed = 1;
				made.last_changed = made.samples > 0 ? made.samples - 1 : 0;

			}

			if ( info & 0x100u )
				made.time_index = take ( width );

		}

		uint32_t name_size = take ( width );

		if ( !sound || at + name_size > size )
			return false;

		made.name = abc_wide ( bytes + at, name_size );
		at += name_size;

		uint32_t meta_index = ( info >> 20 ) & 0xFFu;

		if ( meta_index == 0xFFu ) {

			uint32_t meta_size = take ( width );

			if ( !sound || at + meta_size > size )
				return false;

			made.meta = abc_wide ( bytes + at, meta_size );
			at += meta_size;

		} else if ( static_cast < int32_t > ( meta_index ) < reader.metas.count ( ) )
			made.meta = reader.metas [ meta_index ];

		out.push ( static_cast < abc_property&& > ( made ) );

	}

	return sound;

}

int32_t assets::abc_find ( const base::list < abc_property >& properties, const char* name ) {

	for ( int32_t i = 0; i < properties.count ( ); i++ ) {

		const wchar_t* have = properties [ static_cast < size_t > ( i ) ].name.get ( );
		int32_t k = 0;

		while ( have && name [ k ] && have [ k ] == static_cast < wchar_t > ( name [ k ] ) )
			k++;

		if ( have && !name [ k ] && !have [ k ] )
			return i;

	}

	return -1;

}

bool assets::abc_sample ( const abc_reader& reader, const abc_property& property, uint32_t index, const uint8_t*& bytes, uint64_t& size ) {

	base::list < uint64_t > children;
	uint32_t slot = 0;

	bytes = nullptr;
	size = 0;

	if ( property.type == 0 || property.samples == 0 || !ogawa_children ( reader.file, property.child, children ) )
		return false;

	if ( index >= property.samples )
		index = property.samples - 1;

	if ( index < property.first_changed || ( property.first_changed == 0 && property.last_changed == 0 ) )
		slot = 0;
	else if ( index >= property.last_changed )
		slot = property.last_changed - property.first_changed + 1;
	else
		slot = index - property.first_changed + 1;

	uint64_t child = static_cast < uint64_t > ( slot ) * ( property.type == 1 ? 1u : 2u );

	if ( child >= static_cast < uint64_t > ( children.count ( ) ) || !ogawa_data ( reader.file, children [ static_cast < size_t > ( child ) ], bytes, size ) )
		return false;

	if ( size < abc_key_size ) {

		bytes = nullptr;
		size = 0;

		return true;

	}

	bytes += abc_key_size;
	size -= abc_key_size;

	return true;

}

bool assets::abc_doubles ( const abc_reader& reader, const abc_property& property, uint32_t index, base::list < double >& out ) {

	const uint8_t* bytes = nullptr;
	uint64_t size = 0;

	out.clear ( );

	if ( !abc_sample ( reader, property, index, bytes, size ) )
		return false;

	if ( property.pod == static_cast < int32_t > ( abc_pod::FLOAT64 ) ) {

		for ( uint64_t at = 0; at + 8 <= size; at += 8 ) {

			double value = 0.0;

			for ( int32_t i = 0; i < 8; i++ )
				reinterpret_cast < uint8_t* > ( &value ) [ i ] = bytes [ at + static_cast < uint64_t > ( i ) ];

			out.push ( value );

		}

		return true;

	}

	if ( property.pod == static_cast < int32_t > ( abc_pod::FLOAT32 ) ) {

		for ( uint64_t at = 0; at + 4 <= size; at += 4 ) {

			float value = 0.0f;

			for ( int32_t i = 0; i < 4; i++ )
				reinterpret_cast < uint8_t* > ( &value ) [ i ] = bytes [ at + static_cast < uint64_t > ( i ) ];

			out.push ( value );

		}

		return true;

	}

	return false;

}

bool assets::abc_floats ( const abc_reader& reader, const abc_property& property, uint32_t index, base::list < float >& out ) {

	const uint8_t* bytes = nullptr;
	uint64_t size = 0;

	out.clear ( );

	if ( property.pod == static_cast < int32_t > ( abc_pod::FLOAT32 ) ) {

		if ( !abc_sample ( reader, property, index, bytes, size ) )
			return false;

		out.resize_raw ( static_cast < size_t > ( size / 4 ) );

		for ( uint64_t i = 0; i < size / 4 * 4; i++ )
			reinterpret_cast < uint8_t* > ( out.data ( ) ) [ i ] = bytes [ i ];

		return true;

	}

	base::list < double > wide;

	if ( !abc_doubles ( reader, property, index, wide ) )
		return false;

	for ( double value : wide )
		out.push ( static_cast < float > ( value ) );

	return true;

}

bool assets::abc_whole ( const abc_reader& reader, const abc_property& property, uint32_t index, base::list < int64_t >& out ) {

	const uint8_t* bytes = nullptr;
	uint64_t size = 0;
	const int32_t widths [ 9 ] = { 1, 1, 1, 2, 2, 4, 4, 8, 8 };

	out.clear ( );

	if ( property.pod < 0 || property.pod > 8 || !abc_sample ( reader, property, index, bytes, size ) )
		return false;

	int32_t width = widths [ property.pod ];
	bool is_signed = property.pod == 2 || property.pod == 4 || property.pod == 6 || property.pod == 8;

	for ( uint64_t at = 0; at + static_cast < uint64_t > ( width ) <= size; at += static_cast < uint64_t > ( width ) ) {

		uint64_t value = 0;

		for ( int32_t i = 0; i < width; i++ )
			value |= static_cast < uint64_t > ( bytes [ at + static_cast < uint64_t > ( i ) ] ) << ( i * 8 );

		if ( is_signed && width < 8 && ( value >> ( width * 8 - 1 ) ) & 1u )
			value |= ~0ull << ( width * 8 );

		out.push ( static_cast < int64_t > ( value ) );

	}

	return true;

}

void assets::abc_local_matrix ( const abc_reader& reader, const base::list < abc_property >& properties, uint32_t index, double* matrix, bool& inherits ) {

	base::list < int64_t > ops;
	base::list < int64_t > flags;
	base::list < double > values;
	int32_t inherit_at = abc_find ( properties, ".inherits" );
	int32_t ops_at = abc_find ( properties, ".ops" );
	int32_t values_at = abc_find ( properties, ".vals" );

	abc_identity ( matrix );
	inherits = true;

	if ( inherit_at >= 0 && abc_whole ( reader, properties [ static_cast < size_t > ( inherit_at ) ], index, flags ) && !flags.empty ( ) )
		inherits = flags [ 0 ] != 0;

	if ( ops_at < 0 || values_at < 0 || !abc_whole ( reader, properties [ static_cast < size_t > ( ops_at ) ], 0, ops ) || !abc_doubles ( reader, properties [ static_cast < size_t > ( values_at ) ], index, values ) )
		return;

	int32_t cursor = 0;
	const int32_t needs [ 7 ] = { 3, 3, 4, 16, 1, 1, 1 };

	for ( int64_t op : ops ) {

		int32_t kind = static_cast < int32_t > ( ( op >> 4 ) & 0xF );
		double made [ 16 ];

		if ( kind > 6 || cursor + needs [ kind ] > values.count ( ) )
			break;

		const double* v = values.data ( ) + cursor;

		abc_identity ( made );

		if ( kind == 0 ) {

			made [ 0 ] = v [ 0 ];
			made [ 5 ] = v [ 1 ];
			made [ 10 ] = v [ 2 ];

		} else if ( kind == 1 ) {

			made [ 12 ] = v [ 0 ];
			made [ 13 ] = v [ 1 ];
			made [ 14 ] = v [ 2 ];

		} else if ( kind == 3 ) {

			for ( int32_t i = 0; i < 16; i++ )
				made [ i ] = v [ i ];

		} else {

			double axis [ 3 ] = { kind == 4 ? 1.0 : 0.0, kind == 5 ? 1.0 : 0.0, kind == 6 ? 1.0 : 0.0 };
			double degrees = v [ 0 ];

			if ( kind == 2 ) {

				axis [ 0 ] = v [ 0 ];
				axis [ 1 ] = v [ 1 ];
				axis [ 2 ] = v [ 2 ];
				degrees = v [ 3 ];

			}

			abc_rotation ( axis, degrees, made );

		}

		abc_multiply ( made, matrix, matrix );
		cursor += needs [ kind ];

	}

}

bool assets::abc_object ( abc_reader& reader, uint64_t group, const wchar_t* name, const wchar_t* meta, const base::list < double >& parent, int32_t parent_samples, int32_t depth, abc_scene& out ) {

	base::list < uint64_t > children;
	base::list < abc_property > properties;
	base::list < double > world = parent;
	int32_t world_samples = parent_samples;

	if ( depth > 64 || reader.objects > 200000 || !ogawa_children ( reader.file, group, children ) )
		return false;

	reader.objects++;

	if ( children.empty ( ) )
		return true;

	if ( !ogawa_is_data ( children [ 0 ] ) )
		abc_compound ( reader, children [ 0 ], properties );

	auto timing = [ & ] ( const abc_property& property ) {

		if ( reader.timed || property.samples < 2 || static_cast < int32_t > ( property.time_index ) >= reader.timings.count ( ) )
			return;

		const abc_timing& found = reader.timings [ property.time_index ];

		out.start = found.start;
		out.step = found.step > 0.0 ? found.step : 1.0 / 24.0;
		reader.timed = true;

	};

	if ( abc_meta_has ( meta, L"AbcGeom_Xform" ) ) {

		int32_t at = abc_find ( properties, ".xform" );
		base::list < abc_property > inner;

		if ( at >= 0 && properties [ static_cast < size_t > ( at ) ].type == 0 && abc_compound ( reader, properties [ static_cast < size_t > ( at ) ].child, inner ) ) {

			int32_t values_at = abc_find ( inner, ".vals" );
			int32_t own = values_at >= 0 ? static_cast < int32_t > ( base::min ( inner [ static_cast < size_t > ( values_at ) ].samples, 100000u ) ) : 1;

			own = base::max ( own, 1 );
			world_samples = base::max ( own, parent_samples );
			world.resize ( static_cast < size_t > ( world_samples ) * 16 );

			if ( values_at >= 0 )
				timing ( inner [ static_cast < size_t > ( values_at ) ] );

			for ( int32_t s = 0; s < world_samples; s++ ) {

				double local [ 16 ];
				bool inherits = true;
				const double* above = parent.data ( ) + static_cast < size_t > ( base::min ( s, parent_samples - 1 ) ) * 16;

				abc_local_matrix ( reader, inner, static_cast < uint32_t > ( base::min ( s, own - 1 ) ), local, inherits );

				if ( inherits )
					abc_multiply ( local, above, world.data ( ) + static_cast < size_t > ( s ) * 16 );
				else
					for ( int32_t i = 0; i < 16; i++ )
						world [ static_cast < size_t > ( s * 16 + i ) ] = local [ i ];

			}

		}

	} else if ( abc_meta_has ( meta, L"AbcGeom_PolyMesh" ) || abc_meta_has ( meta, L"AbcGeom_SubD" ) ) {

		int32_t at = abc_find ( properties, ".geom" );
		base::list < abc_property > inner;

		if ( at >= 0 && properties [ static_cast < size_t > ( at ) ].type == 0 && abc_compound ( reader, properties [ static_cast < size_t > ( at ) ].child, inner ) ) {

			int32_t points_at = abc_find ( inner, "P" );
			int32_t indices_at = abc_find ( inner, ".faceIndices" );
			int32_t counts_at = abc_find ( inner, ".faceCounts" );
			abc_mesh made;
			base::list < int64_t > whole;

			if ( points_at >= 0 && indices_at >= 0 && counts_at >= 0 && abc_floats ( reader, inner [ static_cast < size_t > ( points_at ) ], 0, made.positions ) ) {

				const abc_property& points = inner [ static_cast < size_t > ( points_at ) ];

				abc_whole ( reader, inner [ static_cast < size_t > ( indices_at ) ], 0, whole );

				for ( int64_t each : whole )
					made.face_indices.push ( static_cast < int32_t > ( each ) );

				abc_whole ( reader, inner [ static_cast < size_t > ( counts_at ) ], 0, whole );

				for ( int64_t each : whole )
					made.face_counts.push ( static_cast < int32_t > ( each ) );

				for ( int32_t pass = 0; pass < 2; pass++ ) {

					int32_t found = abc_find ( inner, pass == 0 ? "uv" : "N" );
					base::list < float >& values = pass == 0 ? made.uvs : made.normals;
					abc_scope& scope = pass == 0 ? made.uv_scope : made.normal_scope;

					if ( found < 0 )
						continue;

					const abc_property& property = inner [ static_cast < size_t > ( found ) ];

					scope = abc_scope_of ( property.meta.get ( ), abc_scope::FACE_VARYING );

					if ( property.type != 0 ) {

						abc_floats ( reader, property, 0, values );

						continue;

					}

					base::list < abc_property > parts;

					if ( !abc_compound ( reader, property.child, parts ) )
						continue;

					int32_t values_at = abc_find ( parts, ".vals" );
					int32_t slots_at = abc_find ( parts, ".indices" );

					if ( values_at >= 0 )
						abc_floats ( reader, parts [ static_cast < size_t > ( values_at ) ], 0, values );

					if ( slots_at >= 0 && abc_whole ( reader, parts [ static_cast < size_t > ( slots_at ) ], 0, whole ) ) {

						base::list < uint32_t > slots;

						for ( int64_t each : whole )
							slots.push ( static_cast < uint32_t > ( each ) );

						if ( pass == 0 )
							made.uv_indices = slots;
						else {

							base::list < float > direct;

							for ( uint32_t slot : slots )
								for ( int32_t a = 0; a < 3; a++ )
									direct.push ( static_cast < int32_t > ( slot ) * 3 + a < values.count ( ) ? values [ static_cast < size_t > ( slot ) * 3 + static_cast < size_t > ( a ) ] : 0.0f );

							values = direct;

						}

					}

				}

				int64_t floats = static_cast < int64_t > ( points.samples ) * made.positions.count ( );

				if ( points.samples > 1 && floats <= abc_frame_room ) {

					base::list < float > frame;

					made.samples = static_cast < int32_t > ( points.samples );
					timing ( points );

					for ( uint32_t s = 0; s < points.samples; s++ ) {

						if ( !abc_floats ( reader, points, s, frame ) ) {

							made.samples = static_cast < int32_t > ( s );

							break;

						}

						for ( int32_t i = 0; i < made.positions.count ( ); i++ )
							made.frames.push ( i < frame.count ( ) ? frame [ static_cast < size_t > ( i ) ] : made.positions [ static_cast < size_t > ( i ) ] );

					}

					if ( made.samples < 2 ) {

						made.samples = 1;
						made.frames.clear ( );

					}

				}

				made.name = base::text ( name );
				made.matrices = world;
				made.matrix_samples = world_samples;
				out.meshes.push ( static_cast < abc_mesh&& > ( made ) );

			}

		}

	} else if ( abc_meta_has ( meta, L"AbcGeom_Camera" ) ) {

		int32_t at = abc_find ( properties, ".geom" );
		base::list < abc_property > inner;

		if ( at >= 0 && properties [ static_cast < size_t > ( at ) ].type == 0 && abc_compound ( reader, properties [ static_cast < size_t > ( at ) ].child, inner ) ) {

			int32_t core_at = abc_find ( inner, ".core" );
			base::list < double > core;
			abc_camera made;

			if ( core_at >= 0 && abc_doubles ( reader, inner [ static_cast < size_t > ( core_at ) ], 0, core ) && core.count ( ) >= 16 ) {

				made.focal = core [ 0 ];
				made.aperture_wide = core [ 1 ];
				made.aperture_tall = core [ 3 ];
				made.near_clip = core [ 14 ];
				made.far_clip = core [ 15 ];

			}

			made.name = base::text ( name );
			made.matrices = world;
			made.matrix_samples = world_samples;
			out.cameras.push ( static_cast < abc_camera&& > ( made ) );

		}

	}

	const uint8_t* bytes = nullptr;
	uint64_t size = 0;

	if ( children.count ( ) < 3 || !ogawa_data ( reader.file, children.back ( ), bytes, size ) || size < 32 )
		return true;

	size -= 32;

	uint64_t at = 0;

	for ( int32_t child = 1; child < children.count ( ) - 1 && at + 4 <= size; child++ ) {

		uint32_t name_size = 0;

		for ( int32_t i = 0; i < 4; i++ )
			name_size |= static_cast < uint32_t > ( bytes [ at + static_cast < uint64_t > ( i ) ] ) << ( i * 8 );

		at += 4;

		if ( at + name_size + 1 > size )
			break;

		base::text child_name = abc_wide ( bytes + at, name_size );
		base::text child_meta;

		at += name_size;

		uint8_t meta_index = bytes [ at++ ];

		if ( meta_index == 0xFF ) {

			uint32_t meta_size = 0;

			if ( at + 4 > size )
				break;

			for ( int32_t i = 0; i < 4; i++ )
				meta_size |= static_cast < uint32_t > ( bytes [ at + static_cast < uint64_t > ( i ) ] ) << ( i * 8 );

			at += 4;

			if ( at + meta_size > size )
				break;

			child_meta = abc_wide ( bytes + at, meta_size );
			at += meta_size;

		} else if ( meta_index < reader.metas.count ( ) )
			child_meta = reader.metas [ meta_index ];

		const wchar_t* given_meta = child_meta.get ( ) ? child_meta.get ( ) : L"";
		bool shape = abc_meta_has ( given_meta, L"AbcGeom_PolyMesh" ) || abc_meta_has ( given_meta, L"AbcGeom_SubD" ) || abc_meta_has ( given_meta, L"AbcGeom_Camera" );
		bool under_xform = abc_meta_has ( meta, L"AbcGeom_Xform" ) && name && *name;

		if ( !ogawa_is_data ( children [ static_cast < size_t > ( child ) ] ) )
			abc_object ( reader, children [ static_cast < size_t > ( child ) ], shape && under_xform ? name : child_name.get ( ), given_meta, world, world_samples, depth + 1, out );

	}

	return true;

}

bool assets::read_abc ( const uint8_t* data, uint64_t size, abc_scene& out, base::text& problem ) {

	abc_reader reader;
	base::list < uint64_t > root;
	base::list < double > identity;

	out = abc_scene ( );

	if ( size >= 8 && data && data [ 0 ] == 0x89 && data [ 1 ] == 'H' && data [ 2 ] == 'D' && data [ 3 ] == 'F' ) {

		problem = base::text ( L"this Alembic file uses the old HDF5 layout; save it again as Ogawa, the layout every current exporter writes" );

		return false;

	}

	if ( !ogawa_open ( data, size, reader.file ) || !ogawa_children ( reader.file, reader.file.root, root ) || root.count ( ) < 3 || ogawa_is_data ( root [ 2 ] ) ) {

		problem = base::text ( L"not a readable Alembic (Ogawa) file" );

		return false;

	}

	reader.metas.push ( base::text ( L"" ) );

	const uint8_t* bytes = nullptr;
	uint64_t length = 0;

	if ( root.count ( ) > 5 && ogawa_data ( reader.file, root [ 5 ], bytes, length ) ) {

		for ( uint64_t at = 0; at < length; ) {

			uint64_t each = bytes [ at++ ];

			if ( at + each > length )
				break;

			reader.metas.push ( abc_wide ( bytes + at, each ) );
			at += each;

		}

	}

	if ( root.count ( ) > 4 && ogawa_data ( reader.file, root [ 4 ], bytes, length ) ) {

		for ( uint64_t at = 0; at + 16 <= length; ) {

			abc_timing made;
			double cycle = 0.0;
			uint32_t count = 0;

			at += 4;

			for ( int32_t i = 0; i < 8; i++ )
				reinterpret_cast < uint8_t* > ( &cycle ) [ i ] = bytes [ at + static_cast < uint64_t > ( i ) ];

			at += 8;

			for ( int32_t i = 0; i < 4; i++ )
				count |= static_cast < uint32_t > ( bytes [ at + static_cast < uint64_t > ( i ) ] ) << ( i * 8 );

			at += 4;

			if ( at + static_cast < uint64_t > ( count ) * 8 > length )
				break;

			double first = 0.0;
			double second = 0.0;

			for ( int32_t i = 0; i < 8 && count >= 1; i++ )
				reinterpret_cast < uint8_t* > ( &first ) [ i ] = bytes [ at + static_cast < uint64_t > ( i ) ];

			for ( int32_t i = 0; i < 8 && count >= 2; i++ )
				reinterpret_cast < uint8_t* > ( &second ) [ i ] = bytes [ at + 8 + static_cast < uint64_t > ( i ) ];

			made.start = first;
			made.uniform = count == 1;
			made.step = count >= 2 ? second - first : cycle;

			if ( made.step > 1000000.0 || made.step <= 0.0 )
				made.step = 1.0 / 24.0;

			reader.timings.push ( made );
			at += static_cast < uint64_t > ( count ) * 8;

		}

	}

	identity.resize ( 16 );
	abc_identity ( identity.data ( ) );
	abc_object ( reader, root [ 2 ], L"ABC", L"", identity, 1, 0, out );

	if ( out.meshes.empty ( ) && out.cameras.empty ( ) ) {

		problem = base::text ( L"the Alembic file has no polygon mesh or camera" );

		return false;

	}

	return true;

}

void assets::abc_mesh_build ( const abc_mesh& mesh, abc_built& out ) {

	int32_t points = mesh.positions.count ( ) / 3;
	base::list < int32_t > heads;
	base::list < int32_t > links;
	base::list < int32_t > uv_of;
	base::list < int32_t > normal_of;
	base::list < uint32_t > plain;
	base::list < float > smooth;
	bool has_uvs = !mesh.uvs.empty ( );
	bool has_normals = !mesh.normals.empty ( );
	int32_t cursor = 0;

	out = abc_built ( );
	heads.fill ( static_cast < size_t > ( points ), -1 );

	if ( !has_normals ) {

		smooth.fill ( static_cast < size_t > ( points ) * 3, 0.0f );

		for ( int32_t face = 0, at = 0; face < mesh.face_counts.count ( ); face++ ) {

			int32_t n = mesh.face_counts [ static_cast < size_t > ( face ) ];

			if ( n < 0 || at + n > mesh.face_indices.count ( ) )
				break;

			for ( int32_t k = 1; k + 1 < n; k++ ) {

				int32_t a = mesh.face_indices [ static_cast < size_t > ( at ) ];
				int32_t b = mesh.face_indices [ static_cast < size_t > ( at + k + 1 ) ];
				int32_t c = mesh.face_indices [ static_cast < size_t > ( at + k ) ];

				if ( a < 0 || b < 0 || c < 0 || a >= points || b >= points || c >= points )
					continue;

				const float* pa = mesh.positions.data ( ) + static_cast < size_t > ( a ) * 3;
				const float* pb = mesh.positions.data ( ) + static_cast < size_t > ( b ) * 3;
				const float* pc = mesh.positions.data ( ) + static_cast < size_t > ( c ) * 3;
				float u [ 3 ] = { pb [ 0 ] - pa [ 0 ], pb [ 1 ] - pa [ 1 ], pb [ 2 ] - pa [ 2 ] };
				float v [ 3 ] = { pc [ 0 ] - pa [ 0 ], pc [ 1 ] - pa [ 1 ], pc [ 2 ] - pa [ 2 ] };
				float normal [ 3 ] = { u [ 1 ] * v [ 2 ] - u [ 2 ] * v [ 1 ], u [ 2 ] * v [ 0 ] - u [ 0 ] * v [ 2 ], u [ 0 ] * v [ 1 ] - u [ 1 ] * v [ 0 ] };
				const int32_t corners [ 3 ] = { a, b, c };

				for ( int32_t corner : corners )
					for ( int32_t i = 0; i < 3; i++ )
						smooth [ static_cast < size_t > ( corner * 3 + i ) ] += normal [ i ];

			}

			at += n;

		}

	}

	for ( int32_t face = 0; face < mesh.face_counts.count ( ); face++ ) {

		int32_t n = mesh.face_counts [ static_cast < size_t > ( face ) ];

		if ( n < 0 || cursor + n > mesh.face_indices.count ( ) )
			break;

		auto corner = [ & ] ( int32_t k ) {

			int32_t slot = cursor + k;
			int32_t point = mesh.face_indices [ static_cast < size_t > ( slot ) ];

			if ( point < 0 || point >= points )
				point = 0;

			int32_t uv = has_uvs ? abc_corner_slot ( mesh.uv_scope, mesh.uv_indices, slot, point, face ) : -1;
			int32_t normal = has_normals ? abc_corner_slot ( mesh.normal_scope, plain, slot, point, face ) : -1;

			for ( int32_t at = heads [ static_cast < size_t > ( point ) ]; at >= 0; at = links [ static_cast < size_t > ( at ) ] )
				if ( uv_of [ static_cast < size_t > ( at ) ] == uv && normal_of [ static_cast < size_t > ( at ) ] == normal ) {

					out.triangles.push ( static_cast < uint32_t > ( at ) );

					return;

				}

			int32_t made = out.points.count ( );

			out.points.push ( point );
			uv_of.push ( uv );
			normal_of.push ( normal );
			links.push ( heads [ static_cast < size_t > ( point ) ] );
			heads [ static_cast < size_t > ( point ) ] = made;

			for ( int32_t a = 0; a < 3; a++ )
				out.positions.push ( mesh.positions [ static_cast < size_t > ( point * 3 + a ) ] );

			float direction [ 3 ] = { 0.0f, 1.0f, 0.0f };

			for ( int32_t a = 0; a < 3; a++ ) {

				if ( has_normals && normal >= 0 && normal * 3 + a < mesh.normals.count ( ) )
					direction [ a ] = mesh.normals [ static_cast < size_t > ( normal * 3 + a ) ];
				else if ( !has_normals )
					direction [ a ] = smooth [ static_cast < size_t > ( point * 3 + a ) ];

			}

			float length = math::sqrt ( direction [ 0 ] * direction [ 0 ] + direction [ 1 ] * direction [ 1 ] + direction [ 2 ] * direction [ 2 ] );

			for ( int32_t a = 0; a < 3; a++ )
				out.normals.push ( length > 0.000001f ? direction [ a ] / length : ( a == 1 ? 1.0f : 0.0f ) );

			if ( has_uvs ) {

				out.uvs.push ( uv >= 0 && uv * 2 + 1 < mesh.uvs.count ( ) ? mesh.uvs [ static_cast < size_t > ( uv * 2 ) ] : 0.0f );
				out.uvs.push ( uv >= 0 && uv * 2 + 1 < mesh.uvs.count ( ) ? 1.0f - mesh.uvs [ static_cast < size_t > ( uv * 2 + 1 ) ] : 0.0f );

			}

			out.triangles.push ( static_cast < uint32_t > ( made ) );

		};

		for ( int32_t k = 1; k + 1 < n; k++ ) {

			corner ( 0 );
			corner ( k + 1 );
			corner ( k );

		}

		cursor += n;

	}

}

bool assets::abc_to_import ( const abc_scene& scene, import_mesh& out ) {

	base::list < import_corner > corners;
	bool all_uvs = true;

	for ( const abc_mesh& mesh : scene.meshes ) {

		abc_built built;
		double still [ 16 ];
		const double* matrix = mesh.matrices.count ( ) >= 16 ? mesh.matrices.data ( ) : still;

		abc_identity ( still );
		abc_mesh_build ( mesh, built );
		all_uvs = all_uvs && !built.uvs.empty ( );

		for ( uint32_t index : built.triangles ) {

			import_corner made;
			float ahead [ 3 ];
			float origin [ 3 ];
			const float zero [ 3 ] = { 0.0f, 0.0f, 0.0f };

			abc_transform ( matrix, built.positions.data ( ) + static_cast < size_t > ( index ) * 3, made.values );
			abc_transform ( matrix, built.normals.data ( ) + static_cast < size_t > ( index ) * 3, ahead );
			abc_transform ( matrix, zero, origin );

			float direction [ 3 ] = { ahead [ 0 ] - origin [ 0 ], ahead [ 1 ] - origin [ 1 ], ahead [ 2 ] - origin [ 2 ] };
			float length = math::sqrt ( direction [ 0 ] * direction [ 0 ] + direction [ 1 ] * direction [ 1 ] + direction [ 2 ] * direction [ 2 ] );

			for ( int32_t a = 0; a < 3; a++ )
				made.values [ 3 + a ] = length > 0.000001f ? direction [ a ] / length : 0.0f;

			if ( !built.uvs.empty ( ) ) {

				made.values [ 6 ] = built.uvs [ static_cast < size_t > ( index ) * 2 ];
				made.values [ 7 ] = built.uvs [ static_cast < size_t > ( index ) * 2 + 1 ];

			}

			y_up_corner ( made );
			corners.push ( made );

		}

	}

	if ( corners.empty ( ) )
		return false;

	corners_to_mesh ( corners, true, all_uvs, out );

	return !out.triangles.empty ( );

}