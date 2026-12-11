#include "editor/tools/scene/scene.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "editor/tools/importer/importer.h"
#include "editor/tools/studio/studio.h"
#include "render/trace/bvh/bvh.h"
#include "base/math/math.h"
#include "base/strings/strings.h"

void models::turn_scene_point ( const float* turn, const float* in, float* out ) {

	float p [ 3 ] = { in [ 0 ], in [ 1 ], in [ 2 ] };

	for ( int32_t axis = 0; axis < 3; axis++ ) {

		if ( turn [ axis ] == 0.0f )
			continue;

		float sine = 0.0f;
		float cosine = 1.0f;

		math::sin_cos ( math::radians ( turn [ axis ] ), sine, cosine );

		int32_t a = ( axis + 1 ) % 3;
		int32_t b = ( axis + 2 ) % 3;
		float pa = p [ a ] * cosine - p [ b ] * sine;
		float pb = p [ a ] * sine + p [ b ] * cosine;

		p [ a ] = pa;
		p [ b ] = pb;

	}

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] = p [ k ];

}

void models::place_scene_point ( const scene_object& object, const float* in, float* out ) {

	float scaled [ 3 ] = { in [ 0 ] * object.scale, in [ 1 ] * object.scale, in [ 2 ] * object.scale };

	turn_scene_point ( object.turn, scaled, out );

	for ( int32_t k = 0; k < 3; k++ )
		out [ k ] += object.position [ k ];

}

void models::append_scene_object ( assets::model_mesh& display, const assets::mod_mesh& object, const scene_matrix& world, const wchar_t* material, const base::list < object_slot >* slots ) {

	uint32_t first_vertex = static_cast < uint32_t > ( display.vertices.count ( ) );
	uint32_t first_index = static_cast < uint32_t > ( display.indices.count ( ) );
	int32_t count = object.positions.count ( ) / 3;
	float no_turn [ 3 ] = { };

	for ( int32_t v = 0; v < count; v++ ) {

		assets::model_vertex made;
		const float* normal = object.normals.count ( ) == count * 3 ? object.normals.data ( ) + v * 3 : no_turn;
		float placed [ 3 ] = { };
		float turned [ 3 ] = { };

		matrix_point ( world, object.positions.data ( ) + v * 3, placed );
		matrix_vector ( world, normal, turned );

		float length = math::sqrt ( turned [ 0 ] * turned [ 0 ] + turned [ 1 ] * turned [ 1 ] + turned [ 2 ] * turned [ 2 ] );
		float unit [ 3 ] = { 0.0f, 0.0f, 1.0f };

		for ( int32_t k = 0; length > 1e-12f && k < 3; k++ )
			unit [ k ] = turned [ k ] / length;

		made.position [ 0 ] = placed [ 0 ];
		made.position [ 1 ] = placed [ 2 ];
		made.position [ 2 ] = -placed [ 1 ];
		made.normal [ 0 ] = unit [ 0 ];
		made.normal [ 1 ] = unit [ 2 ];
		made.normal [ 2 ] = -unit [ 1 ];

		if ( object.uvs.count ( ) == count * 2 ) {

			made.uv [ 0 ] = object.uvs [ static_cast < size_t > ( v * 2 ) ];
			made.uv [ 1 ] = object.uvs [ static_cast < size_t > ( v * 2 + 1 ) ];

		}

		made.weights [ 0 ] = 1.0f;
		display.vertices.push ( made );

	}

	bool split = slots && !slots->empty ( ) && object.face_slots.count ( ) == object.triangles.count ( ) / 3;
	int32_t groups = split ? slots->count ( ) + 1 : 1;

	for ( int32_t group = 0; group < groups; group++ ) {

		uint32_t start = static_cast < uint32_t > ( display.indices.count ( ) );

		for ( int32_t t = 0; t + 2 < object.triangles.count ( ); t += 3 ) {

			if ( split ) {

				int32_t slot = object.face_slots [ static_cast < size_t > ( t / 3 ) ];

				if ( slot < 0 || slot > slots->count ( ) )
					slot = 0;

				if ( slot != group )
					continue;

			}

			bool valid = true;

			for ( int32_t k = 0; k < 3; k++ )
				valid = valid && object.triangles [ static_cast < size_t > ( t + k ) ] < static_cast < uint32_t > ( count );

			for ( int32_t k = 0; valid && k < 3; k++ )
				display.indices.push ( object.triangles [ static_cast < size_t > ( t + k ) ] + first_vertex );

		}

		if ( split && group > 0 && display.indices.count ( ) == static_cast < int32_t > ( start ) )
			continue;

		assets::model_part& part = display.parts.emplace ( );
		base::writer name;

		name.add ( material );

		if ( group > 0 )
			name.add ( L"/" ).add ( ( *slots ) [ static_cast < size_t > ( group - 1 ) ].name.get ( ) );

		part.first_index = group == 0 ? first_index : start;
		part.index_count = static_cast < uint32_t > ( display.indices.count ( ) ) - part.first_index;
		part.material = base::text ( name.text ( ) );
		part.lod_mask = ~0u;
		part.group_mask = ~0ull;

	}

}

