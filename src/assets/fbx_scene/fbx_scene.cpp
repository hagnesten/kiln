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