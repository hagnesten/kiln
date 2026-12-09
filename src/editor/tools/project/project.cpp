#include "editor/tools/project/project.h"
#include "editor/tools/paint/paint.h"
#include "editor/tools/game_clips/game_clips.h"
#include "editor/shared/disk/disk.h"
#include "assets/kv3/kv3.h"
#include "assets/kv3_writer/kv3_writer.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/nm_build/nm_build.h"
#include "assets/modifiers/stack/stack.h"
#include "assets/simulate/sim_table/sim_table.h"
#include "editor/tools/scene_anim/scene_anim.h"
#include "base/strings/strings.h"

int32_t models::project_add ( assets::kv3_tree& tree, int32_t parent, assets::kv3_kind kind, const wchar_t* key ) {

	return assets::tree_add ( tree, parent, -1, kind, key );

}

void models::project_number ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, double value ) {

	assets::tree_set_number ( tree, project_add ( tree, parent, assets::kv3_kind::REAL, key ), value );

}

void models::project_text ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const wchar_t* value ) {

	assets::tree_set_string ( tree, project_add ( tree, parent, assets::kv3_kind::STRING, key ), value ? value : L"" );

}

void models::project_vector ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const float* values, int32_t count ) {

	int32_t list = project_add ( tree, parent, assets::kv3_kind::ARRAY, key );

	for ( int32_t k = 0; k < count; k++ )
		assets::tree_set_number ( tree, project_add ( tree, list, assets::kv3_kind::REAL, nullptr ), static_cast < double > ( values [ k ] ) );

}

void models::project_floats ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const base::list < float >& values ) {

	base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( project_add ( tree, parent, assets::kv3_kind::BLOB, key ) ) ].blob;

	blob.resize ( values.size ( ) * 4 );

	for ( size_t i = 0; i < values.size ( ); i++ )
		for ( int32_t b = 0; b < 4; b++ )
			blob [ i * 4 + static_cast < size_t > ( b ) ] = reinterpret_cast < const uint8_t* > ( &values [ i ] ) [ b ];

}

void models::project_bytes ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const base::list < uint8_t >& values ) {

	tree.items [ static_cast < size_t > ( project_add ( tree, parent, assets::kv3_kind::BLOB, key ) ) ].blob = values;

}

void models::project_indices ( assets::kv3_tree& tree, int32_t parent, const wchar_t* key, const base::list < uint32_t >& values ) {

	base::list < uint8_t >& blob = tree.items [ static_cast < size_t > ( project_add ( tree, parent, assets::kv3_kind::BLOB, key ) ) ].blob;

	blob.resize ( values.size ( ) * 4 );

	for ( size_t i = 0; i < values.size ( ); i++ )
		for ( int32_t b = 0; b < 4; b++ )
			blob [ i * 4 + static_cast < size_t > ( b ) ] = static_cast < uint8_t > ( values [ i ] >> ( b * 8 ) );

}

void models::read_project_vector ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key, float* out, int32_t count ) {

	int32_t list = assets::tree_child ( tree, parent, key );

	for ( int32_t k = 0; list >= 0 && k < count && k < tree.items [ static_cast < size_t > ( list ) ].children.count ( ); k++ ) {

		const assets::kv3_item& item = tree.items [ static_cast < size_t > ( tree.items [ static_cast < size_t > ( list ) ].children [ static_cast < size_t > ( k ) ] ) ];

		out [ k ] = static_cast < float > ( item.kind == assets::kv3_kind::REAL ? item.real : static_cast < double > ( item.integer ) );

	}

}

const base::list < uint8_t >* models::read_project_bytes ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key ) {

	int32_t item = assets::tree_child ( tree, parent, key );

	return item >= 0 && tree.items [ static_cast < size_t > ( item ) ].kind == assets::kv3_kind::BLOB ? &tree.items [ static_cast < size_t > ( item ) ].blob : nullptr;

}

void models::read_project_floats ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key, base::list < float >& out ) {

	out.clear ( );

	const base::list < uint8_t >* blob = read_project_bytes ( tree, parent, key );

	if ( !blob )
		return;

	out.resize ( blob->size ( ) / 4 );

	for ( size_t i = 0; i < out.size ( ); i++ )
		for ( int32_t b = 0; b < 4; b++ )
			reinterpret_cast < uint8_t* > ( &out [ i ] ) [ b ] = ( *blob ) [ i * 4 + static_cast < size_t > ( b ) ];

}