void models::catmull_rom ( const float* a, const float* b, const float* c, const float* d, float t, int32_t count, float* out ) {

	float t2 = t * t;
	float t3 = t2 * t;

	for ( int32_t k = 0; k < count; k++ )
		out [ k ] = 0.5f * ( 2.0f * b [ k ] + ( -a [ k ] + c [ k ] ) * t + ( 2.0f * a [ k ] - 5.0f * b [ k ] + 4.0f * c [ k ] - d [ k ] ) * t2 + ( -a [ k ] + 3.0f * b [ k ] - 3.0f * c [ k ] + d [ k ] ) * t3 );

}

int32_t models::find_scene_name ( const wchar_t* name, const base::list < scene_camera >& cameras ) {

	for ( int32_t i = 0; name && i < cameras.count ( ); i++ )
		if ( base::same_text ( cameras [ static_cast < size_t > ( i ) ].name.get ( ), name ) )
			return i;

	return -1;

}

bool models::editor::model_material_set ( const wchar_t* op, const pbr_material& value, base::writer& note ) {

	if ( op && base::same_text ( op, L"clear" ) ) {

		model_pbr.clear ( );
		note.add ( L"Materials cleared" );

		return true;

	}

	if ( op && base::same_text ( op, L"list" ) ) {

		note.add ( L"Materials " ).number ( model_pbr.count ( ) );

		for ( const pbr_material& item : model_pbr )
			note.add ( L"\n" ).add ( item.match.get ( ) ).add ( L" color " ).fixed ( item.color [ 0 ], 3 ).add ( L" " ).fixed ( item.color [ 1 ], 3 ).add ( L" " ).fixed ( item.color [ 2 ], 3 ).add ( L" roughness " ).fixed ( item.roughness, 2 ).add ( L" metallic " ).fixed ( item.metallic, 2 ).add ( L" emission " ).fixed ( item.emission [ 0 ], 2 ).add ( L" " ).fixed ( item.emission [ 1 ], 2 ).add ( L" " ).fixed ( item.emission [ 2 ], 2 );

		return true;

	}

	if ( value.match.empty ( ) || model_pbr.count ( ) >= scene_item_limit ) {

		note.add ( L"Give the part of a material name to match." );

		return false;

	}

	for ( pbr_material& item : model_pbr )
		if ( base::same_text ( item.match.get ( ), value.match.get ( ) ) ) {

			assets::node_graph kept = item.shader;

			item = value;

			if ( value.shader.nodes.empty ( ) )
				item.shader = kept;

			note.add ( L"Material " ).add ( value.match.get ( ) ).add ( L" updated" );
			redraw ( 2 );

			return true;

		}

	model_pbr.push ( value );
	note.add ( L"Material " ).add ( value.match.get ( ) ).add ( L" set: roughness " ).fixed ( value.roughness, 2 ).add ( L", metallic " ).fixed ( value.metallic, 2 );
	redraw ( 2 );

	return true;

}

