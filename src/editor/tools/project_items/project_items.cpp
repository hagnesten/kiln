#include "editor/tools/project_items/project_items.h"
#include "editor/tools/project/project.h"
#include "editor/shared/disk/disk.h"
#include "assets/kv3/kv3.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/modifiers/stack/stack.h"
#include "assets/simulate/sim_table/sim_table.h"
#include "assets/shader_nodes/shader_nodes.h"
#include "assets/geometry_nodes/geometry_nodes.h"
#include "base/strings/strings.h"

void models::read_project_material ( const assets::kv3_tree& tree, int32_t item, pbr_material& made ) {

	const wchar_t* match = assets::tree_string ( tree, item, L"match" );

	made.match = base::text ( match ? match : L"" );
	read_project_vector ( tree, item, L"color", made.color, 3 );
	made.roughness = static_cast < float > ( assets::tree_number ( tree, item, L"roughness", 0.55 ) );
	made.metallic = static_cast < float > ( assets::tree_number ( tree, item, L"metallic", 0.0 ) );
	made.sheen = static_cast < float > ( assets::tree_number ( tree, item, L"sheen", 0.0 ) );
	read_project_vector ( tree, item, L"emission", made.emission, 3 );
	made.transmission = static_cast < float > ( assets::tree_number ( tree, item, L"transmission", 0.0 ) );
	made.ior = static_cast < float > ( assets::tree_number ( tree, item, L"ior", 1.45 ) );
	made.clearcoat = static_cast < float > ( assets::tree_number ( tree, item, L"clearcoat", 0.0 ) );
	made.clearcoat_roughness = static_cast < float > ( assets::tree_number ( tree, item, L"clearcoat_roughness", 0.05 ) );
	made.anisotropy = static_cast < float > ( assets::tree_number ( tree, item, L"anisotropy", 0.0 ) );
	made.subsurface = static_cast < float > ( assets::tree_number ( tree, item, L"subsurface", 0.0 ) );
	read_project_vector ( tree, item, L"subsurface_color", made.subsurface_color, 3 );
	made.subsurface_radius = static_cast < float > ( assets::tree_number ( tree, item, L"subsurface_radius", 0.0 ) );
	read_project_vector ( tree, item, L"subsurface_spread", made.subsurface_scale, 3 );
	made.priority = static_cast < float > ( assets::tree_number ( tree, item, L"priority", 0.0 ) );
	made.volume_density = static_cast < float > ( assets::tree_number ( tree, item, L"volume_density", 0.0 ) );
	read_project_vector ( tree, item, L"volume_color", made.volume_color, 3 );
	read_project_graph ( tree, item, L"shader_nodes", L"shader_links", made.shader, assets::shader_kinds, assets::shader_kind_count );

	const wchar_t* picture = assets::tree_string ( tree, item, L"shader_picture" );

	made.picture = base::text ( picture ? picture : L"" );

	const wchar_t* tags = assets::tree_string ( tree, item, L"tags" );

	made.tags = base::text ( tags ? tags : L"" );

}

void models::read_project_camera ( const assets::kv3_tree& tree, int32_t item, scene_camera& made ) {

	const wchar_t* name = assets::tree_string ( tree, item, L"name" );

	made.name = base::text ( name ? name : L"" );
	read_project_vector ( tree, item, L"eye", made.eye, 3 );
	read_project_vector ( tree, item, L"target", made.target, 3 );
	made.field = static_cast < float > ( assets::tree_number ( tree, item, L"field", 30.0 ) );
	read_project_links ( tree, item, made.links );
	read_project_library ( tree, item, made.library, made.library_name );

}

void models::read_project_light ( const assets::kv3_tree& tree, int32_t item, scene_light& made ) {

	const wchar_t* name = assets::tree_string ( tree, item, L"name" );

	made.name = base::text ( name ? name : L"" );
	read_project_vector ( tree, item, L"position", made.position, 3 );
	read_project_vector ( tree, item, L"target", made.target, 3 );
	read_project_vector ( tree, item, L"color", made.color, 3 );
	made.power = static_cast < float > ( assets::tree_number ( tree, item, L"power", 3.0 ) );
	made.size = static_cast < float > ( assets::tree_number ( tree, item, L"size", 10.0 ) );
	made.kind = static_cast < int32_t > ( assets::tree_number ( tree, item, L"kind", 0.0 ) );
	made.cone = static_cast < float > ( assets::tree_number ( tree, item, L"cone", 45.0 ) );
	made.blend = static_cast < float > ( assets::tree_number ( tree, item, L"blend", 0.2 ) );

	const wchar_t* linked = assets::tree_string ( tree, item, L"linked" );

	made.linked = base::text ( linked ? linked : L"" );
	made.exclude = assets::tree_number ( tree, item, L"exclude", 0.0 ) != 0.0;
	read_project_links ( tree, item, made.links );
	read_project_library ( tree, item, made.library, made.library_name );

}

