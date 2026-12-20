#include "editor/shared/scene_state/scene_state.h"

void models::scene_hasher::bytes ( const void* data, size_t size ) {

	const uint8_t* at = static_cast < const uint8_t* > ( data );

	for ( size_t i = 0; i < size; i++ ) {

		value ^= at [ i ];
		value *= 1099511628211ull;

	}

}

void models::scene_hasher::number ( float item ) {

	bytes ( &item, sizeof ( item ) );

}

void models::scene_hasher::whole ( int32_t item ) {

	bytes ( &item, sizeof ( item ) );

}

void models::scene_hasher::words ( const base::text& item ) {

	const wchar_t* text = item.get ( );
	int32_t length = 0;

	while ( text && text [ length ] )
		length++;

	whole ( length );

	if ( length )
		bytes ( text, static_cast < size_t > ( length ) * sizeof ( wchar_t ) );

}

void models::scene_hasher::floats ( const float* items, int32_t count ) {

	whole ( count );

	if ( count > 0 )
		bytes ( items, static_cast < size_t > ( count ) * sizeof ( float ) );

}

void models::view_of_state ( const scene_state& state, scene_view& out ) {

	out.objects = &state.objects;
	out.lights = &state.lights;
	out.cameras = &state.cameras;
	out.empties = &state.empties;
	out.materials = &state.materials;
	out.strokes = &state.strokes;
	out.pencil_mods = &state.pencil_mods;
	out.channels = &state.channels;
	out.constraints = &state.constraints;
	out.strips = &state.strips;
	out.markers = &state.markers;
	out.poses = &state.poses;
	out.bone_constraints = &state.bone_constraints;
	out.compositor = &state.compositor;
	out.compositor_ready = state.compositor_ready;
	out.cursor = state.cursor;
	out.model_modifiers = &state.model_modifiers;
	out.sequencer = &state.sequencer;
	out.tints = &state.tints;
	out.sim_frames = state.sim_frames;

}

