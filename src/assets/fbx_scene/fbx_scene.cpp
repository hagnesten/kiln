#include "assets/fbx_scene/fbx_scene.h"
#include "base/writer/writer.h"
#include "base/math/math.h"

bool assets::fbx_bytes_are ( const base::list < uint8_t >& bytes, const char* text ) {

	int32_t length = 0;

	while ( text [ length ] )
		length++;

	if ( bytes.count ( ) != length )
		return false;

	for ( int32_t k = 0; k < length; k++ )
		if ( bytes [ static_cast < size_t > ( k ) ] != static_cast < uint8_t > ( text [ k ] ) )
			return false;

	return true;

}

int32_t assets::fbx_object ( const fbx_document& document, int64_t id ) {

	int32_t objects = fbx_child ( document, -1, "Objects" );

	for ( int32_t i = 0; objects >= 0 && i < document.nodes [ static_cast < size_t > ( objects ) ].children.count ( ); i++ ) {

		int32_t node = document.nodes [ static_cast < size_t > ( objects ) ].children [ static_cast < size_t > ( i ) ];

		if ( !document.nodes [ static_cast < size_t > ( node ) ].properties.empty ( ) && document.nodes [ static_cast < size_t > ( node ) ].properties [ 0 ].integer == id )
			return node;

	}

	return -1;

}

void assets::fbx_children_of ( const fbx_document& document, int64_t parent, const char* kind, base::list < int32_t >& out ) {

	out.clear ( );

	int32_t connections = fbx_child ( document, -1, "Connections" );

	for ( int32_t i = 0; connections >= 0 && i < document.nodes [ static_cast < size_t > ( connections ) ].children.count ( ); i++ ) {

		const fbx_node& link = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( connections ) ].children [ static_cast < size_t > ( i ) ] ) ];

		if ( link.properties.count ( ) < 3 || link.properties [ 2 ].integer != parent )
			continue;

		int32_t child = fbx_object ( document, link.properties [ 1 ].integer );

		if ( child >= 0 && fbx_named ( document.nodes [ static_cast < size_t > ( child ) ], kind ) )
			out.push ( child );

	}

}

void assets::fbx_object_name ( const fbx_node& node, base::text& out ) {

	base::writer name;

	if ( node.properties.count ( ) >= 2 ) {

		const base::list < uint8_t >& bytes = node.properties [ 1 ].bytes;

		for ( int32_t k = 0; k < bytes.count ( ) && bytes [ static_cast < size_t > ( k ) ]; k++ ) {

			if ( k + 1 < bytes.count ( ) && bytes [ static_cast < size_t > ( k ) ] == ':' && bytes [ static_cast < size_t > ( k + 1 ) ] == ':' )
				break;

			name.add ( static_cast < wchar_t > ( bytes [ static_cast < size_t > ( k ) ] ) );

		}

	}

	out = base::text ( name.text ( ) );

}

void assets::fbx_material_values ( const fbx_document& document, int32_t material, obj_material& out ) {

	out = obj_material ( );
	fbx_object_name ( document.nodes [ static_cast < size_t > ( material ) ], out.name );

	int32_t props = fbx_child ( document, material, "Properties70" );
	float opacity = 1.0f;
	float transparency = 0.0f;
	bool has_opacity = false;

	for ( int32_t i = 0; props >= 0 && i < document.nodes [ static_cast < size_t > ( props ) ].children.count ( ); i++ ) {

		const fbx_node& p = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( props ) ].children [ static_cast < size_t > ( i ) ] ) ];

		if ( p.properties.count ( ) < 5 || p.properties [ 0 ].type != 'S' )
			continue;

		const base::list < uint8_t >& key = p.properties [ 0 ].bytes;
		auto real = [ & ] ( int32_t at ) {

			return at < p.properties.count ( ) ? static_cast < float > ( p.properties [ static_cast < size_t > ( at ) ].type == 'D' || p.properties [ static_cast < size_t > ( at ) ].type == 'F' ? p.properties [ static_cast < size_t > ( at ) ].real : static_cast < double > ( p.properties [ static_cast < size_t > ( at ) ].integer ) ) : 0.0f;

		};

		if ( fbx_bytes_are ( key, "DiffuseColor" ) || fbx_bytes_are ( key, "Diffuse" ) )
			for ( int32_t k = 0; k < 3; k++ )
				out.diffuse [ k ] = real ( 4 + k );
		else if ( fbx_bytes_are ( key, "EmissiveColor" ) || fbx_bytes_are ( key, "Emissive" ) )
			for ( int32_t k = 0; k < 3; k++ )
				out.emission [ k ] = real ( 4 + k );
		else if ( fbx_bytes_are ( key, "ShininessExponent" ) || fbx_bytes_are ( key, "Shininess" ) )
			out.shininess = real ( 4 );
		else if ( fbx_bytes_are ( key, "Opacity" ) ) {

			opacity = real ( 4 );
			has_opacity = true;

		} else if ( fbx_bytes_are ( key, "TransparencyFactor" ) )
			transparency = real ( 4 );

	}

	out.opacity = base::max ( 0.0f, base::min ( has_opacity ? opacity : 1.0f - transparency, 1.0f ) );

}