bool models::editor::model_scene_camera ( const wchar_t* op, const scene_camera& value, base::writer& note ) {

	int32_t found = find_scene_name ( value.name.get ( ), model_cameras );

	if ( op && base::same_text ( op, L"clear" ) ) {

		model_cameras.clear ( );
		note.add ( L"Cameras cleared" );

		return true;

	}

	if ( op && base::same_text ( op, L"list" ) ) {

		note.add ( L"Cameras " ).number ( model_cameras.count ( ) );

		for ( const scene_camera& item : model_cameras )
			note.add ( L"\n" ).add ( item.name.get ( ) ).add ( L" eye " ).fixed ( item.eye [ 0 ], 2 ).add ( L" " ).fixed ( item.eye [ 1 ], 2 ).add ( L" " ).fixed ( item.eye [ 2 ], 2 ).add ( L" target " ).fixed ( item.target [ 0 ], 2 ).add ( L" " ).fixed ( item.target [ 1 ], 2 ).add ( L" " ).fixed ( item.target [ 2 ], 2 ).add ( L" field " ).fixed ( item.field, 1 );

		return true;

	}

	if ( op && base::same_text ( op, L"remove" ) ) {

		if ( found < 0 ) {

			note.add ( L"No camera named " ).add ( value.name.get ( ) );

			return false;

		}

		model_cameras.remove_at ( static_cast < size_t > ( found ) );
		note.add ( L"Camera removed" );

		return true;

	}

	if ( value.name.empty ( ) || ( found < 0 && model_cameras.count ( ) >= scene_item_limit ) || !( value.field > 1.0f && value.field < 170.0f ) ) {

		note.add ( L"A camera needs a name, an eye and a target in model units, and a field of view in degrees." );

		return false;

	}

	if ( found >= 0 && model_cameras [ static_cast < size_t > ( found ) ].links.locked ) {

		note.add ( L"Camera " ).add ( value.name.get ( ) ).add ( L" is locked." );

		return false;

	}

	if ( found >= 0 ) {

		scene_links kept = model_cameras [ static_cast < size_t > ( found ) ].links;

		model_cameras [ static_cast < size_t > ( found ) ] = value;
		model_cameras [ static_cast < size_t > ( found ) ].links = kept;

	} else
		model_cameras.push ( value );

	model_overlay_pick = -2;

	note.add ( L"Camera " ).add ( value.name.get ( ) ).add ( found >= 0 ? L" moved" : L" added" );

	return true;

}

bool models::editor::model_scene_light ( const wchar_t* op, const scene_light& value, base::writer& note ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < model_lights.count ( ); i++ )
		if ( base::same_text ( model_lights [ static_cast < size_t > ( i ) ].name.get ( ), value.name.get ( ) ) )
			found = i;

	if ( op && base::same_text ( op, L"clear" ) ) {

		model_lights.clear ( );
		note.add ( L"Lights cleared" );

		return true;

	}

	if ( op && base::same_text ( op, L"list" ) ) {

		note.add ( L"Lights " ).number ( model_lights.count ( ) );

		for ( const scene_light& item : model_lights )
			note.add ( L"\n" ).add ( item.name.get ( ) ).add ( L" " ).add ( item.kind == 1 ? L"point" : item.kind == 2 ? L"spot" : item.kind == 3 ? L"sun" : item.kind == 4 ? L"disk" : L"area" ).add ( L" at " ).fixed ( item.position [ 0 ], 2 ).add ( L" " ).fixed ( item.position [ 1 ], 2 ).add ( L" " ).fixed ( item.position [ 2 ], 2 ).add ( L" power " ).fixed ( item.power, 2 ).add ( L" size " ).fixed ( item.size, 2 );

		return true;

	}

	if ( op && base::same_text ( op, L"remove" ) ) {

		if ( found < 0 ) {

			note.add ( L"No light named " ).add ( value.name.get ( ) );

			return false;

		}

		model_lights.remove_at ( static_cast < size_t > ( found ) );
		note.add ( L"Light removed" );

		return true;

	}

	if ( value.name.empty ( ) || ( found < 0 && model_lights.count ( ) >= scene_item_limit ) || !( value.power > 0.0f ) || !( value.size > 0.0f ) ) {

		note.add ( L"A light needs a name, a position and target in model units, a power above 0 and a size above 0." );

		return false;

	}

	if ( found >= 0 && model_lights [ static_cast < size_t > ( found ) ].links.locked ) {

		note.add ( L"Light " ).add ( value.name.get ( ) ).add ( L" is locked." );

		return false;

	}

	if ( found >= 0 ) {

		scene_links kept = model_lights [ static_cast < size_t > ( found ) ].links;

		model_lights [ static_cast < size_t > ( found ) ] = value;
		model_lights [ static_cast < size_t > ( found ) ].links = kept;

	} else
		model_lights.push ( value );

	model_overlay_pick = -2;

	note.add ( L"Light " ).add ( value.name.get ( ) ).add ( found >= 0 ? L" moved" : L" added" );

	return true;

}