void models::read_project_object ( const assets::kv3_tree& tree, int32_t item, scene_object& made ) {

	const wchar_t* name = assets::tree_string ( tree, item, L"name" );
	const wchar_t* source = assets::tree_string ( tree, item, L"path" );
	const wchar_t* shared = assets::tree_string ( tree, item, L"source" );
	const wchar_t* library = assets::tree_string ( tree, item, L"library" );
	const wchar_t* library_name = assets::tree_string ( tree, item, L"library_name" );

	made.name = base::text ( name ? name : L"" );
	made.path = base::text ( source ? source : L"" );
	read_project_vector ( tree, item, L"position", made.position, 3 );
	read_project_vector ( tree, item, L"turn", made.turn, 3 );
	made.scale = static_cast < float > ( assets::tree_number ( tree, item, L"scale", 1.0 ) );
	read_project_vector ( tree, item, L"color", made.color, 3 );
	made.roughness = static_cast < float > ( assets::tree_number ( tree, item, L"roughness", 0.6 ) );
	made.overrides = static_cast < int32_t > ( assets::tree_number ( tree, item, L"overrides", 0.0 ) );
	made.holdout = assets::tree_number ( tree, item, L"holdout", 0.0 ) != 0.0;
	made.catcher = assets::tree_number ( tree, item, L"catcher", 0.0 ) != 0.0;
	read_project_floats ( tree, item, L"positions", made.positions );
	read_project_floats ( tree, item, L"normals", made.normals );
	read_project_floats ( tree, item, L"uvs", made.uvs );
	read_project_indices ( tree, item, L"triangles", made.triangles );
	read_project_floats ( tree, item, L"edge_marks", made.edge_marks );

	int32_t cache_frames = static_cast < int32_t > ( assets::tree_number ( tree, item, L"cache_frames", 0.0 ) );

	if ( cache_frames > 0 ) {

		read_project_floats ( tree, item, L"cache", made.baked.data );

		if ( !made.positions.empty ( ) && made.baked.data.count ( ) == cache_frames * made.positions.count ( ) ) {

			made.baked.frames = cache_frames;
			made.baked.stride = made.positions.count ( );
			made.baked.serial = 1;

		} else
			made.baked.data.clear ( );

	}

	int32_t slots = assets::tree_child ( tree, item, L"slots" );

	for ( int32_t s = 0; slots >= 0 && s < tree.items [ static_cast < size_t > ( slots ) ].children.count ( ); s++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( slots ) ].children [ static_cast < size_t > ( s ) ];
		object_slot& slot = made.slots.emplace ( );
		const wchar_t* slot_name = assets::tree_string ( tree, entry, L"name" );

		slot.name = base::text ( slot_name ? slot_name : L"" );
		read_project_vector ( tree, entry, L"color", slot.color, 3 );
		slot.roughness = static_cast < float > ( assets::tree_number ( tree, entry, L"roughness", 0.6 ) );
		slot.metallic = static_cast < float > ( assets::tree_number ( tree, entry, L"metallic", 0.0 ) );

	}

	base::list < float > faces;

	read_project_floats ( tree, item, L"face_slots", faces );

	for ( float value : faces )
		made.face_slots.push ( static_cast < int32_t > ( value ) );
	made.source = base::text ( shared ? shared : L"" );
	made.library = base::text ( library ? library : L"" );
	made.library_name = base::text ( library_name ? library_name : L"" );
	read_project_links ( tree, item, made.links );
	read_project_graph ( tree, item, L"geometry_nodes", L"geometry_links", made.geometry, assets::geo_kinds, assets::geo_kind_count );

	int32_t stack = assets::tree_child ( tree, item, L"modifiers" );

	for ( int32_t m = 0; stack >= 0 && m < tree.items [ static_cast < size_t > ( stack ) ].children.count ( ); m++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( stack ) ].children [ static_cast < size_t > ( m ) ];
		int32_t kind = assets::find_modifier_kind ( assets::tree_string ( tree, entry, L"kind" ) );
		const wchar_t* aimed = assets::tree_string ( tree, entry, L"target" );

		if ( kind < 0 )
			continue;

		assets::modifier_spec& spec = made.modifiers.emplace ( );

		spec.kind = static_cast < assets::modifier_kind > ( kind );
		spec.enabled = assets::tree_number ( tree, entry, L"enabled", 1.0 ) != 0.0;
		read_project_vector ( tree, entry, L"values", spec.values, assets::modifier_value_count );
		spec.target = base::text ( aimed ? aimed : L"" );

	}

	int32_t simulated = assets::find_sim_kind ( assets::tree_string ( tree, item, L"simulation" ) );

	if ( simulated > 0 ) {

		made.sim.kind = static_cast < assets::sim_kind > ( simulated );

		for ( int32_t k = 0; k < assets::sim_value_count; k++ )
			made.sim.values [ k ] = assets::sim_infos [ simulated ].defaults [ k ];

		read_project_vector ( tree, item, L"simulation_values", made.sim.values, assets::sim_value_count );
		read_project_floats ( tree, item, L"simulation_pins", made.sim.pins );
		read_project_floats ( tree, item, L"simulation_groom", made.sim.groom );
		read_project_floats ( tree, item, L"simulation_trim", made.sim.trim );

	}

	int32_t generated = static_cast < int32_t > ( assets::tree_number ( tree, item, L"generator", 0.0 ) );

	if ( generated > 0 && generated < generator_kind_count ) {

		const wchar_t* generator_source = assets::tree_string ( tree, item, L"generator_source" );

		made.generator.kind = static_cast < generator_kind > ( generated );
		made.generator.source = base::text ( generator_source ? generator_source : L"" );
		read_project_vector ( tree, item, L"generator_values", made.generator.values, generator_value_count );
		read_project_floats ( tree, item, L"generator_points", made.generator.points );

		base::text* extras [ 4 ] = { &made.generator.profile, &made.generator.follow, &made.generator.fonts, &made.generator.letter_fonts };
		const wchar_t* extra_keys [ 4 ] = { L"generator_profile", L"generator_follow", L"generator_fonts", L"generator_letter_fonts" };

		for ( int32_t k = 0; k < 4; k++ ) {

			const wchar_t* value = assets::tree_string ( tree, item, extra_keys [ k ] );

			*extras [ k ] = base::text ( value ? value : L"" );

		}

	}

	int32_t shapes = assets::tree_child ( tree, item, L"shapes" );

	for ( int32_t s = 0; shapes >= 0 && s < tree.items [ static_cast < size_t > ( shapes ) ].children.count ( ); s++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( shapes ) ].children [ static_cast < size_t > ( s ) ];
		scene_shape& shape = made.shapes.emplace ( );
		const wchar_t* shape_name = assets::tree_string ( tree, entry, L"name" );

		shape.name = base::text ( shape_name ? shape_name : L"" );
		shape.weight = static_cast < float > ( assets::tree_number ( tree, entry, L"weight", 0.0 ) );
		read_project_floats ( tree, entry, L"positions", shape.positions );

	}

}

