#pragma once

#include "shell/kit/kit.h"
#include "editor/shared/services/services.h"
#include "editor/shared/model_scene/model_scene.h"
#include "editor/shared/doc_history/doc_history.h"
#include "editor/shared/local_archive/local_archive.h"
#include "render/camera/camera.h"
#include "render/video/video.h"
#include "render/trace/scene/scene.h"
#include "render/trace/film/film.h"
#include "render/realtime/realtime.h"
#include "render/gpu_trace/gpu_trace.h"
#include "editor/shared/sample_path/sample_path.h"
#include "render/line_art/line_art.h"
#include "assets/auto_rig/auto_rig.h"
#include "assets/abc_io/abc_io.h"
#include "assets/studio_mdl/studio_mdl.h"
#include "assets/track_features/track_features.h"
#include "loader/images/images.h"
#include "assets/pencil_fill/pencil_fill.h"
#include "render/typeface/typeface.h"
#include "editor/shared/layout/layout.h"
#include "assets/editable_doc/editable_doc.h"
#include "assets/model_outline/model_outline.h"
#include "assets/vmdl/vmdl.h"
#include "assets/mtl_io/mtl_io.h"
#include "assets/anim/anim.h"
#include "assets/nm_anim/nm_anim.h"
#include "assets/nm_graph/nm_graph.h"
#include "assets/keys/keys.h"
#include "assets/weights/weights.h"
#include "assets/mesh_import/mesh_import.h"
#include "assets/paint/paint.h"
#include "assets/paint_brush/paint_brush.h"
#include "assets/paint_layers/paint_layers.h"
#include "editor/shared/scene_state/scene_state.h"
#include "editor/shared/seq_cache/seq_cache.h"
#include "assets/sequencer/sequencer.h"
#include "assets/sculpt_session/sculpt_session.h"
#include "assets/texture/texture.h"
#include "editor/shared/scene_types/scene_types.h"
#include "editor/shared/asset_entry/asset_entry.h"
#include "assets/node_graph/node_graph.h"
#include "base/writer/writer.h"
#include "base/long_writer/long_writer.h"
#include "shell/keymap/keymap.h"
#include "platform/audio/audio.h"

namespace models {

	using plugin::tone;

	namespace metric = ui::metric;

	constexpr int32_t plugin_command_count = 1;

	constexpr int32_t self_test_room = 16384;

	struct script_run;

	struct vertex_span {

		int32_t mesh = -1;
		int32_t buffer = -1;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct model_companion {

		base::text path;
		base::text attach;
		assets::model_mesh mesh;
		base::list < int32_t > bones;
		int32_t matched = 0;
		base::list < base::text > attachment_names;
		base::list < int32_t > attachment_bones;
		base::list < float > attachment_offsets;

	};

	struct studio_request {

		int32_t width = 1920;
		int32_t height = 1080;
		int32_t samples = 128;
		int32_t bounces = 4;
		int32_t frames = 1;
		int32_t first_frame = 0;
		int32_t frame_step = 1;
		float yaw = 35.0f;
		float pitch = 8.0f;
		float zoom = 1.0f;
		float turn = 0.0f;
		float field = 30.0f;
		float exposure = 1.0f;
		float focus = -1.0f;
		bool light = false;
		bool animate = false;
		bool denoise = true;
		base::text finishes;
		base::text camera;
		base::text camera_path;
		int32_t lights = 0;
		float aperture = 0.0f;
		float focus_distance = 0.0f;
		float shutter = 0.0f;
		float region [ 4 ] = { 0.0f, 0.0f, 1.0f, 1.0f };
		float adaptive = 0.0f;
		float fog_density = 0.0f;
		float fog_color [ 3 ] = { 0.8f, 0.8f, 0.85f };
		float fog_height = 1e30f;
		bool passes = false;
		bool caustics = false;
		bool transparent = false;
		int32_t quality = 92;
		bool queue = false;
		bool realtime = false;
		bool gpu = false;

	};

	struct render_entry {

		base::text path;
		studio_request request;

	};

	struct render_task {

		bool gpu = false;
		bool gpu_used = false;
		const wchar_t* gpu_reason = nullptr;
		bool realtime = false;
		render::realtime_settings look;
		render::realtime_probes probes;
		base::list < render::trace_scene > blur_scenes;
		assets::hdr_image sky;
		render::sun_table sky_sun;
		bool active = false;
		base::text path;
		studio_request request;
		bool video = false;
		bool exr = false;
		bool jpeg = false;
		bool still = false;
		bool clip = false;
		bool loops = true;
		int32_t clip_frames = 0;
		int32_t frame = 0;
		int32_t sim_start = 0;
		float scene_time = 0.0f;
		int32_t triangles = 0;
		float bounds [ 6 ] = { };
		render::trace_scene scene;
		base::list < int32_t > slots;
		base::list < float > world;
		base::list < float > posed;
		base::list < uint8_t > pixels;
		render::video_writer writer;
		render::trace_settings settings;
		render::trace_camera camera;
		render::trace_buffers buffers;
		void* thread = nullptr;
		volatile int32_t done = 0;
		volatile int32_t stop = 0;
		volatile int32_t rows = 0;
		bool traced = false;

	};

	constexpr int32_t workspace_slots = 8;

	struct workspace_state {

		bool used = false;
		base::text dock;
		render::orbit_camera camera;
		int32_t select_mode = 0;
		int32_t gizmo_mode = 0;
		plugin::scene_view render_mode = plugin::scene_view::LIT;

	};

	class editor : public plugin::kit, public plugin::tool, public services::model_editing {

	public:

		const plugin::about& describe ( ) const override;

		void attach ( plugin::host& owner_host ) override;

		int32_t command_count ( ) const override;

		const plugin::command_info* command ( int32_t index ) const override;

		void run ( int32_t index ) override;

		void draw ( math::rect area ) override;

		bool alone ( ) const override;

		bool script ( const wchar_t* word, const wchar_t* rest ) override;

		bool script_word ( const wchar_t* word, const wchar_t* rest );

		bool wants_scene ( ) const override;

		void render_scene ( ) override;

		void lost_device ( ) override;

		void draw_model_viewport ( math::rect view );

		void build_model_overlay ( );

		void build_grid_overlay ( );

		bool model_view_set ( const wchar_t* name, const wchar_t* value, base::writer& note );

		void draw_model_markers ( math::rect view );

		bool model_set_value ( int32_t block, int32_t item, const wchar_t* text, const wchar_t* label );

		bool model_undo ( );

		bool model_redo ( );

		void model_go ( int32_t at );

		void draw_model_history ( math::rect area );

		bool model_save ( const wchar_t* folder );

		base::text model_save_note;

		plugin::field model_save_folder;

		void model_rebuild ( );

		doc_history::history model_steps;

		plugin::field inspector_edit;

		int32_t inspector_edit_block = -1;

		int32_t inspector_edit_item = -1;

		double inspector_edit_started = 0.0;

		bool key ( uint32_t code ) override;

		int32_t model_bone_index ( const wchar_t* name ) const;

		bool model_attachment_point ( int32_t row, float* out ) const;

		render::orbit_camera model_camera;

		stage::model_scene model_stage;

		stage::scene_frame model_frame;

		base::list < float > model_lines;

		int32_t model_lines_revision = 0;

		int32_t model_mesh_revision = 0;

		int32_t model_overlay_pick = -2;

		plugin::scene_view model_render_mode = plugin::scene_view::LIT;

		bool model_scene_wanted = false;

		bool model_frame_pending = false;

		bool model_show_bones = true;

		bool model_show_grid = true;

		int32_t model_grid_revision = -1;

		float model_grid_tone = -1.0f;

		bool model_show_hitboxes = true;

		void build_hitbox_overlay ( );

		void build_physics_overlay ( );

		bool model_show_physics = false;

		bool model_fit_hitbox ( int32_t row );

		bool model_transform_physics ( int32_t row, const float* offset, float scale );

		bool model_transform_mesh ( int32_t mesh, const float* offset, float scale );

		int32_t model_mesh_number ( int32_t row ) const;

		bool model_buffer_report ( base::writer& text ) const;

		float draw_mesh_tools ( float y, float left, float right );

		plugin::field model_mesh_field;

		base::list < int32_t > model_selection;

		base::list < vertex_span > model_spans;

		int32_t model_span_total = 0;

		bool model_spans_ready = false;

		bool model_box_selecting = false;

		math::vec2 model_box_from;

		int32_t model_select_mode = 0;

		int32_t model_gizmo_mode = 0;

		int32_t model_gizmo_axis = -1;

		math::vec2 model_gizmo_from;