bool models::editor::model_scene_object ( const wchar_t* op, const scene_object& value, base::writer& note ) {

	int32_t found = -1;

	for ( int32_t i = 0; i < model_objects.count ( ); i++ )
		if ( base::same_text ( model_objects [ static_cast < size_t > ( i ) ].name.get ( ), value.name.get ( ) ) )
			found = i;

	if ( op && base::same_text ( op, L"clear" ) ) {

		model_objects.clear ( );
		model_object_material_base = -1;
		model_scene_revision++;
		note.add ( L"Objects cleared" );
		redraw ( 2 );

		return true;

	}

	if ( op && base::same_text ( op, L"list" ) ) {

		note.add ( L"Objects " ).number ( model_objects.count ( ) );

		for ( const scene_object& item : model_objects )
			note.add ( L"\n" ).add ( item.name.get ( ) ).add ( L" from " ).add ( item.path.get ( ) ).add ( L", " ).number ( item.triangles.count ( ) / 3 ).add ( L" triangles at " ).fixed ( item.position [ 0 ], 2 ).add ( L" " ).fixed ( item.position [ 1 ], 2 ).add ( L" " ).fixed ( item.position [ 2 ], 2 );

		return true;

	}

	if ( op && base::same_text ( op, L"remove" ) ) {

		if ( found < 0 ) {

			note.add ( L"No object named " ).add ( value.name.get ( ) );

			return false;

		}

		if ( model_objects [ static_cast < size_t > ( found ) ].links.locked ) {

			note.add ( L"Object " ).add ( value.name.get ( ) ).add ( L" is locked." );

			return false;

		}

		model_objects.remove_at ( static_cast < size_t > ( found ) );
		model_scene_revision++;
		note.add ( L"Object removed" );
		redraw ( 2 );

		return true;

	}

	if ( op && base::same_text ( op, L"move" ) ) {

		if ( found < 0 ) {

			note.add ( L"No object named " ).add ( value.name.get ( ) );

			return false;

		}

		scene_object& item = model_objects [ static_cast < size_t > ( found ) ];

		if ( item.links.locked ) {

			note.add ( L"Object " ).add ( value.name.get ( ) ).add ( L" is locked." );

			return false;

		}

		for ( int32_t k = 0; k < 3; k++ ) {

			item.position [ k ] = value.position [ k ];
			item.turn [ k ] = value.turn [ k ];
			item.color [ k ] = value.color [ k ];

		}

		item.scale = value.scale;
		item.roughness = value.roughness;
		model_scene_revision++;
		note.add ( L"Object " ).add ( value.name.get ( ) ).add ( L" moved" );
		redraw ( 2 );

		return true;

	}

	if ( value.name.empty ( ) || value.path.empty ( ) || ( found < 0 && model_objects.count ( ) >= scene_item_limit ) || !( value.scale > 0.0f ) ) {

		note.add ( L"An object needs a name, a .glb, .gltf, .fbx, .obj, .smd or .dmx path and a scale above 0." );

		return false;

	}

	assets::import_mesh source;
	base::text problem;

	if ( !read_import_file ( value.path.get ( ), source, problem ) ) {

		note.add ( L"The object could not be read: " ).add ( problem.get ( ) ? problem.get ( ) : L"unknown file" );

		return false;

	}

	scene_object made = value;
	int32_t count = source.positions.count ( ) / 3;

	made.positions = source.positions;
	made.triangles = source.triangles;
	made.uvs = source.uvs.count ( ) == count * 2 ? source.uvs : base::list < float > ( );
	made.normals = source.normals.count ( ) == count * 3 ? source.normals : base::list < float > ( );

	if ( made.normals.empty ( ) ) {

		made.normals.fill ( static_cast < size_t > ( count ) * 3, 0.0f );

		for ( int32_t t = 0; t + 2 < made.triangles.count ( ); t += 3 ) {

			uint32_t index [ 3 ] = { made.triangles [ static_cast < size_t > ( t ) ], made.triangles [ static_cast < size_t > ( t + 1 ) ], made.triangles [ static_cast < size_t > ( t + 2 ) ] };

			if ( index [ 0 ] >= static_cast < uint32_t > ( count ) || index [ 1 ] >= static_cast < uint32_t > ( count ) || index [ 2 ] >= static_cast < uint32_t > ( count ) )
				continue;

			const float* a = made.positions.data ( ) + index [ 0 ] * 3;
			const float* b = made.positions.data ( ) + index [ 1 ] * 3;
			const float* c = made.positions.data ( ) + index [ 2 ] * 3;
			math::vec3 face = math::cross ( math::vec3 ( b [ 0 ] - a [ 0 ], b [ 1 ] - a [ 1 ], b [ 2 ] - a [ 2 ] ), math::vec3 ( c [ 0 ] - a [ 0 ], c [ 1 ] - a [ 1 ], c [ 2 ] - a [ 2 ] ) );

			for ( uint32_t corner : index ) {

				made.normals [ corner * 3 ] += face.x;
				made.normals [ corner * 3 + 1 ] += face.y;
				made.normals [ corner * 3 + 2 ] += face.z;

			}

		}

	}

	if ( found >= 0 ) {

		made.links = model_objects [ static_cast < size_t > ( found ) ].links;
		model_objects [ static_cast < size_t > ( found ) ] = static_cast < scene_object&& > ( made );

	} else
		model_objects.push ( static_cast < scene_object&& > ( made ) );

	model_scene_revision++;
	note.add ( L"Object " ).add ( value.name.get ( ) ).add ( L" placed: " ).number ( count ).add ( L" vertices, " ).number ( source.triangles.count ( ) / 3 ).add ( L" triangles" );
	redraw ( 2 );

	return true;

}

