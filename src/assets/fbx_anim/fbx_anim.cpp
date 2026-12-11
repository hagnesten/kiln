#include "assets/fbx_anim/fbx_anim.h"
#include "assets/fbx_scene/fbx_scene.h"
#include "base/math/math.h"

void assets::fbx_quaternion_from_euler ( const double* degrees, float* out ) {

	const double half = 0.5 * 0.017453292519943295;
	float sx = 0.0f;
	float cx = 1.0f;
	float sy = 0.0f;
	float cy = 1.0f;
	float sz = 0.0f;
	float cz = 1.0f;

	math::sin_cos ( static_cast < float > ( degrees [ 0 ] * half ), sx, cx );
	math::sin_cos ( static_cast < float > ( degrees [ 1 ] * half ), sy, cy );
	math::sin_cos ( static_cast < float > ( degrees [ 2 ] * half ), sz, cz );

	out [ 0 ] = sx * cy * cz - cx * sy * sz;
	out [ 1 ] = cx * sy * cz + sx * cy * sz;
	out [ 2 ] = cx * cy * sz - sx * sy * cz;
	out [ 3 ] = cx * cy * cz + sx * sy * sz;

}

void assets::fbx_write_animation ( const model_mesh& mesh, const base::list < bone_pose >& poses, int32_t frames, float fps, const wchar_t* name, fbx_document& out ) {

	int32_t objects = fbx_child ( out, -1, "Objects" );
	int32_t links = fbx_child ( out, -1, "Connections" );
	int32_t bones = mesh.bones.count ( );

	if ( objects < 0 || links < 0 || bones <= 0 || frames < 1 || poses.count ( ) != frames * bones || fps <= 0.0f )
		return;

	auto connect = [ & ] ( const char* kind, int64_t child, int64_t parent, const char* property ) {

		int32_t node = fbx_add ( out, links, "C" );

		fbx_string ( out, node, kind );
		fbx_prop ( out, node, 'L' ).integer = child;
		fbx_prop ( out, node, 'L' ).integer = parent;

		if ( property )
			fbx_string ( out, node, property );

	};

	auto p70 = [ & ] ( int32_t parent, const char* key, const char* kind, const char* label, const char* flags ) {

		int32_t node = fbx_add ( out, parent, "P" );

		fbx_string ( out, node, key );
		fbx_string ( out, node, kind );
		fbx_string ( out, node, label );
		fbx_string ( out, node, flags );

		return node;

	};

	int64_t stop = static_cast < int64_t > ( static_cast < double > ( frames - 1 ) / static_cast < double > ( fps ) * static_cast < double > ( fbx_ktime_second ) );
	int32_t stack = fbx_add ( out, objects, "AnimationStack" );

	fbx_prop ( out, stack, 'L' ).integer = fbx_stack_id;
	fbx_named_object ( out, stack, name && *name ? name : L"Take", "AnimStack" );
	fbx_string ( out, stack, "" );

	int32_t stack_props = fbx_add ( out, stack, "Properties70" );

	fbx_prop ( out, p70 ( stack_props, "LocalStop", "KTime", "Time", "" ), 'L' ).integer = stop;
	fbx_prop ( out, p70 ( stack_props, "ReferenceStop", "KTime", "Time", "" ), 'L' ).integer = stop;

	int32_t layer = fbx_add ( out, objects, "AnimationLayer" );

	fbx_prop ( out, layer, 'L' ).integer = fbx_layer_id;
	fbx_named_object ( out, layer, L"BaseLayer", "AnimLayer" );
	fbx_string ( out, layer, "" );
	connect ( "OO", fbx_layer_id, fbx_stack_id, nullptr );

	base::list < int64_t > times;

	for ( int32_t f = 0; f < frames; f++ )
		times.push ( static_cast < int64_t > ( static_cast < double > ( f ) / static_cast < double > ( fps ) * static_cast < double > ( fbx_ktime_second ) ) );

	const char* axes [ 3 ] = { "d|X", "d|Y", "d|Z" };
	const char* channels [ 2 ] = { "Lcl Translation", "Lcl Rotation" };
	const char* short_names [ 2 ] = { "T", "R" };

	for ( int32_t b = 0; b < bones; b++ ) {

		for ( int32_t channel = 0; channel < 2; channel++ ) {

			int64_t node_id = fbx_curve_node_base + static_cast < int64_t > ( b ) * 2 + channel;
			int32_t node = fbx_add ( out, objects, "AnimationCurveNode" );
			base::list < double > values [ 3 ];

			for ( int32_t f = 0; f < frames; f++ ) {

				const bone_pose& pose = poses [ static_cast < size_t > ( f * bones + b ) ];
				double euler [ 3 ];

				fbx_euler_degrees ( pose.rotation, euler );

				for ( int32_t k = 0; k < 3; k++ )
					values [ k ].push ( channel == 0 ? static_cast < double > ( pose.position [ k ] ) : euler [ k ] );

			}

			fbx_prop ( out, node, 'L' ).integer = node_id;

			const wchar_t wide_name [ 2 ] = { static_cast < wchar_t > ( short_names [ channel ] [ 0 ] ), 0 };

			fbx_named_object ( out, node, wide_name, "AnimCurveNode" );
			fbx_string ( out, node, "" );

			int32_t node_props = fbx_add ( out, node, "Properties70" );

			for ( int32_t k = 0; k < 3; k++ )
				fbx_prop ( out, p70 ( node_props, axes [ k ], "Number", "", "A" ), 'D' ).real = values [ k ] [ 0 ];

			connect ( "OO", node_id, fbx_layer_id, nullptr );
			connect ( "OP", node_id, fbx_bone_base + b, channels [ channel ] );

			for ( int32_t k = 0; k < 3; k++ ) {

				int64_t curve_id = fbx_curve_base + ( static_cast < int64_t > ( b ) * 2 + channel ) * 3 + k;
				int32_t curve = fbx_add ( out, objects, "AnimationCurve" );
				fbx_property& key_values = fbx_prop ( out, fbx_add ( out, curve, "KeyValueFloat" ), 'f' );

				fbx_prop ( out, curve, 'L' ).integer = curve_id;
				fbx_named_object ( out, curve, L"", "AnimCurve" );
				fbx_string ( out, curve, "" );
				fbx_prop ( out, fbx_add ( out, curve, "Default" ), 'D' ).real = values [ k ] [ 0 ];
				fbx_prop ( out, fbx_add ( out, curve, "KeyVer" ), 'I' ).integer = 4009;
				fbx_prop ( out, fbx_add ( out, curve, "KeyTime" ), 'l' ).integers = times;
				key_values.reals = values [ k ];
				fbx_prop ( out, fbx_add ( out, curve, "KeyAttrFlags" ), 'i' ).integers.push ( 24840 );
				fbx_property& data = fbx_prop ( out, fbx_add ( out, curve, "KeyAttrDataFloat" ), 'f' );

				for ( int32_t z = 0; z < 4; z++ )
					data.reals.push ( 0.0 );

				fbx_prop ( out, fbx_add ( out, curve, "KeyAttrRefCount" ), 'i' ).integers.push ( frames );
				connect ( "OP", curve_id, node_id, axes [ k ] );

			}

		}

	}

}

