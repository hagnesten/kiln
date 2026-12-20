#include "shell/keymap/keymap.h"
#include "platform/keys/keys.h"
#include "base/strings/strings.h"

const shell::key_action shell::key_actions [ key_action_count ] = {
	{ L"finder", nullptr, nullptr, L"Find a command", { 'K', true, false, false }, { keys::F3, false, false, false } },
	{ L"shortcuts", nullptr, nullptr, L"Keyboard shortcuts", { keys::F1, false, false, false }, { } },
	{ L"tour", nullptr, nullptr, L"Take the tour", { }, { } },
	{ L"asset_browser", nullptr, nullptr, L"Asset browser", { keys::F1, false, true, false }, { } },
	{ L"console", nullptr, nullptr, L"Scripting console", { keys::F4, false, true, false }, { } },
	{ L"open_file", nullptr, nullptr, L"Open a file", { 'O', true, false, false }, { } },
	{ L"open_archive", nullptr, nullptr, L"Open a game archive", { 'O', true, true, false }, { } },
	{ L"watch_agent", nullptr, nullptr, L"Watch the agent", { 'W', true, true, false }, { } },
	{ L"theme", nullptr, nullptr, L"Switch light and dark", { 'L', true, true, false }, { } },
	{ L"fullscreen", nullptr, nullptr, L"Full screen", { keys::F11, false, false, false }, { } },
	{ L"undo", "model_undo", nullptr, L"Undo", { 'Z', true, false, false }, { } },
	{ L"redo", "model_redo", nullptr, L"Redo", { 'Z', true, true, false }, { 'Y', true, false, false } },
	{ L"new_template", "model_starter", nullptr, L"New from a template", { 'N', true, false, false }, { } },
	{ L"new_box", "model_new_empty", L"shape=box", L"New box", { }, { } },
	{ L"new_sphere", "model_new_empty", L"shape=sphere", L"New sphere", { }, { } },
	{ L"new_cylinder", "model_new_empty", L"shape=cylinder", L"New cylinder", { }, { } },
	{ L"new_plane", "model_new_empty", L"shape=plane", L"New plane", { }, { } },
	{ L"new_cone", "model_new_empty", L"shape=cone", L"New cone", { }, { } },
	{ L"new_torus", "model_new_empty", L"shape=torus", L"New torus", { }, { } },
	{ L"import_new", "model_import_new", nullptr, L"Import a mesh as a new model", { 'I', true, false, false }, { } },
	{ L"project_save", "model_project", L"op=save", L"Save project", { 'S', true, false, false }, { } },
	{ L"project_open", "model_project", L"op=open", L"Open project", { 'O', true, false, true }, { } },
	{ L"save_vmdl", "model_save", nullptr, L"Save as .vmdl_c", { }, { } },
	{ L"export_file", "model_export_file", nullptr, L"Export a mesh file", { 'E', true, false, false }, { } },
	{ L"export_vpk", "model_save_vpk", nullptr, L"Pack into a VPK", { }, { } },
	{ L"render", "model_render", nullptr, L"Render", { keys::F12, false, false, false }, { } },
	{ L"turntable", "model_turntable", nullptr, L"Render a turntable", { }, { } },
	{ L"checks", "model_checks", nullptr, L"Check the model", { }, { } },
	{ L"select_vertex", "model_select_mode", L"mode=vertex", L"Vertex select", { '1', false, false, false }, { } },
	{ L"select_edge", "model_select_mode", L"mode=edge", L"Edge select", { '2', false, false, false }, { } },
	{ L"select_face", "model_select_mode", L"mode=face", L"Face select", { '3', false, false, false }, { } },
	{ L"select_clear", "model_select", L"rule=clear", L"Select none", { 'A', false, false, true }, { } },
	{ L"select_grow", "model_select", L"rule=grow", L"Grow the selection", { keys::OEM_PLUS, true, false, false }, { } },
	{ L"select_loop", "model_select", L"rule=loop", L"Select an edge loop", { }, { } },
	{ L"select_ring", "model_select", L"rule=ring", L"Select an edge ring", { }, { } },
	{ L"gizmo_move", "model_gizmo", L"mode=move", L"Move", { 'G', false, false, false }, { } },
	{ L"gizmo_rotate", "model_gizmo", L"mode=rotate", L"Rotate", { 'R', false, false, false }, { } },
	{ L"gizmo_scale", "model_gizmo", L"mode=scale", L"Scale", { 'S', false, false, false }, { } },
	{ L"gizmo_off", "model_gizmo", L"mode=off", L"Hide the gizmo", { 'Q', false, false, false }, { } },
	{ L"extrude", "model_geometry", L"op=extrude", L"Extrude", { 'E', false, false, false }, { } },
	{ L"inset", "model_geometry", L"op=inset", L"Inset faces", { 'I', false, false, false }, { } },
	{ L"bevel", "model_geometry", L"op=bevel", L"Bevel", { 'B', true, false, false }, { } },
	{ L"loopcut", "model_geometry", L"op=loopcut", L"Loop cut", { 'R', true, false, false }, { } },
	{ L"knife", "model_geometry", L"op=knife", L"Knife", { 'K', false, false, false }, { } },
	{ L"merge", "model_geometry", L"op=merge", L"Merge vertices", { 'M', false, false, false }, { } },
	{ L"fill", "model_geometry", L"op=fill", L"Fill a hole", { 'F', false, false, false }, { } },
	{ L"bridge", "model_geometry", L"op=bridge", L"Bridge edge loops", { }, { } },
	{ L"split", "model_geometry", L"op=split", L"Split off", { 'Y', false, false, false }, { } },
	{ L"flip", "model_geometry", L"op=flip", L"Flip normals", { 'N', false, false, true }, { } },
	{ L"normals", "model_geometry", L"op=normals", L"Recalculate normals", { 'N', false, true, false }, { } },
	{ L"delete", "model_delete_faces", nullptr, L"Delete faces", { 'X', false, false, false }, { keys::DELETE_KEY, false, false, false } },
	{ L"subdivide", "model_subdivide", nullptr, L"Subdivide", { }, { } },
	{ L"view_lit", "model_view", L"mode=lit", L"Lit shading", { '1', false, false, true }, { } },
	{ L"view_clay", "model_view", L"mode=clay", L"Clay shading", { '2', false, false, true }, { } },
	{ L"view_wire", "model_view", L"mode=wireframe", L"Wireframe", { '3', false, false, true }, { } },
	{ L"view_albedo", "model_view", L"mode=albedo", L"Albedo only", { '4', false, false, true }, { } },
	{ L"view_normals", "model_view", L"mode=normals", L"Normals", { '5', false, false, true }, { } },
	{ L"view_uv", "model_view", L"mode=uv", L"UV checker", { '6', false, false, true }, { } },
	{ L"grid", "model_overlay", L"name=grid;value=toggle", L"Floor grid", { 'G', false, true, false }, { } },
	{ L"bones", "model_overlay", L"name=bones;value=toggle", L"Bones", { 'B', false, true, false }, { } },
	{ L"hitboxes", "model_overlay", L"name=hitboxes;value=toggle", L"Hitboxes", { 'H', false, true, false }, { } },
	{ L"physics", "model_overlay", L"name=physics;value=toggle", L"Physics shapes", { 'P', false, true, false }, { } },
	{ L"ws_layout", "model_workspace", L"name=Layout", L"Layout workspace", { '1', true, false, false }, { } },
	{ L"ws_model", "model_workspace", L"name=Model", L"Model workspace", { '2', true, false, false }, { } },
	{ L"ws_sculpt", "model_workspace", L"name=Sculpt", L"Sculpt workspace", { '3', true, false, false }, { } },
	{ L"ws_weights", "model_workspace", L"name=Weights", L"Weights workspace", { '4', true, false, false }, { } },
	{ L"ws_rig", "model_workspace", L"name=Rig", L"Rig workspace", { '5', true, false, false }, { } },
	{ L"ws_animate", "model_workspace", L"name=Animate", L"Animate workspace", { '6', true, false, false }, { } },
	{ L"ws_physics", "model_workspace", L"name=Physics", L"Physics workspace", { '7', true, false, false }, { } },
	{ L"ws_ship", "model_workspace", L"name=Ship", L"Ship workspace", { '8', true, false, false }, { } },
	{ L"ws_effects", "model_workspace", L"name=Effects", L"Effects workspace", { '9', true, false, false }, { } },
	{ L"scene_light", "model_scene_light", L"op=add", L"Add a light", { 'L', false, true, false }, { } },
	{ L"scene_camera", "model_scene_camera", L"op=add", L"Add a camera", { 'C', false, true, false }, { } },
	{ L"scene_object", "model_scene_object", L"op=add", L"Add a mesh object", { 'A', false, true, false }, { } },
	{ L"material", "model_material", L"op=set", L"Set a material", { }, { } },
	{ L"remesh", "model_remesh", nullptr, L"Voxel remesh", { 'R', true, false, true }, { } },
	{ L"decimate", "model_decimate", nullptr, L"Decimate", { }, { } },
	{ L"boolean", "model_boolean", nullptr, L"Boolean", { }, { } },
	{ L"bake", "model_bake", nullptr, L"Bake normals and occlusion", { }, { } },
	{ L"multires", "model_multires", nullptr, L"Multiresolution", { }, { } },
	{ L"add_bone", "model_add_bone", nullptr, L"Add a bone", { }, { } },
	{ L"new_clip", "model_new_clip", nullptr, L"New clip", { }, { } },
	{ L"ragdoll", "model_ragdoll", nullptr, L"Simulate the ragdoll", { }, { } },
	{ L"unwrap", "model_uv", nullptr, L"Unwrap UVs", { 'U', false, false, false }, { } },
	{ L"add_empty", "model_scene_node", L"op=empty", L"Add an empty", { 'E', false, true, false }, { } },
	{ L"duplicate_item", "model_scene_node", L"op=duplicate;name=@picked", L"Duplicate the picked item", { 'D', false, true, false }, { } },
	{ L"instance_item", "model_scene_node", L"op=instance;name=@picked", L"Instance the picked object", { 'D', false, false, true }, { } },
	{ L"separate", "model_scene_node", L"op=separate", L"Separate the picked faces", { 'P', false, false, false }, { } },
	{ L"join_object", "model_scene_node", L"op=join;name=@picked;value=0 0", L"Join the picked object", { 'J', true, false, false }, { } },
	{ L"look_through", "model_scene_node", L"op=look;name=@picked", L"Look through the picked camera", { keys::NUMPAD0, false, false, false }, { } },
	{ L"hide_item", "model_scene_node", L"op=hide;name=@picked", L"Hide the picked item", { 'H', false, false, false }, { } },
	{ L"scene_list", "model_scene_node", L"op=list", L"List the scene", { }, { } },
	{ L"sim_rigid", "model_simulate", L"op=set;name=@picked;kind=rigid", L"Rigid body: falls and tumbles", { }, { } },
	{ L"sim_passive", "model_simulate", L"op=set;name=@picked;kind=passive", L"Passive obstacle", { }, { } },
	{ L"sim_cloth", "model_simulate", L"op=set;name=@picked;kind=cloth", L"Cloth: drapes and folds", { }, { } },
	{ L"sim_soft", "model_simulate", L"op=set;name=@picked;kind=soft", L"Soft body: squashes and springs back", { }, { } },
	{ L"sim_particles", "model_simulate", L"op=set;name=@picked;kind=particles", L"Particles from the surface", { }, { } },
	{ L"sim_hair", "model_simulate", L"op=set;name=@picked;kind=hair", L"Hair from the surface", { }, { } },
	{ L"sim_fluid", "model_simulate", L"op=set;name=@picked;kind=fluid", L"Fluid filling the object", { }, { } },
	{ L"sim_smoke", "model_simulate", L"op=set;name=@picked;kind=smoke", L"Smoke and fire from the object", { }, { } },
	{ L"sim_none", "model_simulate", L"op=set;name=@picked;kind=none", L"Remove the simulation", { }, { } },
	{ L"field_wind", "model_simulate", L"op=field;name=@picked;kind=wind", L"Wind field on the picked empty", { }, { } },
	{ L"field_vortex", "model_simulate", L"op=field;name=@picked;kind=vortex", L"Vortex field on the picked empty", { }, { } },
	{ L"field_attract", "model_simulate", L"op=field;name=@picked;kind=attract", L"Attract field on the picked empty", { }, { } },
	{ L"field_turbulence", "model_simulate", L"op=field;name=@picked;kind=turbulence", L"Turbulence field on the picked empty", { }, { } },
	{ L"sim_bake", "model_simulate", L"op=bake", L"Bake every simulation", { 'B', true, true, false }, { } },
	{ L"sim_play", "model_simulate", L"op=play", L"Play the simulation", { 'P', true, true, false }, { } },
	{ L"sim_stop", "model_simulate", L"op=stop", L"Stop the simulation", { }, { } },
	{ L"sim_clear", "model_simulate", L"op=clear", L"Clear baked simulations", { }, { } },
	{ L"sim_list", "model_simulate", L"op=list", L"List simulations", { }, { } },
	{ L"poke", "model_geometry", L"op=poke", L"Poke faces", { }, { } },
	{ L"collapse", "model_geometry", L"op=collapse", L"Collapse to the center", { 'M', false, false, true }, { } },
	{ L"dissolve", "model_geometry", L"op=dissolve", L"Dissolve vertices", { 'X', true, false, false }, { } },
	{ L"connect", "model_geometry", L"op=connect", L"Connect two vertices", { 'J', false, false, false }, { } },
	{ L"spin", "model_geometry", L"op=spin", L"Spin around the vertical axis", { }, { } },
	{ L"rip", "model_geometry", L"op=rip", L"Rip along the selection", { 'V', false, false, false }, { } },
	{ L"slide", "model_geometry", L"op=slide", L"Slide along edges", { 'V', false, true, false }, { } },
	{ L"render_queue_list", "model_render_queue", L"op=list", L"Show the render queue", { }, { } },
	{ L"render_cancel", "model_render_queue", L"op=cancel", L"Cancel the running render", { keys::F12, false, true, false }, { } },
	{ L"add_curve", "model_generate", L"op=add;kind=curve", L"Add a curve", { }, { } },
	{ L"add_nurbs", "model_generate", L"op=add;kind=nurbs", L"Add a NURBS surface", { }, { } },
	{ L"add_text", "model_generate", L"op=add;kind=text;source=Text", L"Add 3D text", { }, { } },
	{ L"add_metaball", "model_generate", L"op=add;kind=metaball", L"Add metaballs", { }, { } },
	{ L"add_ocean", "model_generate", L"op=add;kind=ocean", L"Add an ocean that moves with the scene", { }, { } },
	{ L"ocean_state", "model_ocean", L"op=state", L"Ocean settings", { }, { } },
	{ L"fracture", "model_fracture", L"pieces=12", L"Break the picked object into pieces", { }, { } },
	{ L"cloth_pin", "model_cloth", L"op=pin", L"Pin the picked cloth at the 3D cursor", { }, { } },
	{ L"cloth_unpin", "model_cloth", L"op=clear", L"Clear the picked cloth's pins", { }, { } },
	{ L"cloth_sew", "model_cloth", L"op=sew;sewing=3", L"Sew the picked cloth's nearby borders", { }, { } },
	{ L"curve_profile", "model_curve_text", L"op=profile", L"Bevel profile of the picked curve", { }, { } },
	{ L"text_follow", "model_curve_text", L"op=follow", L"Put the picked text on a curve", { }, { } },
	{ L"text_fonts", "model_curve_text", L"op=fonts", L"Fonts for each letter of the picked text", { }, { } },
	{ L"retopo_draw", "model_retopo", L"op=draw", L"Draw retopology on the picked object", { }, { } },
	{ L"retopo_relax", "model_retopo", L"op=relax", L"Relax the drawn retopology", { }, { } },
	{ L"retopo_snap", "model_retopo", L"op=snap", L"Snap the drawn retopology to the surface", { }, { } },
	{ L"retopo_off", "model_retopo", L"op=off", L"Stop drawing retopology", { }, { } },
	{ L"view_layer_add", "model_view_layer", L"op=add", L"New view layer", { }, { } },
	{ L"view_layer_all", "model_view_layer", L"op=use name=all", L"Show every collection", { }, { } },
	{ L"view_layer_list", "model_view_layer", L"op=list", L"List the view layers", { }, { } },
	{ L"render_layers", "model_render_layers", L"", L"Render each view layer to its own file", { }, { } },
	{ L"override_color", "model_library_override", L"parts=color", L"Override the color of the picked linked object", { }, { } },
	{ L"override_modifiers", "model_library_override", L"parts=modifiers", L"Override the modifiers of the picked linked object", { }, { } },
	{ L"override_clear", "model_library_override", L"op=clear", L"Clear the overrides of the picked linked object", { }, { } },
	{ L"pencil_mods", "model_pencil_modifier", L"op=list", L"List the pencil modifiers", { }, { } },
	{ L"pencil_smooth", "model_pencil_modifier", L"op=add kind=smooth", L"Smooth the pencil lines", { }, { } },
	{ L"pencil_noise", "model_pencil_modifier", L"op=add kind=noise", L"Make the pencil lines wobble", { }, { } },
	{ L"pencil_build", "model_pencil_modifier", L"op=add kind=build", L"Draw the pencil lines on over time", { }, { } },
	{ L"pencil_shadow", "model_pencil_modifier", L"op=add kind=shadow", L"Add a shadow behind the pencil lines", { }, { } },
	{ L"pencil_glow", "model_pencil_modifier", L"op=add kind=glow", L"Add a glow around the pencil lines", { }, { } },
	{ L"pencil_outline", "model_pencil_modifier", L"op=add kind=outline", L"Add an outline around the pencil lines", { }, { } },
	{ L"line_art_toggle", "model_line_art", L"op=toggle", L"Ink line art over renders", { }, { } },
	{ L"line_art_paper", "model_line_art", L"op=paper", L"Render a pure line drawing on white", { }, { } },
	{ L"light_link_state", "model_light_link", L"op=state", L"Which objects the picked light reaches", { }, { } },
	{ L"light_link_clear", "model_light_link", L"op=clear", L"Let the picked light reach everything", { }, { } },
	{ L"holdout_set", "model_holdout", L"op=holdout", L"Make the picked object a holdout", { }, { } },
	{ L"catcher_set", "model_holdout", L"op=catcher", L"Make the picked object a shadow catcher", { }, { } },
	{ L"holdout_clear", "model_holdout", L"op=normal", L"Render the picked object normally", { }, { } },
	{ L"caustics_toggle", "model_light_paths", L"op=caustics", L"Turn caustics on or off", { }, { } },
	{ L"transparent_toggle", "model_light_paths", L"op=transparent", L"Turn the transparent background on or off", { }, { } },
	{ L"live_trace_toggle", "model_live_trace", L"op=toggle", L"Path trace the viewport live", { 'Z', false, true, true }, { } },
	{ L"live_trace_state", "model_live_trace", L"op=state", L"How far the live path tracing has refined", { }, { } },
	{ L"udim_tiles", "model_udim", L"op=tiles", L"List the UDIM tiles the UVs reach", { }, { } },
	{ L"udim_spread", "model_udim", L"op=spread", L"Give every UV island its own UDIM tile", { }, { } },
	{ L"udim_new", "model_udim", L"op=new", L"Give every UDIM tile its own image", { }, { } },
	{ L"udim_load", "model_udim", L"op=load", L"Load UDIM tile images", { }, { } },
	{ L"udim_save", "model_udim", L"op=save", L"Save UDIM tile images", { }, { } },
	{ L"auto_rig", "model_auto_rig", L"op=auto", L"Auto-rig the model in one click", { }, { } },
	{ L"auto_rig_human", "model_auto_rig", L"op=biped", L"Auto-rig the model as a human", { }, { } },
	{ L"auto_rig_animal", "model_auto_rig", L"op=quadruped", L"Auto-rig the model as a four-legged animal", { }, { } },
	{ L"auto_rig_preview", "model_auto_rig", L"op=state", L"Preview where the auto-rig's joints would go", { }, { } },
	{ L"auto_rig_remove", "model_auto_rig", L"op=remove", L"Remove the auto-rig", { }, { } },
	{ L"alembic_preview", "model_alembic", L"op=state", L"Say what an Alembic export would hold", { }, { } },
	{ L"source1_preview", "model_source1", L"op=state", L"Say what a Source 1 compile would write", { }, { } },
	{ L"track_detect", "model_track_camera", L"op=detect", L"Detect features in the footage", { }, { } },
	{ L"track_follow", "model_track_camera", L"op=track", L"Track the features through the footage", { }, { } },
	{ L"track_solve", "model_track_camera", L"op=solve", L"Solve the camera from the tracked footage", { }, { } },
	{ L"track_apply", "model_track_camera", L"op=apply", L"Put the solved camera in the scene", { }, { } },
	{ L"track_view", "model_track_camera", L"op=view", L"Show or hide the footage in the viewport", { }, { } },
	{ L"gpu_trace_on", "model_gpu_trace", L"op=on", L"Path trace on the graphics card", { }, { } },
	{ L"gpu_trace_off", "model_gpu_trace", L"op=off", L"Path trace on the processor", { }, { } },
	{ L"realtime_view", "model_realtime", L"op=toggle", L"Show the real-time render in the viewport", { }, { } },
	{ L"realtime_renders", "model_realtime", L"op=render value=1", L"Render with the real-time engine", { }, { } },
	{ L"realtime_path", "model_realtime", L"op=render value=0", L"Render with the path tracer", { }, { } },
	{ L"toggle_outliner", "model_panes", L"name=outliner", L"Collapse or reopen the outliner", { keys::OEM_4, true, false, false }, { } },
	{ L"toggle_inspector", "model_panes", L"name=inspector", L"Collapse or reopen the inspector", { keys::OEM_6, true, false, false }, { } },
	{ L"toggle_history", "model_panes", L"name=history", L"Collapse or reopen the history", { keys::OEM_6, true, true, false }, { } },
	{ L"panes_focus", "model_panes", L"op=focus", L"Collapse every side pane, or bring them back", { keys::OEM_5, true, false, false }, { } },
	{ L"panes_all", "model_panes", L"op=all", L"Show every side pane", { }, { } },
	{ L"hair_comb","model_hair", L"op=comb_brush", L"Comb the picked hair in the viewport", { }, { } },
	{ L"hair_cut", "model_hair", L"op=cut_brush", L"Cut the picked hair in the viewport", { }, { } },
	{ L"hair_reset", "model_hair", L"op=reset", L"Grow the picked hair back", { }, { } },
	{ L"dynamic_paint","model_dynamic_paint", nullptr, L"Dynamic paint: the picked object paints the model along its path", { }, { } },
	{ L"convert_mesh", "model_generate", L"op=convert;name=@picked", L"Convert the picked object to a mesh", { }, { } },
	{ L"weights_heat", "model_weights", L"op=heat", L"Heat weights for the selected vertices", { }, { } },
	{ L"constraint_list", "model_bone_constraints", L"op=list", L"List bone constraints", { }, { } },
	{ L"constraint_ik", "model_bone_constraints", L"op=add;kind=ik", L"Add an IK constraint with a pole", { }, { } },
	{ L"constraint_track", "model_bone_constraints", L"op=add;kind=track_to", L"Add a track-to constraint", { }, { } },
	{ L"pose_save", "model_pose_library", L"op=save", L"Save the pose to the library", { }, { } },
	{ L"pose_apply", "model_pose_library", L"op=apply", L"Apply a pose from the library", { }, { } },
	{ L"pose_rest", "model_pose_library", L"op=rest", L"Back to the rest pose", { }, { } },
	{ L"compositor", "model_compositor", L"op=toggle", L"Compositor nodes", { }, { } },
	{ L"compositor_reset", "model_compositor", L"op=reset", L"Reset the compositor", { }, { } },
	{ L"shader_nodes", "model_shader", L"op=toggle", L"Shader nodes", { }, { } },
	{ L"shader_materials", "model_shader", L"op=materials", L"Materials with shaders", { }, { } },
	{ L"texture_paint", "model_paint_brush", L"op=toggle", L"Texture paint", { }, { } },
	{ L"brush_draw", "model_paint_brush", L"op=set mode=draw", L"Paint brush: draw", { }, { } },
	{ L"brush_erase", "model_paint_brush", L"op=set mode=erase", L"Paint brush: erase", { }, { } },
	{ L"brush_soften", "model_paint_brush", L"op=set mode=soften", L"Paint brush: soften", { }, { } },
	{ L"brush_smear", "model_paint_brush", L"op=set mode=smear", L"Paint brush: smear", { }, { } },
	{ L"brush_clone", "model_paint_brush", L"op=set mode=clone", L"Paint brush: clone", { }, { } },
	{ L"brush_stencil", "model_paint_brush", L"op=set mode=stencil", L"Paint brush: stencil", { }, { } },
	{ L"stencil_clear", "model_paint_brush", L"op=stencil_clear", L"Clear the paint stencil", { }, { } },
	{ L"stencil_invert", "model_paint_brush", L"op=stencil_invert", L"Invert the paint stencil", { }, { } },
	{ L"stencil_image", "model_paint_brush", L"op=stencil_image", L"Paint stencil from an image", { }, { } },
	{ L"paint_layer_add", "model_paint_layers", L"op=add", L"Add a paint layer", { }, { } },
	{ L"paint_layer_list", "model_paint_layers", L"op=list", L"List the paint layers", { }, { } },
	{ L"paint_layer_merge", "model_paint_layers", L"op=merge", L"Merge the paint layers", { }, { } },
	{ L"vertex_paint", "model_vertex_colors", L"op=toggle", L"Vertex paint", { }, { } },
	{ L"vertex_fill", "model_vertex_colors", L"op=fill", L"Fill vertex colors", { }, { } },
	{ L"vertex_clear", "model_vertex_colors", L"op=clear", L"Clear vertex colors", { }, { } },
	{ L"history_list", "model_scene_history", L"op=list", L"Undo history", { }, { } },
	{ L"dyntopo_on", "model_sculpt_options", L"dyntopo=on", L"Dyntopo on: strokes add detail where they pass", { }, { } },
	{ L"dyntopo_off", "model_sculpt_options", L"dyntopo=off", L"Dyntopo off", { }, { } },
	{ L"shape_inflate", "model_scene_animate", L"op=shape_add;name=@picked;property=inflate;values=inflate 1", L"Shape key: inflate the picked object", { }, { } },
	{ L"shape_squash", "model_scene_animate", L"op=shape_add;name=@picked;property=squash;values=squash 0.5", L"Shape key: squash the picked object", { }, { } },
	{ L"shape_twist", "model_scene_animate", L"op=shape_add;name=@picked;property=twist;values=twist 45", L"Shape key: twist the picked object", { }, { } },
	{ L"uv_align_u", "model_uv_edit", L"op=align_u", L"UVs: align U of the selected vertices", { }, { } },
	{ L"uv_align_v", "model_uv_edit", L"op=align_v", L"UVs: align V of the selected vertices", { }, { } },
	{ L"uv_stitch", "model_uv_edit", L"op=stitch", L"UVs: stitch the selected seam", { }, { } },
	{ L"uv_pin", "model_uv_edit", L"op=pin", L"UVs: pin the selected vertices", { }, { } },
	{ L"uv_unpin", "model_uv_edit", L"op=unpin", L"UVs: forget the pins", { }, { } },
	{ L"addon_list", "model_addons", L"op=list", L"List add-ons", { }, { } },
	{ L"addon_reload", "model_addons", L"op=reload", L"Reload add-ons", { }, { } },
	{ L"geometry_nodes", "model_geometry_nodes", L"op=toggle;name=@picked", L"Geometry nodes of the picked object", { }, { } },
	{ L"geometry_scatter", "model_geometry_nodes", L"op=preset;name=@picked;kind=scatter", L"Geometry nodes: scatter cubes over the picked object", { }, { } },
	{ L"geometry_rocky", "model_geometry_nodes", L"op=preset;name=@picked;kind=rocky", L"Geometry nodes: make the picked object rocky", { }, { } },
	{ L"geometry_apply", "model_geometry_nodes", L"op=apply;name=@picked", L"Apply geometry nodes to the mesh", { }, { } },
	{ L"sequencer", "model_sequencer", L"op=toggle", L"Video sequencer", { }, { } },
	{ L"sequencer_list", "model_sequencer", L"op=list", L"List sequencer strips", { }, { } },
	{ L"model_mirror", "model_mesh_modifiers", L"op=add;kind=mirror", L"Live mirror on the model", { }, { } },
	{ L"model_subsurf", "model_mesh_modifiers", L"op=add;kind=subdivision", L"Live subdivision on the model", { }, { } },
	{ L"model_solidify", "model_mesh_modifiers", L"op=add;kind=solidify", L"Live solidify on the model", { }, { } },
	{ L"model_modifiers_list", "model_mesh_modifiers", L"op=list", L"List the model's modifiers", { }, { } },
	{ L"model_modifiers_apply", "model_mesh_modifiers", L"op=apply", L"Apply the model's modifiers into its mesh", { }, { } },
	{ L"environment_load", "model_environment", L"op=load", L"Light renders with an .hdr environment", { }, { } },
	{ L"environment_clear", "model_environment", L"op=clear", L"Back to the studio sky", { }, { } },
	{ L"curve_bezier", "model_generate", L"op=bezier;name=@picked", L"Turn the picked curve into a Bezier curve with tangent handles", { }, { } },
	{ L"pencil_draw", "model_pencil", L"op=toggle", L"Draw with the grease pencil", { }, { } },
	{ L"pencil_mesh", "model_pencil", L"op=convert", L"Turn pencil strokes into a mesh", { }, { } },
	{ L"pencil_clear", "model_pencil", L"op=clear", L"Clear pencil strokes", { }, { } },
	{ L"object_edit", "model_edit_object", L"op=begin;name=@picked", L"Edit the picked object's mesh", { }, { } },
	{ L"object_edit_done", "model_edit_object", L"op=done", L"Done editing the object's mesh", { }, { } },
	{ L"object_edit_cancel", "model_edit_object", L"op=cancel", L"Cancel editing the object's mesh", { }, { } },
	{ L"slot_add", "model_material_slots", L"op=add;name=@picked", L"Add a material slot to the picked object", { }, { } },
	{ L"slot_assign", "model_material_slots", L"op=assign;name=@picked", L"Give faces to a material slot", { }, { } },
	{ L"slot_list", "model_material_slots", L"op=list;name=@picked", L"List the picked object's material slots", { }, { } },
	{ L"crease_sharp", "model_edge_weights", L"op=sharp;kind=crease;name=@picked", L"Crease the sharp edges", { }, { } },
	{ L"bevel_weight_sharp", "model_edge_weights", L"op=sharp;kind=bevel;name=@picked", L"Bevel weight on the sharp edges", { }, { } },
	{ L"clear_edge_weights", "model_edge_weights", L"op=clear;name=@picked", L"Clear edge weights", { }, { } },
	{ L"cursor_to_selection", "model_cursor", L"op=selection", L"Cursor to selection", { }, { } },
	{ L"cursor_to_origin", "model_cursor", L"op=origin", L"Cursor to world origin", { }, { } },
	{ L"selection_to_cursor", "model_cursor", L"op=bring", L"Selection to cursor", { }, { } },
	{ L"pivot_cursor", "model_gizmo", L"pivot=cursor", L"Turn and scale about the 3D cursor", { }, { } },
	{ L"pivot_each", "model_gizmo", L"pivot=each", L"Turn and scale each item about its own origin", { }, { } },
	{ L"pick_list", "model_scene_pick", L"op=list", L"List the picked scene items", { }, { } },
	{ L"pick_clear", "model_scene_pick", L"op=clear", L"Let go of every picked scene item", { }, { } },
	{ L"slot_assign_clicked", "model_material_slots", L"op=assign;name=@picked;rule=selected", L"Give the clicked faces to a slot", { }, { } },
	{ L"edge_weight_clicked", "model_edge_weights", L"op=selected;name=@picked", L"Weight the clicked edges", { }, { } },
	{ L"library_list", "model_library", L"op=list", L"See what another project holds", { }, { } },
	{ L"library_append", "model_library", L"op=append", L"Append from another project", { }, { } },
	{ L"library_link", "model_library", L"op=link", L"Link objects from another project", { }, { } },
	{ L"library_reload", "model_library", L"op=reload", L"Reload linked objects", { }, { } },
	{ L"library_local", "model_library", L"op=local;names=@picked", L"Make the picked linked object local", { }, { } },
{ L"library_link_collection", "model_library", L"op=link_collection", L"Link whole collections from another project", { }, { } },
{ L"asset_tags_list", "model_asset_tags", L"op=list", L"List the tags of the picked item, or of the project", { }, { } },
{ L"asset_tags_clear", "model_asset_tags", L"op=clear", L"Clear the tags of the picked item", { }, { } },
	{ L"key_location", "model_scene_animate", L"op=key;name=@picked;property=location", L"Key the picked item's location", { 'I', true, true, false }, { } },
	{ L"key_rotation", "model_scene_animate", L"op=key;name=@picked;property=rotation", L"Key the picked item's rotation", { }, { } },
	{ L"key_scale", "model_scene_animate", L"op=key;name=@picked;property=scale", L"Key the picked item's scale", { }, { } },
	{ L"scene_play", "model_scene_animate", L"op=play", L"Play the scene animation", { keys::SPACE, false, true, false }, { } },
	{ L"scene_stop", "model_scene_animate", L"op=stop", L"Stop the scene animation", { }, { } },
	{ L"anim_list", "model_scene_animate", L"op=list", L"List keys, drivers and constraints", { }, { } },
	{ L"mark_sharp", "model_geometry", L"op=sharp", L"Mark sharp edges", { }, { } },
	{ L"refine", "model_geometry", L"op=refine", L"Refine long edges", { }, { } },
	{ L"degenerate", "model_geometry", L"op=degenerate amount=0.01", L"Degenerate dissolve: collapse tiny edges and flat faces", { }, { } },
	{ L"symmetrize", "model_geometry", L"op=symmetrize amount=0", L"Symmetrize: rebuild the -X half as a mirror of the +X half", { }, { } },
	{ L"coarsen", "model_geometry", L"op=coarsen amount=1", L"Coarsen: collapse short edges without folding the surface", { }, { } },
	{ L"snap_symmetry", "model_geometry", L"op=snapsymmetry amount=0", L"Snap to symmetry: move -X vertices onto their +X partners", { }, { } },
	{ L"select_linked", "model_select", L"rule=linked", L"Select linked", { 'L', true, false, false }, { } },
	{ L"select_less", "model_select", L"rule=less", L"Shrink the selection", { keys::OEM_MINUS, true, false, false }, { } },
	{ L"select_similar", "model_select", L"rule=similar;value=10", L"Select faces facing the same way", { }, { } },
	{ L"select_path", "model_select", L"rule=path", L"Shortest path between two vertices", { }, { } },
	{ L"here", "model_here", L"op=toggle", L"What can I do here?", { keys::F2, false, false, false }, { } },
	{ L"send_to_game", "model_send_to_game", nullptr, L"Send to a game (CS2, Godot, Unity, Unreal, Roblox)", { 'G', true, true, false }, { } },
	{ L"undo_history", "model_undo_history", L"op=state", L"Undo history: size and whether projects keep it", { }, { } },
	{ L"sound_load", "model_timeline_sound", L"op=load", L"Put a sound on the timeline", { }, { } },
	{ L"sound_mute", "model_timeline_sound", L"op=mute", L"Mute the timeline sound", { }, { } },
	{ L"sound_unmute", "model_timeline_sound", L"op=unmute", L"Hear the timeline sound again", { }, { } },
	{ L"sound_clear", "model_timeline_sound", L"op=clear", L"Remove the timeline sound", { }, { } },
	{ L"motion_paths", "model_motion_paths", L"op=toggle", L"Motion paths of moving items", { 'P', false, true, true }, { } },
	{ L"ghosts_on", "model_motion_paths", L"op=ghosts;count=2;step=5", L"Onion ghosts for objects and pencil frames", { }, { } },
	{ L"ghosts_off", "model_motion_paths", L"op=ghosts;count=0", L"Hide the onion ghosts", { }, { } }
};