		math::vec2 model_gizmo_screen_axis;

		float model_gizmo_pixels_per_unit = 1.0f;

		int32_t model_gizmo_space = 0;

		int32_t model_gizmo_pivot = 0;

		float model_cursor_point [ 3 ] = { };

		bool model_cursor_shown = true;

		bool model_cursor ( const wchar_t* op, const wchar_t* values, base::writer& note );

		bool cursor_from_screen ( math::vec2 at, math::rect view, float* source );

		bool selection_source_center ( float* source );

		void draw_cursor_mark ( math::rect view );

		bool model_edge_marks ( const wchar_t* op, const wchar_t* name, const wchar_t* kind, double value, double angle, const wchar_t* edges, base::writer& note );

		bool object_base_mesh ( int32_t object, assets::mod_mesh& out );

		float draw_edge_panel ( math::rect area, float y, int32_t object );

		void draw_edge_marks ( math::rect view );

		int32_t model_edge_kind = 0;

		plugin::field model_edge_value;

		plugin::field model_edge_angle;

		float model_gizmo_step = 1.0f;

		wchar_t model_gizmo_typed [ 24 ] = { };

		int32_t model_gizmo_typed_length = 0;

		void model_gizmo_frame ( float* axes );

		bool model_gizmo_pivot_point ( float* source );

		bool model_gizmo_apply ( int32_t axis, float amount, base::writer& note );

		bool model_gizmo_options ( const wchar_t* space, const wchar_t* pivot, double step, base::writer& note );

		bool model_gizmo_type ( uint32_t code );

		void draw_gizmo_options ( math::rect view );

		plugin::field model_selection_field;

		bool model_refresh_spans ( );

		bool model_move_selection ( const float* offset, float scale );

		int32_t model_grow_selection ( );

		int32_t model_delete_faces ( );

		int32_t model_bind_selection ( int32_t bone );

		bool model_skeleton_edit ( int32_t op, const wchar_t* first, const wchar_t* second, const float* values, int32_t count, base::writer& note );

		bool model_hull_edit ( int32_t row, bool from_selection, base::writer& note );

		bool model_ragdoll ( float seconds, base::writer& note );

		bool model_joint_edit ( const wchar_t* op, int32_t index, int32_t body1, int32_t body2, const float* limits, base::writer& note );

		bool model_joint_report ( base::writer& text ) const;

		bool model_export_gltf ( const wchar_t* path, base::writer& note, float unit_scale = 1.0f );

		bool model_import_gltf ( const wchar_t* path, base::writer& note );

		bool model_export_file ( const wchar_t* path, base::writer& note );

		bool model_import_file ( const wchar_t* path, base::writer& note );

		int32_t model_weight_op ( int32_t op, int32_t bone, float amount, int32_t source_mesh, base::writer& note );

		float draw_bone_tools ( float y, float left, float right );

		float draw_attachment_tools ( float y, float left, float right );

		plugin::field model_bone_name_field;

		plugin::field model_bone_parent_field;

		plugin::field model_bone_pose_field;

		plugin::field model_attach_field;

		plugin::field model_weight_field;

		void draw_weight_marks ( math::rect view );

		int32_t model_select_box ( math::rect box, math::rect view, bool add );

		int32_t model_select_rule ( const wchar_t* rule, double value, bool add );

		int32_t model_select_graph_rule ( const wchar_t* rule, double value );

		void draw_selection_tools ( math::rect area );

		void draw_selection_marks ( math::rect view );

		bool model_play_effect ( int32_t row, const wchar_t* path );

		void model_stop_effect ( );

		float draw_attachment_effect ( float y, float left, float right );

		assets::particle_scene model_effect;

		stage::particle_stage model_effect_stage;

		stage::particle_player model_effect_player;

		base::text model_effect_path;

		int32_t model_effect_row = -1;

		plugin::field model_effect_field;

		const float* bone_world ( int32_t bone ) const;

		void model_load_animations ( const uint8_t* data, uint64_t size );

		bool model_pick_animation ( int32_t clip );

		void advance_model_animation ( );

		void draw_model_timeline ( math::rect area );

		int32_t model_clip_index ( const wchar_t* name ) const;

		assets::anim_set model_anims;

		int32_t model_anim = -1;

		double model_anim_time = 0.0;

		double model_anim_clock = 0.0;

		bool model_anim_playing = true;

		float model_anim_speed = 1.0f;

		int32_t model_anim_frame = -1;

		base::list < float > model_pose_world;

		base::list < float > model_skinned;

		bool model_skin_pending = false;

		int32_t model_anim_row = -1;

		bool model_animating ( ) const;

		bool model_posed ( ) const;

		bool model_solve_ik ( int32_t bone, const float* target, bool look_at );

		bool model_ik_active = false;

		base::list < pose_entry > model_poses;

		base::list < bone_constraint > model_bone_constraints;

		int32_t model_constraint_revision = 0;

		uint64_t model_constraint_key = 0;

		bool model_constrained = false;

		int32_t model_constraint_kind_pick = 0;

		plugin::field model_constraint_target_field;

		plugin::field model_constraint_pole_field;

		bool constraint_target_world ( const wchar_t* name, const base::list < float >& done, int32_t limit, float* out );

		bool spline_target_path ( const wchar_t* name, base::list < float >& out );

		void apply_bone_constraints ( base::list < float >& world );

		void update_bone_constraints ( );

		bool model_bone_constraint ( const wchar_t* op, const wchar_t* bone, const wchar_t* kind, const wchar_t* target, const wchar_t* pole, double influence, const wchar_t* values, int32_t index, base::writer& note );

		float draw_bone_constraints ( float y, float left, float right );

		float draw_material_panel ( float y, float left, float right, const wchar_t* name );

		float draw_detail_panel ( float y, float left, float right );

		plugin::field model_detail_remesh;

		plugin::field model_detail_high;

		plugin::field model_detail_folder;

		plugin::field model_detail_size;

		plugin::field model_material_fields [ 17 ];

		uint64_t model_material_fields_key = 0;

		bool model_pose_library ( const wchar_t* op, const wchar_t* name, double blend, base::writer& note );

		float draw_pose_library ( float y, float left, float right );

		plugin::field model_pose_name_field;

		plugin::field model_pose_blend_field;

		base::list < uint8_t > model_pose_atlas;

		uint64_t model_pose_atlas_key = 0;

		void pose_thumbs_ready ( );

		bool model_solve_aim ( int32_t bone, int32_t chain, const wchar_t* attachment, const float* target, base::writer& note );

		bool model_root_motion ( const wchar_t* op, const float* values, base::writer& note );

		bool model_blend_clip ( const wchar_t* other_path, float weight, bool additive, const wchar_t* mask_bone, const wchar_t* folder, base::writer& note );

		void model_frame_pose ( int32_t frame, base::list < float >& world );

		void model_frame_locals ( int32_t frame, base::list < assets::bone_pose >& pose );

		bool model_clip_locals ( base::list < assets::bone_pose >& poses, int32_t& frames, float& fps );

		int32_t model_onion_step = 0;

		int32_t model_onion_count = 2;

		void build_onion_overlay ( );

		bool model_set_onion ( int32_t step, int32_t count, base::writer& note );

		int32_t model_key_revision = 0;

		int32_t model_curve_bone = -1;

		int32_t model_curve_track = -1;

		int32_t model_curve_revision = -1;

		int32_t model_curve_drag = -1;

		int32_t model_curve_frame = 0;

		base::list < float > model_curve_cache;

		void draw_model_curves ( math::rect area );

		bool model_set_curve ( int32_t bone, int32_t frame, int32_t channel, float degrees, base::writer& note );

		bool model_curve_report ( int32_t bone, base::writer& text );

		assets::editable_doc model_graph_doc;

		int32_t model_graph_pick = -1;

		int32_t model_graph_fields_node = -1;

		plugin::field model_graph_node_fields [ 12 ];

		bool model_graph_reload ( );

		bool model_graph_set_field ( int32_t node, const wchar_t* key, const wchar_t* value, base::writer& note );

		bool model_graph_set_resource ( int32_t index, const wchar_t* path, base::writer& note );

		bool model_graph_change ( const wchar_t* op, const int32_t* numbers, const wchar_t* path, base::writer& note );

		bool model_save_graph ( const wchar_t* folder, base::writer& note );

		int32_t model_uv_mesh = -1;

		int32_t model_uv_call = 0;

		int32_t model_uv_revision = -1;

		base::list < float > model_uv_points;

		base::list < uint32_t > model_uv_triangles;

		bool model_uv_dragging = false;

		math::vec2 model_uv_from;