uint64_t models::hash_scene_view ( const scene_view& state ) {

	scene_hasher h;

	auto links = [ & ] ( const scene_links& item ) {

		h.words ( item.parent );
		h.words ( item.collection );
		h.whole ( item.hidden ? 1 : 0 );
		h.whole ( item.locked ? 1 : 0 );

	};

	auto graph = [ & ] ( const assets::node_graph& item ) {

		h.whole ( item.nodes.count ( ) );

		for ( const assets::graph_node& node : item.nodes ) {

			h.whole ( node.kind );
			h.number ( node.x );
			h.number ( node.y );
			h.floats ( node.values, assets::node_value_count );

		}

		h.whole ( item.links.count ( ) );

		for ( const assets::graph_link& link : item.links ) {

			h.whole ( link.from );
			h.whole ( link.to );
			h.whole ( link.socket );

		}

	};

	auto curve = [ & ] ( const assets::anim_curve& item ) {

		h.whole ( item.keys.count ( ) );

		for ( const assets::curve_key& key : item.keys ) {

			h.number ( key.frame );
			h.number ( key.value );
			h.whole ( static_cast < int32_t > ( key.shape ) );
			h.number ( key.in_slope );
			h.number ( key.out_slope );
			h.whole ( key.free_handles ? 1 : 0 );

		}

		h.whole ( static_cast < int32_t > ( item.extend ) );
		h.number ( item.noise_amount );
		h.number ( item.noise_scale );

	};

	h.whole ( state.objects->count ( ) );

	for ( const scene_object& item : *state.objects ) {

		h.words ( item.name );
		h.words ( item.path );
		h.floats ( item.position, 3 );
		h.floats ( item.turn, 3 );
		h.number ( item.scale );
		h.floats ( item.color, 3 );
		h.number ( item.roughness );
		h.floats ( item.positions.data ( ), item.positions.count ( ) );
		h.floats ( item.normals.data ( ), item.normals.count ( ) );
		h.floats ( item.uvs.data ( ), item.uvs.count ( ) );
		h.whole ( item.triangles.count ( ) );

		if ( !item.triangles.empty ( ) )
			h.bytes ( item.triangles.data ( ), item.triangles.size ( ) * sizeof ( uint32_t ) );

		h.words ( item.source );
		links ( item.links );
		h.whole ( item.modifiers.count ( ) );

		for ( const assets::modifier_spec& spec : item.modifiers ) {

			h.whole ( static_cast < int32_t > ( spec.kind ) );
			h.whole ( spec.enabled ? 1 : 0 );
			h.floats ( spec.values, assets::modifier_value_count );
			h.words ( spec.target );

		}

		h.whole ( static_cast < int32_t > ( item.sim.kind ) );
		h.floats ( item.sim.values, assets::sim_value_count );
		h.whole ( item.baked.frames );
		h.whole ( item.baked.serial );
		h.whole ( item.shapes.count ( ) );

		for ( const scene_shape& shape : item.shapes ) {

			h.words ( shape.name );
			h.floats ( shape.positions.data ( ), shape.positions.count ( ) );
			h.number ( shape.weight );

		}

		h.whole ( static_cast < int32_t > ( item.generator.kind ) );
		h.words ( item.generator.source );
		h.words ( item.generator.profile );
		h.words ( item.generator.follow );
		h.words ( item.generator.fonts );
		h.words ( item.generator.letter_fonts );
		h.floats ( item.generator.points.data ( ), item.generator.points.count ( ) );
		h.floats ( item.generator.values, generator_value_count );
		h.words ( item.library );
		h.words ( item.library_name );
		h.bytes ( &item.overrides, sizeof ( item.overrides ) );
		h.whole ( ( item.holdout ? 1 : 0 ) + ( item.catcher ? 2 : 0 ) );
		h.floats ( item.edge_marks.data ( ), item.edge_marks.count ( ) );
		h.whole ( item.slots.count ( ) );

		for ( const object_slot& slot : item.slots ) {

			h.words ( slot.name );
			h.floats ( slot.color, 3 );
			h.number ( slot.roughness );
			h.number ( slot.metallic );

		}

		graph ( item.geometry );
		h.whole ( item.face_slots.count ( ) );

		if ( !item.face_slots.empty ( ) )
			h.bytes ( item.face_slots.data ( ), item.face_slots.size ( ) * sizeof ( int32_t ) );

	}

	h.whole ( state.lights->count ( ) );

	for ( const scene_light& item : *state.lights ) {

		h.words ( item.name );
		h.floats ( item.position, 3 );
		h.floats ( item.target, 3 );
		h.floats ( item.color, 3 );
		h.number ( item.power );
		h.number ( item.size );
		h.whole ( item.kind );
		h.number ( item.cone );
		h.number ( item.blend );
		h.words ( item.linked );
		h.whole ( item.exclude ? 1 : 0 );
		links ( item.links );

	}

	h.whole ( state.cameras->count ( ) );

	for ( const scene_camera& item : *state.cameras ) {

		h.words ( item.name );
		h.floats ( item.eye, 3 );
		h.floats ( item.target, 3 );
		h.number ( item.field );
		links ( item.links );

	}

	h.whole ( state.empties->count ( ) );

	for ( const scene_empty& item : *state.empties ) {

		h.words ( item.name );
		h.floats ( item.position, 3 );
		h.floats ( item.turn, 3 );
		h.number ( item.scale );
		links ( item.links );
		h.whole ( static_cast < int32_t > ( item.field.kind ) );
		h.floats ( item.field.position, 3 );
		h.floats ( item.field.axis, 3 );
		h.number ( item.field.strength );
		h.number ( item.field.falloff );

	}

	h.whole ( state.materials->count ( ) );

	for ( const pbr_material& item : *state.materials ) {

		h.words ( item.match );
		h.floats ( item.color, 3 );
		h.number ( item.roughness );
		h.number ( item.metallic );
		h.number ( item.sheen );
		h.floats ( item.emission, 3 );
		h.number ( item.transmission );
		h.number ( item.ior );
		h.number ( item.clearcoat );
		h.number ( item.clearcoat_roughness );
		h.number ( item.anisotropy );
		h.number ( item.subsurface );
		h.floats ( item.subsurface_color, 3 );
		h.number ( item.subsurface_radius );
		h.number ( item.volume_density );
		h.floats ( item.volume_color, 3 );
		h.floats ( item.subsurface_scale, 3 );
		h.number ( item.priority );
		graph ( item.shader );

	}

	h.whole ( state.strokes->count ( ) );

	for ( const pencil_stroke& item : *state.strokes ) {

		h.words ( item.layer );
		h.floats ( item.points.data ( ), item.points.count ( ) );
		h.floats ( item.color, 3 );
		h.number ( item.thickness );
		h.whole ( item.frame );

	}

	if ( state.pencil_mods ) {

		h.whole ( state.pencil_mods->count ( ) );

		for ( const assets::pencil_mod& item : *state.pencil_mods ) {

			h.whole ( static_cast < int32_t > ( item.kind ) );
			h.words ( item.layer );
			h.floats ( item.values, assets::pencil_mod_values );
			h.whole ( item.enabled ? 1 : 0 );

		}

	}

	h.whole ( state.channels->count ( ) );

	for ( const scene_channel& item : *state.channels ) {

		h.words ( item.owner );
		h.words ( item.property );
		h.words ( item.action );
		curve ( item.curve );
		h.words ( item.driver );
		h.whole ( item.muted ? 1 : 0 );

	}

	h.whole ( state.constraints->count ( ) );

	for ( const scene_constraint& item : *state.constraints ) {

		h.words ( item.owner );
		h.whole ( static_cast < int32_t > ( item.kind ) );
		h.words ( item.target );
		h.floats ( item.values, constraint_value_count );
		h.number ( item.influence );
		h.whole ( item.enabled ? 1 : 0 );

	}

	h.whole ( state.strips->count ( ) );

	for ( const scene_strip& item : *state.strips ) {

		h.words ( item.action );
		h.number ( item.start );
		h.number ( item.scale );
		h.whole ( item.repeat );
		h.number ( item.influence );
		h.whole ( item.add ? 1 : 0 );
		h.whole ( item.muted ? 1 : 0 );

	}

	h.whole ( state.markers->count ( ) );

	for ( const scene_marker& item : *state.markers ) {

		h.words ( item.name );
		h.number ( item.frame );

	}

	h.whole ( state.poses->count ( ) );

	for ( const pose_entry& item : *state.poses ) {

		h.words ( item.name );
		h.whole ( item.bones.count ( ) );

		for ( const base::text& bone : item.bones )
			h.words ( bone );

		h.floats ( item.worlds.data ( ), item.worlds.count ( ) );

	}

	h.whole ( state.bone_constraints->count ( ) );

	for ( const bone_constraint& item : *state.bone_constraints ) {

		h.words ( item.bone );
		h.whole ( static_cast < int32_t > ( item.kind ) );
		h.words ( item.target );
		h.words ( item.pole );
		h.number ( item.influence );
		h.floats ( item.values, 6 );
		h.floats ( item.offset, 16 );
		h.whole ( item.enabled ? 1 : 0 );

	}

	graph ( *state.compositor );
	h.whole ( state.compositor_ready ? 1 : 0 );
	h.floats ( state.cursor, 3 );

	for ( int32_t m = 0; state.model_modifiers && m < state.model_modifiers->count ( ); m++ ) {

		const assets::modifier_spec& spec = ( *state.model_modifiers ) [ static_cast < size_t > ( m ) ];

		h.whole ( static_cast < int32_t > ( spec.kind ) );
		h.whole ( spec.enabled ? 1 : 0 );
		h.floats ( spec.values, assets::modifier_value_count );

	}

	if ( state.sequencer ) {

		h.whole ( state.sequencer->width );
		h.whole ( state.sequencer->height );
		h.whole ( state.sequencer->fps );
		h.whole ( state.sequencer->strips.count ( ) );

		for ( const assets::seq_strip& strip : state.sequencer->strips ) {

			h.whole ( static_cast < int32_t > ( strip.kind ) );
			h.words ( strip.path );
			h.whole ( strip.channel );
			h.whole ( strip.start );
			h.whole ( strip.length );
			h.whole ( strip.offset );
			h.floats ( strip.color, 3 );
			h.number ( strip.opacity );
			h.whole ( strip.fade_in );
			h.whole ( strip.fade_out );
			h.whole ( strip.blend );
			h.whole ( strip.muted ? 1 : 0 );
			h.floats ( strip.place, 2 );
			h.number ( strip.scale );
			h.whole ( strip.wipe );

		}

	}

	if ( state.tints ) {

		h.whole ( state.tints->count ( ) );
		h.floats ( state.tints->data ( ), state.tints->count ( ) );

	}

	h.whole ( state.sim_frames );

	return h.value;

}

