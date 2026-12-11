#include "editor/tools/modifiers/modifiers.h"
#include "editor/tools/scene_nodes/scene_nodes.h"
#include "assets/modifiers/basic/basic.h"
#include "assets/geometry_nodes/geometry_nodes.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"

void models::hash_bytes ( uint64_t& hash, const void* data, size_t size ) {

	const uint8_t* bytes = static_cast < const uint8_t* > ( data );

	for ( size_t i = 0; i < size; i++ ) {

		hash ^= bytes [ i ];
		hash *= 0x100000001B3ull;

	}

}

void models::geometry_mesh ( const scene_object& object, assets::mod_mesh& out ) {

	out.positions = object.positions;
	out.uvs = object.uvs;
	out.triangles = object.triangles;
	out.normals = object.normals;

	bool shaped = false;

	for ( const scene_shape& shape : object.shapes ) {

		if ( shape.weight == 0.0f || shape.positions.count ( ) != object.positions.count ( ) )
			continue;

		for ( int32_t k = 0; k < out.positions.count ( ); k++ )
			out.positions [ static_cast < size_t > ( k ) ] += ( shape.positions [ static_cast < size_t > ( k ) ] - object.positions [ static_cast < size_t > ( k ) ] ) * shape.weight;

		shaped = true;

	}

	if ( shaped )
		out.normals.clear ( );

}

void models::transform_mod_mesh ( assets::mod_mesh& mesh, const scene_matrix& matrix ) {

	for ( int32_t v = 0; v + 2 < mesh.positions.count ( ); v += 3 )
		matrix_point ( matrix, mesh.positions.data ( ) + v, mesh.positions.data ( ) + v );

}

void models::editor::modifier_inputs ( int32_t object, base::list < assets::modifier_input >& out, uint64_t& key ) {

	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	scene_matrix world;
	scene_matrix inverse;

	out.clear ( );
	scene_world ( scene_ref { scene_kind::OBJECT, object }, world );
	matrix_invert ( world, inverse );

	for ( const assets::modifier_spec& spec : item.modifiers ) {

		assets::modifier_input& input = out.emplace ( );

		hash_bytes ( key, &spec.kind, sizeof ( spec.kind ) );
		hash_bytes ( key, &spec.enabled, sizeof ( spec.enabled ) );
		hash_bytes ( key, spec.values, sizeof ( spec.values ) );
		hash_bytes ( key, spec.target.get ( ), static_cast < size_t > ( spec.target.size ( ) ) * sizeof ( wchar_t ) );

		if ( !spec.enabled )
			continue;

		if ( spec.kind == assets::modifier_kind::BOOLEAN || spec.kind == assets::modifier_kind::SHRINKWRAP ) {

			scene_ref target = scene_find ( spec.target.get ( ) );

			if ( target.kind != scene_kind::OBJECT || target.index == object )
				continue;

			scene_matrix target_world;
			scene_matrix into;

			scene_world ( target, target_world );
			matrix_multiply ( inverse, target_world, into );
			geometry_mesh ( *scene_geometry ( model_objects [ static_cast < size_t > ( target.index ) ] ), input.target );
			transform_mod_mesh ( input.target, into );
			input.has_target = true;
			hash_bytes ( key, into.m, sizeof ( into.m ) );
			hash_bytes ( key, input.target.positions.data ( ), static_cast < size_t > ( base::min ( input.target.positions.count ( ), 3072 ) ) * sizeof ( float ) );

		} else if ( spec.kind == assets::modifier_kind::CURVE || spec.kind == assets::modifier_kind::LATTICE ) {

			const wchar_t* at = spec.target.get ( );

			while ( at && *at ) {

				wchar_t name [ 128 ] = { };
				int32_t n = 0;

				while ( *at == L' ' || *at == L',' )
					at++;

				while ( *at && *at != L',' && n < 127 )
					name [ n++ ] = *at++;

				while ( n > 0 && name [ n - 1 ] == L' ' )
					name [ --n ] = 0;

				scene_ref empty = scene_find ( name );

				if ( empty.kind == scene_kind::NONE )
					continue;

				scene_matrix empty_world;
				float origin [ 3 ] = { };

				scene_world ( empty, empty_world );

				if ( empty.kind == scene_kind::LIGHT )
					matrix_point ( empty_world, model_lights [ static_cast < size_t > ( empty.index ) ].position, origin );
				else if ( empty.kind == scene_kind::CAMERA )
					matrix_point ( empty_world, model_cameras [ static_cast < size_t > ( empty.index ) ].eye, origin );
				else
					matrix_point ( empty_world, origin, origin );

				matrix_point ( inverse, origin, origin );

				for ( int32_t k = 0; k < 3; k++ )
					input.points.push ( origin [ k ] );

			}

			hash_bytes ( key, input.points.data ( ), static_cast < size_t > ( input.points.count ( ) ) * sizeof ( float ) );

		} else if ( spec.kind == assets::modifier_kind::ARMATURE ) {

			int32_t bone = -1;

			for ( int32_t b = 0; b < model_mesh.bones.count ( ) && bone < 0; b++ )
				if ( base::same_text ( model_mesh.bones [ static_cast < size_t > ( b ) ].name.get ( ), spec.target.get ( ) ) )
					bone = b;

			if ( bone < 0 )
				continue;

			scene_matrix bind;
			scene_matrix posed;
			scene_matrix unbind;
			scene_matrix delta_view;
			scene_matrix delta;
			scene_matrix local;

			matrix_from_columns ( model_mesh.bones [ static_cast < size_t > ( bone ) ].world, bind );
			matrix_from_columns ( bone_world ( bone ), posed );

			if ( !matrix_invert ( bind, unbind ) )
				continue;

			matrix_multiply ( posed, unbind, delta_view );
			matrix_view_to_source ( delta_view, delta );
			matrix_multiply ( delta, world, local );
			matrix_multiply ( inverse, local, local );

			for ( int32_t k = 0; k < 12; k++ )
				input.matrix [ k ] = local.m [ k ];

			input.has_matrix = true;
			hash_bytes ( key, input.matrix, sizeof ( input.matrix ) );

		}

	}

}

