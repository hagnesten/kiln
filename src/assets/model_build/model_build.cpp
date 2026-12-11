#include "assets/model_build/model_build.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/normals/normals.h"
#include "assets/vmdl/vmdl.h"
#include "assets/mesh_edit/mesh_edit.h"
#include "assets/skeleton_edit/skeleton_edit.h"
#include "assets/hull_write/hull_write.h"
#include "base/murmur/murmur.h"
#include "base/writer/writer.h"
#include "base/long_writer/long_writer.h"
#include "base/utf8/utf8.h"
#include "base/strings/strings.h"
#include "base/sort/sort.h"
#include "base/utility/utility.h"
#include "base/math/math.h"

void assets::build_box ( const float* half, const wchar_t* material, build_part& out ) {

	out = build_part ( );
	out.material = base::text ( material ? material : build_default_material );

	const float axes [ 6 ] [ 3 ] [ 3 ] = {
		{ { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } },
		{ { -1, 0, 0 }, { 0, -1, 0 }, { 0, 0, 1 } },
		{ { 0, 1, 0 }, { -1, 0, 0 }, { 0, 0, 1 } },
		{ { 0, -1, 0 }, { 1, 0, 0 }, { 0, 0, 1 } },
		{ { 0, 0, 1 }, { 0, 1, 0 }, { -1, 0, 0 } },
		{ { 0, 0, -1 }, { 0, 1, 0 }, { 1, 0, 0 } }
	};
	const float corners [ 4 ] [ 2 ] = { { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f } };

	for ( int32_t f = 0; f < 6; f++ ) {

		const float* normal = axes [ f ] [ 0 ];
		const float* across = axes [ f ] [ 1 ];
		const float* up = axes [ f ] [ 2 ];
		uint32_t first = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

		for ( int32_t c = 0; c < 4; c++ ) {

			for ( int32_t k = 0; k < 3; k++ ) {

				out.positions.push ( ( normal [ k ] + across [ k ] * corners [ c ] [ 0 ] + up [ k ] * corners [ c ] [ 1 ] ) * half [ k ] );
				out.normals.push ( normal [ k ] );

			}

			out.uvs.push ( ( corners [ c ] [ 0 ] + 1.0f ) * 0.5f );
			out.uvs.push ( ( 1.0f - corners [ c ] [ 1 ] ) * 0.5f );

		}

		const uint32_t order [ 6 ] = { 0, 1, 2, 0, 2, 3 };

		for ( uint32_t corner : order )
			out.triangles.push ( first + corner );

	}

}

const wchar_t* const assets::build_shape_names [ build_shape_count ] = { L"box", L"sphere", L"cylinder", L"plane", L"cone", L"torus" };

void assets::build_sphere ( float radius, int32_t rings, int32_t segments, const wchar_t* material, build_part& out ) {

	out = build_part ( );
	out.material = base::text ( material ? material : build_default_material );
	rings = base::max ( rings, 3 );
	segments = base::max ( segments, 3 );

	for ( int32_t r = 0; r <= rings; r++ ) {

		float v = static_cast < float > ( r ) / static_cast < float > ( rings );
		float theta = v * 3.14159265f;

		for ( int32_t s = 0; s <= segments; s++ ) {

			float u = static_cast < float > ( s ) / static_cast < float > ( segments );
			float phi = u * 6.28318531f;
			float normal [ 3 ] = { math::sin ( theta ) * math::cos ( phi ), math::sin ( theta ) * math::sin ( phi ), math::cos ( theta ) };

			for ( int32_t k = 0; k < 3; k++ ) {

				out.positions.push ( normal [ k ] * radius );
				out.normals.push ( normal [ k ] );

			}

			out.uvs.push ( u );
			out.uvs.push ( v );

		}

	}

	for ( int32_t r = 0; r < rings; r++ )
		for ( int32_t s = 0; s < segments; s++ ) {

			uint32_t a = static_cast < uint32_t > ( r * ( segments + 1 ) + s );
			uint32_t b = a + static_cast < uint32_t > ( segments + 1 );

			if ( r > 0 ) {

				out.triangles.push ( a );
				out.triangles.push ( b );
				out.triangles.push ( a + 1 );

			}

			if ( r < rings - 1 ) {

				out.triangles.push ( a + 1 );
				out.triangles.push ( b );
				out.triangles.push ( b + 1 );

			}

		}

}

void assets::build_cylinder ( float radius, float height, int32_t segments, const wchar_t* material, build_part& out ) {

	out = build_part ( );
	out.material = base::text ( material ? material : build_default_material );
	segments = base::max ( segments, 3 );

	for ( int32_t s = 0; s <= segments; s++ ) {

		float u = static_cast < float > ( s ) / static_cast < float > ( segments );
		float phi = u * 6.28318531f;
		float c = math::cos ( phi );
		float d = math::sin ( phi );

		for ( int32_t level = 0; level < 2; level++ ) {

			out.positions.push ( c * radius );
			out.positions.push ( d * radius );
			out.positions.push ( level ? height * 0.5f : -height * 0.5f );
			out.normals.push ( c );
			out.normals.push ( d );
			out.normals.push ( 0.0f );
			out.uvs.push ( u );
			out.uvs.push ( level ? 0.0f : 1.0f );

		}

	}

	for ( int32_t s = 0; s < segments; s++ ) {

		uint32_t a = static_cast < uint32_t > ( s * 2 );
		const uint32_t order [ 6 ] = { a, a + 2, a + 3, a, a + 3, a + 1 };

		for ( uint32_t corner : order )
			out.triangles.push ( corner );

	}

	for ( int32_t cap = 0; cap < 2; cap++ ) {

		float z = cap ? height * 0.5f : -height * 0.5f;
		float nz = cap ? 1.0f : -1.0f;
		uint32_t center = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

		out.positions.push ( 0.0f );
		out.positions.push ( 0.0f );
		out.positions.push ( z );
		out.normals.push ( 0.0f );
		out.normals.push ( 0.0f );
		out.normals.push ( nz );
		out.uvs.push ( 0.5f );
		out.uvs.push ( 0.5f );

		for ( int32_t s = 0; s <= segments; s++ ) {

			float phi = static_cast < float > ( s ) / static_cast < float > ( segments ) * 6.28318531f;

			out.positions.push ( math::cos ( phi ) * radius );
			out.positions.push ( math::sin ( phi ) * radius );
			out.positions.push ( z );
			out.normals.push ( 0.0f );
			out.normals.push ( 0.0f );
			out.normals.push ( nz );
			out.uvs.push ( 0.5f + math::cos ( phi ) * 0.5f );
			out.uvs.push ( 0.5f + math::sin ( phi ) * 0.5f );

		}

		for ( int32_t s = 0; s < segments; s++ ) {

			uint32_t a = center + 1 + static_cast < uint32_t > ( s );

			out.triangles.push ( center );
			out.triangles.push ( cap ? a : a + 1 );
			out.triangles.push ( cap ? a + 1 : a );

		}

	}

}