		bool model_unwrap ( int32_t mesh, int32_t call, float margin, base::writer& note, bool angle = false );

		bool model_move_uvs ( float du, float dv, float scale, float turn, base::writer& note );

		bool model_clip_file ( const wchar_t* op, const wchar_t* path, const wchar_t* folder, base::writer& note );

		void draw_model_uvs ( math::rect area );

		base::list < int32_t > model_uv_pins;

		base::list < float > model_uv_pinned;

		bool model_uv_edit ( const wchar_t* op, base::writer& note );

		bool model_uv_keep_pins ( int32_t mesh, base::writer& note );

		base::list < addon_entry > model_addons;

		base::text model_addon_folder;

		plugin::field model_shader_picture;
		bool model_addons_loaded = false;
		int32_t model_addon_revision = 0;

		int32_t find_addon ( const wchar_t* name );

		bool model_addon_load ( const wchar_t* folder, base::writer& note );

		bool model_addon_run ( int32_t index, const plugin::mcp_argument* args, int32_t count, base::writer& note );

		bool model_addon_tool ( const wchar_t* op, const wchar_t* name, const wchar_t* folder, const wchar_t* values, base::writer& note );

		bool model_clip_events ( const wchar_t* op, int32_t index, const wchar_t* id, float start, float duration, base::writer& note );

		bool model_open_graph ( const wchar_t* path );

		bool model_set_graph_value ( const wchar_t* parameter, const wchar_t* value );

		bool model_drive_graph ( );

		void draw_model_graph ( math::rect area );

		assets::nm_graph model_graph;
		base::list < assets::nm_graph > model_graph_children;

		assets::nm_graph_values model_graph_values;

		base::list < int32_t > model_graph_active;

		base::text model_graph_path;

		int32_t model_graph_clip = -1;

		bool model_graph_open = false;

		plugin::field model_graph_fields [ 24 ];

		bool model_current_clip ( base::text& name, int32_t& frames, float& fps, bool& loops ) const;

		bool model_play_game_clip ( const wchar_t* path );

		int32_t model_find_game_clips ( const wchar_t* filter, int32_t limit, base::list < base::text >& out, base::list < int32_t >& matched );

		int32_t model_skeleton_matches ( const wchar_t* skeleton_path );

		assets::nm_clip model_game_clip;

		base::text model_game_path;

		int32_t model_game_part = -1;

		base::list < int32_t > model_game_map;

		bool model_game_active = false;

		assets::editable_doc model_game_doc;

		assets::nm_skeleton model_native_skeleton;

		assets::editable_doc model_native_skeleton_doc;

		bool model_native_skeleton_set = false;

		bool model_nm_skeleton ( const wchar_t* path, assets::nm_skeleton& out );

		bool model_new_native_clip ( int32_t frames, float fps, base::writer& note );

		bool model_write_native_skeleton ( const wchar_t* folder, base::writer& note );

		bool model_rotate_clip_bone ( int32_t bone, const float* axis, float degrees );

		bool model_save_clip ( const wchar_t* folder, base::writer& note );

		base::list < assets::key_track > model_keys;

		assets::nm_clip_data model_key_base;

		bool model_key_base_set = false;

		bool model_rebake_keys ( );

		bool model_set_key ( int32_t bone, int32_t frame, const float* degrees, const float* translation, base::writer& note );

		bool model_clear_keys ( int32_t bone, int32_t frame, base::writer& note );

		bool model_key_report ( base::writer& text ) const;

		void draw_model_dope ( math::rect area );

		bool model_retarget_clip ( const wchar_t* template_path, const wchar_t* folder, base::writer& note );

		bool model_new_clip ( int32_t frames, float fps, base::writer& note );

		bool model_viewmodel_camera = false;

		float model_viewmodel_eye [ 3 ] = { -18.0f, -5.0f, 3.5f };

		render::orbit_camera model_saved_camera;

		void model_set_viewmodel_camera ( bool on, float fov );

		bool model_turntable_begin ( const wchar_t* target, int32_t frames, bool video, base::writer& note );

		void model_turntable_capture ( );

		bool model_render ( const wchar_t* path, const studio_request& request, base::writer& note );

		bool render_task_begin ( render_task& task, const wchar_t* path, const studio_request& request, base::writer& note );

		void render_task_prepare ( render_task& task );

		bool render_task_frame ( render_task& task, base::writer& note );

		bool render_task_end ( render_task& task, base::writer& note );

		bool model_render_queue ( const wchar_t* op, const wchar_t* path, const studio_request& request, int32_t index, base::writer& note );

		void advance_render_queue ( );

		void detach ( ) override;

		bool model_script ( const wchar_t* text, base::list < wchar_t >& out );

		bool script_execute ( script_run& run, int32_t from, int32_t to );

		bool script_command ( script_run& run, const wchar_t* line );

		bool script_invoke ( script_run& run, int32_t function, const base::list < base::text >& arguments, double& result );

		bool generator_mesh ( int32_t object, assets::mod_mesh& out, uint64_t* key );

		bool text_outline ( const wchar_t* text, float size, int32_t steps, base::list < float >& points, base::list < int32_t >& ends );

		bool model_generate ( const wchar_t* op, const wchar_t* name, const wchar_t* kind, const wchar_t* source, const wchar_t* values, const wchar_t* points, base::writer& note );

		render::typeface model_text_face;

		bool build_generated ( const scene_generator& generator, const base::list < float >& points, assets::mod_mesh& out, const base::list < float >* follow = nullptr, const base::list < float >* profile = nullptr );

		render::typeface* text_face ( int32_t slot, const wchar_t* fonts );

		bool text_letters ( const wchar_t* text, float size, int32_t steps, const wchar_t* fonts, const wchar_t* letter_fonts, base::list < text_letter >& out );

		bool generator_path ( int32_t object, const scene_matrix& into, base::list < float >& out );

		bool model_curve_text ( const wchar_t* op, const wchar_t* name, const wchar_t* value, const wchar_t* letters, base::writer& note );

		base::list < base::text > model_font_paths;

		base::list < render::typeface > model_fonts;

		plugin::field model_curve_text_fields [ 4 ];

		int32_t model_curve_text_for = -1;

		float draw_curve_text_panel ( math::rect area, float y, int32_t object );

		bool scan_assets ( const wchar_t* folder, base::list < asset_entry >& out, base::writer& note );

		bool model_assets ( const wchar_t* folder, const wchar_t* query, const wchar_t* kind, base::writer& note );

		bool model_library ( const wchar_t* op, const wchar_t* path, const wchar_t* names, base::writer& note );

		int32_t resolve_linked ( base::writer& note );

		int32_t linked_count ( ) const;

		bool model_asset_tags ( const wchar_t* op, const wchar_t* name, const wchar_t* tags, base::writer& note );

		float draw_library_panel ( math::rect area, float y, int32_t object );

		float draw_generator_panel ( math::rect area, float y, int32_t object );

		plugin::field model_generator_source;

		plugin::field model_generator_fields [ generator_value_count ];

		int32_t model_generator_for = -1;

		int32_t model_generator_revision = -1;

		bool model_text_face_tried = false;

		base::list < scene_channel > model_channels;

		base::list < scene_constraint > model_constraints;

		base::list < scene_strip > model_strips;

		base::list < scene_marker > model_markers;

		float model_scene_time = 0.0f;

		int32_t model_scene_start = 0;

		int32_t model_scene_end = 120;

		float model_scene_fps = 24.0f;

		bool model_scene_playing = false;

		double model_scene_clock = 0.0;

		float* scene_property ( scene_ref ref, const wchar_t* name );

		void scene_world_point ( scene_ref ref, float* out );

		void scene_evaluate ( float frame );

		void scene_constrain ( const scene_constraint& constraint, float frame );

		bool model_scene_animate ( const wchar_t* op, const wchar_t* name, const wchar_t* property, const wchar_t* values, double number, base::writer& note );

		void advance_scene_animation ( );

		bool scene_animated ( ) const;

		float draw_scene_timeline ( math::rect area );

		int32_t model_timeline_mode = 0;

		int32_t model_timeline_pick = -1;

		int32_t model_timeline_key = -1;

		int32_t model_timeline_handle = -1;

		float model_graph_range [ 2 ] = { 0.0f, 1.0f };

		bool model_timeline_dragging = false;

		base::list < int32_t > model_graph_keys;

		base::list < float > model_graph_drag_start;

		bool model_graph_boxing = false;

		bool model_graph_group = false;

		math::vec2 model_graph_box_from;

		math::vec2 model_graph_drag_mouse;

		bool graph_key_picked ( int32_t key ) const;