void assets::fbx_euler_degrees ( const float* q, double* out ) {

	double x = q [ 0 ];
	double y = q [ 1 ];
	double z = q [ 2 ];
	double w = q [ 3 ];
	double m00 = 1.0 - 2.0 * ( y * y + z * z );
	double m10 = 2.0 * ( x * y + z * w );
	double m20 = 2.0 * ( x * z - y * w );
	double m21 = 2.0 * ( y * z + x * w );
	double m22 = 1.0 - 2.0 * ( x * x + y * y );
	double sine = base::max ( -1.0, base::min ( -m20, 1.0 ) );
	const double degrees = 57.29577951308232;

	out [ 0 ] = math::atan2 ( static_cast < float > ( m21 ), static_cast < float > ( m22 ) ) * degrees;
	out [ 1 ] = math::asin ( static_cast < float > ( sine ) ) * degrees;
	out [ 2 ] = math::atan2 ( static_cast < float > ( m10 ), static_cast < float > ( m00 ) ) * degrees;

}

void assets::fbx_named_object ( fbx_document& document, int32_t node, const wchar_t* name, const char* type ) {

	fbx_property& made = fbx_prop ( document, node, 'S' );

	for ( const wchar_t* at = name; at && *at; at++ )
		made.bytes.push ( *at < 128 ? static_cast < uint8_t > ( *at ) : '_' );

	made.bytes.push ( 0 );
	made.bytes.push ( 1 );

	for ( int32_t i = 0; type [ i ]; i++ )
		made.bytes.push ( static_cast < uint8_t > ( type [ i ] ) );

}

void assets::fbx_skeleton ( const model_mesh& mesh, fbx_document& out, int32_t objects, int32_t links ) {

	if ( mesh.bones.empty ( ) )
		return;

	auto connect = [ & ] ( int64_t child, int64_t parent ) {

		int32_t node = fbx_add ( out, links, "C" );

		fbx_string ( out, node, "OO" );
		fbx_prop ( out, node, 'L' ).integer = child;
		fbx_prop ( out, node, 'L' ).integer = parent;

	};

	auto p70 = [ & ] ( int32_t parent, const char* key, const char* kind, const char* label, const char* flags ) {

		int32_t node = fbx_add ( out, parent, "P" );

		fbx_string ( out, node, key );
		fbx_string ( out, node, kind );
		fbx_string ( out, node, label );
		fbx_string ( out, node, flags );

		return node;

	};

	int32_t skin = fbx_add ( out, objects, "Deformer" );

	fbx_prop ( out, skin, 'L' ).integer = fbx_skin_id;
	fbx_named_object ( out, skin, L"", "Deformer" );
	fbx_string ( out, skin, "Skin" );
	fbx_prop ( out, fbx_add ( out, skin, "Version" ), 'I' ).integer = 101;
	fbx_prop ( out, fbx_add ( out, skin, "Link_DeformAcuracy" ), 'D' ).real = 50.0;
	connect ( fbx_skin_id, fbx_geometry_id );

	for ( int32_t b = 0; b < mesh.bones.count ( ); b++ ) {

		const model_bone& bone = mesh.bones [ static_cast < size_t > ( b ) ];
		int32_t model = fbx_add ( out, objects, "Model" );
		int32_t attribute = fbx_add ( out, objects, "NodeAttribute" );
		double euler [ 3 ];

		fbx_prop ( out, model, 'L' ).integer = fbx_bone_base + b;
		fbx_named_object ( out, model, bone.name.get ( ), "Model" );
		fbx_string ( out, model, "LimbNode" );
		fbx_prop ( out, fbx_add ( out, model, "Version" ), 'I' ).integer = 232;

		int32_t props = fbx_add ( out, model, "Properties70" );
		int32_t translation = p70 ( props, "Lcl Translation", "Lcl Translation", "", "A" );
		int32_t rotation = p70 ( props, "Lcl Rotation", "Lcl Rotation", "", "A" );

		fbx_euler_degrees ( bone.rotation, euler );

		for ( int32_t k = 0; k < 3; k++ ) {

			fbx_prop ( out, translation, 'D' ).real = bone.position [ k ];
			fbx_prop ( out, rotation, 'D' ).real = euler [ k ];

		}

		fbx_prop ( out, attribute, 'L' ).integer = fbx_attribute_base + b;
		fbx_named_object ( out, attribute, bone.name.get ( ), "NodeAttribute" );
		fbx_string ( out, attribute, "LimbNode" );
		fbx_string ( out, fbx_add ( out, attribute, "TypeFlags" ), "Skeleton" );
		connect ( fbx_attribute_base + b, fbx_bone_base + b );
		connect ( fbx_bone_base + b, bone.parent >= 0 && bone.parent < mesh.bones.count ( ) ? fbx_bone_base + bone.parent : 0 );

		int32_t cluster = fbx_add ( out, objects, "Deformer" );
		base::list < int64_t > indexes;
		base::list < double > weights;

		fbx_prop ( out, cluster, 'L' ).integer = fbx_cluster_base + b;
		fbx_named_object ( out, cluster, bone.name.get ( ), "SubDeformer" );
		fbx_string ( out, cluster, "Cluster" );
		fbx_prop ( out, fbx_add ( out, cluster, "Version" ), 'I' ).integer = 100;

		for ( int32_t v = 0; v < mesh.vertices.count ( ); v++ ) {

			const model_vertex& vertex = mesh.vertices [ static_cast < size_t > ( v ) ];
			double total = 0.0;

			for ( int32_t k = 0; k < 4; k++ )
				total += vertex.bones [ k ] == b ? vertex.weights [ k ] : 0.0f;

			if ( total <= 0.0 )
				continue;

			indexes.push ( v );
			weights.push ( total );

		}

		fbx_prop ( out, fbx_add ( out, cluster, "Indexes" ), 'i' ).integers = indexes;
		fbx_prop ( out, fbx_add ( out, cluster, "Weights" ), 'd' ).reals = weights;

		fbx_property& transform = fbx_prop ( out, fbx_add ( out, cluster, "Transform" ), 'd' );
		fbx_property& link = fbx_prop ( out, fbx_add ( out, cluster, "TransformLink" ), 'd' );

		for ( int32_t k = 0; k < 16; k++ ) {

			transform.reals.push ( k % 5 == 0 ? 1.0 : 0.0 );
			link.reals.push ( bone.world [ k ] );

		}

		connect ( fbx_cluster_base + b, fbx_skin_id );
		connect ( fbx_bone_base + b, fbx_cluster_base + b );

	}

}