void assets::build_plane ( float half, int32_t cuts, const wchar_t* material, build_part& out ) {

	out = build_part ( );
	out.material = base::text ( material ? material : build_default_material );
	cuts = base::max ( cuts, 1 );

	for ( int32_t y = 0; y <= cuts; y++ )
		for ( int32_t x = 0; x <= cuts; x++ ) {

			float u = static_cast < float > ( x ) / static_cast < float > ( cuts );
			float v = static_cast < float > ( y ) / static_cast < float > ( cuts );

			out.positions.push ( ( u * 2.0f - 1.0f ) * half );
			out.positions.push ( ( v * 2.0f - 1.0f ) * half );
			out.positions.push ( 0.0f );
			out.normals.push ( 0.0f );
			out.normals.push ( 0.0f );
			out.normals.push ( 1.0f );
			out.uvs.push ( u );
			out.uvs.push ( 1.0f - v );

		}

	for ( int32_t y = 0; y < cuts; y++ )
		for ( int32_t x = 0; x < cuts; x++ ) {

			uint32_t a = static_cast < uint32_t > ( y * ( cuts + 1 ) + x );
			uint32_t b = a + static_cast < uint32_t > ( cuts + 1 );
			const uint32_t order [ 6 ] = { a, a + 1, b + 1, a, b + 1, b };

			for ( uint32_t corner : order )
				out.triangles.push ( corner );

		}

}

void assets::build_cone ( float radius, float height, int32_t segments, const wchar_t* material, build_part& out ) {

	out = build_part ( );
	out.material = base::text ( material ? material : build_default_material );
	segments = base::max ( segments, 3 );

	float slope = math::sqrt ( height * height + radius * radius );

	for ( int32_t s = 0; s <= segments; s++ ) {

		float u = static_cast < float > ( s ) / static_cast < float > ( segments );
		float phi = u * 6.28318531f;
		float c = math::cos ( phi );
		float d = math::sin ( phi );
		float nx = c * height / slope;
		float ny = d * height / slope;
		float nz = radius / slope;

		for ( int32_t level = 0; level < 2; level++ ) {

			out.positions.push ( level ? 0.0f : c * radius );
			out.positions.push ( level ? 0.0f : d * radius );
			out.positions.push ( level ? height * 0.5f : -height * 0.5f );
			out.normals.push ( nx );
			out.normals.push ( ny );
			out.normals.push ( nz );
			out.uvs.push ( u );
			out.uvs.push ( level ? 0.0f : 1.0f );

		}

	}

	for ( int32_t s = 0; s < segments; s++ ) {

		uint32_t a = static_cast < uint32_t > ( s * 2 );

		out.triangles.push ( a );
		out.triangles.push ( a + 2 );
		out.triangles.push ( a + 1 );

	}

	uint32_t center = static_cast < uint32_t > ( out.positions.count ( ) / 3 );

	out.positions.push ( 0.0f );
	out.positions.push ( 0.0f );
	out.positions.push ( -height * 0.5f );
	out.normals.push ( 0.0f );
	out.normals.push ( 0.0f );
	out.normals.push ( -1.0f );
	out.uvs.push ( 0.5f );
	out.uvs.push ( 0.5f );

	for ( int32_t s = 0; s <= segments; s++ ) {

		float phi = static_cast < float > ( s ) / static_cast < float > ( segments ) * 6.28318531f;

		out.positions.push ( math::cos ( phi ) * radius );
		out.positions.push ( math::sin ( phi ) * radius );
		out.positions.push ( -height * 0.5f );
		out.normals.push ( 0.0f );
		out.normals.push ( 0.0f );
		out.normals.push ( -1.0f );
		out.uvs.push ( 0.5f + math::cos ( phi ) * 0.5f );
		out.uvs.push ( 0.5f + math::sin ( phi ) * 0.5f );

	}

	for ( int32_t s = 0; s < segments; s++ ) {

		uint32_t a = center + 1 + static_cast < uint32_t > ( s );

		out.triangles.push ( center );
		out.triangles.push ( a + 1 );
		out.triangles.push ( a );

	}

}