		int32_t graph_box_keys ( int32_t channel, float frame_low, float frame_high, float value_low, float value_high, bool add );

		bool graph_keys_begin_drag ( );

		void graph_keys_drag ( float frames, float value );

		int32_t graph_delete_keys ( );

		float draw_render_queue ( math::rect area, float y );

		float draw_render_settings ( math::rect area, float y );

		void render_fields_fill ( );

		bool render_settings_apply ( base::writer& note );

		studio_request model_render_settings;

		plugin::field model_render_fields [ 14 ];

		plugin::field model_render_output;

		bool model_render_fields_ready = false;

		base::list < render_entry > model_render_entries;

		assets::hdr_image model_sky;

		render::sun_table model_sky_sun;

		base::text model_sky_path;

		float model_sky_turn = 0.0f;

		float model_sky_strength = 1.0f;

		bool model_sky_shown = true;

		bool model_sky_studio = false;

		int32_t model_sky_revision = 0;

		int32_t model_sky_staged = -1;

		void model_sky_stage ( );

		plugin::field model_sky_field;

		bool model_environment ( const wchar_t* op, const wchar_t* path, double strength, double turn, const wchar_t* shown, const wchar_t* studio, base::writer& note );

		int32_t model_last_blur = 0;

		render_task model_render_now;

		render_task model_render_sync;

		base::list < base::text > model_render_log;

		bool model_write_passes ( const wchar_t* stem, const render::trace_buffers& buffers, base::writer& note );

		bool model_material_image ( const wchar_t* material, bool normal, assets::texture_image& out, int32_t& mode );

		int32_t model_obj_materials ( const wchar_t* obj_path, base::list < assets::obj_material >& out );

		bool model_material_cutout ( const wchar_t* material );

		void model_trace_materials ( const studio_request& request, render::trace_scene& scene, base::list < int32_t >& slots );

		void model_trace_geometry ( const base::list < float >* posed, const base::list < int32_t >& slots, render::trace_scene& scene );

		void model_trace_frame ( const studio_request& request, float turn, render::trace_scene& scene, float* bounds, bool fixed, render::trace_settings& settings, render::trace_camera& camera );

		bool model_turning = false;

		bool model_turn_video = false;

		int32_t model_turn_frame = 0;

		int32_t model_turn_total = 0;

		float model_turn_yaw = 0.0f;

		base::text model_turn_target;

		base::list < uint8_t > model_turn_pixels;

		render::video_writer model_video;

		bool model_browsing = false;

		plugin::field model_browse_field;

		base::text model_browse_filter;

		base::list < int32_t > model_browse_entries;

		const assets::asset_archive* model_browse_source = nullptr;

		float model_browse_offset = 0.0f;

		void model_browse_refresh ( );

		void draw_model_browser ( math::rect area );

		base::list < uint8_t > model_thumb_atlas;

		base::list < int32_t > model_thumb_entries;

		base::list < int32_t > model_thumb_failed;

		int32_t model_thumb_next = 0;

		int32_t model_thumb_wanted = -1;

		int32_t model_thumb_revision = 0;

		assets::model_mesh model_thumb_mesh;

		stage::model_scene model_thumb_stage;

		int32_t model_thumb_slot ( int32_t entry ) const;

		void model_thumb_render ( );

		bool model_fork ( const wchar_t* game_path, base::writer& note );

		layout::dock model_dock;

		int32_t model_panes [ 4 ] = { };

		bool model_headless ( ) const;

		bool model_layout_file ( base::writer& out ) const;

		void model_layout_setup ( );

		void model_layout_save ( );

		bool model_panes_op ( const wchar_t* op, const wchar_t* name, base::writer& note );

		base::list < assets::pencil_mod > model_pencil_mods;

		int32_t model_pencil_mod_pick = -1;

		plugin::field model_pencil_mod_field;

		int32_t model_pencil_mod_field_for = -2;

		void pencil_lines ( float frame, base::list < assets::pencil_line >& out );

		bool model_pencil_modifier ( const wchar_t* op, const wchar_t* kind, const wchar_t* layer, const wchar_t* values, int32_t index, base::writer& note );

		float draw_pencil_mod_panel ( math::rect area, float y );

		render::line_art_settings model_line_art;

		bool model_line_art_on = false;

		render::line_art_report model_line_art_last;

		plugin::field model_line_art_fields [ 3 ];

		int32_t model_line_art_for = -1;

		void line_art_describe ( base::writer& note );

		bool model_line_art_op ( const wchar_t* op, const wchar_t* kinds, const wchar_t* values, const wchar_t* color, base::writer& note );

		float draw_line_art_panel ( math::rect area, float y );

		plugin::field model_light_link_field;

		int32_t model_light_link_for = -1;

		bool model_last_alpha_cut = false;

		void light_link_targets ( const scene_light& light, render::trace_light& made );

		const wchar_t* light_kind_label ( int32_t light ) const;

		bool model_live_on = false;

		render_task model_live_task;

		base::list < float > model_live_sum;

		base::list < uint8_t > model_live_pixels;

		int32_t model_live_samples = 0;

		int32_t model_live_goal = 256;

		int32_t model_live_width = 0;

		int32_t model_live_height = 0;

		float model_live_scale = 0.4f;

		bool model_live_fresh = false;

		uint64_t model_live_scene_key = 0;

		uint64_t model_live_view_key = 0;

		int32_t model_picture_owner = 0;

		bool model_live_trace ( const wchar_t* op, double value, base::writer& note );

		void live_trace_camera ( render::trace_camera& camera, float aspect );

		bool live_trace_step ( math::rect view );

		void draw_live_trace ( math::rect view );

		float draw_live_panel ( math::rect area, float y );

		base::list < udim_set > model_udims;

		const udim_set* udim_for ( const wchar_t* material ) const;

		void udim_display_remap ( );

		const assets::model_part* udim_part ( const wchar_t* material ) const;

		int32_t udim_tiles_of ( const wchar_t* material, base::list < int32_t >& tiles ) const;

		int32_t udim_canvas ( const wchar_t* material ) const;

		bool udim_prepare ( const wchar_t* material, int32_t tile, base::writer& note );

		void udim_tile_cell ( const udim_set& set, int32_t number, int32_t& x, int32_t& y ) const;

		bool model_udim ( const wchar_t* op, const wchar_t* material, const wchar_t* pattern, double value, base::writer& note );

		float draw_udim_panel ( math::rect area, float y );

		plugin::field model_udim_field;

		int32_t model_rig_before = -1;

		int32_t model_rig_after = -1;

		bool auto_rig_plan ( const wchar_t* body, assets::rig_plan& plan, base::writer& note );

		bool model_auto_rig ( const wchar_t* op, const wchar_t* body, double controls, base::writer& note );

		float draw_auto_rig_panel ( math::rect area, float y );

		float section ( float left, float right, float y, const wchar_t* title, const wchar_t* status = nullptr );

		assets::track_session model_track;

		plugin::field model_track_field;

		bool tracking_picture ( int32_t index, loader::picture& out );

		bool tracking_pyramid ( int32_t index, assets::track_pyramid& out );

		void tracking_detect ( const assets::track_image& image, int32_t frame, int32_t wanted );

		bool model_track_camera ( const wchar_t* op, const wchar_t* text, double value, base::writer& note );

		void draw_track_view ( math::rect view );

		float draw_tracking_panel ( math::rect area, float y );

		bool model_gpu_trace ( const wchar_t* op, base::writer& note );

		render::gpu_tracer model_gpu_tracer;

		const wchar_t* model_gpu_reason = nullptr;

		bool model_gpu_live = false;

		bool model_realtime ( const wchar_t* op, double value, base::writer& note );

		float draw_realtime_panel ( math::rect area, float y );

		render::realtime_settings model_realtime_look;

		render::realtime_probes model_realtime_probes;

		int32_t model_live_engine = 0;

		int32_t live_trace_goal ( ) const;

		bool source1_build ( const wchar_t* name_given, assets::studio_model& made, base::writer& stem );

		bool model_source1 ( const wchar_t* op, const wchar_t* folder, const wchar_t* name, base::writer& note );

		bool alembic_gather ( int32_t frames, assets::abc_scene& scene, base::writer& note );

		bool alembic_place ( const assets::abc_scene& scene, base::writer& note );

		bool model_alembic ( const wchar_t* op, const wchar_t* file, int32_t frames, base::writer& note );

		float draw_alembic_panel ( math::rect area, float y );

		plugin::field model_alembic_field;

		bool model_light_link ( const wchar_t* op, const wchar_t* light, const wchar_t* objects, base::writer& note );