void models::read_project_empty ( const assets::kv3_tree& tree, int32_t item, scene_empty& made ) {

	const wchar_t* name = assets::tree_string ( tree, item, L"name" );

	made.name = base::text ( name ? name : L"" );
	read_project_vector ( tree, item, L"position", made.position, 3 );
	read_project_vector ( tree, item, L"turn", made.turn, 3 );
	made.scale = static_cast < float > ( assets::tree_number ( tree, item, L"scale", 1.0 ) );
	read_project_links ( tree, item, made.links );
	read_project_library ( tree, item, made.library, made.library_name );

	int32_t field = assets::find_field_kind ( assets::tree_string ( tree, item, L"field" ) );

	if ( field > 0 ) {

		made.field.kind = static_cast < assets::field_kind > ( field );
		made.field.strength = static_cast < float > ( assets::tree_number ( tree, item, L"field_strength", 300.0 ) );
		made.field.falloff = static_cast < float > ( assets::tree_number ( tree, item, L"field_falloff", 0.0 ) );

	}

}

void models::write_project_object ( assets::kv3_tree& out, int32_t objects, const scene_object& object ) {

	int32_t item = project_add ( out, objects, assets::kv3_kind::OBJECT, nullptr );
	bool linked = !object.library.empty ( );

	project_text ( out, item, L"name", object.name.get ( ) );
	project_text ( out, item, L"path", object.path.get ( ) );
	project_vector ( out, item, L"position", object.position, 3 );
	project_vector ( out, item, L"turn", object.turn, 3 );
	project_number ( out, item, L"scale", object.scale );
	project_links ( out, item, object.links );

	if ( object.holdout || object.catcher )
		project_number ( out, item, object.holdout ? L"holdout" : L"catcher", 1.0 );

	if ( linked ) {

		project_text ( out, item, L"library", object.library.get ( ) );
		project_text ( out, item, L"library_name", object.library_name.get ( ) ? object.library_name.get ( ) : L"" );

		if ( object.overrides )
			project_number ( out, item, L"overrides", static_cast < double > ( object.overrides ) );

	}

	if ( !linked || ( object.overrides & 1 ) ) {

		project_vector ( out, item, L"color", object.color, 3 );
		project_number ( out, item, L"roughness", object.roughness );

	}

	if ( !linked ) {

		project_floats ( out, item, L"positions", object.positions );
		project_floats ( out, item, L"normals", object.normals );
		project_floats ( out, item, L"uvs", object.uvs );
		project_indices ( out, item, L"triangles", object.triangles );
		project_text ( out, item, L"source", object.source.get ( ) );

		if ( object.sim.kind == assets::sim_kind::NONE && object.baked.frames > 0 && object.baked.stride == object.positions.count ( ) ) {

			project_number ( out, item, L"cache_frames", static_cast < double > ( object.baked.frames ) );
			project_floats ( out, item, L"cache", object.baked.data );

		}

		if ( !object.edge_marks.empty ( ) )
			project_floats ( out, item, L"edge_marks", object.edge_marks );

	}

	if ( !object.slots.empty ( ) && ( !linked || ( object.overrides & 2 ) ) ) {

		int32_t slots = project_add ( out, item, assets::kv3_kind::ARRAY, L"slots" );
		base::list < float > faces;

		for ( const object_slot& slot : object.slots ) {

			int32_t entry = project_add ( out, slots, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"name", slot.name.get ( ) );
			project_vector ( out, entry, L"color", slot.color, 3 );
			project_number ( out, entry, L"roughness", slot.roughness );
			project_number ( out, entry, L"metallic", slot.metallic );

		}

		for ( int32_t value : object.face_slots )
			faces.push ( static_cast < float > ( value ) );

		project_floats ( out, item, L"face_slots", faces );

	}

	if ( !linked && !assets::geo_is_plain ( object.geometry ) )
		write_project_graph ( out, item, L"geometry_nodes", L"geometry_links", object.geometry, assets::geo_kinds );

	int32_t stack = !linked || ( object.overrides & 4 ) ? project_add ( out, item, assets::kv3_kind::ARRAY, L"modifiers" ) : -1;

	for ( const assets::modifier_spec& spec : object.modifiers ) {

		if ( stack < 0 )
			break;

		int32_t entry = project_add ( out, stack, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, entry, L"kind", assets::modifier_infos [ static_cast < int32_t > ( spec.kind ) ].name );
		project_number ( out, entry, L"enabled", spec.enabled ? 1.0 : 0.0 );
		project_vector ( out, entry, L"values", spec.values, assets::modifier_value_count );
		project_text ( out, entry, L"target", spec.target.get ( ) );

	}

	if ( !linked && object.generator.kind != generator_kind::NONE ) {

		project_number ( out, item, L"generator", static_cast < double > ( object.generator.kind ) );
		project_text ( out, item, L"generator_source", object.generator.source.get ( ) ? object.generator.source.get ( ) : L"" );
		project_vector ( out, item, L"generator_values", object.generator.values, generator_value_count );
		project_floats ( out, item, L"generator_points", object.generator.points );

		const base::text* extras [ 4 ] = { &object.generator.profile, &object.generator.follow, &object.generator.fonts, &object.generator.letter_fonts };
		const wchar_t* extra_keys [ 4 ] = { L"generator_profile", L"generator_follow", L"generator_fonts", L"generator_letter_fonts" };

		for ( int32_t k = 0; k < 4; k++ )
			if ( !extras [ k ]->empty ( ) )
				project_text ( out, item, extra_keys [ k ], extras [ k ]->get ( ) );

	}

	if ( !object.shapes.empty ( ) && ( !linked || ( object.overrides & 16 ) ) ) {

		int32_t shapes = project_add ( out, item, assets::kv3_kind::ARRAY, L"shapes" );

		for ( const scene_shape& shape : object.shapes ) {

			int32_t entry = project_add ( out, shapes, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"name", shape.name.get ( ) );
			project_number ( out, entry, L"weight", shape.weight );
			project_floats ( out, entry, L"positions", shape.positions );

		}

	}

	if ( object.sim.kind != assets::sim_kind::NONE && ( !linked || ( object.overrides & 8 ) ) ) {

		project_text ( out, item, L"simulation", assets::sim_infos [ static_cast < int32_t > ( object.sim.kind ) ].name );
		project_vector ( out, item, L"simulation_values", object.sim.values, assets::sim_value_count );

		if ( !object.sim.pins.empty ( ) )
			project_floats ( out, item, L"simulation_pins", object.sim.pins );

		if ( !object.sim.groom.empty ( ) )
			project_floats ( out, item, L"simulation_groom", object.sim.groom );

		if ( !object.sim.trim.empty ( ) )
			project_floats ( out, item, L"simulation_trim", object.sim.trim );

	}

}