void assets::build_torus ( float major, float minor, int32_t rings, int32_t segments, const wchar_t* material, build_part& out ) {

	out = build_part ( );
	out.material = base::text ( material ? material : build_default_material );
	rings = base::max ( rings, 3 );
	segments = base::max ( segments, 3 );

	for ( int32_t i = 0; i <= rings; i++ ) {

		float u = static_cast < float > ( i ) / static_cast < float > ( rings );
		float cu = math::cos ( u * 6.28318531f );
		float su = math::sin ( u * 6.28318531f );

		for ( int32_t j = 0; j <= segments; j++ ) {

			float v = static_cast < float > ( j ) / static_cast < float > ( segments );
			float cv = math::cos ( v * 6.28318531f );
			float sv = math::sin ( v * 6.28318531f );
			float normal [ 3 ] = { cv * cu, cv * su, sv };

			out.positions.push ( cu * major + normal [ 0 ] * minor );
			out.positions.push ( su * major + normal [ 1 ] * minor );
			out.positions.push ( normal [ 2 ] * minor );

			for ( float value : normal )
				out.normals.push ( value );

			out.uvs.push ( u );
			out.uvs.push ( v );

		}

	}

	uint32_t stride = static_cast < uint32_t > ( segments + 1 );

	for ( int32_t i = 0; i < rings; i++ )
		for ( int32_t j = 0; j < segments; j++ ) {

			uint32_t a = static_cast < uint32_t > ( i ) * stride + static_cast < uint32_t > ( j );
			uint32_t b = a + stride;
			const uint32_t order [ 6 ] = { a, b, b + 1, a, b + 1, a + 1 };

			for ( uint32_t corner : order )
				out.triangles.push ( corner );

		}

}

bool assets::build_shape ( const wchar_t* name, float size, const wchar_t* material, build_part& out ) {

	float half = size > 0.0f ? size * 0.5f : 16.0f;

	if ( !name || !name [ 0 ] || base::same_text ( name, L"box" ) ) {

		const float extents [ 3 ] = { half, half, half };

		build_box ( extents, material, out );

	} else if ( base::same_text ( name, L"sphere" ) )
		build_sphere ( half, 16, 32, material, out );
	else if ( base::same_text ( name, L"cylinder" ) )
		build_cylinder ( half, half * 2.0f, 32, material, out );
	else if ( base::same_text ( name, L"plane" ) )
		build_plane ( half, 8, material, out );
	else if ( base::same_text ( name, L"cone" ) )
		build_cone ( half, half * 2.0f, 32, material, out );
	else if ( base::same_text ( name, L"torus" ) )
		build_torus ( half * 0.7f, half * 0.3f, 48, 24, material, out );
	else
		return false;

	return true;

}

void assets::build_normals ( build_part& part ) {

	int32_t count = part.positions.count ( ) / 3;

	part.normals.fill ( static_cast < size_t > ( count ) * 3, 0.0f );

	for ( int32_t t = 0; t + 2 < part.triangles.count ( ); t += 3 ) {

		const float* a = part.positions.data ( ) + static_cast < size_t > ( part.triangles [ static_cast < size_t > ( t ) ] ) * 3;
		const float* b = part.positions.data ( ) + static_cast < size_t > ( part.triangles [ static_cast < size_t > ( t + 1 ) ] ) * 3;
		const float* c = part.positions.data ( ) + static_cast < size_t > ( part.triangles [ static_cast < size_t > ( t + 2 ) ] ) * 3;
		float e [ 3 ] = { b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] };
		float f [ 3 ] = { c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] };
		float n [ 3 ] = { e [ 1 ] * f [ 2 ] - e [ 2 ] * f [ 1 ], e [ 2 ] * f [ 0 ] - e [ 0 ] * f [ 2 ], e [ 0 ] * f [ 1 ] - e [ 1 ] * f [ 0 ] };

		for ( int32_t corner = 0; corner < 3; corner++ )
			for ( int32_t k = 0; k < 3; k++ )
				part.normals [ static_cast < size_t > ( part.triangles [ static_cast < size_t > ( t + corner ) ] ) * 3 + static_cast < size_t > ( k ) ] += n [ k ];

	}

	for ( int32_t v = 0; v < count; v++ ) {

		float* n = part.normals.data ( ) + static_cast < size_t > ( v ) * 3;
		float length = math::sqrt ( n [ 0 ] * n [ 0 ] + n [ 1 ] * n [ 1 ] + n [ 2 ] * n [ 2 ] );

		if ( length > 1e-20f )
			for ( int32_t k = 0; k < 3; k++ )
				n [ k ] /= length;
		else
			n [ 2 ] = 1.0f;

	}

}

void assets::quantize_weights ( const float* weights, uint8_t* out ) {

	float total = 0.0f;

	for ( int32_t k = 0; k < 4; k++ )
		total += base::max ( weights [ k ], 0.0f );

	if ( !( total > 0.0f ) ) {

		out [ 0 ] = 255;
		out [ 1 ] = 0;
		out [ 2 ] = 0;
		out [ 3 ] = 0;

		return;

	}

	int32_t given = 0;
	float remainder [ 4 ];

	for ( int32_t k = 0; k < 4; k++ ) {

		float exact = base::max ( weights [ k ], 0.0f ) / total * 255.0f;
		int32_t whole = static_cast < int32_t > ( exact );

		out [ k ] = static_cast < uint8_t > ( whole );
		remainder [ k ] = exact - static_cast < float > ( whole );
		given += whole;

	}

	while ( given < 255 ) {

		int32_t best = 0;

		for ( int32_t k = 1; k < 4; k++ )
			if ( remainder [ k ] > remainder [ best ] )
				best = k;

		out [ best ]++;
		remainder [ best ] = -1.0f;
		given++;

	}

}

void assets::bind_to_root ( build_model& model ) {

	model.bones.clear ( );

	build_bone& root = model.bones.emplace ( );

	root.name = base::text ( build_root_bone );

	for ( build_part& part : model.parts ) {

		int32_t count = part.positions.count ( ) / 3;

		part.joints.fill ( static_cast < size_t > ( count ) * 4, 0 );
		part.weights.fill ( static_cast < size_t > ( count ) * 4, 0.0f );

		for ( int32_t v = 0; v < count; v++ )
			part.weights [ static_cast < size_t > ( v ) * 4 ] = 1.0f;

	}

}