		bool model_holdout ( const wchar_t* op, const wchar_t* name, base::writer& note );

		bool model_light_paths ( const wchar_t* op, const wchar_t* value, base::writer& note );

		float draw_light_link_panel ( math::rect area, float y, int32_t light );

		float draw_holdout_panel ( math::rect area, float y, int32_t object );

		bool model_enter_workspace ( int32_t index );

		workspace_state model_workspaces [ workspace_slots ];

		int32_t model_workspace = 0;

		int32_t model_workspace_request = -1;
		bool model_export_vmdl ( const wchar_t* folder, base::writer& note );

		bool model_save_vpk ( const wchar_t* path, base::writer& note );

		assets::editable_doc model_original;

		bool model_diff_report ( base::writer& text ) const;

		bool model_check_report ( base::writer& text ) const;

		int32_t model_geometry_op ( const wchar_t* name, float amount, float depth, base::writer& note, int32_t segments = 1 );

		bool model_import_mesh ( const wchar_t* path, int32_t mesh, int32_t call, bool skeleton, base::writer& note );

		bool model_import_source ( const assets::import_mesh& source, int32_t mesh, int32_t call, bool skeleton, base::writer& note );

		bool model_body ( const wchar_t* spec, int32_t mesh, int32_t call, bool only, float margin, base::writer& note );

		bool model_paint ( const wchar_t* spec, int32_t mesh, int32_t call, int32_t size, bool fresh, base::writer& note );

		void model_show_canvas ( const assets::paint_canvas& canvas );

		base::list < assets::paint_canvas > model_canvases;

		base::list < scene_step > model_scene_undo;

		base::list < scene_step > model_scene_redo;

		scene_state model_scene_ref;

		uint64_t model_scene_ref_hash = 0;

		bool model_scene_ref_ready = false;

		base::list < base::list < float > > model_canvas_ref;

		int32_t model_canvas_revision = 0;

		int32_t model_canvas_ref_revision = -1;

		base::list < base::list < float > > model_mask_ref;

		layer_state model_layer_ref;

		int32_t model_layer_revision = 0;

		int32_t model_layer_ref_revision = -1;

		void model_layer_capture ( layer_state& out );

		void model_layer_restore ( const layer_state& state );

		int32_t model_scene_seen_at = 0;

		int32_t model_scene_seen_count = 0;

		double model_scene_watched = 0.0;

		bool model_scene_mouse_was = false;

		int32_t model_journal_hold = 0;

		plugin::field model_shape_name_field;

		plugin::field model_action_field;

		float draw_shape_panel ( math::rect area, float y, int32_t object );

		void model_scene_live ( scene_view& out );

		void model_scene_capture ( scene_state& out );

		void model_scene_restore ( const scene_state& state );

		void model_scene_resync ( );

		bool model_scene_watch ( const wchar_t* label );

		bool model_undo_any ( );

		bool model_redo_any ( );

		bool model_scene_history ( const wchar_t* op, base::writer& note );

		int32_t model_ensure_canvas ( const assets::model_part& part, int32_t size, bool fresh, base::writer& note );

		bool model_tex_on = false;

		assets::paint_brush model_tex_brush;

		int32_t model_tex_canvas = -1;

		render::trace_scene model_tex_scene;

		bool model_tex_bound = false;

		int32_t model_tex_revision = -1;

		bool model_tex_painting = false;

		bool model_tex_has_last = false;

		float model_tex_last [ 3 ] = { };

		math::vec2 model_tex_mouse;

		int32_t model_tex_dabs = 0;

		plugin::field model_tex_fields [ 5 ];

		bool model_paint_brush ( const wchar_t* op, const wchar_t* mode, const wchar_t* color, double radius, double strength, double hardness, const wchar_t* clone, const wchar_t* at, base::writer& note );

		base::list < assets::paint_layer > model_layers;

		base::list < float > model_layer_bottom;

		int32_t model_layer_active = -1;

		int32_t model_layer_canvas = -1;

		void layers_composite ( );

		base::list < assets::paint_stack > model_layer_parked;

		void layers_follow ( );

		int32_t tex_dab ( const assets::brush_stamp& stamp );

		bool model_paint_layers ( const wchar_t* op, const wchar_t* name, int32_t index, double value, base::writer& note );

		plugin::field model_layer_opacity_field;

		base::list < float > model_tints;

		int32_t model_tints_revision = 0;

		int32_t model_display_tints = -1;

		bool model_vpaint_on = false;

		bool model_vpaint_painting = false;

		bool model_vpaint_has_last = false;

		float model_vpaint_last [ 3 ] = { };

		int32_t model_vpaint_dabs = 0;

		float model_vpaint_color [ 4 ] = { 0.65f, 0.05f, 0.02f, 1.0f };

		float model_vpaint_radius = 4.0f;

		float model_vpaint_strength = 0.6f;

		plugin::field model_vpaint_fields [ 3 ];

		float model_vpaint_synced [ 5 ] = { };

		bool vertex_paint_hit ( const float* origin, const float* direction, float* out );

		int32_t vertex_paint_dab ( const float* center );

		bool model_vertex_colors ( const wchar_t* op, const wchar_t* color, double radius, double strength, const wchar_t* at, base::writer& note );

		bool model_here_open = false;

		int32_t model_here_request = -1;

		const shell::key_chord* model_key_bindings = nullptr;

		int32_t model_here_place ( );

		bool model_here ( const wchar_t* op, const wchar_t* place_name, base::long_writer& note );

		float draw_here_panel ( math::rect area, float y );

		bool model_send_to_game ( const wchar_t* target_name, const wchar_t* root_given, const wchar_t* addon_given, base::long_writer& note );

		float draw_send_panel ( math::rect area, float y );

		plugin::field model_send_fields [ 2 ];

		int32_t model_send_target = 0;

		bool model_history_saved = true;

		scene_sound model_sound;

		platform::audio_out model_sound_out;

		base::list < int16_t > model_sound_buffer;

		bool model_sound_live = false;

		int32_t model_sound_revision = 0;

		int32_t model_sound_scaled_revision = -1;

		float model_sound_scaled_volume = -1.0f;

		bool model_sound_dragging = false;

		float model_sound_drag_from = 0.0f;

		bool model_timeline_sound ( const wchar_t* op, const wchar_t* path, double start, double volume, base::writer& note );

		void model_sound_stop ( );

		bool model_sound_play_from ( float frame, double seconds_long );

		void model_sound_sync ( );

		plugin::field model_sound_fields [ 3 ];

		float model_sound_synced [ 2 ] = { -1e30f, -1e30f };

		float draw_sound_panel ( math::rect area, float y );

		void model_write_history ( assets::kv3_tree& tree, int32_t root );

		int32_t model_read_history ( const assets::kv3_tree& tree );

		bool model_undo_history ( const wchar_t* op, base::writer& note );

		bool vertex_paint_input ( math::rect view, uint64_t viewport_id );

		void draw_vertex_paint_ring ( math::rect view );

		float draw_vertex_paint_panel ( math::rect area, float y );

		float draw_paint_layer_panel ( float y, float left, float right );

		bool tex_hit_from_screen ( math::vec2 at, math::rect view, float* source, float* normal );

		bool tex_brush_input ( math::rect view, uint64_t viewport_id );

		void draw_tex_ring ( math::rect view );

		float draw_tex_panel ( math::rect area, float y );

		bool model_tex_uv_painting = false;

		base::text model_tex_object;

		int32_t model_tex_object_revision = -1;

		bool tex_paint_object ( const wchar_t* name, base::writer& note );

		plugin::field model_tex_stencil_field;

		int32_t model_handle_drag = -1;

		float model_handle_plane [ 4 ] = { };

		int32_t curve_handle_object ( );

		bool curve_handle_screen ( int32_t object, int32_t handle, math::rect view, float* world, math::vec2& out );

		void draw_curve_handles ( math::rect view );

		bool curve_handle_input ( math::rect view, uint64_t viewport_id );

		bool draw_uv_canvas ( math::rect square );

		base::list < pbr_material > model_pbr;

		base::list < scene_camera > model_cameras;

		base::list < scene_light > model_lights;

		base::list < scene_object > model_objects;

		base::list < scene_empty > model_empties;

		base::list < object_cache > model_object_caches;

		plugin::field model_modifier_fields [ assets::modifier_stack_limit * ( assets::modifier_value_count + 1 ) ];

		int32_t model_modifier_fields_for = -1;

		int32_t model_modifier_fields_revision = -1;

		scene_ref model_scene_pick;

		base::list < scene_ref > model_scene_more;

		bool model_click_armed = false;

		math::vec2 model_click_from;