void models::editor::model_trace_objects ( render::trace_scene& scene ) {

	scene.volumes.clear ( );

	for ( int32_t o = 0; o < model_objects.count ( ) && model_object_material_base >= 0; o++ ) {

		if ( !scene_shown ( model_objects [ static_cast < size_t > ( o ) ].links ) )
			continue;

		assets::mod_mesh plain;
		bool smoky = sim_trace_volume ( o, scene );

		if ( smoky )
			sim_plain_mesh ( o, plain );

		const assets::mod_mesh& object = smoky ? plain : scene_mesh ( o );
		uint32_t first = static_cast < uint32_t > ( scene.positions.count ( ) / 3 );
		int32_t count = object.positions.count ( ) / 3;
		bool textured = object.uvs.count ( ) == count * 2;
		bool shaded = object.normals.count ( ) == count * 3;
		scene_matrix world;

		scene_world ( scene_ref { scene_kind::OBJECT, o }, world );

		for ( int32_t v = 0; v < count; v++ ) {

			float placed [ 3 ];
			float turned [ 3 ];
			float raw [ 3 ] = { 0.0f, 0.0f, 1.0f };

			if ( shaded )
				matrix_vector ( world, object.normals.data ( ) + static_cast < size_t > ( v ) * 3, raw );

			float length = math::sqrt ( raw [ 0 ] * raw [ 0 ] + raw [ 1 ] * raw [ 1 ] + raw [ 2 ] * raw [ 2 ] );

			for ( int32_t k = 0; k < 3; k++ )
				turned [ k ] = length > 1e-12f ? raw [ k ] / length : ( k == 2 ? 1.0f : 0.0f );

			matrix_point ( world, object.positions.data ( ) + static_cast < size_t > ( v ) * 3, placed );

			for ( int32_t k = 0; k < 3; k++ ) {

				scene.positions.push ( placed [ k ] );
				scene.normals.push ( turned [ k ] );

			}

			scene.uvs.push ( textured ? object.uvs [ static_cast < size_t > ( v ) * 2 ] : 0.0f );
			scene.uvs.push ( textured ? object.uvs [ static_cast < size_t > ( v ) * 2 + 1 ] : 0.0f );

		}

		for ( int32_t t = 0; t + 2 < object.triangles.count ( ); t += 3 ) {

			uint32_t a = object.triangles [ static_cast < size_t > ( t ) ];
			uint32_t b = object.triangles [ static_cast < size_t > ( t + 1 ) ];
			uint32_t c = object.triangles [ static_cast < size_t > ( t + 2 ) ];

			if ( a >= static_cast < uint32_t > ( count ) || b >= static_cast < uint32_t > ( count ) || c >= static_cast < uint32_t > ( count ) || a == b || b == c || a == c )
				continue;

			int32_t slot = 0;
			int32_t slot_count = scene_geometry ( model_objects [ static_cast < size_t > ( o ) ] )->slots.count ( );

			if ( object.face_slots.count ( ) == object.triangles.count ( ) / 3 )
				slot = object.face_slots [ static_cast < size_t > ( t / 3 ) ];

			if ( slot < 0 || slot > slot_count )
				slot = 0;

			scene.indices.push ( first + a );
			scene.indices.push ( first + b );
			scene.indices.push ( first + c );
			scene.triangle_materials.push ( ( o < model_object_material_first.count ( ) ? model_object_material_first [ static_cast < size_t > ( o ) ] : model_object_material_base + o ) + slot );

		}

	}

}