bool assets::build_physics_hull ( editable_doc& doc, int32_t block, const build_model& model, base::text& problem ) {

	kv3_tree& tree = doc.blocks [ static_cast < size_t > ( block ) ].tree;
	int32_t parts = tree_child ( tree, tree.root, L"m_parts" );
	int32_t part = parts >= 0 && !tree.items [ static_cast < size_t > ( parts ) ].children.empty ( ) ? tree.items [ static_cast < size_t > ( parts ) ].children [ 0 ] : -1;
	int32_t shape = tree_child ( tree, part, L"m_rnShape" );
	int32_t hulls = tree_child ( tree, shape, L"m_hulls" );
	int32_t entry = hulls >= 0 && !tree.items [ static_cast < size_t > ( hulls ) ].children.empty ( ) ? tree.items [ static_cast < size_t > ( hulls ) ].children [ 0 ] : -1;
	int32_t hull = tree_child ( tree, entry, L"m_Hull" );
	base::list < float > points;

	for ( const build_part& item : model.parts )
		for ( float value : item.positions )
			points.push ( value );

	base::list < float > support;

	if ( points.count ( ) / 3 > build_hull_points )
		support_points ( points.data ( ), points.count ( ) / 3, 40, support );
	else
		support = points;

	if ( hull < 0 || support.count ( ) < 12 || !store_hull ( tree, hull, support.data ( ), support.count ( ) / 3 ) ) {

		problem = base::text ( L"the collision hull could not be built; the model may be flat" );

		return false;

	}

	hull_mesh solid;

	if ( !read_hull_mesh ( tree, hull, solid ) || !hull_mesh_valid ( solid ) || !( hull_mesh_volume ( solid ) > 1e-6 ) ) {

		problem = base::text ( L"the collision hull is not a closed solid; the model may be flat" );

		return false;

	}

	double volume = tree_number ( tree, hull, L"m_flVolume", 0.0 );
	int32_t bounds = tree_child ( tree, hull, L"m_Bounds" );
	int32_t low_item = tree_child ( tree, bounds, L"m_vMinBounds" );
	int32_t high_item = tree_child ( tree, bounds, L"m_vMaxBounds" );
	int32_t centroid_item = tree_child ( tree, hull, L"m_vCentroid" );
	double size [ 3 ] = { };
	double centroid [ 3 ] = { };

	for ( int32_t k = 0; k < 3; k++ ) {

		auto value_at = [ & ] ( int32_t vector ) {

			return vector >= 0 && k < tree.items [ static_cast < size_t > ( vector ) ].children.count ( ) ? tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( vector ) ].children [ static_cast < size_t > ( k ) ] ) ].real : 0.0;

		};

		size [ k ] = value_at ( high_item ) - value_at ( low_item );
		centroid [ k ] = value_at ( centroid_item );

	}

	int32_t mass = tree_child ( tree, part, L"m_flMass" );
	int32_t inertia = tree_child ( tree, hull, L"m_MassProperties" );

	if ( mass >= 0 )
		tree_set_number ( tree, mass, base::max ( volume * build_density, 0.01 ) );

	if ( inertia >= 0 && tree.items [ static_cast < size_t > ( inertia ) ].children.count ( ) == 12 ) {

		const double diagonal [ 3 ] = { volume * ( size [ 1 ] * size [ 1 ] + size [ 2 ] * size [ 2 ] ) / 12.0, volume * ( size [ 0 ] * size [ 0 ] + size [ 2 ] * size [ 2 ] ) / 12.0, volume * ( size [ 0 ] * size [ 0 ] + size [ 1 ] * size [ 1 ] ) / 12.0 };

		for ( int32_t row = 0; row < 3; row++ )
			for ( int32_t column = 0; column < 4; column++ ) {

				double value = column == 3 ? centroid [ row ] : ( column == row ? diagonal [ row ] : 0.0 );

				tree_set_number ( tree, tree.items [ static_cast < size_t > ( inertia ) ].children [ static_cast < size_t > ( row * 4 + column ) ], value );

			}

	}

	return true;

}

void assets::build_resource_refs ( const base::list < base::text >& paths, base::list < uint8_t >& out ) {

	base::list < int32_t > order;

	for ( int32_t i = 0; i < paths.count ( ); i++ )
		order.push ( i );

	base::sort ( order.data ( ), order.count ( ), [ & ] ( int32_t a, int32_t b ) {

		return base::compare_folded ( paths [ static_cast < size_t > ( a ) ].get ( ), paths [ static_cast < size_t > ( b ) ].get ( ) ) < 0;

	} );

	out.clear ( );

	auto put32 = [ & ] ( uint32_t value ) {

		for ( int32_t b = 0; b < 4; b++ )
			out.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

	};

	put32 ( 8 );
	put32 ( static_cast < uint32_t > ( paths.count ( ) ) );

	uint32_t strings = 8 + 16 * static_cast < uint32_t > ( paths.count ( ) );
	uint32_t cursor = strings;

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		const wchar_t* path = paths [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ].get ( );
		uint64_t id = base::resource_id ( path );
		uint32_t field = 8 + 16 * static_cast < uint32_t > ( i ) + 8;

		put32 ( static_cast < uint32_t > ( id ) );
		put32 ( static_cast < uint32_t > ( id >> 32 ) );
		put32 ( cursor - field );
		put32 ( 0 );
		cursor += static_cast < uint32_t > ( base::text_length ( path ) ) + 1;

	}

	for ( int32_t i = 0; i < order.count ( ); i++ ) {

		const wchar_t* path = paths [ static_cast < size_t > ( order [ static_cast < size_t > ( i ) ] ) ].get ( );

		for ( int32_t c = 0; path [ c ]; c++ )
			out.push ( static_cast < uint8_t > ( path [ c ] ) );

		out.push ( 0 );

	}

}