		math::rect model_view_last = math::rect ( 0.0f, 0.0f, 1280.0f, 720.0f );

		bool scene_picked ( scene_ref ref );

		void scene_pick_set ( scene_ref ref, bool add );

		void scene_pick_clear ( );

		void scene_picks ( base::list < scene_ref >& out );

		bool scene_hit ( math::vec2 at, math::rect view, scene_ref& out );

		float scene_objects_ray ( const float* origin, const float* direction, int32_t& object );

		bool scene_pivot_point ( float* source );

		bool viewport_click ( math::vec2 at, math::rect view, bool add, base::writer& note );

		bool element_click ( math::vec2 at, math::rect view, bool add, base::writer& note );

		bool model_scene_pick_op ( const wchar_t* op, const wchar_t* names, const wchar_t* at, bool add, base::writer& note );

		bool editing_world_inverse ( scene_matrix& out );

		plugin::field model_scene_fields [ scene_field_room ];

		scene_ref model_scene_fields_for;

		int32_t model_scene_fields_revision = -1;

		int32_t model_lines_scene = -1;

		scene_ref model_lines_pick;

		base::text model_project_path;

		bool model_material_set ( const wchar_t* op, const pbr_material& value, base::writer& note );

		bool model_scene_camera ( const wchar_t* op, const scene_camera& value, base::writer& note );

		bool model_scene_light ( const wchar_t* op, const scene_light& value, base::writer& note );

		bool model_scene_object ( const wchar_t* op, const scene_object& value, base::writer& note );

		scene_ref scene_find ( const wchar_t* name );

		void scene_rows ( base::list < scene_row >& out );

		void scene_fields_fill ( );

		void scene_fields_apply ( int32_t which, base::writer& note );

		float draw_scene_inspector ( math::rect area, float y );

		void modifier_fields_fill ( int32_t object );

		float draw_modifier_panel ( math::rect area, float y, int32_t object );

		void build_scene_overlay ( );

		bool scene_gizmo_center ( float* view );

		bool scene_gizmo_apply ( const float* offset, const float* rotate, float scale, base::writer& note );

		scene_links* scene_links_of ( scene_ref ref );

		const wchar_t* scene_name_of ( scene_ref ref );

		void scene_world ( scene_ref ref, scene_matrix& out );

		const scene_object* scene_geometry ( const scene_object& object );

		void modifier_inputs ( int32_t object, base::list < assets::modifier_input >& out, uint64_t& key );

		const assets::mod_mesh& scene_mesh ( int32_t object );

		bool model_modifier ( const wchar_t* op, const wchar_t* object, const wchar_t* kind, const wchar_t* values, const wchar_t* target, int32_t index, base::writer& note );

		bool model_scene_node ( const wchar_t* op, const wchar_t* name, const wchar_t* value, base::writer& note );

		bool model_simulate ( const wchar_t* op, const wchar_t* name, const wchar_t* kind, const wchar_t* values, int32_t number, base::writer& note );

		void advance_simulation ( );

		void scene_sim_world ( assets::sim_world& out );

		bool sim_rigid_matrix ( int32_t object, scene_matrix& out );

		void sim_apply_mesh ( int32_t object, assets::mod_mesh& mesh );

		void sim_world_mesh ( int32_t object, assets::mod_mesh& out, scene_matrix& world );

		void sim_plain_mesh ( int32_t object, assets::mod_mesh& out );

		bool sim_trace_volume ( int32_t object, render::trace_scene& scene );

		bool model_sim_bake ( int32_t frames, base::writer& note );

		bool model_sim_bake_volume ( int32_t object, const assets::mod_mesh& mesh, const assets::sim_world& world, int32_t frames, assets::sim_cache& out );

		int32_t model_sim_serial = 0;

		float draw_sim_panel ( math::rect area, float y, scene_ref ref );

		void sim_fields_fill ( scene_ref ref );

		plugin::field model_sim_fields [ assets::sim_value_count ];

		scene_ref model_sim_fields_for;

		int32_t model_sim_fields_revision = -1;

		int32_t model_sim_frame = 0;

		int32_t model_sim_frames = 0;

		bool model_sim_playing = false;

		double model_sim_clock = 0.0;

		double model_sim_time = 0.0;

		bool model_scene_join ( const wchar_t* name, int32_t mesh, int32_t call, base::writer& note );

		bool model_scene_separate ( const wchar_t* name, base::writer& note );

		bool model_project_save ( const wchar_t* path, base::writer& note );

		bool model_project_open ( const wchar_t* path, base::writer& note );

		void model_trace_objects ( render::trace_scene& scene );

		int32_t model_object_material_base = -1;

		base::list < int32_t > model_object_material_first;

		assets::node_graph model_compositor;

		bool model_compositor_ready = false;

		bool model_node_view_open = false;

		int32_t model_node_pick = -1;

		int32_t model_node_drag = -1;

		int32_t model_link_from = -1;

		math::vec2 model_node_grab;

		float model_node_pan [ 2 ] = { 0.0f, 0.0f };

		plugin::field model_node_fields [ assets::node_value_count ];

		int32_t model_node_fields_for = -1;

		void ensure_compositor ( );

		bool model_compositor_op ( const wchar_t* op, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note );

		bool composite_buffers ( render::trace_buffers& buffers );

		bool model_compositor_sequence ( const wchar_t* from, const wchar_t* to, base::writer& note );

		plugin::field model_comp_from_field;

		plugin::field model_comp_to_field;

		plugin::scroller node_side_scroll;

		int32_t model_node_target = 0;

		int32_t model_shader_material = -1;

		int32_t model_geo_object = -1;

		assets::seq_project model_seq;

		base::list < seq_cached > model_seq_cache;

		base::list < seq_sound_cached > model_seq_sounds;
		seq_video_cached model_seq_videos [ seq_video_room ];
		int32_t model_seq_video_next = 0;

		int32_t model_seq_frame = 0;

		int32_t model_seq_pick = -1;

		int32_t model_seq_revision = 0;

		bool model_seq_open = false;

		int32_t model_seq_drag = -1;

		float model_seq_grab [ 2 ] = { };

		base::list < float > model_seq_preview;

		int32_t model_seq_preview_key = -1;

		plugin::field model_seq_fields [ 6 ];
		plugin::field model_seq_place;

		plugin::field model_seq_turn;

		plugin::field model_seq_crop;

		plugin::field model_seq_font;

		plugin::field model_seq_size;

		plugin::field model_seq_volume;

		plugin::scroller seq_side_scroll;
		bool model_fluid_meshed = false;

		int32_t model_seq_fields_for = -2;

		bool model_sequencer ( const wchar_t* op, const wchar_t* kind, const wchar_t* path, int32_t index, int32_t channel, int32_t start, int32_t length, const wchar_t* values, base::writer& note );

		void draw_sequencer_view ( math::rect area );

		bool model_geometry_nodes ( const wchar_t* op, const wchar_t* name, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note );

		int32_t model_graph_op ( assets::node_graph& graph, const assets::node_kind_info* kinds, int32_t kind_count, const wchar_t* title, const wchar_t* verb, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note );

		bool model_shader_op ( const wchar_t* op, const wchar_t* material, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, const wchar_t* values, double x, double y, base::writer& note );

		int32_t model_shader_program ( const pbr_material& item, render::trace_scene& scene );

		assets::node_graph* node_view_graph ( const assets::node_kind_info*& kinds, int32_t& kind_count );

		bool node_view_op ( const wchar_t* op, const wchar_t* kind, int32_t node, int32_t target, int32_t socket, double x, double y, base::writer& note );

		void draw_node_view ( math::rect area );

		base::list < pencil_stroke > model_strokes;

		bool model_pencil_on = false;

		bool model_pencil_drawing = false;

		bool model_pencil_keyed = false;
		bool model_pencil_fill = false;
		bool model_pencil_erasing = false;
		bool model_pencil_surface = false;

		bool pencil_surface_point ( const float* origin, const float* direction, float lift, float* source );

		int32_t pencil_erase_at ( const float* center, float radius );

		void pencil_fill_mesh ( const assets::pencil_line& stroke, base::list < float >& positions, base::list < float >& normals, base::list < uint32_t >& triangles, base::list < float >* uvs = nullptr );

		int32_t model_pencil_fill_style = 0;

		float model_pencil_fill_second [ 3 ] = { 1.0f, 1.0f, 1.0f };

		float model_pencil_fill_angle = 0.0f;

		base::text model_pencil_fill_picture;

		base::text model_pencil_picture_path;

		loader::picture model_pencil_picture;

		bool model_pencil_picture_read = false;

		plugin::field model_pencil_picture_field;