bool models::editor::model_camera_at ( const studio_request& request, int32_t frame, int32_t frames, render::trace_camera& camera ) {

	base::list < int32_t > stops;

	if ( !request.camera_path.empty ( ) ) {

		base::writer word;

		for ( const wchar_t* at = request.camera_path.get ( ); ; at++ ) {

			if ( !*at || *at == L',' || *at == L' ' || *at == L';' ) {

				int32_t found = word.size ( ) ? find_scene_name ( word.text ( ), model_cameras ) : -1;

				if ( found >= 0 )
					stops.push ( found );

				word.clear ( );

				if ( !*at )
					break;

				continue;

			}

			word.add ( *at );

		}

	} else if ( !request.camera.empty ( ) ) {

		int32_t found = find_scene_name ( request.camera.get ( ), model_cameras );

		if ( found >= 0 )
			stops.push ( found );

	}

	if ( stops.empty ( ) )
		return false;

	float t = frames > 1 ? static_cast < float > ( frame ) / static_cast < float > ( frames - 1 ) : 0.0f;
	float along = t * static_cast < float > ( stops.count ( ) - 1 );
	int32_t segment = base::clamp ( static_cast < int32_t > ( math::floor ( along ) ), 0, base::max ( stops.count ( ) - 2, 0 ) );
	float local = stops.count ( ) > 1 ? along - static_cast < float > ( segment ) : 0.0f;
	base::list < scene_camera > placed;

	for ( int32_t found : stops ) {

		scene_camera& made = placed.emplace ( );
		scene_matrix world;

		made = model_cameras [ static_cast < size_t > ( found ) ];
		scene_world ( scene_ref { scene_kind::CAMERA, found }, world );
		matrix_point ( world, made.eye, made.eye );
		matrix_point ( world, made.target, made.target );

	}

	auto stop = [ & ] ( int32_t index ) -> const scene_camera& {

		return placed [ static_cast < size_t > ( base::clamp ( index, 0, placed.count ( ) - 1 ) ) ];

	};

	const scene_camera& a = stop ( segment - 1 );
	const scene_camera& b = stop ( segment );
	const scene_camera& c = stop ( segment + 1 );
	const scene_camera& d = stop ( segment + 2 );
	float fields [ 4 ] = { a.field, b.field, c.field, d.field };
	float field = 0.0f;

	camera = render::trace_camera ( );
	catmull_rom ( a.eye, b.eye, c.eye, d.eye, local, 3, camera.eye );
	catmull_rom ( a.target, b.target, c.target, d.target, local, 3, camera.target );
	catmull_rom ( fields, fields + 1, fields + 2, fields + 3, local, 1, &field );
	camera.field = math::radians ( base::clamp ( field, 5.0f, 120.0f ) );

	return true;

}

