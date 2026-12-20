#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"
#include "assets/modifiers/modifier_types/modifier_types.h"
#include "assets/simulate/sim_types/sim_types.h"
#include "assets/anim_curve/anim_curve.h"
#include "assets/node_graph/node_graph.h"
#include "assets/audio/wave/wave.h"

namespace models {

	struct text_letter {

		base::list < float > points;
		base::list < int32_t > ends;
		float center = 0.0f;
		float width = 0.0f;

	};

	struct scene_sound {

		base::text path;
		float start = 0.0f;
		float volume = 1.0f;
		bool muted = false;
		bool loaded = false;
		assets::sound_pcm pcm;
		base::list < float > peaks;

	};

	constexpr int32_t scene_item_limit = 64;

	constexpr int32_t scene_depth_limit = 32;

	constexpr int32_t scene_field_room = 11;

	enum class scene_kind : int32_t {

		NONE,
		OBJECT,
		CAMERA,
		LIGHT,
		EMPTY

	};

	struct scene_ref {

		scene_kind kind = scene_kind::NONE;
		int32_t index = -1;

	};

	struct scene_row {

		scene_ref ref;
		int32_t depth = 0;

	};

	struct scene_matrix {

		float m [ 12 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f };

	};

	struct scene_links {

		base::text parent;
		base::text collection;
		bool hidden = false;
		bool locked = false;
		base::text tags;

	};

	struct udim_set {

		base::text material;
		int32_t grid = 1;
		int32_t tile = 512;
		base::text pattern;

	};

	struct scene_view_layer {

		base::text name;
		base::text excluded;

	};

	struct scene_empty {

		base::text name;
		float position [ 3 ] = { };
		float turn [ 3 ] = { };
		float scale = 1.0f;
		scene_links links;
		assets::sim_field field;
		base::text library;
		base::text library_name;

	};

	struct pbr_material {

		base::text match;
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float roughness = 0.55f;
		float metallic = 0.0f;
		float sheen = 0.0f;
		float emission [ 3 ] = { };
		float transmission = 0.0f;
		float ior = 1.45f;
		float clearcoat = 0.0f;
		float clearcoat_roughness = 0.05f;
		float anisotropy = 0.0f;
		float subsurface = 0.0f;
		float subsurface_color [ 3 ] = { 1.0f, 0.4f, 0.3f };
		float subsurface_radius = 0.0f;
		float volume_density = 0.0f;
		float volume_color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float subsurface_scale [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float priority = 0.0f;
		assets::node_graph shader;
		base::text picture;
		base::text tags;

	};

	enum class bone_constraint_kind : int32_t {

		COPY_LOCATION,
		COPY_ROTATION,
		TRACK_TO,
		STRETCH_TO,
		LIMIT_LOCATION,
		CHILD_OF,
		IK,
		LIMIT_ROTATION,
		DAMPED_TRACK,
		SPLINE_IK

	};

	constexpr int32_t bone_constraint_kind_count = 10;

	struct bone_constraint {

		base::text bone;
		bone_constraint_kind kind = bone_constraint_kind::COPY_LOCATION;
		base::text target;
		base::text pole;
		float influence = 1.0f;
		float values [ 6 ] = { };
		float offset [ 16 ] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
		bool enabled = true;
		bool axes = false;

	};

	struct pose_entry {

		base::text name;
		base::list < base::text > bones;
		base::list < float > worlds;

	};

	struct scene_camera {

		base::text name;
		float eye [ 3 ] = { };
		float target [ 3 ] = { };
		float field = 30.0f;
		scene_links links;
		base::text library;
		base::text library_name;

	};

	struct scene_light {

		base::text name;
		float position [ 3 ] = { };
		float target [ 3 ] = { };
		float color [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float power = 3.0f;
		float size = 10.0f;
		int32_t kind = 0;
		float cone = 45.0f;
		float blend = 0.2f;
		scene_links links;
		base::text linked;
		bool exclude = false;
		base::text library;
		base::text library_name;

	};

	enum class generator_kind : int32_t {

		NONE,
		CURVE,
		NURBS,
		TEXT,
		METABALL,
		OCEAN

	};

	constexpr int32_t generator_kind_count = 6;

	constexpr int32_t generator_value_count = 6;

	struct scene_generator {

		generator_kind kind = generator_kind::NONE;
		base::text source;
		base::text profile;
		base::text follow;
		base::text fonts;
		base::text letter_fonts;
		base::list < float > points;
		float values [ generator_value_count ] = { };

	};

	struct scene_shape {

		base::text name;
		base::list < float > positions;
		float weight = 0.0f;

	};

	struct pencil_stroke {

		base::text layer;
		base::list < float > points;
		float color [ 3 ] = { 0.1f, 0.1f, 0.12f };
		float thickness = 0.4f;
		int32_t frame = -1;
		bool filled = false;
		int32_t fill_style = 0;
		float fill_second [ 3 ] = { 1.0f, 1.0f, 1.0f };
		float fill_angle = 0.0f;
		base::text fill_picture;

	};

	struct object_slot {

		base::text name;
		float color [ 3 ] = { 0.7f, 0.7f, 0.7f };
		float roughness = 0.6f;
		float metallic = 0.0f;

	};

	struct scene_object {

		base::text name;
		base::text path;
		float position [ 3 ] = { };
		float turn [ 3 ] = { };
		float scale = 1.0f;
		float color [ 3 ] = { 0.7f, 0.7f, 0.7f };
		float roughness = 0.6f;
		base::list < float > positions;
		base::list < float > normals;
		base::list < float > uvs;
		base::list < uint32_t > triangles;
		base::text source;
		scene_links links;
		base::list < assets::modifier_spec > modifiers;
		assets::sim_settings sim;
		assets::sim_cache baked;
		base::list < scene_shape > shapes;
		scene_generator generator;
		base::text library;
		base::text library_name;
		int32_t overrides = 0;
		bool holdout = false;
		bool catcher = false;
		base::list < float > edge_marks;
		base::list < object_slot > slots;
		base::list < int32_t > face_slots;
		assets::node_graph geometry;

	};

	enum class constraint_kind : int32_t {

		COPY_LOCATION,
		COPY_ROTATION,
		COPY_SCALE,
		TRACK_TO,
		FOLLOW_PATH,
		LIMIT_LOCATION,
		FLOOR,
		DAMPED_TRACK

	};

	constexpr int32_t constraint_kind_count = 8;

	constexpr int32_t constraint_value_count = 6;

	struct scene_channel {

		base::text owner;
		base::text property;
		base::text action;
		assets::anim_curve curve;
		base::text driver;
		bool muted = false;

	};

	struct scene_constraint {

		base::text owner;
		constraint_kind kind = constraint_kind::TRACK_TO;
		base::text target;
		float values [ constraint_value_count ] = { };
		float influence = 1.0f;
		bool enabled = true;

	};

	struct scene_strip {

		base::text action;
		float start = 0.0f;
		float scale = 1.0f;
		int32_t repeat = 1;
		float influence = 1.0f;
		bool add = false;
		bool muted = false;

	};

	struct scene_marker {

		base::text name;
		float frame = 0.0f;

	};

	struct addon_input {

		base::text name;
		base::text fallback;
		base::text about;

	};

	struct addon_entry {

		base::text name;
		base::text about;
		base::text menu;
		base::text path;
		base::list < addon_input > inputs;
		base::list < base::text > lines;
		bool enabled = true;

	};

	struct object_cache {

		uint64_t key = 0;
		bool valid = false;
		assets::mod_mesh mesh;
		base::text problem;

	};

}