bool assets::build_vertex_block ( const build_model& model, base::list < uint8_t >& out, base::text& problem ) {

	base::list < uint8_t > vertices;
	base::list < uint32_t > indices;
	int32_t vertex_total = 0;
	bool skinned = !model.bones.empty ( );
	int32_t stride = skinned ? build_skinned_stride : build_vertex_stride;
	int32_t attribute_count = skinned ? build_skinned_attribute_count : build_attribute_count;

	for ( const build_part& part : model.parts ) {

		int32_t count = part.positions.count ( ) / 3;

		if ( !count || part.triangles.empty ( ) || part.triangles.count ( ) % 3 || part.normals.count ( ) != count * 3 || part.uvs.count ( ) != count * 2 || ( skinned && ( part.joints.count ( ) != count * 4 || part.weights.count ( ) != count * 4 ) ) ) {

			problem = base::text ( L"a part has no triangles or mismatched normals and UVs" );

			return false;

		}

		for ( int32_t v = 0; v < count; v++ ) {

			uint8_t vertex [ build_skinned_stride ] = { };
			const float* normal = part.normals.data ( ) + static_cast < size_t > ( v ) * 3;
			float first [ 3 ];
			float second [ 3 ];

			tangent_basis ( normal, first, second );
			write_field ( vertex, 0, format_float3, 3, part.positions.data ( ) + static_cast < size_t > ( v ) * 3 );
			write_field ( vertex, 12, format_float2, 2, part.uvs.data ( ) + static_cast < size_t > ( v ) * 2 );

			uint32_t packed = encode_packed_frame ( normal, first, 1.0f );

			for ( int32_t b = 0; b < 4; b++ )
				vertex [ 20 + b ] = static_cast < uint8_t > ( packed >> ( b * 8 ) );

			if ( skinned ) {

				for ( int32_t k = 0; k < 4; k++ )
					vertex [ 24 + k ] = part.joints [ static_cast < size_t > ( v ) * 4 + static_cast < size_t > ( k ) ];

				quantize_weights ( part.weights.data ( ) + static_cast < size_t > ( v ) * 4, vertex + 28 );

			}

			for ( int32_t b = 0; b < stride; b++ )
				vertices.push ( vertex [ b ] );

		}

		for ( uint32_t corner : part.triangles ) {

			if ( static_cast < int32_t > ( corner ) >= count ) {

				problem = base::text ( L"a triangle uses a vertex outside its part" );

				return false;

			}

			indices.push ( corner );

		}

		vertex_total += count;

	}

	int32_t index_stride = vertex_total > static_cast < int32_t > ( build_index_wide ) ? 4 : 2;

	out.clear ( );

	auto put32 = [ & ] ( uint32_t value ) {

		for ( int32_t b = 0; b < 4; b++ )
			out.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

	};

	auto align = [ & ] ( ) {

		while ( out.count ( ) % 16 )
			out.push ( 0 );

	};

	const char* semantics [ build_skinned_attribute_count ] = { "POSITION", "TEXCOORD", "NORMAL", "BLENDINDICES", "BLENDWEIGHT" };
	const int32_t formats [ build_skinned_attribute_count ] = { format_float3, format_float2, 42, format_rgba8_uint, format_rgba8_unorm };
	const int32_t offsets [ build_skinned_attribute_count ] = { 0, 12, 20, 24, 28 };
	uint32_t attributes = 64;
	uint32_t vertex_payload = attributes + vbib_attribute_bytes * static_cast < uint32_t > ( attribute_count );

	vertex_payload = ( vertex_payload + 15 ) & ~15u;

	uint32_t index_payload = vertex_payload + static_cast < uint32_t > ( vertices.count ( ) );

	index_payload = ( index_payload + 15 ) & ~15u;

	put32 ( 16 );
	put32 ( 1 );
	put32 ( 32 );
	put32 ( 1 );
	put32 ( static_cast < uint32_t > ( vertex_total ) );
	put32 ( static_cast < uint32_t > ( stride ) );
	put32 ( attributes - 24 );
	put32 ( static_cast < uint32_t > ( attribute_count ) );
	put32 ( vertex_payload - 32 );
	put32 ( static_cast < uint32_t > ( vertices.count ( ) ) );
	put32 ( static_cast < uint32_t > ( indices.count ( ) ) );
	put32 ( static_cast < uint32_t > ( index_stride ) );
	put32 ( 0 );
	put32 ( 0 );
	put32 ( index_payload - 56 );
	put32 ( static_cast < uint32_t > ( indices.count ( ) * index_stride ) );

	for ( int32_t a = 0; a < attribute_count; a++ ) {

		for ( uint32_t c = 0; c < vbib_semantic_bytes; c++ )
			out.push ( c < static_cast < uint32_t > ( base::text_length ( semantics [ a ] ) ) ? static_cast < uint8_t > ( semantics [ a ] [ c ] ) : 0 );

		put32 ( 0 );
		put32 ( static_cast < uint32_t > ( formats [ a ] ) );
		put32 ( static_cast < uint32_t > ( offsets [ a ] ) );
		put32 ( 0 );
		put32 ( 0 );
		put32 ( 0 );

	}

	align ( );

	for ( uint8_t value : vertices )
		out.push ( value );

	align ( );

	for ( uint32_t value : indices )
		for ( int32_t b = 0; b < index_stride; b++ )
			out.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

	return true;

}