void models::editor::light_link_targets ( const scene_light& light, render::trace_light& made ) {

	made.linked.clear ( );
	made.exclude = light.exclude;

	if ( light.linked.empty ( ) )
		return;

	for ( const wchar_t* at = light.linked.get ( ); *at; ) {

		wchar_t piece [ 128 ] = { };
		int32_t n = 0;

		while ( *at == L',' || *at == L' ' || *at == L'|' )
			at++;

		while ( *at && *at != L',' && *at != L'|' && n < 127 )
			piece [ n++ ] = *at++;

		while ( n > 0 && piece [ n - 1 ] == L' ' )
			piece [ --n ] = 0;

		if ( !n )
			continue;

		if ( base::same_text ( piece, L"model" ) )
			made.linked.push ( -1 );
		else if ( base::same_text ( piece, L"floor" ) )
			made.linked.push ( -2 );
		else {

			scene_ref found = scene_find ( piece );

			if ( found.kind == scene_kind::OBJECT )
				made.linked.push ( found.index );
			else
				made.linked.push ( -1000 );

		}

	}

}

void models::editor::model_scene_lights ( const studio_request& request, render::trace_scene& scene ) {

	if ( request.lights <= 0 || model_lights.empty ( ) )
		return;

	if ( request.lights == 1 )
		scene.lights.clear ( );

	for ( int32_t l = 0; l < model_lights.count ( ); l++ ) {

		const scene_light& light = model_lights [ static_cast < size_t > ( l ) ];
		scene_matrix world;
		float position [ 3 ];
		float target [ 3 ];

		if ( !scene_shown ( light.links ) )
			continue;

		scene_world ( scene_ref { scene_kind::LIGHT, l }, world );
		matrix_point ( world, light.position, position );
		matrix_point ( world, light.target, target );

		if ( light.kind <= 0 ) {

			int32_t before = scene.lights.count ( );

			studio_light ( scene, target, position, light.size, light.size, light.color, light.power );

			for ( int32_t i = before; i < scene.lights.count ( ); i++ )
				light_link_targets ( light, scene.lights [ static_cast < size_t > ( i ) ] );

			continue;

		}

		render::trace_light& made = scene.lights.emplace ( );

		light_link_targets ( light, made );
		float gap [ 3 ] = { target [ 0 ] - position [ 0 ], target [ 1 ] - position [ 1 ], target [ 2 ] - position [ 2 ] };
		float distance_squared = gap [ 0 ] * gap [ 0 ] + gap [ 1 ] * gap [ 1 ] + gap [ 2 ] * gap [ 2 ];
		float length = math::sqrt ( distance_squared );
		float scale = light.power;

		made.kind = light.kind == 1 ? render::light_kind::POINT : light.kind == 2 ? render::light_kind::SPOT : light.kind == 3 ? render::light_kind::SUN : render::light_kind::DISK;

		for ( int32_t k = 0; k < 3; k++ ) {

			made.position [ k ] = position [ k ];
			made.direction [ k ] = length > 1e-6f ? gap [ k ] / length : ( k == 2 ? -1.0f : 0.0f );

		}

		if ( made.kind == render::light_kind::POINT || made.kind == render::light_kind::SPOT ) {

			made.radius = light.size * 0.5f;
			scale = light.power * distance_squared;

		} else if ( made.kind == render::light_kind::SUN )
			made.radius = math::radians ( light.size );
		else {

			made.radius = light.size * 0.5f;
			scale = light.power * distance_squared / base::max ( 3.14159265f * made.radius * made.radius, 1e-4f );

		}

		made.cone = math::radians ( base::clamp ( light.cone, 1.0f, 179.0f ) );
		made.blend = light.blend;

		for ( int32_t k = 0; k < 3; k++ )
			made.radiance [ k ] = light.color [ k ] * scale;

	}

}