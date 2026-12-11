#pragma once

#include "editor/shared/scene_types/scene_types.h"
#include "assets/node_graph/node_graph.h"
#include "assets/paint_layers/paint_layers.h"
#include "assets/sequencer/sequencer.h"
#include "assets/paint/paint.h"
#include "assets/pencil_effects/pencil_effects.h"

namespace models {

	struct scene_state {

		base::list < scene_object > objects;
		base::list < scene_light > lights;
		base::list < scene_camera > cameras;
		base::list < scene_empty > empties;
		base::list < pbr_material > materials;
		base::list < pencil_stroke > strokes;
		base::list < assets::pencil_mod > pencil_mods;
		base::list < scene_channel > channels;
		base::list < scene_constraint > constraints;
		base::list < scene_strip > strips;
		base::list < scene_marker > markers;
		base::list < pose_entry > poses;
		base::list < bone_constraint > bone_constraints;
		assets::node_graph compositor;
		bool compositor_ready = false;
		float cursor [ 3 ] = { };
		base::list < assets::modifier_spec > model_modifiers;
		assets::seq_project sequencer;
		base::list < float > tints;
		int32_t sim_frames = 0;

	};

	struct canvas_patch {

		int32_t canvas = -1;
		int32_t stride = 3;
		base::list < int32_t > texels;
		base::list < float > before;
		base::list < float > after;

	};

	struct layer_state {

		base::list < assets::paint_layer > layers;
		base::list < float > bottom;
		int32_t active = -1;
		int32_t canvas = -1;
		base::list < assets::paint_stack > parked;

	};

	struct scene_step {

		base::text label;
		int32_t model_at = 0;
		bool has_state = false;
		scene_state before;
		scene_state after;
		base::list < canvas_patch > patches;
		bool has_layers = false;
		layer_state layers_before;
		layer_state layers_after;
		base::list < assets::paint_canvas > added;

	};

	struct scene_hasher {

		uint64_t value = 1469598103934665603ull;

		void bytes ( const void* data, size_t size );

		void number ( float item );

		void whole ( int32_t item );

		void words ( const base::text& item );

		void floats ( const float* items, int32_t count );

	};

	struct scene_view {

		const base::list < scene_object >* objects = nullptr;
		const base::list < scene_light >* lights = nullptr;
		const base::list < scene_camera >* cameras = nullptr;
		const base::list < scene_empty >* empties = nullptr;
		const base::list < pbr_material >* materials = nullptr;
		const base::list < pencil_stroke >* strokes = nullptr;
		const base::list < assets::pencil_mod >* pencil_mods = nullptr;
		const base::list < scene_channel >* channels = nullptr;
		const base::list < scene_constraint >* constraints = nullptr;
		const base::list < scene_strip >* strips = nullptr;
		const base::list < scene_marker >* markers = nullptr;
		const base::list < pose_entry >* poses = nullptr;
		const base::list < bone_constraint >* bone_constraints = nullptr;
		const assets::node_graph* compositor = nullptr;
		bool compositor_ready = false;
		const float* cursor = nullptr;
		const base::list < assets::modifier_spec >* model_modifiers = nullptr;
		const assets::seq_project* sequencer = nullptr;
		const base::list < float >* tints = nullptr;
		int32_t sim_frames = 0;

	};

	void view_of_state ( const scene_state& state, scene_view& out );

	uint64_t hash_scene_view ( const scene_view& state );

	void diff_canvas ( int32_t canvas, int32_t stride, const base::list < float >& before, const base::list < float >& after, canvas_patch& out );

	void apply_patch ( const canvas_patch& patch, bool forward, base::list < float >& target );

}