void models::read_project_indices ( const assets::kv3_tree& tree, int32_t parent, const wchar_t* key, base::list < uint32_t >& out ) {

	out.clear ( );

	const base::list < uint8_t >* blob = read_project_bytes ( tree, parent, key );

	if ( !blob )
		return;

	out.resize ( blob->size ( ) / 4 );

	for ( size_t i = 0; i < out.size ( ); i++ ) {

		uint32_t value = 0;

		for ( int32_t b = 0; b < 4; b++ )
			value |= static_cast < uint32_t > ( ( *blob ) [ i * 4 + static_cast < size_t > ( b ) ] ) << ( b * 8 );

		out [ i ] = value;

	}

}

void models::project_links ( assets::kv3_tree& tree, int32_t parent, const scene_links& links ) {

	project_text ( tree, parent, L"parent", links.parent.get ( ) );
	project_text ( tree, parent, L"collection", links.collection.get ( ) );
	project_number ( tree, parent, L"hidden", links.hidden ? 1.0 : 0.0 );
	project_number ( tree, parent, L"locked", links.locked ? 1.0 : 0.0 );

}

void models::read_project_links ( const assets::kv3_tree& tree, int32_t parent, scene_links& links ) {

	const wchar_t* above = assets::tree_string ( tree, parent, L"parent" );
	const wchar_t* group = assets::tree_string ( tree, parent, L"collection" );

	links.parent = base::text ( above ? above : L"" );
	links.collection = base::text ( group ? group : L"" );
	links.hidden = assets::tree_number ( tree, parent, L"hidden", 0.0 ) != 0.0;
	links.locked = assets::tree_number ( tree, parent, L"locked", 0.0 ) != 0.0;

}