void models::diff_canvas ( int32_t canvas, int32_t stride, const base::list < float >& before, const base::list < float >& after, canvas_patch& out ) {

	out = canvas_patch ( );
	out.canvas = canvas;
	out.stride = stride;

	if ( before.count ( ) != after.count ( ) || stride <= 0 )
		return;

	for ( int32_t i = 0; i + stride - 1 < after.count ( ); i += stride ) {

		size_t at = static_cast < size_t > ( i );
		bool same = true;

		for ( int32_t k = 0; same && k < stride; k++ )
			same = before [ at + static_cast < size_t > ( k ) ] == after [ at + static_cast < size_t > ( k ) ];

		if ( same )
			continue;

		out.texels.push ( i / stride );

		for ( int32_t k = 0; k < stride; k++ ) {

			out.before.push ( before [ at + static_cast < size_t > ( k ) ] );
			out.after.push ( after [ at + static_cast < size_t > ( k ) ] );

		}

	}

}

void models::apply_patch ( const canvas_patch& patch, bool forward, base::list < float >& target ) {

	const base::list < float >& values = forward ? patch.after : patch.before;
	size_t stride = static_cast < size_t > ( patch.stride );

	for ( int32_t i = 0; i < patch.texels.count ( ); i++ ) {

		size_t at = static_cast < size_t > ( patch.texels [ static_cast < size_t > ( i ) ] ) * stride;

		if ( at + stride > target.size ( ) )
			continue;

		for ( size_t k = 0; k < stride; k++ )
			target [ at + k ] = values [ static_cast < size_t > ( i ) * stride + k ];

	}

}