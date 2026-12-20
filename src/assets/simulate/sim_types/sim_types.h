#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace assets {

	enum class sim_kind : int32_t {

		NONE,
		RIGID,
		PASSIVE,
		CLOTH,
		SOFT,
		PARTICLES,
		HAIR,
		FLUID,
		SMOKE

	};

	enum class field_kind : int32_t {

		NONE,
		WIND,
		VORTEX,
		ATTRACT,
		TURBULENCE

	};

	constexpr int32_t sim_kind_count = 9;

	constexpr int32_t sim_value_count = 8;

	constexpr int32_t sim_substeps = 8;

	constexpr int32_t sim_frame_limit = 1000;

	constexpr int32_t sim_particle_limit = 20000;

	constexpr int32_t smoke_resolution_limit = 64;

	struct sim_info {

		const wchar_t* name;
		const wchar_t* about;
		const wchar_t* fields [ sim_value_count ];
		float defaults [ sim_value_count ];

	};

	struct sim_settings {

		sim_kind kind = sim_kind::NONE;
		float values [ sim_value_count ] = { };
		base::list < float > pins;
		base::list < float > groom;
		base::list < float > trim;

	};

	struct sim_cache {

		int32_t frames = 0;
		int32_t stride = 0;
		int32_t serial = 0;
		int32_t grid [ 3 ] = { };
		float bounds [ 6 ] = { };
		float start [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };
		float origin [ 3 ] = { };
		base::list < float > data;
		base::list < float > heat;

	};

	struct sim_field {

		field_kind kind = field_kind::NONE;
		float position [ 3 ] = { };
		float axis [ 3 ] = { 0.0f, 0.0f, 1.0f };
		float strength = 1.0f;
		float falloff = 0.0f;

	};

	struct sim_collider {

		float center [ 3 ] = { };
		float radius = 0.0f;
		float velocity [ 3 ] = { };
		float half [ 3 ] = { };
		bool box = false;
		bool mesh = false;
		base::list < float > corners;
		float cell = 0.0f;
		float low [ 3 ] = { };
		int32_t cells [ 3 ] = { };
		base::list < int32_t > starts;
		base::list < int32_t > items;

	};

	constexpr int32_t mesh_collider_cells = 48;

	struct sim_body {

		float center [ 3 ] = { };
		float half [ 3 ] = { };
		float rotation [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
		float velocity [ 3 ] = { };
		float spin [ 3 ] = { };
		float mass = 1.0f;
		float bounce = 0.3f;
		float friction = 0.5f;
		float radius = 1.0f;
		bool moving = true;

	};

	struct sim_world {

		float gravity = 386.0f;
		float ground = 0.0f;
		float fps = 24.0f;
		base::list < sim_field > fields;
		base::list < sim_collider > colliders;

	};

	struct deform_state {

		base::list < int32_t > seams;
		base::list < float > positions;
		base::list < float > previous;
		base::list < float > rest;
		base::list < float > inverse_mass;
		base::list < int32_t > map;
		base::list < int32_t > edges;
		base::list < float > lengths;
		base::list < int32_t > bends;
		base::list < float > bend_lengths;
		base::list < int32_t > faces;
		float rest_center [ 3 ] = { };
		float turn [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	};

	struct surface_sampler {

		base::list < float > sums;
		float total = 0.0f;

	};

}