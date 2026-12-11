#include "assets/fbx_io/fbx_io.h"
#include "assets/fbx_scene/fbx_scene.h"
#include "base/inflate/inflate.h"
#include "base/math/math.h"
#include "base/sort/sort.h"
#include "base/strings/strings.h"
#include "base/utility/utility.h"

bool assets::fbx_named ( const fbx_node& node, const char* name ) {

	int32_t length = 0;

	while ( name [ length ] )
		length++;

	if ( node.name.count ( ) != length )
		return false;

	for ( int32_t i = 0; i < length; i++ )
		if ( node.name [ static_cast < size_t > ( i ) ] != name [ i ] )
			return false;

	return true;

}

int32_t assets::fbx_child ( const fbx_document& document, int32_t node, const char* name ) {

	const base::list < int32_t >& list = node < 0 ? document.roots : document.nodes [ static_cast < size_t > ( node ) ].children;

	for ( int32_t child : list )
		if ( fbx_named ( document.nodes [ static_cast < size_t > ( child ) ], name ) )
			return child;

	return -1;

}

int32_t assets::fbx_add ( fbx_document& document, int32_t parent, const char* name ) {

	int32_t index = document.nodes.count ( );
	fbx_node& made = document.nodes.emplace ( );

	for ( int32_t i = 0; name [ i ]; i++ )
		made.name.push ( name [ i ] );

	if ( parent < 0 )
		document.roots.push ( index );
	else
		document.nodes [ static_cast < size_t > ( parent ) ].children.push ( index );

	return index;

}

assets::fbx_property& assets::fbx_prop ( fbx_document& document, int32_t node, char type ) {

	fbx_property& made = document.nodes [ static_cast < size_t > ( node ) ].properties.emplace ( );

	made.type = type;

	return made;

}

void assets::fbx_string ( fbx_document& document, int32_t node, const char* text, int32_t length ) {

	fbx_property& made = fbx_prop ( document, node, 'S' );

	if ( length < 0 ) {

		length = 0;

		while ( text [ length ] )
			length++;

	}

	for ( int32_t i = 0; i < length; i++ )
		made.bytes.push ( static_cast < uint8_t > ( text [ i ] ) );

}

bool assets::read_fbx ( const uint8_t* data, uint64_t size, fbx_document& out, base::text& problem ) {

	out = fbx_document ( );

	const char magic [ 21 ] = { 'K', 'a', 'y', 'd', 'a', 'r', 'a', ' ', 'F', 'B', 'X', ' ', 'B', 'i', 'n', 'a', 'r', 'y', ' ', ' ', 0 };

	if ( size < 27 ) {

		problem = base::text ( L"the file is too small to be an FBX" );

		return false;

	}

	for ( int32_t i = 0; i < 21; i++ )
		if ( data [ i ] != static_cast < uint8_t > ( magic [ i ] ) ) {

			problem = base::text ( L"only binary FBX files are read; save as binary FBX" );

			return false;

		}

	auto u32 = [ & ] ( uint64_t at ) {

		return static_cast < uint32_t > ( data [ at ] ) | static_cast < uint32_t > ( data [ at + 1 ] ) << 8 | static_cast < uint32_t > ( data [ at + 2 ] ) << 16 | static_cast < uint32_t > ( data [ at + 3 ] ) << 24;

	};

	auto u64 = [ & ] ( uint64_t at ) {

		return static_cast < uint64_t > ( u32 ( at ) ) | static_cast < uint64_t > ( u32 ( at + 4 ) ) << 32;

	};

	out.version = u32 ( 23 );

	bool wide = out.version >= 7500;
	uint64_t header = wide ? 25 : 13;
	base::list < uint64_t > ends;
	base::list < int32_t > parents;
	uint64_t at = 27;
	int32_t guard = 0;

	while ( at + header <= size && guard++ < 50000000 ) {

		while ( !ends.empty ( ) && at >= ends [ static_cast < size_t > ( ends.count ( ) - 1 ) ] ) {

			ends.pop ( );
			parents.pop ( );

		}

		uint64_t end = wide ? u64 ( at ) : u32 ( at );
		uint64_t count = wide ? u64 ( at + 8 ) : u32 ( at + 4 );
		uint64_t length = wide ? u64 ( at + 16 ) : u32 ( at + 8 );
		uint32_t name_length = data [ at + ( wide ? 24 : 12 ) ];

		if ( !end ) {

			at += header;

			if ( ends.empty ( ) )
				break;

			continue;

		}

		if ( end > size || end <= at || at + header + name_length + length > end ) {

			problem = base::text ( L"an FBX node runs past its end" );

			return false;

		}

		int32_t parent = parents.empty ( ) ? -1 : parents [ static_cast < size_t > ( parents.count ( ) - 1 ) ];
		int32_t index = out.nodes.count ( );
		fbx_node& node = out.nodes.emplace ( );
		uint64_t cursor = at + header;

		for ( uint32_t i = 0; i < name_length; i++ )
			node.name.push ( static_cast < char > ( data [ cursor + i ] ) );

		cursor += name_length;

		for ( uint64_t p = 0; p < count; p++ ) {

			if ( cursor >= end ) {

				problem = base::text ( L"an FBX property runs past its node" );

				return false;

			}

			fbx_property& property = node.properties.emplace ( );
			char type = static_cast < char > ( data [ cursor++ ] );

			property.type = type;

			if ( type == 'Y' ) {

				property.integer = static_cast < int16_t > ( data [ cursor ] | data [ cursor + 1 ] << 8 );
				cursor += 2;

			} else if ( type == 'C' ) {

				property.integer = data [ cursor ];
				cursor += 1;

			} else if ( type == 'I' ) {

				property.integer = static_cast < int32_t > ( u32 ( cursor ) );
				cursor += 4;

			} else if ( type == 'F' ) {

				uint32_t bits = u32 ( cursor );
				float value = 0.0f;

				__builtin_memcpy ( &value, &bits, 4 );
				property.real = value;
				cursor += 4;

			} else if ( type == 'D' ) {

				uint64_t bits = u64 ( cursor );
				double value = 0.0;

				__builtin_memcpy ( &value, &bits, 8 );
				property.real = value;
				cursor += 8;

			} else if ( type == 'L' ) {

				property.integer = static_cast < int64_t > ( u64 ( cursor ) );
				cursor += 8;

			} else if ( type == 'S' || type == 'R' ) {

				uint32_t bytes = u32 ( cursor );

				cursor += 4;

				if ( cursor + bytes > end ) {

					problem = base::text ( L"an FBX string runs past its node" );

					return false;

				}

				for ( uint32_t i = 0; i < bytes; i++ )
					property.bytes.push ( data [ cursor + i ] );

				cursor += bytes;

			} else if ( type == 'f' || type == 'd' || type == 'l' || type == 'i' || type == 'b' ) {

				uint32_t elements = u32 ( cursor );
				uint32_t encoding = u32 ( cursor + 4 );
				uint32_t stored = u32 ( cursor + 8 );
				uint32_t width = type == 'd' || type == 'l' ? 8 : ( type == 'b' ? 1 : 4 );
				base::list < uint8_t > raw;

				cursor += 12;

				if ( cursor + stored > end ) {

					problem = base::text ( L"an FBX array runs past its node" );

					return false;

				}

				if ( encoding == 1 ) {

					if ( !base::inflate_zlib ( data + cursor, stored, raw, static_cast < uint64_t > ( elements ) * width ) ) {

						problem = base::text ( L"an FBX array does not inflate" );

						return false;

					}

				} else
					for ( uint32_t i = 0; i < stored; i++ )
						raw.push ( data [ cursor + i ] );

				cursor += stored;

				if ( raw.count ( ) < static_cast < int32_t > ( elements * width ) ) {

					problem = base::text ( L"an FBX array is shorter than its count" );

					return false;

				}

				for ( uint32_t i = 0; i < elements; i++ ) {

					const uint8_t* item = raw.data ( ) + static_cast < size_t > ( i ) * width;

					if ( type == 'f' ) {

						float value = 0.0f;

						__builtin_memcpy ( &value, item, 4 );
						property.reals.push ( value );

					} else if ( type == 'd' ) {

						double value = 0.0;

						__builtin_memcpy ( &value, item, 8 );
						property.reals.push ( value );

					} else if ( type == 'l' ) {

						int64_t value = 0;

						__builtin_memcpy ( &value, item, 8 );
						property.integers.push ( value );

					} else if ( type == 'i' ) {

						int32_t value = 0;

						__builtin_memcpy ( &value, item, 4 );
						property.integers.push ( value );

					} else
						property.integers.push ( item [ 0 ] );

				}

			} else {

				problem = base::text ( L"an FBX property has an unknown type" );

				return false;

			}

		}

		if ( parent < 0 )
			out.roots.push ( index );
		else
			out.nodes [ static_cast < size_t > ( parent ) ].children.push ( index );

		at = at + header + name_length + length;

		if ( at < end ) {

			ends.push ( end );
			parents.push ( index );

		} else
			at = end;

	}

	if ( out.roots.empty ( ) ) {

		problem = base::text ( L"the FBX has no nodes" );

		return false;

	}

	return true;

}