bool models::read_project_file ( const wchar_t* path, assets::kv3_tree& tree ) {

	base::list < uint8_t > bytes;
	assets::kv3_document document;
	base::writer native;

	if ( !path || !*path )
		return false;

	disk::native_path ( path, native );

	return disk::read_bytes_from_disk ( native.text ( ), bytes ) && assets::parse_kv3 ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), document ) && assets::tree_from_document ( document, tree ) && assets::tree_number ( tree, tree.root, L"kiln_project", 0.0 ) >= 1.0;

}

void models::write_project_graph ( assets::kv3_tree& tree, int32_t parent, const wchar_t* nodes_key, const wchar_t* links_key, const assets::node_graph& graph, const assets::node_kind_info* kinds ) {

	int32_t nodes = project_add ( tree, parent, assets::kv3_kind::ARRAY, nodes_key );
	base::list < float > links;

	for ( const assets::graph_node& item : graph.nodes ) {

		int32_t entry = project_add ( tree, nodes, assets::kv3_kind::OBJECT, nullptr );
		float place [ 2 ] = { item.x, item.y };

		project_text ( tree, entry, L"kind", kinds [ item.kind ].name );
		project_vector ( tree, entry, L"place", place, 2 );
		project_vector ( tree, entry, L"values", item.values, assets::node_value_count );

	}

	for ( const assets::graph_link& link : graph.links ) {

		links.push ( static_cast < float > ( link.from ) );
		links.push ( static_cast < float > ( link.to ) );
		links.push ( static_cast < float > ( link.socket ) );

	}

	project_floats ( tree, parent, links_key, links );

}