const assets::mod_mesh& models::editor::scene_mesh ( int32_t object ) {

	if ( model_object_caches.count ( ) != model_objects.count ( ) )
		model_object_caches.resize ( static_cast < size_t > ( model_objects.count ( ) ) );

	object_cache& cache = model_object_caches [ static_cast < size_t > ( object ) ];
	const scene_object& item = model_objects [ static_cast < size_t > ( object ) ];
	const scene_object* owner = scene_geometry ( item );
	base::list < assets::modifier_input > inputs;
	uint64_t key = 0xCBF29CE484222325ull;

	hash_bytes ( key, item.name.get ( ), static_cast < size_t > ( item.name.size ( ) ) * sizeof ( wchar_t ) );
	hash_bytes ( key, owner->name.get ( ), static_cast < size_t > ( owner->name.size ( ) ) * sizeof ( wchar_t ) );

	int32_t counts [ 2 ] = { owner->positions.count ( ), owner->triangles.count ( ) };

	hash_bytes ( key, counts, sizeof ( counts ) );

	for ( const scene_shape& shape : owner->shapes )
		hash_bytes ( key, &shape.weight, sizeof ( shape.weight ) );

	if ( item.generator.kind != generator_kind::NONE )
		generator_mesh ( object, cache.mesh, &key );
	hash_bytes ( key, owner->positions.data ( ), static_cast < size_t > ( base::min ( owner->positions.count ( ), 3072 ) ) * sizeof ( float ) );
	hash_bytes ( key, owner->edge_marks.data ( ), static_cast < size_t > ( owner->edge_marks.count ( ) ) * sizeof ( float ) );
	hash_bytes ( key, owner->face_slots.data ( ), static_cast < size_t > ( owner->face_slots.count ( ) ) * sizeof ( int32_t ) );
	modifier_inputs ( object, inputs, key );

	for ( const assets::graph_node& node : item.geometry.nodes )
		hash_bytes ( key, &node, sizeof ( node ) );

	for ( const assets::graph_link& link : item.geometry.links )
		hash_bytes ( key, &link, sizeof ( link ) );

	if ( item.sim.kind != assets::sim_kind::NONE || item.baked.frames > 0 ) {

		int32_t sim_key [ 4 ] = { static_cast < int32_t > ( item.sim.kind ), item.baked.serial, item.baked.frames > 0 ? model_sim_frame : -1, 0 };

		hash_bytes ( key, sim_key, sizeof ( sim_key ) );
		hash_bytes ( key, item.sim.values, sizeof ( item.sim.values ) );

	}

	if ( cache.valid && cache.key == key )
		return cache.mesh;

	if ( item.generator.kind != generator_kind::NONE ) {

		cache.mesh = assets::mod_mesh ( );
		generator_mesh ( object, cache.mesh, nullptr );

	} else
		geometry_mesh ( *owner, cache.mesh );

	cache.mesh.edge_marks = owner->edge_marks;
	cache.mesh.face_slots.clear ( );

	if ( owner->face_slots.count ( ) == cache.mesh.triangles.count ( ) / 3 )
		cache.mesh.face_slots = owner->face_slots;

	cache.problem = base::text ( L"" );

	if ( !assets::geo_is_plain ( item.geometry ) ) {

		assets::mod_mesh built;

		if ( cache.mesh.normals.count ( ) != cache.mesh.positions.count ( ) )
			assets::mesh_normals ( cache.mesh );

		if ( assets::geo_evaluate ( item.geometry, cache.mesh, built, cache.problem ) )
			cache.mesh = static_cast < assets::mod_mesh&& > ( built );

	}

	if ( !item.modifiers.empty ( ) )
		assets::evaluate_stack ( cache.mesh, item.modifiers, inputs, cache.problem );
	else if ( cache.mesh.normals.count ( ) != cache.mesh.positions.count ( ) )
		assets::mesh_normals ( cache.mesh );

	if ( item.sim.kind != assets::sim_kind::NONE || item.baked.frames > 0 )
		sim_apply_mesh ( object, cache.mesh );

	cache.key = key;
	cache.valid = true;

	return cache.mesh;

}