int32_t shell::find_key_action ( const wchar_t* id ) {

	for ( int32_t i = 0; id && i < key_action_count; i++ )
		if ( key_actions [ i ].id && base::same_text ( key_actions [ i ].id, id ) )
			return i;

	return -1;

}

shell::app_action shell::key_app_action ( const wchar_t* id ) {

	const wchar_t* names [ 10 ] = { L"finder", L"open_file", L"open_archive", L"theme", L"fullscreen", L"shortcuts", L"tour", L"console", L"asset_browser", L"watch_agent" };
	const app_action kinds [ 10 ] = { app_action::FINDER, app_action::OPEN_FILE, app_action::OPEN_ARCHIVE, app_action::THEME, app_action::FULLSCREEN, app_action::SHORTCUTS, app_action::TOUR, app_action::CONSOLE, app_action::ASSETS, app_action::WATCH };

	for ( int32_t i = 0; id && i < 10; i++ )
		if ( base::same_text ( id, names [ i ] ) )
			return kinds [ i ];

	return app_action::NONE;

}

bool shell::chord_matches ( const key_chord& chord, uint32_t code, bool control, bool shift, bool alt ) {

	return chord.code && chord.code == code && chord.control == control && chord.shift == shift && chord.alt == alt;

}

const wchar_t* shell::key_name ( uint32_t code ) {

	const uint32_t codes [ 32 ] = { keys::F1, keys::F2, keys::F3, keys::F4, keys::F5, keys::F6, keys::F7, keys::F8, keys::F9, keys::F10, keys::F11, keys::F12, keys::DELETE_KEY, keys::ESCAPE, keys::TAB, keys::SPACE, keys::RETURN, keys::BACK, keys::OEM_PLUS, keys::OEM_MINUS, keys::HOME, keys::END, keys::NUMPAD0, keys::NUMPAD0 + 1, keys::NUMPAD0 + 2, keys::NUMPAD0 + 3, keys::NUMPAD0 + 4, keys::NUMPAD0 + 5, keys::NUMPAD0 + 6, keys::NUMPAD0 + 7, keys::NUMPAD0 + 8, keys::NUMPAD9 };
	const wchar_t* names [ 32 ] = { L"F1", L"F2", L"F3", L"F4", L"F5", L"F6", L"F7", L"F8", L"F9", L"F10", L"F11", L"F12", L"Delete", L"Esc", L"Tab", L"Space", L"Enter", L"Backspace", L"+", L"-", L"Home", L"End", L"Numpad 0", L"Numpad 1", L"Numpad 2", L"Numpad 3", L"Numpad 4", L"Numpad 5", L"Numpad 6", L"Numpad 7", L"Numpad 8", L"Numpad 9" };

	for ( int32_t i = 0; i < 32; i++ )
		if ( codes [ i ] == code )
			return names [ i ];

	return nullptr;

}

void shell::chord_text ( const key_chord& chord, base::writer& out ) {

	if ( !chord.code )
		return;

	if ( chord.control )
		out.add ( L"Ctrl+" );

	if ( chord.shift )
		out.add ( L"Shift+" );

	if ( chord.alt )
		out.add ( L"Alt+" );

	const wchar_t* named = key_name ( chord.code );

	if ( named ) {

		out.add ( named );

		return;

	}

	const uint32_t marks [ 11 ] = { 0xDB, 0xDD, 0xDC, 0xBA, 0xDE, 0xBC, 0xBE, 0xBF, 0xC0, 0xBB, 0xBD };
	const wchar_t* const shown [ 11 ] = { L"[", L"]", L"\\", L";", L"'", L",", L".", L"/", L"`", L"=", L"-" };

	for ( int32_t i = 0; i < 11; i++ )
		if ( chord.code == marks [ i ] ) {

			out.add ( shown [ i ] );

			return;

		}

	wchar_t single [ 2 ] = { static_cast < wchar_t > ( chord.code ), 0 };

	out.add ( single );

}