float assets::fbx_curve_value ( const fbx_document& document, int32_t curve, double seconds, float fallback ) {

	int32_t times_node = fbx_child ( document, curve, "KeyTime" );
	int32_t values_node = fbx_child ( document, curve, "KeyValueFloat" );

	if ( times_node < 0 || values_node < 0 || document.nodes [ static_cast < size_t > ( times_node ) ].properties.empty ( ) || document.nodes [ static_cast < size_t > ( values_node ) ].properties.empty ( ) )
		return fallback;

	const base::list < int64_t >& times = document.nodes [ static_cast < size_t > ( times_node ) ].properties [ 0 ].integers;
	const base::list < double >& values = document.nodes [ static_cast < size_t > ( values_node ) ].properties [ 0 ].reals;
	int32_t count = base::min ( times.count ( ), values.count ( ) );

	if ( count <= 0 )
		return fallback;

	double at = seconds * static_cast < double > ( fbx_ktime_second );
	int32_t k = 0;

	while ( k + 1 < count && static_cast < double > ( times [ static_cast < size_t > ( k + 1 ) ] ) <= at )
		k++;

	if ( k + 1 >= count || static_cast < double > ( times [ static_cast < size_t > ( k ) ] ) >= at )
		return static_cast < float > ( values [ static_cast < size_t > ( k ) ] );

	double span = static_cast < double > ( times [ static_cast < size_t > ( k + 1 ) ] - times [ static_cast < size_t > ( k ) ] );
	double along = span > 0.0 ? ( at - static_cast < double > ( times [ static_cast < size_t > ( k ) ] ) ) / span : 0.0;

	return static_cast < float > ( values [ static_cast < size_t > ( k ) ] + ( values [ static_cast < size_t > ( k + 1 ) ] - values [ static_cast < size_t > ( k ) ] ) * along );

}