bool assets::fbx_read_skin ( const fbx_document& document, int64_t geometry_id, int32_t up_axis, int32_t up_sign, float scale, import_mesh& out, base::list < float >& control_weights, base::list < int32_t >& control_joints ) {

	base::list < int32_t > skins;

	control_weights.clear ( );
	control_joints.clear ( );
	fbx_children_of ( document, geometry_id, "Deformer", skins );

	if ( skins.empty ( ) )
		return false;

	base::list < int32_t > clusters;
	base::list < int64_t > bone_ids;
	int32_t geometry = fbx_object ( document, geometry_id );
	int32_t vertices_node = geometry >= 0 ? fbx_child ( document, geometry, "Vertices" ) : -1;
	int32_t controls = vertices_node >= 0 && !document.nodes [ static_cast < size_t > ( vertices_node ) ].properties.empty ( ) ? document.nodes [ static_cast < size_t > ( vertices_node ) ].properties [ 0 ].reals.count ( ) / 3 : 0;

	fbx_children_of ( document, document.nodes [ static_cast < size_t > ( skins [ 0 ] ) ].properties [ 0 ].integer, "Deformer", clusters );

	if ( clusters.empty ( ) || controls <= 0 )
		return false;

	control_weights.fill ( static_cast < size_t > ( controls ) * 4, 0.0f );
	control_joints.fill ( static_cast < size_t > ( controls ) * 4, -1 );

	for ( int32_t cluster : clusters ) {

		base::list < int32_t > bones;

		fbx_children_of ( document, document.nodes [ static_cast < size_t > ( cluster ) ].properties [ 0 ].integer, "Model", bones );

		if ( bones.empty ( ) )
			continue;

		const fbx_node& bone = document.nodes [ static_cast < size_t > ( bones [ 0 ] ) ];
		int32_t joint = bone_ids.count ( );
		base::text name;
		int32_t link = fbx_child ( document, cluster, "TransformLink" );
		int32_t indexes = fbx_child ( document, cluster, "Indexes" );
		int32_t weights = fbx_child ( document, cluster, "Weights" );
		float world [ 3 ] = { };

		fbx_object_name ( bone, name );
		bone_ids.push ( bone.properties [ 0 ].integer );
		out.bone_names.push ( name );

		if ( link >= 0 && !document.nodes [ static_cast < size_t > ( link ) ].properties.empty ( ) && document.nodes [ static_cast < size_t > ( link ) ].properties [ 0 ].reals.count ( ) == 16 ) {

			const base::list < double >& m = document.nodes [ static_cast < size_t > ( link ) ].properties [ 0 ].reals;
			float c [ 3 ] = { static_cast < float > ( m [ 12 ] ), static_cast < float > ( m [ 13 ] ), static_cast < float > ( m [ 14 ] ) };

			if ( up_axis == 2 ) {

				world [ 0 ] = c [ 0 ];
				world [ 1 ] = c [ 2 ] * static_cast < float > ( up_sign );
				world [ 2 ] = -c [ 1 ] * static_cast < float > ( up_sign );

			} else {

				world [ 0 ] = c [ 0 ];
				world [ 1 ] = c [ 1 ] * static_cast < float > ( up_sign );
				world [ 2 ] = c [ 2 ] * static_cast < float > ( up_sign );

			}

		}

		for ( int32_t k = 0; k < 3; k++ )
			out.bone_positions.push ( world [ k ] * scale );

		if ( indexes < 0 || weights < 0 || document.nodes [ static_cast < size_t > ( indexes ) ].properties.empty ( ) || document.nodes [ static_cast < size_t > ( weights ) ].properties.empty ( ) )
			continue;

		const base::list < int64_t >& index_values = document.nodes [ static_cast < size_t > ( indexes ) ].properties [ 0 ].integers;
		const base::list < double >& weight_values = document.nodes [ static_cast < size_t > ( weights ) ].properties [ 0 ].reals;

		for ( int32_t i = 0; i < index_values.count ( ) && i < weight_values.count ( ); i++ ) {

			int64_t control = index_values [ static_cast < size_t > ( i ) ];
			float weight = static_cast < float > ( weight_values [ static_cast < size_t > ( i ) ] );

			if ( control < 0 || control >= controls || weight <= 0.0f )
				continue;

			int32_t slot = 0;

			for ( int32_t k = 1; k < 4; k++ )
				if ( control_weights [ static_cast < size_t > ( control ) * 4 + static_cast < size_t > ( k ) ] < control_weights [ static_cast < size_t > ( control ) * 4 + static_cast < size_t > ( slot ) ] )
					slot = k;

			if ( weight <= control_weights [ static_cast < size_t > ( control ) * 4 + static_cast < size_t > ( slot ) ] )
				continue;

			control_weights [ static_cast < size_t > ( control ) * 4 + static_cast < size_t > ( slot ) ] = weight;
			control_joints [ static_cast < size_t > ( control ) * 4 + static_cast < size_t > ( slot ) ] = joint;

		}

	}

	for ( int32_t b = 0; b < bone_ids.count ( ); b++ ) {

		int32_t parent = -1;
		int64_t at = bone_ids [ static_cast < size_t > ( b ) ];
		int32_t connections = fbx_child ( document, -1, "Connections" );

		for ( int32_t guard = 0; guard < 256 && parent < 0 && at != 0; guard++ ) {

			int64_t up = 0;

			for ( int32_t i = 0; connections >= 0 && i < document.nodes [ static_cast < size_t > ( connections ) ].children.count ( ); i++ ) {

				const fbx_node& c = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( connections ) ].children [ static_cast < size_t > ( i ) ] ) ];

				if ( c.properties.count ( ) >= 3 && c.properties [ 1 ].integer == at ) {

					int32_t target = fbx_object ( document, c.properties [ 2 ].integer );

					if ( target >= 0 && fbx_named ( document.nodes [ static_cast < size_t > ( target ) ], "Model" ) ) {

						up = c.properties [ 2 ].integer;

						break;

					}

				}

			}

			for ( int32_t k = 0; up && k < bone_ids.count ( ); k++ )
				if ( bone_ids [ static_cast < size_t > ( k ) ] == up )
					parent = k;

			at = up;

		}

		out.bone_parents.push ( parent );

	}

	return !bone_ids.empty ( );

}

int32_t assets::fbx_polygon_material ( const fbx_document& document, int32_t geometry, int32_t polygon ) {

	int32_t layer = fbx_child ( document, geometry, "LayerElementMaterial" );
	int32_t values = layer >= 0 ? fbx_child ( document, layer, "Materials" ) : -1;
	int32_t mapping = layer >= 0 ? fbx_child ( document, layer, "MappingInformationType" ) : -1;

	if ( values < 0 || document.nodes [ static_cast < size_t > ( values ) ].properties.empty ( ) )
		return 0;

	const base::list < int64_t >& indices = document.nodes [ static_cast < size_t > ( values ) ].properties [ 0 ].integers;
	bool same = mapping >= 0 && !document.nodes [ static_cast < size_t > ( mapping ) ].properties.empty ( ) && fbx_bytes_are ( document.nodes [ static_cast < size_t > ( mapping ) ].properties [ 0 ].bytes, "AllSame" );
	int32_t at = same ? 0 : polygon;

	return at >= 0 && at < indices.count ( ) ? static_cast < int32_t > ( indices [ static_cast < size_t > ( at ) ] ) : 0;

}