void assets::write_fbx ( const fbx_document& document, base::list < uint8_t >& out ) {

	out.clear ( );

	const char magic [ 23 ] = { 'K', 'a', 'y', 'd', 'a', 'r', 'a', ' ', 'F', 'B', 'X', ' ', 'B', 'i', 'n', 'a', 'r', 'y', ' ', ' ', 0, 0x1A, 0 };

	auto put32 = [ & ] ( uint32_t value ) {

		for ( int32_t b = 0; b < 4; b++ )
			out.push ( static_cast < uint8_t > ( value >> ( b * 8 ) ) );

	};

	auto put64 = [ & ] ( uint64_t value ) {

		put32 ( static_cast < uint32_t > ( value ) );
		put32 ( static_cast < uint32_t > ( value >> 32 ) );

	};

	auto patch32 = [ & ] ( int32_t at, uint32_t value ) {

		for ( int32_t b = 0; b < 4; b++ )
			out [ static_cast < size_t > ( at + b ) ] = static_cast < uint8_t > ( value >> ( b * 8 ) );

	};

	for ( char c : magic )
		out.push ( static_cast < uint8_t > ( c ) );

	put32 ( fbx_write_version );

	base::list < int32_t > stack;
	base::list < int32_t > positions;
	base::list < int32_t > next_child;

	auto open_node = [ & ] ( int32_t index ) {

		const fbx_node& node = document.nodes [ static_cast < size_t > ( index ) ];
		int32_t start = out.count ( );

		put32 ( 0 );
		put32 ( static_cast < uint32_t > ( node.properties.count ( ) ) );
		put32 ( 0 );
		out.push ( static_cast < uint8_t > ( node.name.count ( ) ) );

		for ( char c : node.name )
			out.push ( static_cast < uint8_t > ( c ) );

		int32_t list_start = out.count ( );

		for ( const fbx_property& property : node.properties ) {

			out.push ( static_cast < uint8_t > ( property.type ) );

			switch ( property.type ) {

				case 'C':
					out.push ( static_cast < uint8_t > ( property.integer ) );
					break;

				case 'Y':
					out.push ( static_cast < uint8_t > ( property.integer ) );
					out.push ( static_cast < uint8_t > ( property.integer >> 8 ) );
					break;

				case 'I':
					put32 ( static_cast < uint32_t > ( property.integer ) );
					break;

				case 'L':
					put64 ( static_cast < uint64_t > ( property.integer ) );
					break;

				case 'F': {

					float value = static_cast < float > ( property.real );
					uint32_t bits = 0;

					__builtin_memcpy ( &bits, &value, 4 );
					put32 ( bits );
					break;

				}

				case 'D': {

					uint64_t bits = 0;

					__builtin_memcpy ( &bits, &property.real, 8 );
					put64 ( bits );
					break;

				}

				case 'S':
				case 'R':
					put32 ( static_cast < uint32_t > ( property.bytes.count ( ) ) );

					for ( uint8_t b : property.bytes )
						out.push ( b );

					break;

				case 'd':
				case 'f':
				case 'l':
				case 'i': {

					bool reals = property.type == 'd' || property.type == 'f';
					int32_t count = reals ? property.reals.count ( ) : property.integers.count ( );
					uint32_t width = property.type == 'd' || property.type == 'l' ? 8 : 4;

					put32 ( static_cast < uint32_t > ( count ) );
					put32 ( 0 );
					put32 ( static_cast < uint32_t > ( count ) * width );

					for ( int32_t i = 0; i < count; i++ ) {

						if ( property.type == 'd' ) {

							uint64_t bits = 0;

							__builtin_memcpy ( &bits, &property.reals [ static_cast < size_t > ( i ) ], 8 );
							put64 ( bits );

						} else if ( property.type == 'f' ) {

							float value = static_cast < float > ( property.reals [ static_cast < size_t > ( i ) ] );
							uint32_t bits = 0;

							__builtin_memcpy ( &bits, &value, 4 );
							put32 ( bits );

						} else if ( property.type == 'l' )
							put64 ( static_cast < uint64_t > ( property.integers [ static_cast < size_t > ( i ) ] ) );
						else
							put32 ( static_cast < uint32_t > ( property.integers [ static_cast < size_t > ( i ) ] ) );

					}

					break;

				}

				default:
					break;

			}

		}

		patch32 ( start + 8, static_cast < uint32_t > ( out.count ( ) - list_start ) );
		stack.push ( index );
		positions.push ( start );
		next_child.push ( 0 );

	};

	auto close_node = [ & ] ( ) {

		int32_t index = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];
		int32_t start = positions [ static_cast < size_t > ( positions.count ( ) - 1 ) ];

		if ( !document.nodes [ static_cast < size_t > ( index ) ].children.empty ( ) )
			for ( int32_t b = 0; b < 13; b++ )
				out.push ( 0 );

		patch32 ( start, static_cast < uint32_t > ( out.count ( ) ) );
		stack.pop ( );
		positions.pop ( );
		next_child.pop ( );

	};

	for ( int32_t root : document.roots ) {

		open_node ( root );

		while ( !stack.empty ( ) ) {

			int32_t top = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];
			int32_t& child = next_child [ static_cast < size_t > ( next_child.count ( ) - 1 ) ];
			const fbx_node& node = document.nodes [ static_cast < size_t > ( top ) ];

			if ( child < node.children.count ( ) ) {

				int32_t next = node.children [ static_cast < size_t > ( child ) ];

				child++;
				open_node ( next );

			} else
				close_node ( );

		}

	}

	for ( int32_t b = 0; b < 13; b++ )
		out.push ( 0 );

	const uint8_t footer_id [ 16 ] = { 0xFA, 0xBC, 0xAB, 0x09, 0xD0, 0xC8, 0xD4, 0x66, 0xB1, 0x76, 0xFB, 0x83, 0x1C, 0xF7, 0x26, 0x7E };
	const uint8_t footer_magic [ 16 ] = { 0xF8, 0x5A, 0x8C, 0x6A, 0xDE, 0xF5, 0xD9, 0x7E, 0xEC, 0xE9, 0x0C, 0xE3, 0x75, 0x8F, 0x29, 0x0B };

	for ( uint8_t b : footer_id )
		out.push ( b );

	int32_t padding = ( 16 - ( out.count ( ) % 16 ) ) % 16;

	if ( !padding )
		padding = 16;

	for ( int32_t b = 0; b < padding; b++ )
		out.push ( 0 );

	put32 ( 0 );
	put32 ( fbx_write_version );

	for ( int32_t b = 0; b < 120; b++ )
		out.push ( 0 );

	for ( uint8_t b : footer_magic )
		out.push ( b );

}