bool assets::build_model_doc ( const build_model& model, editable_doc& out, base::text& problem ) {

	out = editable_doc ( );

	if ( model.parts.empty ( ) ) {

		problem = base::text ( L"the model has no parts" );

		return false;

	}

	if ( model.bones.count ( ) > build_bone_limit ) {

		problem = base::text ( L"a mesh can use at most 255 bones" );

		return false;

	}

	for ( int32_t b = 0; b < model.bones.count ( ); b++ )
		if ( model.bones [ static_cast < size_t > ( b ) ].parent >= b ) {

			problem = base::text ( L"every bone's parent must come before it" );

			return false;

		}

	const wchar_t* path = model.path.get ( ) && model.path.get ( ) [ 0 ] ? model.path.get ( ) : L"models/kiln/untitled.vmdl";
	const wchar_t* stem = path;

	for ( const wchar_t* at = path; *at; at++ )
		if ( *at == L'/' || *at == L'\\' )
			stem = at + 1;

	base::list < base::text > materials;

	for ( const build_part& part : model.parts ) {

		const wchar_t* name = part.material.get ( ) && part.material.get ( ) [ 0 ] ? part.material.get ( ) : build_default_material;
		bool known = false;

		for ( const base::text& item : materials )
			known = known || base::same_text ( item.get ( ), name );

		if ( !known )
			materials.push ( base::text ( name ) );

	}

	float low [ 3 ] = { 1e30f, 1e30f, 1e30f };
	float high [ 3 ] = { -1e30f, -1e30f, -1e30f };
	int64_t vertex_total = 0;
	int64_t triangle_total = 0;

	for ( const build_part& part : model.parts ) {

		for ( int32_t i = 0; i + 2 < part.positions.count ( ); i += 3 )
			for ( int32_t k = 0; k < 3; k++ ) {

				low [ k ] = base::min ( low [ k ], part.positions [ static_cast < size_t > ( i + k ) ] );
				high [ k ] = base::max ( high [ k ], part.positions [ static_cast < size_t > ( i + k ) ] );

			}

		vertex_total += part.positions.count ( ) / 3;
		triangle_total += part.triangles.count ( ) / 3;

	}

	auto real = [ ] ( base::long_writer& text, float value ) {

		if ( value < 0.0f )
			text.add ( L"-" );

		text.fixed ( value < 0.0f ? -value : value, 6 );

	};

	auto vector = [ & ] ( base::long_writer& text, const float* v ) {

		text.add ( L"[ " );
		real ( text, v [ 0 ] );
		text.add ( L", " );
		real ( text, v [ 1 ] );
		text.add ( L", " );
		real ( text, v [ 2 ] );
		text.add ( L" ]" );

	};

	auto parse = [ & ] ( const base::long_writer& text, kv3_tree& tree ) {

		int32_t length = base::utf8_from_wide ( text.text ( ), text.size ( ), nullptr, 0 );
		base::list < char > bytes;

		bytes.resize ( static_cast < size_t > ( base::max ( length, 1 ) ) );
		base::utf8_from_wide ( text.text ( ), text.size ( ), bytes.data ( ), length );

		return kv3_read_text ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), static_cast < uint64_t > ( length ), tree, problem );

	};

	auto add_block = [ & ] ( const char* name ) -> editable_block& {

		editable_block& block = out.blocks.emplace ( );

		for ( int32_t i = 0; i < 4; i++ )
			block.fourcc |= static_cast < uint32_t > ( static_cast < uint8_t > ( name [ i ] ) ) << ( i * 8 );

		block.changed = true;

		return block;

	};

	base::long_writer mesh;

	mesh.add ( kv3_text_header ).add ( L"\n{\n_class = \"CRenderMesh\"\nm_sceneObjects =\n[\n{\nm_vMinBounds = " );
	vector ( mesh, low );
	mesh.add ( L"\nm_vMaxBounds = " );
	vector ( mesh, high );
	mesh.add ( L"\nm_drawCalls =\n[\n" );

	int64_t base_vertex = 0;
	int64_t start_index = 0;

	for ( const build_part& part : model.parts ) {

		const wchar_t* material = part.material.get ( ) && part.material.get ( ) [ 0 ] ? part.material.get ( ) : build_default_material;

		mesh.add ( L"{\nm_nPrimitiveType = \"RENDER_PRIM_TRIANGLES\"\nm_nBaseVertex = " ).number ( base_vertex ).add ( L"\nm_nVertexCount = " ).number ( part.positions.count ( ) / 3 ).add ( L"\nm_nStartIndex = " ).number ( start_index ).add ( L"\nm_nIndexCount = " ).number ( part.triangles.count ( ) );
		mesh.add ( L"\nm_flUvDensity = 1.0\nm_vTintColor = [ 1.0, 1.0, 1.0 ]\nm_flAlpha = 1.0\nm_nFirstMeshlet = 0\nm_nNumMeshlets = 0\nm_indexBuffer = { m_hBuffer = 0 m_nBindOffsetBytes = 0 }\nm_material = resource:\"" ).add ( material );
		mesh.add ( L"\"\nm_vertexBuffers = [ { m_hBuffer = 0 m_nBindOffsetBytes = 0 }, ]\nm_bUseCompressedNormalTangent = true\n},\n" );
		base_vertex += part.positions.count ( ) / 3;
		start_index += part.triangles.count ( );

	}

	mesh.add ( L"]\nm_drawBounds = [ ]\nm_meshlets = [ ]\nm_vTintColor = [ 0.0, 0.0, 0.0, 0.0 ]\n},\n]\nm_constraints = [ ]\nm_skeleton =\n{\nm_bones =\n[\n" );

	for ( const build_bone& bone : model.bones ) {

		const wchar_t* parent_name = bone.parent >= 0 && bone.parent < model.bones.count ( ) ? model.bones [ static_cast < size_t > ( bone.parent ) ].name.get ( ) : L"";

		mesh.add ( L"{\nm_boneName = \"" ).add ( bone.name.get ( ) ).add ( L"\"\nm_parentName = \"" ).add ( parent_name ).add ( L"\"\nm_invBindPose = [ 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0 ]\nm_bbox = { m_vecCenter = [ 0.0, 0.0, 0.0 ] m_vecSize = [ 0.0, 0.0, 0.0 ] }\nm_flSphereRadius = 0.0\n},\n" );

	}

	mesh.add ( L"]\nm_boneParents = [ ]\nm_nBoneWeightCount = 4\n}\n" );
	mesh.add ( L"m_meshDeformParams = { m_flTensionCompressScale = 0.0 m_flTensionStretchScale = 0.0 m_bRecomputeSmoothNormalsAfterAnimation = false m_bComputeDynamicMeshTensionAfterAnimation = false }\n" );
	mesh.add ( L"m_pGroomData = null\nm_attachments = [ ]\nm_hitboxsets = [ ]\nm_morphSet = resource:\"\"\n}\n" );

	editable_block& mesh_block = add_block ( "MDAT" );

	mesh_block.structured = true;

	if ( !parse ( mesh, mesh_block.tree ) )
		return false;

	editable_block& buffers = add_block ( "MBUF" );

	if ( !build_vertex_block ( model, buffers.raw, problem ) )
		return false;

	wchar_t mesh_name [ 256 ] = { };
	int32_t name_length = 0;

	for ( ; stem [ name_length ] && stem [ name_length ] != L'.' && name_length < 255; name_length++ )
		mesh_name [ name_length ] = stem [ name_length ];

	int32_t physics_index = -1;

	if ( model.collision ) {

		base::long_writer physics;
		uint32_t surface_hash = base::murmur2_lower ( build_surface, base::murmur_seed );
		uint32_t group_hash = base::murmur2_lower ( L"default", base::murmur_seed );

		physics.add ( kv3_text_header ).add ( L"\n{\nm_nFlags = 0\nm_nRefCounter = 0\nm_bonesHash = [ ]\nm_boneNames = [ ]\nm_indexNames = [ ]\nm_indexHash = [ ]\nm_bindPose = [ ]\nm_parts =\n[\n{\nm_nFlags = 0\nm_flMass = 1.0\nm_rnShape =\n{\nm_spheres = [ ]\nm_capsules = [ ]\nm_hulls =\n[\n{\nm_nCollisionAttributeIndex = 0\nm_nSurfacePropertyIndex = 0\nm_UserFriendlyName = \"" ).add ( mesh_name ).add ( L"_hull\"\nm_Hull =\n{\n" );
		physics.add ( L"m_vCentroid = [ 0.0, 0.0, 0.0 ]\nm_flMaxAngularRadius = 0.0\nm_Bounds = { m_vMinBounds = [ 0.0, 0.0, 0.0 ] m_vMaxBounds = [ 0.0, 0.0, 0.0 ] }\nm_vOrthographicAreas = [ 1.0, 1.0, 1.0 ]\nm_MassProperties = [ 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 ]\nm_flVolume = 0.0\nm_flSurfaceArea = 0.0\nm_nFlags = 1\nm_pRegionSVM = null\n" );
		physics.add ( L"m_Vertices = #[ 00 ]\nm_VertexPositions = #[ 00 00 00 00 ]\nm_Edges = #[ 00 00 00 00 ]\nm_Faces = #[ 00 ]\nm_Planes = #[ 00 00 00 00 ]\n}\n},\n]\nm_meshes = [ ]\nm_CollisionAttributeIndices = [ ]\n}\nm_nCollisionAttributeIndex = 0\nm_nReserved = 0\nm_flInertiaScale = 1.0\nm_flLinearDamping = 0.0\nm_flAngularDamping = 0.0\nm_bOverrideMassCenter = false\nm_vMassCenterOverride = [ 0.0, 0.0, 0.0 ]\n},\n]\n" );
		physics.add ( L"m_constraints2 = [ ]\nm_joints = [ ]\nm_pFeModel = null\nm_boneParents = [ ]\nm_surfacePropertyHashes = [ " ).number ( surface_hash ).add ( L" ]\nm_collisionAttributes =\n[\n{\nm_CollisionGroup = " ).number ( group_hash ).add ( L"\nm_InteractAs = [ ]\nm_InteractWith = [ ]\nm_InteractExclude = [ ]\nm_CollisionGroupString = \"default\"\nm_InteractAsStrings = [ ]\nm_InteractWithStrings = [ ]\nm_InteractExcludeStrings = [ ]\n},\n]\nm_debugPartNames = [ ]\nm_embeddedKeyvalues = \"\"\n}\n" );

		editable_block& physics_block = add_block ( "PHYS" );

		physics_block.structured = true;

		if ( !parse ( physics, physics_block.tree ) )
			return false;

		physics_index = out.blocks.count ( ) - 1;

		base::text hull_problem;

		if ( !build_physics_hull ( out, physics_index, model, hull_problem ) ) {

			out.blocks.pop ( );
			physics_index = -1;

		}

	}

	base::long_writer control;

	control.add ( kv3_text_header ).add ( L"\n{\nembedded_meshes =\n[\n{\nname = \"" ).add ( mesh_name ).add ( L"_lod0\"\nmesh_index = 0\ndata_block = 0\nvbib_block = 1\nmorph_block = -1\nmorph_texture = resource:\"\"\n},\n]\npool_size_hint_mesh = 240\n" );

	if ( physics_index >= 0 )
		control.add ( L"embedded_physics = { phys_data_block = " ).number ( physics_index ).add ( L" }\npool_size_hint_physics = 608\n" );

	control.add ( L"pool_size_hint = 240\n}\n" );

	editable_block& control_block = add_block ( "CTRL" );

	control_block.structured = true;

	if ( !parse ( control, control_block.tree ) )
		return false;

	editable_block& refs = add_block ( "RERL" );

	build_resource_refs ( materials, refs.raw );

	base::long_writer info;

	info.add ( kv3_text_header ).add ( L"\n{\nm_InputDependencies = [ ]\nm_AdditionalInputDependencies = [ ]\nm_ArgumentDependencies = [ ]\nm_SpecialDependencies =\n[\n{\nm_String = \"ModelDoc Compiler Version\"\nm_CompilerIdentifier = \"CompileModel\"\nm_nFingerprint = 3\nm_nUserData = 0\n},\n]\n" );
	info.add ( L"m_AdditionalRelatedFiles = [ ]\nm_ChildResourceList = [ ]\nm_WeakReferenceList = [ ]\nm_SearchableUserData =\n{\nvertex_attributes = \"vPositionOs (POSITION0),vTexCoord (TEXCOORD0),nPackedFrame (NORMAL0)" ).add ( model.bones.empty ( ) ? L"" : L",vBlendIndices (BLENDINDICES0),vBlendWeight (BLENDWEIGHT0)" ).add ( L"\"\nuv_sets = 1\nmorph = 0\nmodel_is_modeldoc = 1\nmodel_lod_count = 0\n" );
	info.add ( L"model_lod0_vertex_count = " ).number ( vertex_total ).add ( L"\nmodel_total_vertex_count = " ).number ( vertex_total ).add ( L"\nmodel_lod0_triangle_count = " ).number ( triangle_total ).add ( L"\nmodel_total_triangle_count = " ).number ( triangle_total );
	info.add ( L"\nmodel_materialgroup_count = 1\nmodel_bodygroup_count = 0\nmodel_bone_count = " ).number ( model.bones.count ( ) ).add ( L"\nIsChildResource = 0\n}\nm_SubassetReferences = { }\nm_SubassetDefinitions = null\n}\n" );

	editable_block& info_block = add_block ( "RED2" );

	info_block.structured = true;

	if ( !parse ( info, info_block.tree ) )
		return false;

	base::long_writer data;

	data.add ( kv3_text_header ).add ( L"\n{\nm_name = \"" ).add ( path ).add ( L"\"\nm_modelInfo =\n{\nm_nFlags = 0\nm_vHullMin = [ 0.0, 0.0, 0.0 ]\nm_vHullMax = [ 0.0, 0.0, 0.0 ]\nm_vViewMin = [ 0.0, 0.0, 0.0 ]\nm_vViewMax = [ 0.0, 0.0, 0.0 ]\nm_flMass = 0.0\nm_vEyePosition = [ 0.0, 0.0, 0.0 ]\nm_flMaxEyeDeflection = 0.0\nm_sSurfaceProperty = \"\"\nm_keyValueText = \"\"\n}\n" );
	data.add ( L"m_ExtParts = [ ]\nm_refMeshes = [ resource:\"\", ]\nm_refMeshGroupMasks = [ -1 ]\nm_refPhysGroupMasks = [ ]\nm_refLODGroupMasks = [ 255 ]\nm_lodGroupSwitchDistances = [ ]\nm_refPhysicsData = [ ]\nm_refPhysicsHitboxData = [ ]\nm_refAnimGroups = [ ]\nm_refSequenceGroups = [ ]\nm_meshGroups = [ ]\nm_materialGroups =\n[\n{\nm_name = \"default\"\nm_materials =\n[\n" );

	for ( const base::text& item : materials )
		data.add ( L"resource:\"" ).add ( item.get ( ) ).add ( L"\",\n" );

	data.add ( L"]\n},\n]\nm_nDefaultMeshGroupMask = -1\nm_modelSkeleton =\n{\nm_boneName = [ " );

	for ( const build_bone& bone : model.bones )
		data.add ( L"\"" ).add ( bone.name.get ( ) ).add ( L"\", " );

	data.add ( L"]\nm_nParent = [ " );

	for ( const build_bone& bone : model.bones ) {

		if ( bone.parent < 0 )
			data.add ( L"-1, " );
		else
			data.number ( bone.parent ).add ( L", " );

	}

	data.add ( L"]\nm_boneSphere = [ " );

	for ( int32_t b = 0; b < model.bones.count ( ); b++ )
		data.add ( L"0.0, " );

	data.add ( L"]\nm_nFlag = [ " );

	for ( int32_t b = 0; b < model.bones.count ( ); b++ )
		data.number ( build_bone_flag ).add ( L", " );

	data.add ( L"]\nm_bonePosParent = [ " );

	for ( const build_bone& bone : model.bones ) {

		vector ( data, bone.position );
		data.add ( L", " );

	}

	data.add ( L"]\nm_boneRotParent = [ " );

	for ( const build_bone& bone : model.bones ) {

		data.add ( L"[ " );

		for ( int32_t k = 0; k < 4; k++ ) {

			real ( data, bone.rotation [ k ] );
			data.add ( k < 3 ? L", " : L" ]" );

		}

		data.add ( L", " );

	}

	data.add ( L"]\nm_boneScaleParent = [ " );

	for ( int32_t b = 0; b < model.bones.count ( ); b++ )
		data.add ( L"1.0, " );

	data.add ( L"]\n}\nm_remappingTable = [ " );

	for ( int32_t b = 0; b < model.bones.count ( ); b++ )
		data.number ( b ).add ( L", " );

	data.add ( L"]\nm_remappingTableStarts = [ 0 ]\nm_boneFlexDrivers = [ ]\nm_pModelConfigList = null\nm_BodyGroupsHiddenInTools = [ ]\nm_refAnimIncludeModels = [ ]\nm_AnimatedMaterialAttributes = [ ]\n}\n" );

	editable_block& data_block = add_block ( "DATA" );

	data_block.structured = true;

	if ( !parse ( data, data_block.tree ) )
		return false;

	out.version = 1;
	out.path = base::text ( path );

	for ( int32_t b = 0; b < model.bones.count ( ); b++ )
		if ( model.bones [ static_cast < size_t > ( b ) ].parent < 0 )
			update_inverse_binds ( out, b );

	return true;

}