		plugin::field model_pencil_second_field;

		plugin::field model_pencil_angle_field;

		const loader::picture* pencil_fill_picture ( const wchar_t* path );

		bool pencil_fill_op ( const wchar_t* style, const wchar_t* color, const wchar_t* value, int32_t index, base::writer& note );

		pencil_stroke model_pencil_live;

		float model_pencil_color [ 3 ] = { 0.1f, 0.1f, 0.12f };

		float model_pencil_thickness = 0.4f;

		base::text model_pencil_layer = base::text ( L"Lines" );

		math::vec2 model_pencil_last;

		plugin::field model_pencil_layer_field;

		plugin::field model_pencil_color_field;

		plugin::field model_pencil_thickness_field;

		bool screen_ray ( math::vec2 at, math::rect view, float* origin, float* direction );

		bool pencil_point_from_screen ( math::vec2 at, math::rect view, float* source );

		bool pencil_shown ( int32_t stroke ) const;

		bool pencil_shown_at ( int32_t stroke, float frame ) const;

		bool model_paths_on = false;

		int32_t model_paths_every = 1;

		int32_t model_ghost_count = 0;

		int32_t model_ghost_step = 5;

		base::list < float > model_path_points;

		base::list < scene_ref > model_path_items;

		int32_t model_path_samples = 0;

		uint64_t model_path_key = 0;

		void model_motion_cache ( );

		void build_motion_overlay ( );

		bool model_motion_paths ( const wchar_t* op, double every, double count, double step, base::writer& note );

		float draw_motion_panel ( math::rect area, float y );

		bool model_ocean ( const wchar_t* op, const wchar_t* name, const double* settings, double x, double y, base::writer& note );

		bool model_fracture ( const wchar_t* name, int32_t pieces, int32_t seed, double gap, bool rigid, base::writer& note );

		plugin::field model_fracture_field;

		bool model_cloth ( const wchar_t* op, const wchar_t* name, const wchar_t* at, double radius, double sewing, base::writer& note );

		void build_pin_overlay ( );

		bool model_groom_on = false;

		bool model_groom_cut = false;

		bool model_groom_active = false;

		int32_t model_groom_object = -1;

		int32_t model_groom_strokes = 0;

		float model_groom_radius = 4.0f;

		float model_groom_strength = 0.8f;

		float model_groom_depth = 0.0f;

		float model_groom_last [ 3 ] = { };

		bool model_hair_rebake ( int32_t object, int32_t frames );

		int32_t hair_object ( const wchar_t* name );

		bool model_hair ( const wchar_t* op, const wchar_t* name, const wchar_t* at, const wchar_t* direction, double radius, double strength, base::writer& note );

		bool groom_hit ( const float* origin, const float* direction, float* center_view, float& depth );

		bool hair_groom_input ( math::rect view, uint64_t viewport_id );

		void draw_groom_ring ( math::rect view );

		float draw_hair_panel ( math::rect area, float y, int32_t object );

		bool model_retopo_on = false;

		bool model_retopo_held = false;

		base::text model_retopo_target;

		base::text model_retopo_object;

		base::list < float > model_retopo_points;

		float model_retopo_merge = 0.0f;

		float model_retopo_offset = -1.0f;

		float model_retopo_size = 1.0f;

		render::trace_scene model_retopo_surface;

		int32_t model_retopo_surface_for = -1;

		int32_t model_retopo_surface_size = 0;

		float model_retopo_surface_matrix [ 12 ] = { };

		bool retopo_objects ( int32_t& target, int32_t& object, bool create, base::writer& note );

		bool retopo_prepare ( int32_t target );

		float retopo_merge ( );

		float retopo_offset ( );

		void retopo_refresh ( int32_t object );

		bool retopo_commit ( const float* points, int32_t count, base::writer& note );

		bool retopo_place ( const float* point, bool close, base::writer& note );

		bool model_retopo ( const wchar_t* op, const wchar_t* target, const wchar_t* object, const wchar_t* points, double value, base::writer& note );

		bool retopo_pick ( math::vec2 at, math::rect view, float* source );

		bool retopo_input ( math::rect view, uint64_t viewport_id );

		void draw_retopo ( math::rect view );

		float draw_retopo_panel ( math::rect area, float y, int32_t object );

		base::list < scene_view_layer > model_view_layers;

		int32_t model_view_layer_on = -1;

		bool scene_shown ( const scene_links& links );

		void scene_collections ( base::list < base::text >& out );

		int32_t view_layer_find ( const wchar_t* name );

		void view_layer_changed ( );

		bool model_view_layer ( const wchar_t* op, const wchar_t* name, const wchar_t* collections, base::writer& note );

		bool model_render_layers ( const wchar_t* path, const wchar_t* layers, base::writer& note );

		float draw_view_layer_panel ( math::rect area, float y, int32_t object );

		bool model_library_override ( const wchar_t* op, const wchar_t* name, const wchar_t* parts, base::writer& note );

		bool model_dynamic_paint (const wchar_t* brushes, const wchar_t* color, double radius, double strength, int32_t first, int32_t last, base::writer& note );

		plugin::field model_dynamic_paint_field;

		float draw_dynamic_paint_panel ( math::rect area, float y, int32_t object );

		float draw_cloth_panel ( math::rect area, float y, int32_t object );

		float draw_fracture_panel ( math::rect area, float y, int32_t object );

		bool model_pencil ( const wchar_t* op, const wchar_t* points, const wchar_t* layer, const wchar_t* color, double thickness, int32_t index, base::writer& note );

		bool pencil_input ( math::rect view, uint64_t viewport_id );

		void draw_pencil ( math::rect view );

		float draw_pencil_panel ( math::rect area, float y );

		void model_trace_strokes ( render::trace_scene& scene );

		base::text model_editing_object;

		base::list < uint8_t > model_editing_saved;

		base::text model_editing_path;

		scene_matrix model_editing_world;

		bool model_editing_hidden = false;

		assets::model_mesh model_editing_backdrop;

		bool model_edit_object ( const wchar_t* op, const wchar_t* name, base::writer& note );

		void draw_object_edit_bar ( math::rect view );

		uint64_t model_tint_key = 0;

		void tint_scene_parts ( );

		bool model_material_slots ( const wchar_t* op, const wchar_t* name, const wchar_t* slot, const wchar_t* color, double roughness, double metallic, const wchar_t* rule, base::writer& note );

		float draw_slot_panel ( math::rect area, float y, int32_t object );

		int32_t model_slot_pick = 0;

		plugin::field model_slot_name_field;

		plugin::field model_slot_color_field;

		bool model_camera_at ( const studio_request& request, int32_t frame, int32_t frames, render::trace_camera& camera );

		void model_scene_lights ( const studio_request& request, render::trace_scene& scene );

		bool model_physics_mesh ( int32_t row, bool from_selection, base::writer& note );

		bool model_companion_op ( const wchar_t* op, const wchar_t* path, const wchar_t* attach, base::writer& note );

		void model_refresh_display ( );

		bool model_viewmodel_pair ( const wchar_t* weapon, const wchar_t* glove, base::writer& note );

		bool model_viewmodel_action ( const wchar_t* action, const wchar_t* effect, base::writer& note );

		bool model_companion_point ( int32_t companion, int32_t attachment, float* out ) const;

		int32_t model_effect_companion = -1;

		int32_t model_effect_companion_attachment = -1;

		base::list < model_companion > model_companions;

		assets::model_mesh model_display;

		int32_t model_display_revision = 0;

		int32_t model_display_mesh_revision = -1;

		base::list < assets::modifier_spec > model_modifiers;

		int32_t model_modifiers_revision = 0;

		int32_t model_display_modifiers = -1;

		base::text model_modifier_problem;

		plugin::field model_modifier_field;

		bool model_mesh_modifiers ( const wchar_t* op, const wchar_t* kind, int32_t index, const wchar_t* values, base::writer& note );

		bool model_modifiers_apply ( base::writer& note );

		float draw_model_modifier_panel ( float y, float left, float right );

		int32_t model_display_companions = -1;

		int32_t model_companion_revision = 0;

		int32_t model_display_scene = -1;

		int32_t model_scene_revision = 0;

		bool model_brush_dab ( math::vec2 at, math::rect view, bool subtract );

		int32_t model_brush_finish ( base::writer& note );

		int32_t model_brush_at ( int32_t bone, int32_t vertex, float radius, float strength, bool subtract, base::writer& note );