bool models::read_project_graph ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* nodes_key, const wchar_t* links_key, assets::node_graph& graph, const assets::node_kind_info* kinds, int32_t kind_count ) {

	int32_t list = assets::tree_child ( tree, parent, nodes_key );

	if ( list < 0 || tree.items [ static_cast < size_t > ( list ) ].children.empty ( ) )
		return false;

	base::list < float > links;

	graph = assets::node_graph ( );

	for ( int32_t item : tree.items [ static_cast < size_t > ( list ) ].children ) {

		int32_t kind = assets::graph_find_kind ( kinds, kind_count, assets::tree_string ( tree, item, L"kind" ) );
		float place [ 2 ] = { };

		read_project_vector ( tree, item, L"place", place, 2 );

		int32_t made = assets::graph_add ( graph, kinds, kind_count, kind < 0 ? 0 : kind, place [ 0 ], place [ 1 ] );

		if ( made >= 0 )
			read_project_vector ( tree, item, L"values", graph.nodes [ static_cast < size_t > ( made ) ].values, assets::node_value_count );

	}

	read_project_floats ( tree, parent, links_key, links );

	for ( int32_t l = 0; l + 2 < links.count ( ); l += 3 )
		assets::graph_connect ( graph, kinds, static_cast < int32_t > ( links [ static_cast < size_t > ( l ) ] ), static_cast < int32_t > ( links [ static_cast < size_t > ( l + 1 ) ] ), static_cast < int32_t > ( links [ static_cast < size_t > ( l + 2 ) ] ) );

	return true;

}

int32_t models::project_list_count ( const assets::kv3_tree& tree, const wchar_t* key ) {

	int32_t list = assets::tree_child ( tree, tree.root, key );

	return list >= 0 ? tree.items [ static_cast < size_t > ( list ) ].children.count ( ) : 0;

}

int32_t models::project_list_item ( const assets::kv3_tree& tree, const wchar_t* key, int32_t index ) {

	int32_t list = assets::tree_child ( tree, tree.root, key );

	return tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( index ) ];

}