bool models::build_project_tree ( editor& owner, assets::kv3_tree& out, base::text& problem ) {

	base::writer empty;

	empty.add ( assets::kv3_text_header ).add ( L"\n{\n}\n" );

	if ( !assets::parse_kv3_writer ( empty, out, problem ) )
		return false;

	int32_t root = out.root;
	base::list < uint8_t > model_bytes;

	if ( !assets::save_editable_doc ( owner.model, model_bytes ) ) {

		problem = base::text ( L"the model could not be written" );

		return false;

	}

	project_number ( out, root, L"kiln_project", project_version );
	project_text ( out, root, L"game_path", owner.model.path.get ( ) );
	project_bytes ( out, root, L"model", model_bytes );

	int32_t canvases = project_add ( out, root, assets::kv3_kind::ARRAY, L"canvases" );

	for ( const assets::paint_canvas& canvas : owner.model_canvases ) {

		int32_t item = project_add ( out, canvases, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"material", canvas.material.get ( ) );
		project_number ( out, item, L"size", canvas.size );
		project_floats ( out, item, L"color", canvas.color );
		project_floats ( out, item, L"base", canvas.base );
		project_floats ( out, item, L"mask", canvas.mask );
		project_floats ( out, item, L"height", canvas.height );
		project_bytes ( out, item, L"detail", canvas.detail );

	}

	int32_t materials = project_add ( out, root, assets::kv3_kind::ARRAY, L"materials" );

	for ( const pbr_material& material : owner.model_pbr ) {

		int32_t item = project_add ( out, materials, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"match", material.match.get ( ) );
		project_vector ( out, item, L"color", material.color, 3 );
		project_number ( out, item, L"roughness", material.roughness );
		project_number ( out, item, L"metallic", material.metallic );
		project_number ( out, item, L"sheen", material.sheen );
		project_vector ( out, item, L"emission", material.emission, 3 );
		project_number ( out, item, L"transmission", material.transmission );
		project_number ( out, item, L"ior", material.ior );
		project_number ( out, item, L"clearcoat", material.clearcoat );
		project_number ( out, item, L"clearcoat_roughness", material.clearcoat_roughness );
		project_number ( out, item, L"anisotropy", material.anisotropy );
		project_number ( out, item, L"subsurface", material.subsurface );
		project_vector ( out, item, L"subsurface_color", material.subsurface_color, 3 );

	}

	int32_t cameras = project_add ( out, root, assets::kv3_kind::ARRAY, L"cameras" );

	for ( const scene_camera& camera : owner.model_cameras ) {

		int32_t item = project_add ( out, cameras, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"name", camera.name.get ( ) );
		project_vector ( out, item, L"eye", camera.eye, 3 );
		project_vector ( out, item, L"target", camera.target, 3 );
		project_number ( out, item, L"field", camera.field );
		project_links ( out, item, camera.links );

	}

	int32_t lights = project_add ( out, root, assets::kv3_kind::ARRAY, L"lights" );

	for ( const scene_light& light : owner.model_lights ) {

		int32_t item = project_add ( out, lights, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"name", light.name.get ( ) );
		project_vector ( out, item, L"position", light.position, 3 );
		project_vector ( out, item, L"target", light.target, 3 );
		project_vector ( out, item, L"color", light.color, 3 );
		project_number ( out, item, L"power", light.power );
		project_number ( out, item, L"size", light.size );
		project_number ( out, item, L"kind", static_cast < double > ( light.kind ) );
		project_number ( out, item, L"cone", light.cone );
		project_number ( out, item, L"blend", light.blend );
		project_links ( out, item, light.links );

	}

	int32_t objects = project_add ( out, root, assets::kv3_kind::ARRAY, L"objects" );

	for ( const scene_object& object : owner.model_objects ) {

		int32_t item = project_add ( out, objects, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"name", object.name.get ( ) );
		project_text ( out, item, L"path", object.path.get ( ) );
		project_vector ( out, item, L"position", object.position, 3 );
		project_vector ( out, item, L"turn", object.turn, 3 );
		project_number ( out, item, L"scale", object.scale );
		project_vector ( out, item, L"color", object.color, 3 );
		project_number ( out, item, L"roughness", object.roughness );
		project_floats ( out, item, L"positions", object.positions );
		project_floats ( out, item, L"normals", object.normals );
		project_floats ( out, item, L"uvs", object.uvs );
		project_indices ( out, item, L"triangles", object.triangles );
		project_text ( out, item, L"source", object.source.get ( ) );
		project_links ( out, item, object.links );

		int32_t stack = project_add ( out, item, assets::kv3_kind::ARRAY, L"modifiers" );

		for ( const assets::modifier_spec& spec : object.modifiers ) {

			int32_t entry = project_add ( out, stack, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"kind", assets::modifier_infos [ static_cast < int32_t > ( spec.kind ) ].name );
			project_number ( out, entry, L"enabled", spec.enabled ? 1.0 : 0.0 );
			project_vector ( out, entry, L"values", spec.values, assets::modifier_value_count );
			project_text ( out, entry, L"target", spec.target.get ( ) );

		}

		if ( object.generator.kind != generator_kind::NONE ) {

			project_number ( out, item, L"generator", static_cast < double > ( object.generator.kind ) );
			project_text ( out, item, L"generator_source", object.generator.source.get ( ) ? object.generator.source.get ( ) : L"" );
			project_vector ( out, item, L"generator_values", object.generator.values, generator_value_count );
			project_floats ( out, item, L"generator_points", object.generator.points );

		}

		if ( !object.shapes.empty ( ) ) {

			int32_t shapes = project_add ( out, item, assets::kv3_kind::ARRAY, L"shapes" );

			for ( const scene_shape& shape : object.shapes ) {

				int32_t entry = project_add ( out, shapes, assets::kv3_kind::OBJECT, nullptr );

				project_text ( out, entry, L"name", shape.name.get ( ) );
				project_number ( out, entry, L"weight", shape.weight );
				project_floats ( out, entry, L"positions", shape.positions );

			}

		}

		if ( object.sim.kind != assets::sim_kind::NONE ) {

			project_text ( out, item, L"simulation", assets::sim_infos [ static_cast < int32_t > ( object.sim.kind ) ].name );
			project_vector ( out, item, L"simulation_values", object.sim.values, assets::sim_value_count );

		}

	}

	int32_t empties = project_add ( out, root, assets::kv3_kind::ARRAY, L"empties" );

	for ( const scene_empty& empty : owner.model_empties ) {

		int32_t item = project_add ( out, empties, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"name", empty.name.get ( ) );
		project_vector ( out, item, L"position", empty.position, 3 );
		project_vector ( out, item, L"turn", empty.turn, 3 );
		project_number ( out, item, L"scale", empty.scale );
		project_links ( out, item, empty.links );

		if ( empty.field.kind != assets::field_kind::NONE ) {

			project_text ( out, item, L"field", assets::field_names [ static_cast < int32_t > ( empty.field.kind ) ] );
			project_number ( out, item, L"field_strength", empty.field.strength );
			project_number ( out, item, L"field_falloff", empty.field.falloff );

		}

	}

	if ( owner.scene_animated ( ) || !owner.model_strips.empty ( ) || !owner.model_markers.empty ( ) ) {

		int32_t animation = project_add ( out, root, assets::kv3_kind::OBJECT, L"animation" );
		float range [ 3 ] = { static_cast < float > ( owner.model_scene_start ), static_cast < float > ( owner.model_scene_end ), owner.model_scene_fps };
		int32_t channels = project_add ( out, animation, assets::kv3_kind::ARRAY, L"channels" );

		project_vector ( out, animation, L"range", range, 3 );

		for ( const scene_channel& channel : owner.model_channels ) {

			int32_t item = project_add ( out, channels, assets::kv3_kind::OBJECT, nullptr );
			base::list < float > keys;
			float curve_settings [ 3 ] = { static_cast < float > ( channel.curve.extend ), channel.curve.noise_amount, channel.curve.noise_scale };

			for ( const assets::curve_key& key : channel.curve.keys ) {

				keys.push ( key.frame );
				keys.push ( key.value );
				keys.push ( static_cast < float > ( key.shape ) );
				keys.push ( key.in_slope );
				keys.push ( key.out_slope );
				keys.push ( key.free_handles ? 1.0f : 0.0f );

			}

			project_text ( out, item, L"owner", channel.owner.get ( ) );
			project_text ( out, item, L"property", channel.property.get ( ) );
			project_text ( out, item, L"action", channel.action.get ( ) ? channel.action.get ( ) : L"" );
			project_text ( out, item, L"driver", channel.driver.get ( ) ? channel.driver.get ( ) : L"" );
			project_number ( out, item, L"muted", channel.muted ? 1.0 : 0.0 );
			project_vector ( out, item, L"curve", curve_settings, 3 );
			project_floats ( out, item, L"keys", keys );

		}

		int32_t constraints = project_add ( out, animation, assets::kv3_kind::ARRAY, L"constraints" );

		for ( const scene_constraint& constraint : owner.model_constraints ) {

			int32_t item = project_add ( out, constraints, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, item, L"owner", constraint.owner.get ( ) );
			project_text ( out, item, L"kind", constraint_kind_names [ static_cast < int32_t > ( constraint.kind ) ] );
			project_text ( out, item, L"target", constraint.target.get ( ) ? constraint.target.get ( ) : L"" );
			project_vector ( out, item, L"values", constraint.values, constraint_value_count );
			project_number ( out, item, L"influence", constraint.influence );
			project_number ( out, item, L"enabled", constraint.enabled ? 1.0 : 0.0 );

		}

		int32_t strips = project_add ( out, animation, assets::kv3_kind::ARRAY, L"strips" );

		for ( const scene_strip& strip : owner.model_strips ) {

			int32_t item = project_add ( out, strips, assets::kv3_kind::OBJECT, nullptr );
			float numbers [ 6 ] = { strip.start, strip.scale, static_cast < float > ( strip.repeat ), strip.influence, strip.add ? 1.0f : 0.0f, strip.muted ? 1.0f : 0.0f };

			project_text ( out, item, L"action", strip.action.get ( ) );
			project_vector ( out, item, L"settings", numbers, 6 );

		}

		int32_t markers = project_add ( out, animation, assets::kv3_kind::ARRAY, L"markers" );

		for ( const scene_marker& marker : owner.model_markers ) {

			int32_t item = project_add ( out, markers, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, item, L"name", marker.name.get ( ) );
			project_number ( out, item, L"frame", marker.frame );

		}

	}

	if ( owner.model_game_active && owner.model_game_part >= 0 ) {

		base::list < uint8_t > clip_bytes;

		if ( assets::save_editable_doc ( owner.model_game_doc, clip_bytes ) ) {

			int32_t clip = project_add ( out, root, assets::kv3_kind::OBJECT, L"clip" );

			project_text ( out, clip, L"path", owner.model_game_path.get ( ) );
			project_number ( out, clip, L"part", owner.model_game_part );
			project_bytes ( out, clip, L"data", clip_bytes );

			base::list < uint8_t > skeleton_bytes;

			if ( owner.model_native_skeleton_set && assets::save_editable_doc ( owner.model_native_skeleton_doc, skeleton_bytes ) )
				project_bytes ( out, clip, L"skeleton", skeleton_bytes );

		}

	}

	return true;

}