		bool model_brush_on = false;
		bool model_sculpt_on = false;
		bool model_sculpt_stroke = false;
		int32_t model_sculpt_brush = 0;
		int32_t model_sculpt_mirror = -1;
		int32_t model_sculpt_symmetry = 0;
		int32_t model_sculpt_alpha = 0;
		base::list < float > model_sculpt_alpha_pixels;
		int32_t model_sculpt_alpha_width = 0;
		int32_t model_sculpt_alpha_height = 0;
		base::text model_sculpt_alpha_path;
		plugin::field model_sculpt_alpha_field;
		bool sculpt_alpha_load ( const wchar_t* path, base::writer& note );
		void sculpt_alpha_settings ( assets::sculpt_settings& settings );
		int32_t model_sculpt_method = 0;
		bool model_sculpt_face_set_only = false;
		int32_t model_sculpt_face_set_value = 1;
		bool model_sculpt_dyntopo = false;
		float model_sculpt_detail = 1.0f;
		base::list < float > model_sculpt_mask;
		base::list < int32_t > model_sculpt_sets;
		int32_t model_sculpt_mask_revision = -1;
		bool model_sculpt_options ( const wchar_t* key, const wchar_t* value, base::writer& note );
		bool model_sculpt_mask_op ( const wchar_t* op, base::writer& note );
		void sculpt_layers_ready ( );
		int32_t model_sculpt_mesh = -1;
		int32_t model_sculpt_call = -1;
		int32_t model_sculpt_dabs = 0;
		int32_t model_sculpt_block = -1;

		assets::sculpt_session model_sculpt_session;

		int32_t model_sculpt_display_first = 0;

		int32_t model_sculpt_dirty_low = -1;

		int32_t model_sculpt_dirty_high = -1;

		base::list < uint8_t > model_sculpt_used;

		int32_t model_sculpt_used_revision = -1;

		void model_sculpt_push_range ( );
		math::vec2 model_sculpt_last;
		plugin::field model_sculpt_radius_field;
		plugin::field model_sculpt_strength_field;
		doc_history::doc_step model_sculpt_step;

		bool model_brush_stroke = false;

		math::vec2 model_brush_last;

		base::list < int32_t > model_brush_touched;

		base::list < assets::vertex_weights > model_brush_values;

		plugin::field model_geometry_field;

		int32_t model_edit_revision = 0;

		int32_t model_autosaved_revision = 0;

		double model_edit_time = 0.0;

		bool model_autosave_file ( base::writer& out ) const;

		bool model_autosave ( const wchar_t* path, base::writer& note );

		bool model_restore ( const wchar_t* path, base::writer& note );

		void model_autosave_tick ( );

		assets::editable_doc model_ab;

		doc_history::history model_ab_steps;

		bool model_ab_set = false;

		bool model_ab_showing = false;

		bool model_ab_op ( const wchar_t* op, base::writer& note );

		bool model_new_from_template ( const wchar_t* kind, const wchar_t* game_path, base::writer& note );

		bool model_new_starter ( const wchar_t* kind, const wchar_t* path, base::writer& note );

		bool model_preset ( const wchar_t* op, const wchar_t* path, base::writer& note );

		bool model_decimate ( int32_t mesh, float keep, base::writer& note );

		bool model_subdivide ( int32_t mesh, int32_t call, int32_t levels, base::writer& note );
		bool model_remesh ( int32_t mesh, int32_t call, int32_t resolution, int32_t smooth, bool project, base::writer& note );

		bool model_boolean ( int32_t mesh, int32_t call, const wchar_t* op_name, int32_t other_call, const wchar_t* shape_text, int32_t resolution, base::writer& note );

		int32_t model_select_loop ( bool ring );

		int32_t model_set_select_mode ( int32_t mode );

		bool model_bake_scene ( const render::trace_scene& scene, int32_t mesh, int32_t call, int32_t size, int32_t samples, const wchar_t* folder, const wchar_t* material, base::writer& note, bool nearest );

		bool model_spec_scene ( const wchar_t* high, render::trace_scene& scene, base::writer& note );

		bool model_quad_remesh ( int32_t mesh, int32_t call, int32_t resolution, int32_t relax, base::writer& note );

		bool model_shrinkwrap ( int32_t mesh, int32_t call, const wchar_t* target, float offset, base::writer& note );

		bool model_multires_add ( int32_t mesh, int32_t call, int32_t levels, base::writer& note );

		bool model_multires_level ( int32_t level, base::writer& note );

		bool model_multires_bake ( int32_t size, int32_t samples, const wchar_t* folder, const wchar_t* material, base::writer& note );

		void model_multires_clear ( );

		base::list < assets::editable_doc > model_levels;

		int32_t model_level = -1;

		int32_t model_level_mesh = -1;

		int32_t model_level_call = -1;

		bool model_bake ( const wchar_t* high, int32_t mesh, int32_t call, int32_t size, int32_t samples, const wchar_t* folder, const wchar_t* material, base::writer& note, bool nearest = false );

		bool model_material_compile ( const wchar_t* material, const wchar_t* color, const wchar_t* template_material, const wchar_t* folder, int32_t mesh, int32_t call, int32_t size, const wchar_t* textures, const wchar_t* values, const wchar_t* dynamic, base::writer& note );

		bool model_selection_center ( float* out ) const;

		bool model_gizmo_axes ( math::rect view, math::vec2& origin, math::vec2* tips, float& reach ) const;

		bool model_gizmo_input ( math::rect view, uint64_t viewport_id );

		void draw_transform_gizmo ( math::rect view );

		void draw_mode_shelf ( math::rect view );

		bool model_transform_selection ( const float* offset, const float* rotate, float scale, float radius, float snap, base::writer& note );

		bool model_new_empty ( const wchar_t* shape, float size, const wchar_t* path, const wchar_t* material, base::writer& note );

		bool model_import_new ( const wchar_t* file, const wchar_t* path, const wchar_t* material, base::writer& note );

		bool import_glb_clip ( const wchar_t* file, base::writer& note );

		void draw_model_actions ( math::rect strip );

		const wchar_t* model_status_line ( base::writer& out ) const;

		void draw_shading_switch ( math::rect view );

		void draw_view_gizmo ( math::rect view );

		bool model_sculpt ( int32_t mesh, int32_t call, const wchar_t* brush, const wchar_t* points, float radius, float strength, const wchar_t* mirror, const wchar_t* delta, bool subtract, base::writer& note );

		bool model_sculpt_dab ( math::vec2 at, math::rect view, bool invert );

		bool model_sculpt_holding = false;

		bool model_sculpt_refining = false;

		int32_t model_sculpt_mark = -1;

		bool sculpt_brush_drags ( ) const;

		int32_t sculpt_dyntopo_region ( const base::list < int32_t >& vertices, base::writer& note );

		void model_sculpt_release ( base::writer& note );

		bool sculpt_pass ( int32_t mesh, int32_t call, const base::list < float >& stroke, const assets::sculpt_settings& settings, const wchar_t* brush, base::writer& note );

		int32_t model_sculpt_finish ( base::writer& note );

		void draw_sculpt_tools ( math::rect area );

		bool model_set_view ( const wchar_t* mode, base::writer& note );

		math::vec2 model_drag_from;

		int32_t self_test ( wchar_t* report, int32_t room ) override;

		bool harness ( ) override;

		void* service ( const wchar_t* name ) override;

		bool open_model_entry ( int32_t entry ) override;

		bool edited_model ( const wchar_t* path, base::list < uint8_t >& out ) override;

		bool open_model_bytes ( const uint8_t* data, uint64_t size, const wchar_t* path );

		services::archive_access* archive_service ( ) const;

		int32_t mcp_tool_count ( ) const override;

		const plugin::mcp_tool_info* mcp_tool ( int32_t index ) const override;

		bool mcp_call ( int32_t index, const plugin::mcp_argument* args, int32_t count, wchar_t* out, int32_t room ) override;

		int32_t model_field ( int32_t row, const wchar_t* path ) const;

		services::local_archive model_local_archive;

		services::archive_access* model_archive_override = nullptr;

		void draw_model_editor ( math::rect area );

		void draw_model_outliner ( math::rect area );

		void draw_model_inspector ( math::rect area );

		bool outline_hidden ( int32_t row ) const;

		assets::editable_doc model;

		base::list < assets::outline_item > model_outline;

		base::list < base::text > outline_closed;

		int32_t outline_pick = -1;

		plugin::scroller outline_scroll;

		plugin::scroller inspector_scroll;

		assets::model_mesh model_mesh;

		base::text model_problem;

		bool model_open = false;

		bool model_alone = false;

	};

	extern const plugin::about plugin_about;

	extern const plugin::command_info plugin_commands [ plugin_command_count ];

	plugin::tool* create ( uint32_t version );

}