bool assets::read_fbx_motion ( const fbx_document& document, float step, key_motion& out, base::text& problem ) {

	out = key_motion ( );

	int32_t objects = fbx_child ( document, -1, "Objects" );
	int32_t connections = fbx_child ( document, -1, "Connections" );
	int32_t settings = fbx_child ( document, fbx_child ( document, -1, "GlobalSettings" ), "Properties70" );
	int32_t up_axis = 1;

	if ( objects < 0 || connections < 0 || step <= 0.0f ) {

		problem.set ( L"the file has no objects" );

		return false;

	}

	for ( int32_t i = 0; settings >= 0 && i < document.nodes [ static_cast < size_t > ( settings ) ].children.count ( ); i++ ) {

		const fbx_node& p = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( settings ) ].children [ static_cast < size_t > ( i ) ] ) ];

		if ( p.properties.count ( ) >= 5 && p.properties [ 0 ].type == 'S' && fbx_bytes_are ( p.properties [ 0 ].bytes, "UpAxis" ) )
			up_axis = static_cast < int32_t > ( p.properties [ 4 ].integer );

	}

	base::list < int32_t > bones;
	base::list < int64_t > ids;

	for ( int32_t object : document.nodes [ static_cast < size_t > ( objects ) ].children ) {

		const fbx_node& node = document.nodes [ static_cast < size_t > ( object ) ];

		if ( fbx_named ( node, "Model" ) && node.properties.count ( ) >= 3 && fbx_bytes_are ( node.properties [ 2 ].bytes, "LimbNode" ) ) {

			base::text name;

			fbx_object_name ( node, name );
			bones.push ( object );
			ids.push ( node.properties [ 0 ].integer );
			out.names.push ( name );

		}

	}

	if ( bones.empty ( ) ) {

		problem.set ( L"the file has no skeleton" );

		return false;

	}

	base::list < int32_t > curve_of;
	double duration = 0.0;

	curve_of.fill ( static_cast < size_t > ( bones.count ( ) ) * 6, -1 );

	for ( int32_t b = 0; b < bones.count ( ); b++ )
		out.parents.push ( -1 );

	for ( int32_t i = 0; i < document.nodes [ static_cast < size_t > ( connections ) ].children.count ( ); i++ ) {

		const fbx_node& c = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( connections ) ].children [ static_cast < size_t > ( i ) ] ) ];

		if ( c.properties.count ( ) < 3 )
			continue;

		for ( int32_t b = 0; b < ids.count ( ); b++ ) {

			if ( c.properties [ 1 ].integer == ids [ static_cast < size_t > ( b ) ] )
				for ( int32_t p = 0; p < ids.count ( ); p++ )
					if ( c.properties [ 2 ].integer == ids [ static_cast < size_t > ( p ) ] && p != b )
						out.parents [ static_cast < size_t > ( b ) ] = p;

			if ( c.properties.count ( ) < 4 || c.properties [ 2 ].integer != ids [ static_cast < size_t > ( b ) ] )
				continue;

			int32_t channel = fbx_bytes_are ( c.properties [ 3 ].bytes, "Lcl Translation" ) ? 0 : fbx_bytes_are ( c.properties [ 3 ].bytes, "Lcl Rotation" ) ? 1 : -1;
			int64_t curve_node = c.properties [ 1 ].integer;

			if ( channel < 0 )
				continue;

			for ( int32_t j = 0; j < document.nodes [ static_cast < size_t > ( connections ) ].children.count ( ); j++ ) {

				const fbx_node& d = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( connections ) ].children [ static_cast < size_t > ( j ) ] ) ];

				if ( d.properties.count ( ) < 4 || d.properties [ 2 ].integer != curve_node )
					continue;

				int32_t axis = fbx_bytes_are ( d.properties [ 3 ].bytes, "d|X" ) ? 0 : fbx_bytes_are ( d.properties [ 3 ].bytes, "d|Y" ) ? 1 : fbx_bytes_are ( d.properties [ 3 ].bytes, "d|Z" ) ? 2 : -1;
				int32_t curve = fbx_object ( document, d.properties [ 1 ].integer );

				if ( axis < 0 || curve < 0 )
					continue;

				curve_of [ static_cast < size_t > ( b * 6 + channel * 3 + axis ) ] = curve;

				int32_t times = fbx_child ( document, curve, "KeyTime" );

				if ( times >= 0 && !document.nodes [ static_cast < size_t > ( times ) ].properties.empty ( ) && !document.nodes [ static_cast < size_t > ( times ) ].properties [ 0 ].integers.empty ( ) ) {

					const base::list < int64_t >& keys = document.nodes [ static_cast < size_t > ( times ) ].properties [ 0 ].integers;

					duration = base::max ( duration, static_cast < double > ( keys [ static_cast < size_t > ( keys.count ( ) - 1 ) ] ) / static_cast < double > ( fbx_ktime_second ) );

				}

			}

		}

	}

	if ( duration <= 0.0 ) {

		problem.set ( L"the file has no animation curves on its bones" );

		return false;

	}

	out.frames = base::max ( 2, static_cast < int32_t > ( duration / static_cast < double > ( step ) + 1.5 ) );
	out.duration = static_cast < float > ( duration );
	out.animations = 1;

	for ( int32_t f = 0; f < out.frames; f++ ) {

		double seconds = static_cast < double > ( f ) * static_cast < double > ( step );

		for ( int32_t b = 0; b < bones.count ( ); b++ ) {

			float rest [ 6 ] = { };
			int32_t props = fbx_child ( document, bones [ static_cast < size_t > ( b ) ], "Properties70" );

			for ( int32_t i = 0; props >= 0 && i < document.nodes [ static_cast < size_t > ( props ) ].children.count ( ); i++ ) {

				const fbx_node& p = document.nodes [ static_cast < size_t > ( document.nodes [ static_cast < size_t > ( props ) ].children [ static_cast < size_t > ( i ) ] ) ];

				if ( p.properties.count ( ) < 7 || p.properties [ 0 ].type != 'S' )
					continue;

				int32_t channel = fbx_bytes_are ( p.properties [ 0 ].bytes, "Lcl Translation" ) ? 0 : fbx_bytes_are ( p.properties [ 0 ].bytes, "Lcl Rotation" ) ? 1 : -1;

				for ( int32_t k = 0; channel >= 0 && k < 3; k++ )
					rest [ channel * 3 + k ] = static_cast < float > ( p.properties [ static_cast < size_t > ( 4 + k ) ].real );

			}

			nm_transform& pose = out.poses.emplace ( );
			double euler [ 3 ];
			float t [ 3 ];

			for ( int32_t k = 0; k < 3; k++ ) {

				int32_t curve = curve_of [ static_cast < size_t > ( b * 6 + k ) ];
				int32_t turn = curve_of [ static_cast < size_t > ( b * 6 + 3 + k ) ];

				t [ k ] = curve >= 0 ? fbx_curve_value ( document, curve, seconds, rest [ k ] ) : rest [ k ];
				euler [ k ] = turn >= 0 ? fbx_curve_value ( document, turn, seconds, rest [ 3 + k ] ) : rest [ 3 + k ];

			}

			float q [ 4 ];

			fbx_quaternion_from_euler ( euler, q );

			if ( up_axis == 2 ) {

				pose.translation [ 0 ] = t [ 0 ];
				pose.translation [ 1 ] = t [ 2 ];
				pose.translation [ 2 ] = -t [ 1 ];
				pose.rotation [ 0 ] = q [ 0 ];
				pose.rotation [ 1 ] = q [ 2 ];
				pose.rotation [ 2 ] = -q [ 1 ];
				pose.rotation [ 3 ] = q [ 3 ];

			} else {

				for ( int32_t k = 0; k < 3; k++ )
					pose.translation [ k ] = t [ k ];

				for ( int32_t k = 0; k < 4; k++ )
					pose.rotation [ k ] = q [ k ];

			}

		}

	}

	return true;

}