bool assets::import_from_fbx ( const fbx_document& document, import_mesh& out ) {

	out = import_mesh ( );

	int32_t objects = fbx_child ( document, -1, "Objects" );
	int32_t connections = fbx_child ( document, -1, "Connections" );
	int32_t settings = fbx_child ( document, fbx_child ( document, -1, "GlobalSettings" ), "Properties70" );
	int32_t up_axis = 1;
	int32_t up_sign = 1;
	double unit = 1.0;

	if ( objects < 0 )
		return false;

	for ( int32_t i = 0; settings >= 0 && i < document.nodes [ static_cast < size_t > ( settings ) ].children.count ( ); i++ ) {

		const fbx_node& p = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( settings ) ].children [ static_cast < size_t > ( i ) ] ) ];

		if ( p.properties.count ( ) < 5 || p.properties [ 0 ].type != 'S' )
			continue;

		const base::list < uint8_t >& key = p.properties [ 0 ].bytes;
		auto is = [ & ] ( const char* name ) {

			int32_t length = 0;

			while ( name [ length ] )
				length++;

			if ( key.count ( ) != length )
				return false;

			for ( int32_t k = 0; k < length; k++ )
				if ( key [ static_cast < size_t > ( k ) ] != static_cast < uint8_t > ( name [ k ] ) )
					return false;

			return true;

		};

		const fbx_property& value = p.properties [ 4 ];
		double number = value.type == 'D' || value.type == 'F' ? value.real : static_cast < double > ( value.integer );

		if ( is ( "UpAxis" ) )
			up_axis = static_cast < int32_t > ( number );
		else if ( is ( "UpAxisSign" ) )
			up_sign = number < 0.0 ? -1 : 1;
		else if ( is ( "UnitScaleFactor" ) )
			unit = number > 0.0 ? number : 1.0;

	}

	float scale = static_cast < float > ( unit / static_cast < double > ( fbx_unit_scale ) );

	auto model_of = [ & ] ( int64_t geometry_id ) {

		for ( int32_t i = 0; connections >= 0 && i < document.nodes [ static_cast < size_t > ( connections ) ].children.count ( ); i++ ) {

			const fbx_node& c = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( connections ) ].children [ static_cast < size_t > ( i ) ] ) ];

			if ( c.properties.count ( ) >= 3 && c.properties [ 1 ].integer == geometry_id )
				return c.properties [ 2 ].integer;

		}

		return static_cast < int64_t > ( 0 );

	};

	base::list < float > corner_positions;
	base::list < float > corner_normals;
	base::list < float > corner_uvs;
	base::list < float > corner_weights;
	base::list < int32_t > corner_joints;
	bool skinned = false;

	for ( int32_t object : document.nodes [ static_cast < size_t > ( objects ) ].children ) {

		const fbx_node& geometry = document.nodes [ static_cast < size_t > ( object ) ];

		if ( !fbx_named ( geometry, "Geometry" ) || geometry.properties.empty ( ) )
			continue;

		int32_t vertices_node = fbx_child ( document, object, "Vertices" );
		int32_t polygons_node = fbx_child ( document, object, "PolygonVertexIndex" );

		if ( vertices_node < 0 || polygons_node < 0 || document.nodes [ static_cast < size_t > ( vertices_node ) ].properties.empty ( ) || document.nodes [ static_cast < size_t > ( polygons_node ) ].properties.empty ( ) )
			continue;

		const base::list < double >& vertices = document.nodes [ static_cast < size_t > ( vertices_node ) ].properties [ 0 ].reals;
		const base::list < int64_t >& polygons = document.nodes [ static_cast < size_t > ( polygons_node ) ].properties [ 0 ].integers;
		float translate [ 3 ] = { };
		float rotate [ 3 ] = { };
		float stretch [ 3 ] = { 1.0f, 1.0f, 1.0f };
		int64_t model_id = model_of ( geometry.properties [ 0 ].integer );

		for ( int32_t m = 0; model_id && m < document.nodes [ static_cast < size_t > ( objects ) ].children.count ( ); m++ ) {

			int32_t candidate = document.nodes [ static_cast < size_t > ( objects ) ].children [ static_cast < size_t > ( m ) ];
			const fbx_node& model = document.nodes [ static_cast < size_t > ( candidate ) ];

			if ( !fbx_named ( model, "Model" ) || model.properties.empty ( ) || model.properties [ 0 ].integer != model_id )
				continue;

			int32_t props = fbx_child ( document, candidate, "Properties70" );

			for ( int32_t i = 0; props >= 0 && i < document.nodes [ static_cast < size_t > ( props ) ].children.count ( ); i++ ) {

				const fbx_node& p = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( props ) ].children [ static_cast < size_t > ( i ) ] ) ];

				if ( p.properties.count ( ) < 7 || p.properties [ 0 ].type != 'S' )
					continue;

				const base::list < uint8_t >& key = p.properties [ 0 ].bytes;
				auto is = [ & ] ( const char* wanted ) {

					int32_t length = 0;

					while ( wanted [ length ] )
						length++;

					if ( key.count ( ) != length )
						return false;

					for ( int32_t k = 0; k < length; k++ )
						if ( key [ static_cast < size_t > ( k ) ] != static_cast < uint8_t > ( wanted [ k ] ) )
							return false;

					return true;

				};

				float* target = is ( "Lcl Translation" ) ? translate : ( is ( "Lcl Rotation" ) ? rotate : ( is ( "Lcl Scaling" ) ? stretch : nullptr ) );

				for ( int32_t k = 0; target && k < 3; k++ )
					target [ k ] = static_cast < float > ( p.properties [ 4 + k ].real );

			}

		}

		base::list < int32_t > model_materials;
		int32_t material_base = out.materials.count ( );
		base::list < float > control_weights;
		base::list < int32_t > control_joints;
		bool this_skinned = !skinned && fbx_read_skin ( document, geometry.properties [ 0 ].integer, up_axis, up_sign, scale, out, control_weights, control_joints );

		skinned = skinned || this_skinned;

		fbx_children_of ( document, model_id, "Material", model_materials );

		for ( int32_t material : model_materials ) {

			obj_material& made = out.materials.emplace ( );

			fbx_material_values ( document, material, made );
			out.material_names.push ( made.name );

		}

		float rx [ 2 ];
		float ry [ 2 ];
		float rz [ 2 ];

		math::sin_cos ( rotate [ 0 ] * 0.0174532925f, rx [ 0 ], rx [ 1 ] );
		math::sin_cos ( rotate [ 1 ] * 0.0174532925f, ry [ 0 ], ry [ 1 ] );
		math::sin_cos ( rotate [ 2 ] * 0.0174532925f, rz [ 0 ], rz [ 1 ] );

		auto place = [ & ] ( const float* local, float* result, bool direction ) {

			float p [ 3 ] = { local [ 0 ] * ( direction ? 1.0f : stretch [ 0 ] ), local [ 1 ] * ( direction ? 1.0f : stretch [ 1 ] ), local [ 2 ] * ( direction ? 1.0f : stretch [ 2 ] ) };
			float a [ 3 ] = { p [ 0 ], p [ 1 ] * rx [ 1 ] - p [ 2 ] * rx [ 0 ], p [ 1 ] * rx [ 0 ] + p [ 2 ] * rx [ 1 ] };
			float b [ 3 ] = { a [ 0 ] * ry [ 1 ] + a [ 2 ] * ry [ 0 ], a [ 1 ], -a [ 0 ] * ry [ 0 ] + a [ 2 ] * ry [ 1 ] };
			float c [ 3 ] = { b [ 0 ] * rz [ 1 ] - b [ 1 ] * rz [ 0 ], b [ 0 ] * rz [ 0 ] + b [ 1 ] * rz [ 1 ], b [ 2 ] };

			for ( int32_t k = 0; k < 3; k++ )
				c [ k ] += direction ? 0.0f : translate [ k ];

			if ( up_axis == 2 ) {

				result [ 0 ] = c [ 0 ];
				result [ 1 ] = c [ 2 ] * static_cast < float > ( up_sign );
				result [ 2 ] = -c [ 1 ] * static_cast < float > ( up_sign );

			} else {

				result [ 0 ] = c [ 0 ];
				result [ 1 ] = c [ 1 ] * static_cast < float > ( up_sign );
				result [ 2 ] = c [ 2 ] * static_cast < float > ( up_sign );

			}

			if ( !direction )
				for ( int32_t k = 0; k < 3; k++ )
					result [ k ] *= scale;

		};

		int32_t normal_layer = fbx_child ( document, object, "LayerElementNormal" );
		int32_t uv_layer = fbx_child ( document, object, "LayerElementUV" );

		auto layer_values = [ & ] ( int32_t layer, const char* values_name, const char* index_name, int32_t polygon_corner, int32_t control, int32_t width, float* result, bool flip ) {

			if ( layer < 0 )
				return false;

			int32_t values_node = fbx_child ( document, layer, values_name );
			int32_t index_node = fbx_child ( document, layer, index_name );
			int32_t mapping_node = fbx_child ( document, layer, "MappingInformationType" );

			if ( values_node < 0 || document.nodes [ static_cast < size_t > ( values_node ) ].properties.empty ( ) )
				return false;

			bool by_vertex = false;

			if ( mapping_node >= 0 && !document.nodes [ static_cast < size_t > ( mapping_node ) ].properties.empty ( ) ) {

				const base::list < uint8_t >& mode = document.nodes [ static_cast < size_t > ( mapping_node ) ].properties [ 0 ].bytes;

				by_vertex = mode.count ( ) >= 8 && mode [ 2 ] == 'V' && mode [ 3 ] == 'e' && mode [ 4 ] == 'r' && mode [ 5 ] == 't';

			}

			int64_t slot = by_vertex ? control : polygon_corner;

			if ( index_node >= 0 && !document.nodes [ static_cast < size_t > ( index_node ) ].properties.empty ( ) ) {

				const base::list < int64_t >& indices = document.nodes [ static_cast < size_t > ( index_node ) ].properties [ 0 ].integers;

				if ( slot < 0 || slot >= indices.count ( ) )
					return false;

				slot = indices [ static_cast < size_t > ( slot ) ];

			}

			const base::list < double >& values = document.nodes [ static_cast < size_t > ( values_node ) ].properties [ 0 ].reals;

			if ( slot < 0 || ( slot + 1 ) * width > values.count ( ) )
				return false;

			for ( int32_t k = 0; k < width; k++ )
				result [ k ] = static_cast < float > ( flip && k == 1 ? 1.0 - values [ static_cast < size_t > ( slot * width + k ) ] : values [ static_cast < size_t > ( slot * width + k ) ] );

			return true;

		};

		base::list < int32_t > polygon;
		base::list < int32_t > corners;
		int32_t corner = 0;
		int32_t polygon_index = 0;

		for ( int32_t i = 0; i < polygons.count ( ); i++ ) {

			int64_t value = polygons [ static_cast < size_t > ( i ) ];
			bool last = value < 0;
			int32_t control = static_cast < int32_t > ( last ? -value - 1 : value );

			polygon.push ( control );
			corners.push ( corner++ );

			if ( !last )
				continue;

			int32_t face_material = fbx_polygon_material ( document, object, polygon_index );

			polygon_index++;

			for ( int32_t k = 1; k + 1 < polygon.count ( ); k++ ) {

				const int32_t fan [ 3 ] = { 0, k, k + 1 };
				bool whole = true;

				for ( int32_t f : fan )
					whole = whole && ( polygon [ static_cast < size_t > ( f ) ] + 1 ) * 3 <= vertices.count ( );

				if ( !whole )
					continue;

				out.triangle_materials.push ( face_material >= 0 && face_material < model_materials.count ( ) ? material_base + face_material : -1 );

				for ( int32_t f : fan ) {

					int32_t v = polygon [ static_cast < size_t > ( f ) ];
					float local [ 3 ] = { };
					float placed [ 3 ];
					float normal [ 3 ] = { 0.0f, 1.0f, 0.0f };
					float turned [ 3 ];
					float uv [ 2 ] = { 0.0f, 1.0f };

					if ( ( v + 1 ) * 3 > vertices.count ( ) )
						continue;

					for ( int32_t c = 0; c < 3; c++ )
						local [ c ] = static_cast < float > ( vertices [ static_cast < size_t > ( v * 3 + c ) ] );

					place ( local, placed, false );
					layer_values ( normal_layer, "Normals", "NormalsIndex", corners [ static_cast < size_t > ( f ) ], v, 3, normal, false );
					place ( normal, turned, true );
					layer_values ( uv_layer, "UV", "UVIndex", corners [ static_cast < size_t > ( f ) ], v, 2, uv, true );

					for ( int32_t c = 0; c < 3; c++ ) {

						corner_positions.push ( placed [ c ] );
						corner_normals.push ( turned [ c ] );

					}

					corner_uvs.push ( uv [ 0 ] );
					corner_uvs.push ( uv [ 1 ] );

					for ( int32_t k = 0; k < 4; k++ ) {

						bool known = this_skinned && ( v + 1 ) * 4 <= control_weights.count ( );

						corner_weights.push ( known ? control_weights [ static_cast < size_t > ( v ) * 4 + static_cast < size_t > ( k ) ] : 0.0f );
						corner_joints.push ( known ? control_joints [ static_cast < size_t > ( v ) * 4 + static_cast < size_t > ( k ) ] : -1 );

					}

				}

			}

			polygon.clear ( );
			corners.clear ( );

		}

	}

	int32_t total = corner_positions.count ( ) / 3;

	if ( total < 3 )
		return false;

	base::list < int32_t > order;

	for ( int32_t i = 0; i < total; i++ )
		order.push ( i );

	auto key_less = [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ ) {

			if ( corner_positions [ static_cast < size_t > ( a * 3 + k ) ] != corner_positions [ static_cast < size_t > ( b * 3 + k ) ] )
				return corner_positions [ static_cast < size_t > ( a * 3 + k ) ] < corner_positions [ static_cast < size_t > ( b * 3 + k ) ];

			if ( corner_normals [ static_cast < size_t > ( a * 3 + k ) ] != corner_normals [ static_cast < size_t > ( b * 3 + k ) ] )
				return corner_normals [ static_cast < size_t > ( a * 3 + k ) ] < corner_normals [ static_cast < size_t > ( b * 3 + k ) ];

		}

		for ( int32_t k = 0; k < 2; k++ )
			if ( corner_uvs [ static_cast < size_t > ( a * 2 + k ) ] != corner_uvs [ static_cast < size_t > ( b * 2 + k ) ] )
				return corner_uvs [ static_cast < size_t > ( a * 2 + k ) ] < corner_uvs [ static_cast < size_t > ( b * 2 + k ) ];

		return a < b;

	};

	auto same = [ & ] ( int32_t a, int32_t b ) {

		for ( int32_t k = 0; k < 3; k++ )
			if ( corner_positions [ static_cast < size_t > ( a * 3 + k ) ] != corner_positions [ static_cast < size_t > ( b * 3 + k ) ] || corner_normals [ static_cast < size_t > ( a * 3 + k ) ] != corner_normals [ static_cast < size_t > ( b * 3 + k ) ] )
				return false;

		return corner_uvs [ static_cast < size_t > ( a * 2 ) ] == corner_uvs [ static_cast < size_t > ( b * 2 ) ] && corner_uvs [ static_cast < size_t > ( a * 2 + 1 ) ] == corner_uvs [ static_cast < size_t > ( b * 2 + 1 ) ];

	};

	base::sort ( order.data ( ), order.count ( ), key_less );

	base::list < int32_t > remap;

	remap.fill ( static_cast < size_t > ( total ), -1 );

	for ( int32_t i = 0; i < total; i++ ) {

		int32_t c = order [ static_cast < size_t > ( i ) ];

		if ( i > 0 && same ( order [ static_cast < size_t > ( i - 1 ) ], c ) ) {

			remap [ static_cast < size_t > ( c ) ] = remap [ static_cast < size_t > ( order [ static_cast < size_t > ( i - 1 ) ] ) ];

			continue;

		}

		remap [ static_cast < size_t > ( c ) ] = out.positions.count ( ) / 3;

		for ( int32_t k = 0; k < 3; k++ ) {

			out.positions.push ( corner_positions [ static_cast < size_t > ( c * 3 + k ) ] );
			out.normals.push ( corner_normals [ static_cast < size_t > ( c * 3 + k ) ] );

		}

		out.uvs.push ( corner_uvs [ static_cast < size_t > ( c * 2 ) ] );
		out.uvs.push ( corner_uvs [ static_cast < size_t > ( c * 2 + 1 ) ] );

		if ( skinned ) {

			float total = 0.0f;

			for ( int32_t k = 0; k < 4; k++ )
				total += corner_weights [ static_cast < size_t > ( c * 4 + k ) ];

			for ( int32_t k = 0; k < 4; k++ ) {

				out.joints.push ( corner_joints [ static_cast < size_t > ( c * 4 + k ) ] );
				out.weights.push ( total > 0.0f ? corner_weights [ static_cast < size_t > ( c * 4 + k ) ] / total : 0.0f );

			}

		}

	}

	for ( int32_t i = 0; i < total; i++ )
		out.triangles.push ( static_cast < uint32_t > ( remap [ static_cast < size_t > ( i ) ] ) );

	if ( out.triangle_materials.count ( ) != out.triangles.count ( ) / 3 || out.materials.empty ( ) )
		out.triangle_materials.clear ( );

	return true;

}

