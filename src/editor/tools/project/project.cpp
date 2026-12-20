#include "editor/tools/project/project.h"
#include "editor/tools/project_items/project_items.h"
#include "editor/tools/bone_constraints/bone_constraints.h"
#include "editor/tools/compositor_ops/compositor_ops.h"
#include "assets/compositor/compositor.h"
#include "assets/shader_nodes/shader_nodes.h"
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
#include "editor/tools/view_layers/view_layers.h"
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

	if ( !links.tags.empty ( ) )
		project_text ( tree, parent, L"tags", links.tags.get ( ) );

}

void models::project_library ( assets::kv3_tree& tree, int32_t parent, const base::text& library, const base::text& library_name ) {

	if ( library.empty ( ) )
		return;

	project_text ( tree, parent, L"library", library.get ( ) );
	project_text ( tree, parent, L"library_name", library_name.get ( ) ? library_name.get ( ) : L"" );

}

void models::read_project_library ( const assets::kv3_tree& tree, int32_t parent, base::text& library, base::text& library_name ) {

	const wchar_t* file = assets::tree_string ( tree, parent, L"library" );
	const wchar_t* name = assets::tree_string ( tree, parent, L"library_name" );

	library = base::text ( file ? file : L"" );
	library_name = base::text ( name ? name : L"" );

}

void models::read_project_links ( const assets::kv3_tree& tree, int32_t parent, scene_links& links ) {

	const wchar_t* above = assets::tree_string ( tree, parent, L"parent" );
	const wchar_t* group = assets::tree_string ( tree, parent, L"collection" );

	links.parent = base::text ( above ? above : L"" );
	links.collection = base::text ( group ? group : L"" );
	links.hidden = assets::tree_number ( tree, parent, L"hidden", 0.0 ) != 0.0;
	links.locked = assets::tree_number ( tree, parent, L"locked", 0.0 ) != 0.0;

	const wchar_t* tags = assets::tree_string ( tree, parent, L"tags" );

	links.tags = base::text ( tags ? tags : L"" );

}

void models::project_paint_stack ( assets::kv3_tree& tree, int32_t parent, const assets::paint_stack& stack ) {

	int32_t item = project_add ( tree, parent, assets::kv3_kind::OBJECT, nullptr );
	int32_t layers = 0;

	project_number ( tree, item, L"canvas", stack.canvas );
	project_number ( tree, item, L"active", stack.active );
	project_floats ( tree, item, L"bottom", stack.bottom );
	layers = project_add ( tree, item, assets::kv3_kind::ARRAY, L"layers" );

	for ( const assets::paint_layer& layer : stack.layers ) {

		int32_t entry = project_add ( tree, layers, assets::kv3_kind::OBJECT, nullptr );

		project_text ( tree, entry, L"name", layer.name.get ( ) );
		project_number ( tree, entry, L"opacity", layer.opacity );
		project_number ( tree, entry, L"visible", layer.visible ? 1 : 0 );
		project_floats ( tree, entry, L"rgb", layer.rgb );
		project_floats ( tree, entry, L"alpha", layer.alpha );

	}

}

bool models::read_paint_stack ( const assets::kv3_tree& tree, int32_t item, assets::paint_stack& out ) {

	out = assets::paint_stack ( );
	out.canvas = static_cast < int32_t > ( assets::tree_number ( tree, item, L"canvas", -1.0 ) );
	read_project_floats ( tree, item, L"bottom", out.bottom );

	int32_t layers = assets::tree_child ( tree, item, L"layers" );

	for ( int32_t l = 0; layers >= 0 && l < tree.items [ static_cast < size_t > ( layers ) ].children.count ( ) && l < assets::paint_layer_limit; l++ ) {

		int32_t entry = tree.items [ static_cast < size_t > ( layers ) ].children [ static_cast < size_t > ( l ) ];
		const wchar_t* name = assets::tree_string ( tree, entry, L"name" );
		assets::paint_layer& layer = out.layers.emplace ( );

		layer.name = base::text ( name ? name : L"Layer" );
		layer.opacity = static_cast < float > ( assets::tree_number ( tree, entry, L"opacity", 1.0 ) );
		layer.visible = assets::tree_number ( tree, entry, L"visible", 1.0 ) != 0.0;
		read_project_floats ( tree, entry, L"rgb", layer.rgb );
		read_project_floats ( tree, entry, L"alpha", layer.alpha );

	}

	out.active = base::min ( static_cast < int32_t > ( assets::tree_number ( tree, item, L"active", -1.0 ) ), out.layers.count ( ) - 1 );

	return !out.layers.empty ( );

}