bool models::editor::model_project_save ( const wchar_t* path, base::writer& note ) {

	if ( !model_open || !path || !*path || !base::ends_with_folded ( path, L".kiln" ) ) {

		note.add ( L"Open a model and give a path ending in .kiln." );

		return false;

	}

	assets::kv3_tree tree;
	base::list < uint8_t > bytes;
	base::text problem;
	base::writer native;

	if ( !build_project_tree ( *this, tree, problem ) || !assets::kv3_write_binary ( tree, true, bytes ) ) {

		note.add ( L"The project could not be written: " ).add ( problem.get ( ) ? problem.get ( ) : L"KV3 failed" );

		return false;

	}

	disk::native_path ( path, native );
	disk::make_folders ( native.text ( ) );

	if ( !disk::write_bytes ( native.text ( ), bytes ) ) {

		note.add ( L"Could not write " ).add ( native.text ( ) );

		return false;

	}

	model_project_path = base::text ( path );
	note.add ( L"Saved the project to " ).add ( path ).add ( L": " ).bytes ( static_cast < uint64_t > ( bytes.count ( ) ) ).add ( L", " ).number ( model_canvases.count ( ) ).add ( L" painted canvases, " ).number ( model_pbr.count ( ) ).add ( L" materials, " ).number ( model_cameras.count ( ) ).add ( L" cameras, " ).number ( model_lights.count ( ) ).add ( L" lights, " ).number ( model_objects.count ( ) ).add ( L" objects" ).add ( model_game_active ? L", the playing clip" : L"" );

	return true;

}