bool models::editor::model_modifier ( const wchar_t* op, const wchar_t* object, const wchar_t* kind, const wchar_t* values, const wchar_t* target, int32_t index, base::writer& note ) {

	const wchar_t* verb = op && *op ? op : L"list";
	scene_ref ref = scene_find ( object );

	if ( base::same_text ( verb, L"kinds" ) ) {

		note.add ( L"Modifiers:" );

		for ( const assets::modifier_info& info : assets::modifier_infos )
			note.add ( L"\n" ).add ( info.name ).add ( L": " ).add ( info.about );

		return true;

	}

	if ( ref.kind != scene_kind::OBJECT ) {

		note.add ( L"Modifiers go on mesh objects. Give an object name." );

		return false;

	}

	scene_object& item = model_objects [ static_cast < size_t > ( ref.index ) ];
	int32_t count = item.modifiers.count ( );

	if ( base::same_text ( verb, L"list" ) ) {

		note.add ( item.name.get ( ) ).add ( L" has " ).number ( count ).add ( count == 1 ? L" modifier" : L" modifiers" );

		for ( int32_t m = 0; m < count; m++ ) {

			const assets::modifier_spec& spec = item.modifiers [ static_cast < size_t > ( m ) ];
			const assets::modifier_info& info = assets::modifier_infos [ static_cast < int32_t > ( spec.kind ) ];

			note.add ( L"\n" ).number ( m ).add ( L" " ).add ( info.name ).add ( spec.enabled ? L"" : L" (off)" );

			for ( int32_t k = 0; k < assets::modifier_value_count; k++ )
				if ( info.fields [ k ] )
					note.add ( L", " ).add ( info.fields [ k ] ).add ( L" " ).fixed ( spec.values [ k ], 3 );

			if ( !spec.target.empty ( ) )
				note.add ( L", target " ).add ( spec.target.get ( ) );

		}

		const assets::mod_mesh& result = scene_mesh ( ref.index );

		note.add ( L"\nResult: " ).number ( result.positions.count ( ) / 3 ).add ( L" vertices, " ).number ( result.triangles.count ( ) / 3 ).add ( L" triangles" );

		if ( !model_object_caches [ static_cast < size_t > ( ref.index ) ].problem.empty ( ) )
			note.add ( L"\nSkipped " ).add ( model_object_caches [ static_cast < size_t > ( ref.index ) ].problem.get ( ) );

		return true;

	}

	if ( item.links.locked ) {

		note.add ( item.name.get ( ) ).add ( L" is locked." );

		return false;

	}

	if ( base::same_text ( verb, L"add" ) ) {

		int32_t found = assets::find_modifier_kind ( kind );

		if ( found < 0 || count >= assets::modifier_stack_limit ) {

			note.add ( found < 0 ? L"Unknown modifier. Use op kinds to list them." : L"This object has as many modifiers as it can hold." );

			return false;

		}

		assets::modifier_spec spec;
		float given [ assets::modifier_value_count ] = { };
		int32_t read = 0;

		spec.kind = static_cast < assets::modifier_kind > ( found );

		for ( int32_t k = 0; k < assets::modifier_value_count; k++ )
			spec.values [ k ] = assets::modifier_infos [ found ].defaults [ k ];

		for ( const wchar_t* at = values ? values : L""; *at && read < assets::modifier_value_count; ) {

			wchar_t piece [ 48 ] = { };
			int32_t n = 0;
			double number = 0.0;

			while ( *at == L' ' || *at == L',' )
				at++;

			while ( *at && *at != L' ' && *at != L',' && n < 47 )
				piece [ n++ ] = *at++;

			if ( n && base::parse_real ( piece, number ) )
				given [ read++ ] = static_cast < float > ( number );

		}

		for ( int32_t k = 0; k < read; k++ )
			spec.values [ k ] = given [ k ];

		spec.target = base::text ( target ? target : L"" );
		item.modifiers.push ( spec );
		model_scene_revision++;
		note.add ( L"Added " ).add ( assets::modifier_infos [ found ].name ).add ( L" to " ).add ( item.name.get ( ) );

		const assets::mod_mesh& result = scene_mesh ( ref.index );

		note.add ( L": " ).number ( result.triangles.count ( ) / 3 ).add ( L" triangles" );

		if ( !model_object_caches [ static_cast < size_t > ( ref.index ) ].problem.empty ( ) )
			note.add ( L". Skipped " ).add ( model_object_caches [ static_cast < size_t > ( ref.index ) ].problem.get ( ) );

		return true;

	}

	if ( base::same_text ( verb, L"clear" ) ) {

		item.modifiers.clear ( );
		model_scene_revision++;
		note.add ( L"Removed every modifier from " ).add ( item.name.get ( ) );

		return true;

	}

	if ( index < 0 || index >= count ) {

		note.add ( L"Give the modifier's index, from 0 to " ).number ( base::max ( count - 1, 0 ) ).add ( L"." );

		return false;

	}

	assets::modifier_spec& spec = item.modifiers [ static_cast < size_t > ( index ) ];

	if ( base::same_text ( verb, L"remove" ) )
		item.modifiers.remove_at ( static_cast < size_t > ( index ) );
	else if ( base::same_text ( verb, L"enable" ) || base::same_text ( verb, L"disable" ) )
		spec.enabled = base::same_text ( verb, L"enable" );
	else if ( base::same_text ( verb, L"up" ) || base::same_text ( verb, L"down" ) ) {

		int32_t other = index + ( base::same_text ( verb, L"up" ) ? -1 : 1 );

		if ( other < 0 || other >= count ) {

			note.add ( L"It is already at that end of the stack." );

			return false;

		}

		base::swap ( item.modifiers [ static_cast < size_t > ( index ) ], item.modifiers [ static_cast < size_t > ( other ) ] );

	} else if ( base::same_text ( verb, L"set" ) ) {

		int32_t read = 0;

		for ( const wchar_t* at = values ? values : L""; *at && read < assets::modifier_value_count; ) {

			wchar_t piece [ 48 ] = { };
			int32_t n = 0;
			double number = 0.0;

			while ( *at == L' ' || *at == L',' )
				at++;

			while ( *at && *at != L' ' && *at != L',' && n < 47 )
				piece [ n++ ] = *at++;

			if ( n && base::parse_real ( piece, number ) )
				spec.values [ read++ ] = static_cast < float > ( number );

		}

		if ( target && *target )
			spec.target = base::text ( target );

	} else if ( base::same_text ( verb, L"apply" ) ) {

		base::list < assets::modifier_spec > kept;
		base::list < assets::modifier_spec > applied;
		base::list < assets::modifier_input > inputs;
		uint64_t key = 0;
		assets::mod_mesh baked;
		base::text problem;

		modifier_inputs ( ref.index, inputs, key );

		for ( int32_t m = 0; m < count; m++ )
			( m <= index ? applied : kept ).push ( item.modifiers [ static_cast < size_t > ( m ) ] );

		geometry_mesh ( *scene_geometry ( item ), baked );
		assets::evaluate_stack ( baked, applied, inputs, problem );
		item.positions = baked.positions;
		item.normals = baked.normals;
		item.uvs = baked.uvs;
		item.triangles = baked.triangles;
		item.source = base::text ( L"" );
		item.modifiers = kept;

	} else {

		note.add ( L"Modifier ops: kinds, list, add, set, enable, disable, up, down, remove, apply, clear." );

		return false;

	}

	model_scene_revision++;
	note.add ( item.name.get ( ) ).add ( L": " ).add ( verb ).add ( L" done, " ).number ( item.modifiers.count ( ) ).add ( L" modifiers left" );

	return true;

}