void assets::model_to_fbx ( const model_mesh& mesh, const wchar_t* name, fbx_document& out ) {

	out = fbx_document ( );

	base::list < char > title;

	for ( const wchar_t* at = name && *name ? name : L"model"; *at; at++ )
		title.push ( *at < 128 ? static_cast < char > ( *at ) : '_' );

	auto int_node = [ & ] ( int32_t parent, const char* key, int64_t value ) {

		int32_t node = fbx_add ( out, parent, key );

		fbx_prop ( out, node, 'I' ).integer = value;

		return node;

	};

	auto text_node = [ & ] ( int32_t parent, const char* key, const char* value ) {

		int32_t node = fbx_add ( out, parent, key );

		fbx_string ( out, node, value );

		return node;

	};

	auto p70 = [ & ] ( int32_t parent, const char* key, const char* kind, const char* label, const char* flags ) {

		int32_t node = fbx_add ( out, parent, "P" );

		fbx_string ( out, node, key );
		fbx_string ( out, node, kind );
		fbx_string ( out, node, label );
		fbx_string ( out, node, flags );

		return node;

	};

	int32_t header = fbx_add ( out, -1, "FBXHeaderExtension" );

	int_node ( header, "FBXHeaderVersion", 1003 );
	int_node ( header, "FBXVersion", fbx_write_version );
	int_node ( header, "EncryptionType", 0 );

	int32_t stamp = fbx_add ( out, header, "CreationTimeStamp" );
	const char* stamp_keys [ 8 ] = { "Version", "Year", "Month", "Day", "Hour", "Minute", "Second", "Millisecond" };
	const int32_t stamp_values [ 8 ] = { 1000, 2026, 1, 1, 0, 0, 0, 0 };

	for ( int32_t k = 0; k < 8; k++ )
		int_node ( stamp, stamp_keys [ k ], stamp_values [ k ] );

	text_node ( header, "Creator", "Kiln" );

	int32_t file_id = fbx_add ( out, -1, "FileId" );
	fbx_property& id_bytes = fbx_prop ( out, file_id, 'R' );
	const uint8_t identity [ 16 ] = { 0x28, 0xB3, 0x2A, 0xEB, 0xB6, 0x24, 0xCC, 0xC2, 0xBF, 0xC8, 0xB0, 0x2A, 0xA9, 0x2B, 0xFC, 0xF1 };

	for ( uint8_t b : identity )
		id_bytes.bytes.push ( b );

	text_node ( -1, "CreationTime", "1970-01-01 10:00:00:000" );
	text_node ( -1, "Creator", "Kiln" );

	int32_t global = fbx_add ( out, -1, "GlobalSettings" );

	int_node ( global, "Version", 1000 );

	int32_t global_props = fbx_add ( out, global, "Properties70" );
	const char* axis_keys [ 8 ] = { "UpAxis", "UpAxisSign", "FrontAxis", "FrontAxisSign", "CoordAxis", "CoordAxisSign", "OriginalUpAxis", "OriginalUpAxisSign" };
	const int32_t axis_values [ 8 ] = { 1, 1, 2, 1, 0, 1, 1, 1 };

	for ( int32_t k = 0; k < 8; k++ )
		fbx_prop ( out, p70 ( global_props, axis_keys [ k ], "int", "Integer", "" ), 'I' ).integer = axis_values [ k ];

	fbx_prop ( out, p70 ( global_props, "UnitScaleFactor", "double", "Number", "" ), 'D' ).real = fbx_unit_scale;
	fbx_prop ( out, p70 ( global_props, "OriginalUnitScaleFactor", "double", "Number", "" ), 'D' ).real = fbx_unit_scale;

	base::list < base::text > materials;
	base::list < int32_t > part_material;

	for ( const model_part& part : mesh.parts ) {

		int32_t found = -1;
		const wchar_t* material = part.material.get ( ) && *part.material.get ( ) ? part.material.get ( ) : L"default";

		for ( int32_t m = 0; m < materials.count ( ); m++ )
			if ( !base::compare_folded ( materials [ static_cast < size_t > ( m ) ].get ( ), material ) )
				found = m;

		if ( found < 0 ) {

			found = materials.count ( );
			materials.push ( base::text ( material ) );

		}

		part_material.push ( found );

	}

	int32_t definitions = fbx_add ( out, -1, "Definitions" );

	int_node ( definitions, "Version", 100 );
	int_node ( definitions, "Count", 2 + materials.count ( ) );

	const char* kinds [ 3 ] = { "Model", "Geometry", "Material" };
	const int32_t kind_counts [ 3 ] = { 1, 1, materials.count ( ) };

	for ( int32_t k = 0; k < 3; k++ ) {

		int32_t type = fbx_add ( out, definitions, "ObjectType" );

		fbx_string ( out, type, kinds [ k ] );
		int_node ( type, "Count", kind_counts [ k ] );

	}

	int32_t objects = fbx_add ( out, -1, "Objects" );
	const int64_t geometry_id = 1000001;
	const int64_t model_id = 1000002;
	const int64_t material_base = 2000000;

	auto object_name = [ & ] ( int32_t node, const char* type ) {

		fbx_property& made = fbx_prop ( out, node, 'S' );

		for ( char c : title )
			made.bytes.push ( static_cast < uint8_t > ( c ) );

		made.bytes.push ( 0 );
		made.bytes.push ( 1 );

		for ( int32_t i = 0; type [ i ]; i++ )
			made.bytes.push ( static_cast < uint8_t > ( type [ i ] ) );

	};

	int32_t geometry = fbx_add ( out, objects, "Geometry" );

	fbx_prop ( out, geometry, 'L' ).integer = geometry_id;
	object_name ( geometry, "Geometry" );
	fbx_string ( out, geometry, "Mesh" );

	fbx_property& vertices = fbx_prop ( out, fbx_add ( out, geometry, "Vertices" ), 'd' );

	for ( const model_vertex& vertex : mesh.vertices )
		for ( int32_t k = 0; k < 3; k++ )
			vertices.reals.push ( vertex.position [ k ] );

	int32_t polygons_node = fbx_add ( out, geometry, "PolygonVertexIndex" );
	base::list < int64_t > polygons;
	base::list < double > normals;
	base::list < int64_t > uv_index;
	base::list < int64_t > polygon_materials;

	for ( int32_t p = 0; p < mesh.parts.count ( ); p++ ) {

		const model_part& part = mesh.parts [ static_cast < size_t > ( p ) ];

		if ( !( part.lod_mask & 1u ) || !( part.group_mask & mesh.default_groups ) )
			continue;

		for ( uint32_t i = 0; i + 2 < part.index_count; i += 3 ) {

			for ( uint32_t k = 0; k < 3; k++ ) {

				uint32_t v = mesh.indices [ static_cast < size_t > ( part.first_index + i + k ) ];

				polygons.push ( k == 2 ? -static_cast < int64_t > ( v ) - 1 : static_cast < int64_t > ( v ) );
				uv_index.push ( v );

				for ( int32_t c = 0; c < 3; c++ )
					normals.push ( mesh.vertices [ static_cast < size_t > ( v ) ].normal [ c ] );

			}

			polygon_materials.push ( part_material [ static_cast < size_t > ( p ) ] );

		}

	}

	fbx_prop ( out, polygons_node, 'i' ).integers = polygons;
	int_node ( geometry, "GeometryVersion", 124 );

	int32_t normal_layer = fbx_add ( out, geometry, "LayerElementNormal" );

	fbx_prop ( out, normal_layer, 'I' ).integer = 0;
	int_node ( normal_layer, "Version", 101 );
	text_node ( normal_layer, "Name", "" );
	text_node ( normal_layer, "MappingInformationType", "ByPolygonVertex" );
	text_node ( normal_layer, "ReferenceInformationType", "Direct" );
	fbx_prop ( out, fbx_add ( out, normal_layer, "Normals" ), 'd' ).reals = normals;

	int32_t uv_layer = fbx_add ( out, geometry, "LayerElementUV" );

	fbx_prop ( out, uv_layer, 'I' ).integer = 0;
	int_node ( uv_layer, "Version", 101 );
	text_node ( uv_layer, "Name", "UVMap" );
	text_node ( uv_layer, "MappingInformationType", "ByPolygonVertex" );
	text_node ( uv_layer, "ReferenceInformationType", "IndexToDirect" );

	fbx_property& uv_values = fbx_prop ( out, fbx_add ( out, uv_layer, "UV" ), 'd' );

	for ( const model_vertex& vertex : mesh.vertices ) {

		uv_values.reals.push ( vertex.uv [ 0 ] );
		uv_values.reals.push ( 1.0 - static_cast < double > ( vertex.uv [ 1 ] ) );

	}

	fbx_prop ( out, fbx_add ( out, uv_layer, "UVIndex" ), 'i' ).integers = uv_index;

	int32_t material_layer = fbx_add ( out, geometry, "LayerElementMaterial" );

	fbx_prop ( out, material_layer, 'I' ).integer = 0;
	int_node ( material_layer, "Version", 101 );
	text_node ( material_layer, "Name", "" );
	text_node ( material_layer, "MappingInformationType", "ByPolygon" );
	text_node ( material_layer, "ReferenceInformationType", "IndexToDirect" );
	fbx_prop ( out, fbx_add ( out, material_layer, "Materials" ), 'i' ).integers = polygon_materials;

	int32_t layer = fbx_add ( out, geometry, "Layer" );
	const char* layer_types [ 3 ] = { "LayerElementNormal", "LayerElementUV", "LayerElementMaterial" };

	fbx_prop ( out, layer, 'I' ).integer = 0;
	int_node ( layer, "Version", 100 );

	for ( const char* type : layer_types ) {

		int32_t element = fbx_add ( out, layer, "LayerElement" );

		text_node ( element, "Type", type );
		int_node ( element, "TypedIndex", 0 );

	}

	int32_t model = fbx_add ( out, objects, "Model" );

	fbx_prop ( out, model, 'L' ).integer = model_id;
	object_name ( model, "Model" );
	fbx_string ( out, model, "Mesh" );
	int_node ( model, "Version", 232 );

	int32_t model_props = fbx_add ( out, model, "Properties70" );

	fbx_prop ( out, p70 ( model_props, "DefaultAttributeIndex", "int", "Integer", "" ), 'I' ).integer = 0;
	text_node ( model, "Culling", "CullingOff" );

	for ( int32_t m = 0; m < materials.count ( ); m++ ) {

		int32_t material = fbx_add ( out, objects, "Material" );

		fbx_prop ( out, material, 'L' ).integer = material_base + m;

		fbx_property& name_property = fbx_prop ( out, material, 'S' );

		for ( const wchar_t* at = materials [ static_cast < size_t > ( m ) ].get ( ); *at; at++ )
			name_property.bytes.push ( *at < 128 ? static_cast < uint8_t > ( *at ) : '_' );

		name_property.bytes.push ( 0 );
		name_property.bytes.push ( 1 );

		for ( const char* tag = "Material"; *tag; tag++ )
			name_property.bytes.push ( static_cast < uint8_t > ( *tag ) );

		fbx_string ( out, material, "" );
		int_node ( material, "Version", 102 );
		text_node ( material, "ShadingModel", "phong" );
		int_node ( material, "MultiLayer", 0 );

		int32_t material_props = fbx_add ( out, material, "Properties70" );
		int32_t diffuse = p70 ( material_props, "DiffuseColor", "Color", "", "A" );

		for ( int32_t k = 0; k < 3; k++ )
			fbx_prop ( out, diffuse, 'D' ).real = 0.8;

	}

	int32_t links = fbx_add ( out, -1, "Connections" );

	auto connect = [ & ] ( int64_t child, int64_t parent ) {

		int32_t node = fbx_add ( out, links, "C" );

		fbx_string ( out, node, "OO" );
		fbx_prop ( out, node, 'L' ).integer = child;
		fbx_prop ( out, node, 'L' ).integer = parent;

	};

	connect ( model_id, 0 );
	connect ( geometry_id, model_id );

	for ( int32_t m = 0; m < materials.count ( ); m++ )
		connect ( material_base + m, model_id );

	fbx_skeleton ( mesh, out, objects, links );

}