bool models::editor::model_project_open ( const wchar_t* path, base::writer& note ) {

	base::list < uint8_t > bytes;
	assets::kv3_document document;
	assets::kv3_tree tree;
	base::writer native;

	if ( path )
		disk::native_path ( path, native );

	if ( !path || !*path || !disk::read_bytes_from_disk ( native.text ( ), bytes ) || !assets::parse_kv3 ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), document ) || !assets::tree_from_document ( document, tree ) || assets::tree_number ( tree, tree.root, L"kiln_project", 0.0 ) < 1.0 ) {

		note.add ( L"Not a Kiln project: " ).add ( path ? path : L"" );

		return false;

	}

	const base::list < uint8_t >* model_bytes = read_project_bytes ( tree, tree.root, L"model" );
	const wchar_t* game_path = assets::tree_string ( tree, tree.root, L"game_path" );

	if ( !model_bytes || !open_model_bytes ( model_bytes->data ( ), static_cast < uint64_t > ( model_bytes->count ( ) ), game_path ? game_path : L"" ) ) {

		note.add ( L"The project's model does not load." );

		return false;

	}

	model_canvases.clear ( );
	model_pbr.clear ( );
	model_cameras.clear ( );
	model_lights.clear ( );
	model_objects.clear ( );
	model_channels.clear ( );
	model_constraints.clear ( );
	model_strips.clear ( );
	model_markers.clear ( );
	model_scene_playing = false;
	model_sim_frames = 0;
	model_sim_frame = 0;
	model_sim_playing = false;
	model_empties.clear ( );
	model_scene_pick = scene_ref ( );
	model_scene_revision++;

	int32_t canvases = assets::tree_child ( tree, tree.root, L"canvases" );

	for ( int32_t c = 0; canvases >= 0 && c < tree.items [ static_cast < size_t > ( canvases ) ].children.count ( ); c++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( canvases ) ].children [ static_cast < size_t > ( c ) ];
		const wchar_t* material = assets::tree_string ( tree, item, L"material" );
		int32_t size = static_cast < int32_t > ( assets::tree_number ( tree, item, L"size", 0.0 ) );
		const assets::model_part* part = nullptr;

		for ( const assets::model_part& candidate : model_mesh.parts )
			if ( !part && material && !base::compare_folded ( candidate.material.get ( ), material ) )
				part = &candidate;

		assets::paint_surface surface;
		assets::paint_canvas made;

		if ( part )
			paint_surface_from ( model_mesh, *part, surface );

		if ( !part || !assets::build_paint_canvas ( surface, size, made ) ) {

			made = assets::paint_canvas ( );
			made.size = size;

		}

		made.material = base::text ( material ? material : L"" );
		read_project_floats ( tree, item, L"color", made.color );
		read_project_floats ( tree, item, L"base", made.base );
		read_project_floats ( tree, item, L"mask", made.mask );
		read_project_floats ( tree, item, L"height", made.height );

		const base::list < uint8_t >* detail = read_project_bytes ( tree, item, L"detail" );

		if ( detail )
			made.detail = *detail;

		model_canvases.push ( static_cast < assets::paint_canvas&& > ( made ) );
		model_show_canvas ( model_canvases [ static_cast < size_t > ( model_canvases.count ( ) - 1 ) ] );

	}

	int32_t materials = assets::tree_child ( tree, tree.root, L"materials" );

	for ( int32_t m = 0; materials >= 0 && m < tree.items [ static_cast < size_t > ( materials ) ].children.count ( ); m++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( materials ) ].children [ static_cast < size_t > ( m ) ];
		pbr_material& made = model_pbr.emplace ( );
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

	}

	int32_t cameras = assets::tree_child ( tree, tree.root, L"cameras" );

	for ( int32_t c = 0; cameras >= 0 && c < tree.items [ static_cast < size_t > ( cameras ) ].children.count ( ); c++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( cameras ) ].children [ static_cast < size_t > ( c ) ];
		scene_camera& made = model_cameras.emplace ( );
		const wchar_t* name = assets::tree_string ( tree, item, L"name" );

		made.name = base::text ( name ? name : L"" );
		read_project_vector ( tree, item, L"eye", made.eye, 3 );
		read_project_vector ( tree, item, L"target", made.target, 3 );
		made.field = static_cast < float > ( assets::tree_number ( tree, item, L"field", 30.0 ) );
		read_project_links ( tree, item, made.links );

	}

	int32_t lights = assets::tree_child ( tree, tree.root, L"lights" );

	for ( int32_t l = 0; lights >= 0 && l < tree.items [ static_cast < size_t > ( lights ) ].children.count ( ); l++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( lights ) ].children [ static_cast < size_t > ( l ) ];
		scene_light& made = model_lights.emplace ( );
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
		read_project_links ( tree, item, made.links );

	}

	int32_t objects = assets::tree_child ( tree, tree.root, L"objects" );

	for ( int32_t o = 0; objects >= 0 && o < tree.items [ static_cast < size_t > ( objects ) ].children.count ( ); o++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( objects ) ].children [ static_cast < size_t > ( o ) ];
		scene_object& made = model_objects.emplace ( );
		const wchar_t* name = assets::tree_string ( tree, item, L"name" );
		const wchar_t* source = assets::tree_string ( tree, item, L"path" );

		made.name = base::text ( name ? name : L"" );
		made.path = base::text ( source ? source : L"" );
		read_project_vector ( tree, item, L"position", made.position, 3 );
		read_project_vector ( tree, item, L"turn", made.turn, 3 );
		made.scale = static_cast < float > ( assets::tree_number ( tree, item, L"scale", 1.0 ) );
		read_project_vector ( tree, item, L"color", made.color, 3 );
		made.roughness = static_cast < float > ( assets::tree_number ( tree, item, L"roughness", 0.6 ) );
		read_project_floats ( tree, item, L"positions", made.positions );
		read_project_floats ( tree, item, L"normals", made.normals );
		read_project_floats ( tree, item, L"uvs", made.uvs );
		read_project_indices ( tree, item, L"triangles", made.triangles );

		const wchar_t* shared = assets::tree_string ( tree, item, L"source" );

		made.source = base::text ( shared ? shared : L"" );
		read_project_links ( tree, item, made.links );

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

		}

		int32_t generated = static_cast < int32_t > ( assets::tree_number ( tree, item, L"generator", 0.0 ) );

		if ( generated > 0 && generated < generator_kind_count ) {

			const wchar_t* generator_source = assets::tree_string ( tree, item, L"generator_source" );

			made.generator.kind = static_cast < generator_kind > ( generated );
			made.generator.source = base::text ( generator_source ? generator_source : L"" );
			read_project_vector ( tree, item, L"generator_values", made.generator.values, generator_value_count );
			read_project_floats ( tree, item, L"generator_points", made.generator.points );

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

	int32_t empties = assets::tree_child ( tree, tree.root, L"empties" );

	for ( int32_t e = 0; empties >= 0 && e < tree.items [ static_cast < size_t > ( empties ) ].children.count ( ); e++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( empties ) ].children [ static_cast < size_t > ( e ) ];
		scene_empty& made = model_empties.emplace ( );
		const wchar_t* name = assets::tree_string ( tree, item, L"name" );

		made.name = base::text ( name ? name : L"" );
		read_project_vector ( tree, item, L"position", made.position, 3 );
		read_project_vector ( tree, item, L"turn", made.turn, 3 );
		made.scale = static_cast < float > ( assets::tree_number ( tree, item, L"scale", 1.0 ) );
		read_project_links ( tree, item, made.links );

		int32_t field = assets::find_field_kind ( assets::tree_string ( tree, item, L"field" ) );

		if ( field > 0 ) {

			made.field.kind = static_cast < assets::field_kind > ( field );
			made.field.strength = static_cast < float > ( assets::tree_number ( tree, item, L"field_strength", 300.0 ) );
			made.field.falloff = static_cast < float > ( assets::tree_number ( tree, item, L"field_falloff", 0.0 ) );

		}

	}

	int32_t animation = assets::tree_child ( tree, tree.root, L"animation" );

	if ( animation >= 0 ) {

		float range [ 3 ] = { 0.0f, 120.0f, 24.0f };
		int32_t channels = assets::tree_child ( tree, animation, L"channels" );
		int32_t constraints = assets::tree_child ( tree, animation, L"constraints" );
		int32_t strips = assets::tree_child ( tree, animation, L"strips" );
		int32_t markers = assets::tree_child ( tree, animation, L"markers" );

		read_project_vector ( tree, animation, L"range", range, 3 );
		model_scene_start = static_cast < int32_t > ( range [ 0 ] );
		model_scene_end = static_cast < int32_t > ( range [ 1 ] );
		model_scene_fps = range [ 2 ];

		auto text_of = [ & ] ( int32_t item, const wchar_t* key ) {

			const wchar_t* value = assets::tree_string ( tree, item, key );

			return base::text ( value ? value : L"" );

		};

		for ( int32_t c = 0; channels >= 0 && c < tree.items [ static_cast < size_t > ( channels ) ].children.count ( ); c++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( channels ) ].children [ static_cast < size_t > ( c ) ];
			scene_channel& channel = model_channels.emplace ( );
			float settings [ 3 ] = { 0.0f, 0.0f, 10.0f };
			base::list < float > keys;

			channel.owner = text_of ( item, L"owner" );
			channel.property = text_of ( item, L"property" );
			channel.action = text_of ( item, L"action" );
			channel.driver = text_of ( item, L"driver" );
			channel.muted = assets::tree_number ( tree, item, L"muted", 0.0 ) != 0.0;
			read_project_vector ( tree, item, L"curve", settings, 3 );
			channel.curve.extend = static_cast < assets::curve_extend > ( base::clamp ( static_cast < int32_t > ( settings [ 0 ] ), 0, assets::curve_extend_count - 1 ) );
			channel.curve.noise_amount = settings [ 1 ];
			channel.curve.noise_scale = settings [ 2 ];
			read_project_floats ( tree, item, L"keys", keys );

			for ( int32_t k = 0; k + 5 < keys.count ( ); k += 6 ) {

				assets::curve_key& key = channel.curve.keys.emplace ( );

				key.frame = keys [ static_cast < size_t > ( k ) ];
				key.value = keys [ static_cast < size_t > ( k + 1 ) ];
				key.shape = static_cast < assets::curve_shape > ( base::clamp ( static_cast < int32_t > ( keys [ static_cast < size_t > ( k + 2 ) ] ), 0, assets::curve_shape_count - 1 ) );
				key.in_slope = keys [ static_cast < size_t > ( k + 3 ) ];
				key.out_slope = keys [ static_cast < size_t > ( k + 4 ) ];
				key.free_handles = keys [ static_cast < size_t > ( k + 5 ) ] != 0.0f;

			}

		}

		for ( int32_t c = 0; constraints >= 0 && c < tree.items [ static_cast < size_t > ( constraints ) ].children.count ( ); c++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( constraints ) ].children [ static_cast < size_t > ( c ) ];
			scene_constraint& constraint = model_constraints.emplace ( );
			base::text kind = text_of ( item, L"kind" );

			for ( int32_t k = 0; k < constraint_kind_count; k++ )
				if ( base::same_text ( kind.get ( ), constraint_kind_names [ k ] ) )
					constraint.kind = static_cast < constraint_kind > ( k );

			constraint.owner = text_of ( item, L"owner" );
			constraint.target = text_of ( item, L"target" );
			constraint.influence = static_cast < float > ( assets::tree_number ( tree, item, L"influence", 1.0 ) );
			constraint.enabled = assets::tree_number ( tree, item, L"enabled", 1.0 ) != 0.0;
			read_project_vector ( tree, item, L"values", constraint.values, constraint_value_count );

		}

		for ( int32_t s = 0; strips >= 0 && s < tree.items [ static_cast < size_t > ( strips ) ].children.count ( ); s++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( strips ) ].children [ static_cast < size_t > ( s ) ];
			scene_strip& strip = model_strips.emplace ( );
			float numbers [ 6 ] = { 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f };

			strip.action = text_of ( item, L"action" );
			read_project_vector ( tree, item, L"settings", numbers, 6 );
			strip.start = numbers [ 0 ];
			strip.scale = numbers [ 1 ];
			strip.repeat = static_cast < int32_t > ( numbers [ 2 ] );
			strip.influence = numbers [ 3 ];
			strip.add = numbers [ 4 ] != 0.0f;
			strip.muted = numbers [ 5 ] != 0.0f;

		}

		for ( int32_t m = 0; markers >= 0 && m < tree.items [ static_cast < size_t > ( markers ) ].children.count ( ); m++ ) {

			int32_t item = tree.items [ static_cast < size_t > ( markers ) ].children [ static_cast < size_t > ( m ) ];
			scene_marker& marker = model_markers.emplace ( );

			marker.name = text_of ( item, L"name" );
			marker.frame = static_cast < float > ( assets::tree_number ( tree, item, L"frame", 0.0 ) );

		}

	}

	int32_t clip = assets::tree_child ( tree, tree.root, L"clip" );
	const base::list < uint8_t >* clip_bytes = clip >= 0 ? read_project_bytes ( tree, clip, L"data" ) : nullptr;
	bool clip_loaded = false;

	if ( clip_bytes ) {

		const base::list < uint8_t >* skeleton_bytes = read_project_bytes ( tree, clip, L"skeleton" );
		const wchar_t* clip_path = assets::tree_string ( tree, clip, L"path" );
		assets::nm_clip loaded;

		model_native_skeleton_set = false;

		if ( skeleton_bytes && assets::load_nm_skeleton ( skeleton_bytes->data ( ), static_cast < uint64_t > ( skeleton_bytes->count ( ) ), model_native_skeleton ) && assets::load_editable_doc ( skeleton_bytes->data ( ), static_cast < uint64_t > ( skeleton_bytes->count ( ) ), model_native_skeleton_doc ) )
			model_native_skeleton_set = true;

		if ( assets::load_nm_clip ( clip_bytes->data ( ), static_cast < uint64_t > ( clip_bytes->count ( ) ), loaded ) && !loaded.parts.empty ( ) && assets::load_editable_doc ( clip_bytes->data ( ), static_cast < uint64_t > ( clip_bytes->count ( ) ), model_game_doc ) ) {

			int32_t part = base::clamp ( static_cast < int32_t > ( assets::tree_number ( tree, clip, L"part", 0.0 ) ), 0, loaded.parts.count ( ) - 1 );
			assets::nm_skeleton skeleton;
			base::list < int32_t > map;

			if ( model_nm_skeleton ( loaded.parts [ static_cast < size_t > ( part ) ].skeleton.get ( ), skeleton ) )
				map_skeleton_bones ( skeleton, model_mesh, map );

			model_game_clip = static_cast < assets::nm_clip&& > ( loaded );
			model_game_part = part;
			model_game_map = static_cast < base::list < int32_t >&& > ( map );
			model_game_path = base::text ( clip_path ? clip_path : L"" );
			model_game_active = true;
			model_keys.clear ( );
			model_key_base_set = false;
			model_anim_time = 0.0;
			model_anim_frame = -1;
			clip_loaded = true;

		}

	}

	model_project_path = base::text ( path );
	redraw ( 2 );
	note.add ( L"Opened the project " ).add ( path ).add ( L": " ).number ( model_canvases.count ( ) ).add ( L" painted canvases, " ).number ( model_pbr.count ( ) ).add ( L" materials, " ).number ( model_cameras.count ( ) ).add ( L" cameras, " ).number ( model_lights.count ( ) ).add ( L" lights, " ).number ( model_objects.count ( ) ).add ( L" objects" ).add ( clip_loaded ? L", the playing clip" : L"" );

	return true;

}