void models::write_scene_tree ( const scene_view& view, assets::kv3_tree& out, int32_t root ) {

	project_vector ( out, root, L"cursor", view.cursor, 3 );
	project_number ( out, root, L"sim_frames", view.sim_frames );

	if ( !view.tints->empty ( ) )
		project_floats ( out, root, L"vertex_tints", *view.tints );

	int32_t materials = project_add ( out, root, assets::kv3_kind::ARRAY, L"materials" );

	for ( const pbr_material& material : *view.materials ) {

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
		project_number ( out, item, L"subsurface_radius", material.subsurface_radius );
		project_vector ( out, item, L"subsurface_spread", material.subsurface_scale, 3 );
		project_number ( out, item, L"priority", material.priority );
		project_number ( out, item, L"volume_density", material.volume_density );
		project_vector ( out, item, L"volume_color", material.volume_color, 3 );

		if ( material.shader.nodes.count ( ) > 1 )
			write_project_graph ( out, item, L"shader_nodes", L"shader_links", material.shader, assets::shader_kinds );

		if ( !material.picture.empty ( ) )
			project_text ( out, item, L"shader_picture", material.picture.get ( ) );

		if ( !material.tags.empty ( ) )
			project_text ( out, item, L"tags", material.tags.get ( ) );

	}

	int32_t cameras = project_add ( out, root, assets::kv3_kind::ARRAY, L"cameras" );

	for ( const scene_camera& camera : *view.cameras ) {

		int32_t item = project_add ( out, cameras, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"name", camera.name.get ( ) );
		project_vector ( out, item, L"eye", camera.eye, 3 );
		project_vector ( out, item, L"target", camera.target, 3 );
		project_number ( out, item, L"field", camera.field );
		project_links ( out, item, camera.links );
		project_library ( out, item, camera.library, camera.library_name );

	}

	int32_t lights = project_add ( out, root, assets::kv3_kind::ARRAY, L"lights" );

	for ( const scene_light& light : *view.lights ) {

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

		if ( !light.linked.empty ( ) ) {

			project_text ( out, item, L"linked", light.linked.get ( ) );
			project_number ( out, item, L"exclude", light.exclude ? 1.0 : 0.0 );

		}

		project_links ( out, item, light.links );
		project_library ( out, item, light.library, light.library_name );

	}

	int32_t objects = project_add ( out, root, assets::kv3_kind::ARRAY, L"objects" );

	for ( const scene_object& object : *view.objects )
		write_project_object ( out, objects, object );

	int32_t empties = project_add ( out, root, assets::kv3_kind::ARRAY, L"empties" );

	for ( const scene_empty& empty : *view.empties ) {

		int32_t item = project_add ( out, empties, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"name", empty.name.get ( ) );
		project_vector ( out, item, L"position", empty.position, 3 );
		project_vector ( out, item, L"turn", empty.turn, 3 );
		project_number ( out, item, L"scale", empty.scale );
		project_links ( out, item, empty.links );
		project_library ( out, item, empty.library, empty.library_name );

		if ( empty.field.kind != assets::field_kind::NONE ) {

			project_text ( out, item, L"field", assets::field_names [ static_cast < int32_t > ( empty.field.kind ) ] );
			project_number ( out, item, L"field_strength", empty.field.strength );
			project_number ( out, item, L"field_falloff", empty.field.falloff );

		}

	}

	if ( view.compositor_ready && !compositor_is_plain ( *view.compositor ) )
		write_project_graph ( out, root, L"compositor_nodes", L"compositor_links", *view.compositor, assets::comp_kinds );

	if ( !view.model_modifiers->empty ( ) ) {

		int32_t stack = project_add ( out, root, assets::kv3_kind::ARRAY, L"model_modifiers" );

		for ( const assets::modifier_spec& spec : *view.model_modifiers ) {

			int32_t entry = project_add ( out, stack, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"kind", assets::modifier_infos [ static_cast < int32_t > ( spec.kind ) ].name );
			project_vector ( out, entry, L"values", spec.values, assets::modifier_value_count );
			project_number ( out, entry, L"enabled", spec.enabled ? 1.0 : 0.0 );

		}

	}

	if ( !view.sequencer->strips.empty ( ) ) {

		float size [ 3 ] = { static_cast < float > ( view.sequencer->width ), static_cast < float > ( view.sequencer->height ), static_cast < float > ( view.sequencer->fps ) };
		int32_t strips = project_add ( out, root, assets::kv3_kind::ARRAY, L"sequence_strips" );

		project_vector ( out, root, L"sequence_size", size, 3 );

		for ( const assets::seq_strip& strip : view.sequencer->strips ) {

			int32_t entry = project_add ( out, strips, assets::kv3_kind::OBJECT, nullptr );
			float timing [ 8 ] = { static_cast < float > ( strip.channel ), static_cast < float > ( strip.start ), static_cast < float > ( strip.length ), static_cast < float > ( strip.offset ), static_cast < float > ( strip.fade_in ), static_cast < float > ( strip.fade_out ), static_cast < float > ( strip.blend ), strip.muted ? 1.0f : 0.0f };

			project_text ( out, entry, L"kind", assets::strip_kind_names [ static_cast < int32_t > ( strip.kind ) ] );
			project_text ( out, entry, L"path", strip.path.get ( ) ? strip.path.get ( ) : L"" );
			project_vector ( out, entry, L"timing", timing, 8 );
			project_vector ( out, entry, L"color", strip.color, 3 );
			project_number ( out, entry, L"opacity", strip.opacity );

			float placing [ 4 ] = { strip.place [ 0 ], strip.place [ 1 ], strip.scale, static_cast < float > ( strip.wipe ) };

			project_vector ( out, entry, L"placing", placing, 4 );
			project_vector ( out, entry, L"crop", strip.crop, 4 );
			project_number ( out, entry, L"turn", strip.turn );
			project_number ( out, entry, L"text_size", strip.text_size );
			project_number ( out, entry, L"volume", strip.volume );
			project_text ( out, entry, L"font", strip.font.get ( ) );

		}

	}

	if ( !view.strokes->empty ( ) ) {

		int32_t strokes = project_add ( out, root, assets::kv3_kind::ARRAY, L"strokes" );

		for ( const pencil_stroke& stroke : *view.strokes ) {

			int32_t entry = project_add ( out, strokes, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"layer", stroke.layer.get ( ) ? stroke.layer.get ( ) : L"" );
			project_vector ( out, entry, L"color", stroke.color, 3 );
			project_number ( out, entry, L"thickness", stroke.thickness );
			project_number ( out, entry, L"frame", stroke.frame );
			project_number ( out, entry, L"filled", stroke.filled ? 1 : 0 );
			project_number ( out, entry, L"fill_style", stroke.fill_style );
			project_vector ( out, entry, L"fill_second", stroke.fill_second, 3 );
			project_number ( out, entry, L"fill_angle", stroke.fill_angle );
			project_text ( out, entry, L"fill_picture", stroke.fill_picture.get ( ) );
			project_floats ( out, entry, L"points", stroke.points );

		}

	}

	if ( view.pencil_mods && !view.pencil_mods->empty ( ) ) {

		int32_t mods = project_add ( out, root, assets::kv3_kind::ARRAY, L"pencil_modifiers" );

		for ( const assets::pencil_mod& mod : *view.pencil_mods ) {

			int32_t entry = project_add ( out, mods, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"kind", assets::pencil_mod_infos [ static_cast < int32_t > ( mod.kind ) ].name );
			project_text ( out, entry, L"layer", mod.layer.get ( ) ? mod.layer.get ( ) : L"" );
			project_vector ( out, entry, L"values", mod.values, assets::pencil_mod_values );
			project_number ( out, entry, L"enabled", mod.enabled ? 1.0 : 0.0 );

		}

	}

	if ( !view.bone_constraints->empty ( ) ) {

		int32_t constraints = project_add ( out, root, assets::kv3_kind::ARRAY, L"bone_constraints" );

		for ( const bone_constraint& item : *view.bone_constraints ) {

			int32_t entry = project_add ( out, constraints, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"bone", item.bone.get ( ) );
			project_text ( out, entry, L"kind", bone_constraint_names [ static_cast < int32_t > ( item.kind ) ] );
			project_text ( out, entry, L"target", item.target.get ( ) ? item.target.get ( ) : L"" );
			project_text ( out, entry, L"pole", item.pole.get ( ) ? item.pole.get ( ) : L"" );
			project_number ( out, entry, L"influence", item.influence );
			project_number ( out, entry, L"enabled", item.enabled ? 1.0 : 0.0 );
			project_number ( out, entry, L"axes", item.axes ? 1.0 : 0.0 );
			project_vector ( out, entry, L"values", item.values, 6 );
			project_vector ( out, entry, L"offset", item.offset, 16 );

		}

	}

	if ( !view.poses->empty ( ) ) {

		int32_t poses = project_add ( out, root, assets::kv3_kind::ARRAY, L"poses" );

		for ( const pose_entry& pose : *view.poses ) {

			int32_t item = project_add ( out, poses, assets::kv3_kind::OBJECT, nullptr );
			base::long_writer names;

			for ( int32_t b = 0; b < pose.bones.count ( ); b++ )
				names.add ( b ? L"|" : L"" ).add ( pose.bones [ static_cast < size_t > ( b ) ].get ( ) );

			project_text ( out, item, L"name", pose.name.get ( ) );
			project_text ( out, item, L"bones", names.text ( ) );
			project_floats ( out, item, L"worlds", pose.worlds );

		}

	}

	if ( view.channels->empty ( ) && view.constraints->empty ( ) && view.strips->empty ( ) && view.markers->empty ( ) )
		return;

	int32_t animation = project_add ( out, root, assets::kv3_kind::OBJECT, L"animation" );
	int32_t channels = project_add ( out, animation, assets::kv3_kind::ARRAY, L"channels" );

	for ( const scene_channel& channel : *view.channels ) {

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

	for ( const scene_constraint& constraint : *view.constraints ) {

		int32_t item = project_add ( out, constraints, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"owner", constraint.owner.get ( ) );
		project_text ( out, item, L"kind", constraint_kind_names [ static_cast < int32_t > ( constraint.kind ) ] );
		project_text ( out, item, L"target", constraint.target.get ( ) ? constraint.target.get ( ) : L"" );
		project_vector ( out, item, L"values", constraint.values, constraint_value_count );
		project_number ( out, item, L"influence", constraint.influence );
		project_number ( out, item, L"enabled", constraint.enabled ? 1.0 : 0.0 );

	}

	int32_t strips = project_add ( out, animation, assets::kv3_kind::ARRAY, L"strips" );

	for ( const scene_strip& strip : *view.strips ) {

		int32_t item = project_add ( out, strips, assets::kv3_kind::OBJECT, nullptr );
		float numbers [ 6 ] = { strip.start, strip.scale, static_cast < float > ( strip.repeat ), strip.influence, strip.add ? 1.0f : 0.0f, strip.muted ? 1.0f : 0.0f };

		project_text ( out, item, L"action", strip.action.get ( ) );
		project_vector ( out, item, L"settings", numbers, 6 );

	}

	int32_t markers = project_add ( out, animation, assets::kv3_kind::ARRAY, L"markers" );

	for ( const scene_marker& marker : *view.markers ) {

		int32_t item = project_add ( out, markers, assets::kv3_kind::OBJECT, nullptr );

		project_text ( out, item, L"name", marker.name.get ( ) );
		project_number ( out, item, L"frame", marker.frame );

	}

}

void models::read_scene_tree ( const assets::kv3_tree& tree, scene_state& out ) {

	out = scene_state ( );
	read_project_vector ( tree, tree.root, L"cursor", out.cursor, 3 );
	read_project_floats ( tree, tree.root, L"vertex_tints", out.tints );
	out.sim_frames = static_cast < int32_t > ( assets::tree_number ( tree, tree.root, L"sim_frames", 0.0 ) );

	for ( int32_t m = 0; m < project_list_count ( tree, L"materials" ); m++ )
		read_project_material ( tree, project_list_item ( tree, L"materials", m ), out.materials.emplace ( ) );

	for ( int32_t c = 0; c < project_list_count ( tree, L"cameras" ); c++ )
		read_project_camera ( tree, project_list_item ( tree, L"cameras", c ), out.cameras.emplace ( ) );

	for ( int32_t l = 0; l < project_list_count ( tree, L"lights" ); l++ )
		read_project_light ( tree, project_list_item ( tree, L"lights", l ), out.lights.emplace ( ) );

	for ( int32_t o = 0; o < project_list_count ( tree, L"objects" ); o++ )
		read_project_object ( tree, project_list_item ( tree, L"objects", o ), out.objects.emplace ( ) );

	for ( int32_t e = 0; e < project_list_count ( tree, L"empties" ); e++ )
		read_project_empty ( tree, project_list_item ( tree, L"empties", e ), out.empties.emplace ( ) );

	assets::comp_default_graph ( out.compositor );
	out.compositor_ready = true;
	read_project_graph ( tree, tree.root, L"compositor_nodes", L"compositor_links", out.compositor, assets::comp_kinds, assets::comp_kind_count );

	for ( int32_t m = 0; m < project_list_count ( tree, L"model_modifiers" ); m++ ) {

		int32_t item = project_list_item ( tree, L"model_modifiers", m );
		int32_t kind = assets::find_modifier_kind ( assets::tree_string ( tree, item, L"kind" ) );

		if ( kind < 0 )
			continue;

		assets::modifier_spec& spec = out.model_modifiers.emplace ( );

		spec.kind = static_cast < assets::modifier_kind > ( kind );
		read_project_vector ( tree, item, L"values", spec.values, assets::modifier_value_count );
		spec.enabled = assets::tree_number ( tree, item, L"enabled", 1.0 ) > 0.5;

	}

	if ( project_list_count ( tree, L"sequence_strips" ) > 0 ) {

		float size [ 3 ] = { 1280.0f, 720.0f, 30.0f };

		read_project_vector ( tree, tree.root, L"sequence_size", size, 3 );
		out.sequencer.width = static_cast < int32_t > ( size [ 0 ] );
		out.sequencer.height = static_cast < int32_t > ( size [ 1 ] );
		out.sequencer.fps = static_cast < int32_t > ( size [ 2 ] );

		for ( int32_t s = 0; s < project_list_count ( tree, L"sequence_strips" ); s++ ) {

			int32_t item = project_list_item ( tree, L"sequence_strips", s );
			assets::seq_strip& strip = out.sequencer.strips.emplace ( );
			int32_t kind = assets::seq_find_kind ( assets::tree_string ( tree, item, L"kind" ) );
			const wchar_t* path = assets::tree_string ( tree, item, L"path" );
			float timing [ 8 ] = { 0.0f, 0.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };

			read_project_vector ( tree, item, L"timing", timing, 8 );
			read_project_vector ( tree, item, L"color", strip.color, 3 );
			strip.kind = static_cast < assets::strip_kind > ( kind < 0 ? 2 : kind );
			strip.path = base::text ( path ? path : L"" );
			strip.channel = static_cast < int32_t > ( timing [ 0 ] );
			strip.start = static_cast < int32_t > ( timing [ 1 ] );
			strip.length = static_cast < int32_t > ( timing [ 2 ] );
			strip.offset = static_cast < int32_t > ( timing [ 3 ] );
			strip.fade_in = static_cast < int32_t > ( timing [ 4 ] );
			strip.fade_out = static_cast < int32_t > ( timing [ 5 ] );
			strip.blend = static_cast < int32_t > ( timing [ 6 ] );
			strip.muted = timing [ 7 ] > 0.5f;
			strip.opacity = static_cast < float > ( assets::tree_number ( tree, item, L"opacity", 1.0 ) );

			float placing [ 4 ] = { 0.0f, 0.0f, 1.0f, 0.0f };

			read_project_vector ( tree, item, L"placing", placing, 4 );
			strip.place [ 0 ] = placing [ 0 ];
			strip.place [ 1 ] = placing [ 1 ];
			strip.scale = placing [ 2 ] > 0.0f ? placing [ 2 ] : 1.0f;
			strip.wipe = base::clamp ( static_cast < int32_t > ( placing [ 3 ] ), 0, 2 );
			read_project_vector ( tree, item, L"crop", strip.crop, 4 );
			strip.turn = static_cast < float > ( assets::tree_number ( tree, item, L"turn", 0.0 ) );
			strip.text_size = static_cast < float > ( assets::tree_number ( tree, item, L"text_size", 0.0 ) );
			strip.volume = static_cast < float > ( assets::tree_number ( tree, item, L"volume", 1.0 ) );

			const wchar_t* font = assets::tree_string ( tree, item, L"font" );

			strip.font = base::text ( font ? font : L"" );

		}

	}

	for ( int32_t s = 0; s < project_list_count ( tree, L"strokes" ); s++ ) {

		int32_t item = project_list_item ( tree, L"strokes", s );
		pencil_stroke& stroke = out.strokes.emplace ( );
		const wchar_t* layer = assets::tree_string ( tree, item, L"layer" );

		stroke.layer = base::text ( layer ? layer : L"" );
		read_project_vector ( tree, item, L"color", stroke.color, 3 );
		stroke.thickness = static_cast < float > ( assets::tree_number ( tree, item, L"thickness", 0.4 ) );
		stroke.frame = static_cast < int32_t > ( assets::tree_number ( tree, item, L"frame", -1.0 ) );
		stroke.filled = assets::tree_number ( tree, item, L"filled", 0.0 ) > 0.5;
		stroke.fill_style = static_cast < int32_t > ( assets::tree_number ( tree, item, L"fill_style", 0.0 ) );
		read_project_vector ( tree, item, L"fill_second", stroke.fill_second, 3 );
		stroke.fill_angle = static_cast < float > ( assets::tree_number ( tree, item, L"fill_angle", 0.0 ) );
		const wchar_t* picture = assets::tree_string ( tree, item, L"fill_picture" );
		stroke.fill_picture = base::text ( picture ? picture : L"" );
		read_project_floats ( tree, item, L"points", stroke.points );

	}

	for ( int32_t m = 0; m < project_list_count ( tree, L"pencil_modifiers" ) && m < assets::pencil_mod_limit; m++ ) {

		int32_t item = project_list_item ( tree, L"pencil_modifiers", m );
		int32_t kind = assets::pencil_mod_find ( assets::tree_string ( tree, item, L"kind" ) );
		const wchar_t* layer = assets::tree_string ( tree, item, L"layer" );

		if ( kind < 0 )
			continue;

		assets::pencil_mod& mod = out.pencil_mods.emplace ( );

		mod.kind = static_cast < assets::pencil_mod_kind > ( kind );
		mod.layer = base::text ( layer ? layer : L"" );
		read_project_vector ( tree, item, L"values", mod.values, assets::pencil_mod_values );
		mod.enabled = assets::tree_number ( tree, item, L"enabled", 1.0 ) != 0.0;

	}

	for ( int32_t c = 0; c < project_list_count ( tree, L"bone_constraints" ); c++ ) {

		int32_t item = project_list_item ( tree, L"bone_constraints", c );
		int32_t kind = find_bone_constraint_kind ( assets::tree_string ( tree, item, L"kind" ) );

		if ( kind < 0 )
			continue;

		bone_constraint& made = out.bone_constraints.emplace ( );
		const wchar_t* texts [ 3 ] = { assets::tree_string ( tree, item, L"bone" ), assets::tree_string ( tree, item, L"target" ), assets::tree_string ( tree, item, L"pole" ) };

		made.kind = static_cast < bone_constraint_kind > ( kind );
		made.bone = base::text ( texts [ 0 ] ? texts [ 0 ] : L"" );
		made.target = base::text ( texts [ 1 ] ? texts [ 1 ] : L"" );
		made.pole = base::text ( texts [ 2 ] ? texts [ 2 ] : L"" );
		made.influence = static_cast < float > ( assets::tree_number ( tree, item, L"influence", 1.0 ) );
		made.enabled = assets::tree_number ( tree, item, L"enabled", 1.0 ) != 0.0;
		made.axes = assets::tree_number ( tree, item, L"axes", 0.0 ) != 0.0;
		read_project_vector ( tree, item, L"values", made.values, 6 );
		read_project_vector ( tree, item, L"offset", made.offset, 16 );

	}

	for ( int32_t p = 0; p < project_list_count ( tree, L"poses" ); p++ ) {

		int32_t item = project_list_item ( tree, L"poses", p );
		pose_entry& pose = out.poses.emplace ( );
		const wchar_t* pose_name = assets::tree_string ( tree, item, L"name" );
		const wchar_t* bone_names = assets::tree_string ( tree, item, L"bones" );

		pose.name = base::text ( pose_name ? pose_name : L"" );
		read_project_floats ( tree, item, L"worlds", pose.worlds );

		for ( const wchar_t* at = bone_names ? bone_names : L""; *at; ) {

			base::writer piece;

			while ( *at && *at != L'|' ) {

				wchar_t single [ 2 ] = { *at, 0 };

				piece.add ( single );
				at++;

			}

			pose.bones.push ( base::text ( piece.text ( ) ) );

			if ( *at == L'|' )
				at++;

		}

	}

	int32_t animation = assets::tree_child ( tree, tree.root, L"animation" );

	if ( animation < 0 )
		return;

	int32_t channels = assets::tree_child ( tree, animation, L"channels" );
	int32_t constraints = assets::tree_child ( tree, animation, L"constraints" );
	int32_t strips = assets::tree_child ( tree, animation, L"strips" );
	int32_t markers = assets::tree_child ( tree, animation, L"markers" );

	auto text_of = [ & ] ( int32_t item, const wchar_t* key ) {

		const wchar_t* value = assets::tree_string ( tree, item, key );

		return base::text ( value ? value : L"" );

	};

	for ( int32_t c = 0; channels >= 0 && c < tree.items [ static_cast < size_t > ( channels ) ].children.count ( ); c++ ) {

		int32_t item = tree.items [ static_cast < size_t > ( channels ) ].children [ static_cast < size_t > ( c ) ];
		scene_channel& channel = out.channels.emplace ( );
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
		scene_constraint& constraint = out.constraints.emplace ( );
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
		scene_strip& strip = out.strips.emplace ( );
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
		scene_marker& marker = out.markers.emplace ( );

		marker.name = text_of ( item, L"name" );
		marker.frame = static_cast < float > ( assets::tree_number ( tree, item, L"frame", 0.0 ) );

	}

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

	scene_view live;

	owner.model_scene_live ( live );
	write_scene_tree ( live, out, root );

	if ( owner.scene_animated ( ) || !owner.model_strips.empty ( ) || !owner.model_markers.empty ( ) ) {

		int32_t animation = assets::tree_child ( out, root, L"animation" );
		float range [ 3 ] = { static_cast < float > ( owner.model_scene_start ), static_cast < float > ( owner.model_scene_end ), owner.model_scene_fps };

		if ( animation < 0 )
			animation = project_add ( out, root, assets::kv3_kind::OBJECT, L"animation" );

		project_vector ( out, animation, L"range", range, 3 );

	}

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

	if ( ( !owner.model_layers.empty ( ) && owner.model_layer_canvas >= 0 ) || !owner.model_layer_parked.empty ( ) ) {

		int32_t stacks = project_add ( out, root, assets::kv3_kind::ARRAY, L"paint_stacks" );

		if ( !owner.model_layers.empty ( ) && owner.model_layer_canvas >= 0 ) {

			assets::paint_stack live;

			live.canvas = owner.model_layer_canvas;
			live.layers = owner.model_layers;
			live.bottom = owner.model_layer_bottom;
			live.active = owner.model_layer_active;
			project_paint_stack ( out, stacks, live );

		}

		for ( const assets::paint_stack& parked : owner.model_layer_parked )
			if ( !parked.layers.empty ( ) )
				project_paint_stack ( out, stacks, parked );

	}

	if ( owner.model_sky.width > 0 && !owner.model_sky_path.empty ( ) ) {

		float sky [ 4 ] = { owner.model_sky_strength, owner.model_sky_turn, owner.model_sky_shown ? 1.0f : 0.0f, owner.model_sky_studio ? 1.0f : 0.0f };

		project_text ( out, root, L"environment", owner.model_sky_path.get ( ) );
		project_vector ( out, root, L"environment_settings", sky, 4 );

	}

	if ( owner.model_sound.loaded ) {

		int32_t sound = project_add ( out, root, assets::kv3_kind::OBJECT, L"timeline_sound" );

		project_text ( out, sound, L"path", owner.model_sound.path.get ( ) );
		project_number ( out, sound, L"start", owner.model_sound.start );
		project_number ( out, sound, L"volume", owner.model_sound.volume );
		project_number ( out, sound, L"muted", owner.model_sound.muted ? 1.0 : 0.0 );

	}

	if ( !owner.model_udims.empty ( ) ) {

		int32_t sets = project_add ( out, root, assets::kv3_kind::ARRAY, L"udim_sets" );

		for ( const udim_set& set : owner.model_udims ) {

			int32_t entry = project_add ( out, sets, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"material", set.material.get ( ) );
			project_number ( out, entry, L"grid", static_cast < double > ( set.grid ) );
			project_number ( out, entry, L"tile", static_cast < double > ( set.tile ) );
			project_text ( out, entry, L"pattern", set.pattern.get ( ) ? set.pattern.get ( ) : L"" );

		}

	}

	if ( owner.model_line_art_on ) {

		const render::line_art_settings& art = owner.model_line_art;
		float values [ 10 ] = { art.silhouette ? 1.0f : 0.0f, art.crease ? 1.0f : 0.0f, art.border ? 1.0f : 0.0f, art.crease_angle, art.thickness, art.color [ 0 ], art.color [ 1 ], art.color [ 2 ], art.paper, art.depth_gap };

		project_vector ( out, root, L"line_art", values, 10 );

	}

	if ( !owner.model_view_layers.empty ( ) ) {

		int32_t layers = project_add ( out, root, assets::kv3_kind::ARRAY, L"view_layers" );

		for ( const scene_view_layer& layer : owner.model_view_layers ) {

			int32_t entry = project_add ( out, layers, assets::kv3_kind::OBJECT, nullptr );

			project_text ( out, entry, L"name", layer.name.get ( ) );
			project_text ( out, entry, L"excluded", layer.excluded.get ( ) ? layer.excluded.get ( ) : L"" );

		}

		project_number ( out, root, L"view_layer", static_cast < double > ( owner.model_view_layer_on ) );

	}

	if ( owner.model_history_saved )
		owner.model_write_history ( out, root );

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

	if ( !model_editing_object.empty ( ) ) {

		note.add ( L"Finish editing the mesh of " ).add ( model_editing_object.get ( ) ).add ( L" (Done or Cancel) before saving the project." );

		return false;

	}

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
	model_scene_more.clear ( );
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

	model_layers.clear ( );
	model_layer_bottom.clear ( );
	model_layer_active = -1;
	model_layer_canvas = -1;
	model_layer_parked.clear ( );

	base::list < int32_t > stack_items;
	int32_t legacy = assets::tree_child ( tree, tree.root, L"paint_layers" );
	int32_t stacks = assets::tree_child ( tree, tree.root, L"paint_stacks" );

	if ( legacy >= 0 )
		stack_items.push ( legacy );

	for ( int32_t s = 0; stacks >= 0 && s < tree.items [ static_cast < size_t > ( stacks ) ].children.count ( ); s++ )
		stack_items.push ( tree.items [ static_cast < size_t > ( stacks ) ].children [ static_cast < size_t > ( s ) ] );

	for ( int32_t item : stack_items ) {

		assets::paint_stack read;

		if ( read_paint_stack ( tree, item, read ) && read.canvas >= 0 && read.canvas < model_canvases.count ( ) && read.bottom.size ( ) == model_canvases [ static_cast < size_t > ( read.canvas ) ].color.size ( ) )
			model_layer_parked.push ( static_cast < assets::paint_stack&& > ( read ) );

	}

	scene_state loaded_scene;

	read_scene_tree ( tree, loaded_scene );
	model_scene_restore ( loaded_scene );
	model_sim_frames = 0;
	model_sim_frame = 0;

	for ( const scene_object& item : model_objects )
		if ( item.sim.kind == assets::sim_kind::NONE )
			model_sim_frames = base::max ( model_sim_frames, item.baked.frames );

	model_seq_cache.clear ( );
	model_constrained = false;
	resolve_linked ( note );
	model_shader_material = -1;
	model_node_target = 0;
	model_node_pick = -1;

	model_sky = assets::hdr_image ( );
	model_sky_path = base::text ( );
	model_sky_revision++;

	if ( assets::tree_string ( tree, tree.root, L"environment" ) ) {

		float sky [ 4 ] = { 1.0f, 0.0f, 1.0f, 0.0f };
		base::writer sky_note;

		read_project_vector ( tree, tree.root, L"environment_settings", sky, 4 );
		model_environment ( L"load", assets::tree_string ( tree, tree.root, L"environment" ), sky [ 0 ], sky [ 1 ], sky [ 2 ] > 0.5f ? L"on" : L"off", sky [ 3 ] > 0.5f ? L"on" : L"off", sky_note );

	}

	int32_t animation = assets::tree_child ( tree, tree.root, L"animation" );

	if ( animation >= 0 ) {

		float range [ 3 ] = { 0.0f, 120.0f, 24.0f };

		read_project_vector ( tree, animation, L"range", range, 3 );
		model_scene_start = static_cast < int32_t > ( range [ 0 ] );
		model_scene_end = static_cast < int32_t > ( range [ 1 ] );
		model_scene_fps = range [ 2 ];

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

	int32_t sound = assets::tree_child ( tree, tree.root, L"timeline_sound" );
	base::writer sound_note;

	model_timeline_sound ( L"clear", nullptr, -1e30, 1.0, sound_note );

	if ( sound >= 0 && model_timeline_sound ( L"load", assets::tree_string ( tree, sound, L"path" ), assets::tree_number ( tree, sound, L"start", 0.0 ), 1.0, sound_note ) ) {

		model_sound.volume = static_cast < float > ( assets::tree_number ( tree, sound, L"volume", 1.0 ) );
		model_sound.muted = assets::tree_number ( tree, sound, L"muted", 0.0 ) != 0.0;

	} else if ( sound >= 0 )
		note.add ( L"The timeline sound is missing: " ).add ( sound_note.text ( ) ).add ( L" " );

	model_udims.clear ( );

	for ( int32_t u = 0; u < project_list_count ( tree, L"udim_sets" ); u++ ) {

		int32_t entry = project_list_item ( tree, L"udim_sets", u );
		const wchar_t* material = assets::tree_string ( tree, entry, L"material" );
		const wchar_t* pattern = assets::tree_string ( tree, entry, L"pattern" );
		udim_set& set = model_udims.emplace ( );

		set.material = base::text ( material ? material : L"" );
		set.grid = static_cast < int32_t > ( assets::tree_number ( tree, entry, L"grid", 1.0 ) );
		set.tile = static_cast < int32_t > ( assets::tree_number ( tree, entry, L"tile", 512.0 ) );
		set.pattern = base::text ( pattern ? pattern : L"" );

	}

	model_display_scene = -1;

	float art [ 10 ] = { -1.0f };

	read_project_vector ( tree, tree.root, L"line_art", art, 10 );
	model_line_art_on = art [ 0 ] >= 0.0f;
	model_line_art = render::line_art_settings ( );

	if ( model_line_art_on ) {

		model_line_art.silhouette = art [ 0 ] > 0.5f;
		model_line_art.crease = art [ 1 ] > 0.5f;
		model_line_art.border = art [ 2 ] > 0.5f;
		model_line_art.crease_angle = art [ 3 ];
		model_line_art.thickness = art [ 4 ];
		model_line_art.color [ 0 ] = art [ 5 ];
		model_line_art.color [ 1 ] = art [ 6 ];
		model_line_art.color [ 2 ] = art [ 7 ];
		model_line_art.paper = art [ 8 ];
		model_line_art.depth_gap = art [ 9 ];

	}

	model_line_art_for = -1;
	model_view_layers.clear ( );

	for ( int32_t l = 0; l < project_list_count ( tree, L"view_layers" ) && l < view_layer_limit; l++ ) {

		int32_t entry = project_list_item ( tree, L"view_layers", l );
		const wchar_t* layer_name = assets::tree_string ( tree, entry, L"name" );
		const wchar_t* excluded = assets::tree_string ( tree, entry, L"excluded" );
		scene_view_layer& layer = model_view_layers.emplace ( );

		layer.name = base::text ( layer_name ? layer_name : L"layer" );
		layer.excluded = base::text ( excluded ? excluded : L"" );

	}

	model_view_layer_on = static_cast < int32_t > ( assets::tree_number ( tree, tree.root, L"view_layer", -1.0 ) );

	if ( model_view_layer_on >= model_view_layers.count ( ) )
		model_view_layer_on = -1;

	int32_t history_steps = model_history_saved ? model_read_history ( tree ) : 0;

	model_scene_resync ( );
	model_project_path = base::text ( path );
	redraw ( 2 );

	if ( history_steps > 0 )
		note.add ( L"Restored " ).number ( history_steps ).add ( L" undo steps. " );

	note.add ( L"Opened the project " ).add ( path ).add ( L": " ).number ( model_canvases.count ( ) ).add ( L" painted canvases, " ).number ( model_pbr.count ( ) ).add ( L" materials, " ).number ( model_cameras.count ( ) ).add ( L" cameras, " ).number ( model_lights.count ( ) ).add ( L" lights, " ).number ( model_objects.count ( ) ).add ( L" objects" ).add ( clip_loaded ? L", the playing clip" : L"" );

	return true;

}