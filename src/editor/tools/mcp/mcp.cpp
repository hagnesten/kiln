#include "editor/tools/mcp/mcp.h"
#include "editor/tools/geometry/geometry.h"
#include "editor/tools/studio/studio.h"
#include "editor/tools/body/body.h"
#include "editor/tools/save/save.h"
#include "editor/tools/graph_edit/graph_edit.h"
#include "editor/tools/hitbox/hitbox.h"
#include "editor/tools/mesh/mesh.h"
#include "editor/tools/weights/weights.h"
#include "editor/views/inspector/inspector.h"
#include "editor/shared/disk/disk.h"
#include "base/math/math.h"
#include "base/strings/strings.h"
#include "base/writer/writer.h"
#include "assets/kv3_text/kv3_text.h"
#include "assets/select_modes/select_modes.h"
#include "editor/views/skeleton/skeleton.h"

const plugin::mcp_tool_info models::model_mcp_tools [ model_mcp_count ] = {
	{ "model_archive", "Open a Source 2 game archive (a pak01_dir.vpk) so models and their materials can be read from it. Game files are never changed.", "path!:Full path to the archive" },
	{ "model_list", "List the models (.vmdl) in the open archive. Filter matches part of the path.", "filter:Part of the path|limit#:Most results, default 100" },
	{ "model_open", "Open a model to edit: a game path from the open archive like weapons/models/ak47/weapon_rif_ak47.vmdl, or a .vmdl_c file on disk.", "path!:Game path or file path" },
	{ "model_outline", "The model's outline: numbered rows for meshes, materials, body groups, LODs, bones, attachments, hitbox sets, hitboxes, physics parts, animations and sequences. Row numbers are what the other tools take.", "kind:Only this kind: mesh, material, body, lod, bone, attachment, hitboxset, hitbox, physics, animation or sequence|filter:Part of the name" },
	{ "model_fields", "Every field under an outline row as dotted paths with values, such as m_vMinBounds.0 = -2.5.", "row#!:Row number from model_outline" },
	{ "model_set", "Set a field under an outline row. The first part of the path is searched for under the row, later parts are child keys or array positions, like m_vMinBounds.2 or m_flShapeRadius. Numbers take a number or a sum, flags take true or false.", "row#!:Row number from model_outline|field!:Field path|value!:New value" },
	{ "model_stats", "Counts for the open model: vertices, triangles, draw parts, bones, LODs, mesh groups, material groups and resource blocks.", "" },
	{ "model_bones", "The skeleton: every bone with its index, parent and bind position, its position in model units (x forward, y left, z up) and its own X, Y and Z axes in model space, the axes model_key rotates about.", "filter:Part of the bone name" },
	{ "model_undo", "Undo the last edit.", "" },
	{ "model_redo", "Redo the last undone edit.", "" },
	{ "model_history", "The edit history, with the current step marked.", "" },
	{ "model_save", "Write the model as .vmdl_c into a folder, keeping its game path under it, then reload and compare every block.", "folder!:Folder to write into" },
	{ "model_verify", "Reopen what model_save wrote and compare every block with the edited model.", "folder!:The folder given to model_save" },
	{ "model_fit_hitbox", "Fit a hitbox to the vertices weighted to its bone: boxes take the bounds, capsules run along the longest side with the radius of the widest cross side. One undo step.", "row#!:Hitbox row from model_outline" },
	{ "model_animations", "The model's animation clips with frame count, frames per second and whether they loop.", "filter:Part of the clip name" },
	{ "model_pose", "Play a clip in the viewport, paused at a frame, and return every bone's animated world position at that frame. Sampling is deterministic. An empty clip returns to the bind pose.", "clip:Clip name from model_animations|frame#:Frame number, default 0|filter:Only bones whose name contains this" },
	{ "model_game_clips", "Find Source 2 animation clips (.vnmclip) whose skeleton shares bones with the open model, so they can be played on it. Filter narrows by path, like viewmodel/rifle/rifle_ak or chicken.", "filter!:Part of the clip path|limit#:Most results, default 40" },
	{ "model_game_clip", "Play a game animation clip on the open model, mapping its tracks to the model's bones by name, paused at a frame, and return the animated bone positions. Works for viewmodel weapon clips on weapon models (their secondary weapon track) and for character clips on matching skeletons.", "path!:Clip path like animation/anims/viewmodel/rifle/rifle_ak/draw_ak.vnmclip|frame#:Frame number, default 0|filter:Only bones whose name contains this" },
	{ "model_transform_mesh", "Move and scale one of the model's meshes. The vertex buffers are rewritten, meshopt-compressed again if they were, and the edit is one undo step. Offsets are in Source units (Z up); scale is about the mesh's bounds center.", "mesh#!:Mesh number, 0 for the first mesh in the outline|x:Offset along X|y:Offset along Y|z:Offset along Z, up|scale:Uniform scale, default 1" },
	{ "model_effect", "Play a particle effect in the Model Editor viewport with control point 0 held on an attachment, such as a muzzle flash on muzzle_flash. The effect follows the attachment and loops. An empty path stops it.", "row#!:Attachment row from model_outline|path:Game path like particles/weapons/cs_weapon_fx/weapon_muzzle_flash_assaultrifle.vpcf, or a .vpcf_c file; empty stops" },
	{ "model_select", "Select vertices: rule mesh (all vertices of mesh number value), above or below (vertices higher or lower than value in Source Z), grow (add vertices sharing a triangle with the selection), loop (the edge loop through the first two selected vertices, walked across the quads Kiln finds by pairing triangles), ring (the vertices of every edge across the quad ring of that edge), linked (everything connected to the selection), more and less (grow or shrink by one ring of edges), similar (faces whose normal is within value degrees, default 10, of a selected face), path (the shortest edge path between two selected vertices) or clear. Returns the count.", "rule!:mesh, above, below, grow, loop, ring, linked, more, less, similar, path or clear|value:Mesh number, height or similar angle|add:true to add to the selection" },
	{ "model_move_selection", "Move the selected vertices by x y z in Source units and scale them about their center, as one undo step.", "x:Offset along X|y:Offset along Y|z:Offset along Z, up|scale:Uniform scale, default 1" },
	{ "model_delete_faces", "Delete the faces whose three corners are all selected, as one undo step. The triangles are collapsed in the index buffer, so draw ranges stay valid.", "" },
	{ "model_bind_vertices", "Bind the selected vertices fully to one bone (weight 1), rewriting their blend indices and weights. The bone is added to the mesh's bone remapping table when it is not there yet. One undo step.", "bone!:Bone name from model_bones" },
	{ "model_bone_weights", "Skin influence per bone: how many vertices each bone moves and their summed weight, largest first. Bones that move no vertex are left out.", "limit#:Most bones listed, default 40" },
	{ "model_ik", "Pose the skeleton with IK and show it on the skinned mesh: two_bone moves the bone's parent and grandparent so the bone reaches the target (like a hand or foot); look_at turns the bone so its forward axis points at the target (like a head); aim turns a chain of bones ending at the bone, sharing the rotation along the chain, until the bone's forward axis from an attachment (like a muzzle) points at the target. Starts from the current pose and returns where the bone ended up, or for aim how many degrees off it is.", "bone!:Bone name|x!:Target X in Source units|y!:Target Y|z!:Target Z, up|mode:two_bone, look_at or aim, default two_bone|chain#:Bones in the aim chain, default 3|attachment:Attachment to aim from, default the bone origin" },
	{ "model_graph", "Open a Source 2 animation graph (.vnmgraph) for the open model, evaluate it with default parameters and play the clip it reaches. Returns the control parameters, the active node chain from the root to the clip, and the clip.", "path!:Graph path like animation/graphs/chicken/chicken.vnmgraph" },
	{ "model_graph_set", "Set a control parameter of the open graph (IDs as text, bools as true or false, floats as numbers), evaluate the graph again and play the clip it now reaches.", "parameter!:Parameter name from model_graph|value!:New value" },
	{ "model_clip_rotate", "Edit the playing game clip: rotate one bone by an angle about an axis in its parent space on every frame. Animated tracks are re-encoded frame by frame, still tracks get a new constant rotation. The model shows the edited clip at once.", "bone!:Bone name|x!:Axis X|y!:Axis Y|z!:Axis Z|degrees!:Angle" },
	{ "model_clip_save", "Save the playing game clip, with its edits, as .vnmclip_c under a folder at its game path, then reload it and compare every frame.", "folder!:Folder to write into" },
	{ "model_transform_physics", "Move and scale a physics part: convex hull vertices, hull planes, bounds, centroid and radii, spheres and capsules. Scale is about the part's center. One undo step.", "row#!:Physics row from model_outline|x:Offset along X|y:Offset along Y|z:Offset along Z, up|scale:Uniform scale, default 1" },
	{ "model_buffers", "List every vertex and index buffer of the open model: element count, stride, whether it is meshopt-compressed, stored size and the size Kiln's own meshopt encoder writes. Every compressed buffer is re-encoded and decoded back to prove it saves exactly.", "" },
	{ "model_rename_bone", "Rename a bone everywhere it is named: the model skeleton, mesh skeletons, hitboxes, attachments, physics bodies (with their name hashes) and embedded animation channels. One undo step.", "bone!:Current bone name|name!:New name, not used by another bone" },
	{ "model_add_bone", "Add a bone under a parent with a local offset (and optional rotation in degrees), at the end of the skeleton. One undo step.", "name!:New bone name|parent:Parent bone name, empty for a root bone|x:Local offset X in Source units|y:Local offset Y|z:Local offset Z|rx:Rotation about X in degrees|ry:Rotation about Y|rz:Rotation about Z" },
	{ "model_reparent_bone", "Move a bone under another parent and keep its world pose. The new parent must come earlier in the skeleton and must not be below the bone. Mesh skeletons get the new parent name. One undo step.", "bone!:Bone name|parent:New parent name, empty for the root" },
	{ "model_remove_bone", "Remove a bone that nothing is skinned, attached or hit-tested to. Its children move to its parent and keep their world pose; later bone indices shift. Explains what blocks the removal otherwise.", "bone!:Bone name" },
	{ "model_bind_pose", "Set a bone's bind pose (local offset, and rotation in degrees when given). The inverse bind matrices of the bone and everything below it are updated so the mesh stays where it is at rest. One undo step.", "bone!:Bone name|x!:Local X|y!:Local Y|z!:Local Z|rx:Rotation about X in degrees|ry:Rotation about Y|rz:Rotation about Z" },
	{ "model_attachment", "Add an attachment on a bone at a local offset, or move an existing attachment to a new offset. One undo step.", "name!:Attachment name|bone:Bone for a new attachment|x:Offset X in Source units|y:Offset Y|z:Offset Z" },
	{ "model_weights", "Edit the skin weights of the selected vertices (select with model_select first): add, subtract or set a bone's weight by amount, smooth with triangle neighbors, normalize, mirror from the other side (left/right bones swapped by name), auto-weight from the distance to each deforming bone, heat (bone heat diffusion over the whole surface, like Blender's automatic weights: smooth falloff that follows the mesh, not straight-line distance), or transfer from the nearest vertex of another mesh. Every vertex keeps at most 4 bones summing to exactly 1. One undo step.", "op!:add, subtract, set, smooth, normalize, mirror, auto, transfer or heat|bone:Bone name for add, subtract and set|amount:Weight for add, subtract and set, default 0.25|mesh#:Source mesh number for transfer, default 0" },
	{ "model_hull", "Rebuild convex physics hulls with Kiln's own quickhull: rebuild every hull of a physics part from its own vertices (after editing them), or replace the part's first hull with the convex hull of the selected mesh vertices. Writes half-edges, planes, volume, area, centroid, bounds and radii. One undo step.", "row#!:Physics row from model_outline|from:part (rebuild its hulls) or selection (hull from selected vertices), default part" },
	{ "model_joints", "List the physics joints: type, the two bodies' bones, swing and twist limits in degrees, the anchor, and how closely the two joint frames agree on it.", "" },
	{ "model_joint", "Edit physics joints: limits sets swing max and twist min/max (degrees) and enables both; add joins two bodies, anchored at the second body's bone; remove deletes a joint. One undo step.", "op!:limits, add or remove|index#:Joint number for limits and remove|body1#:First body for add|body2#:Second body for add|swing:Swing limit in degrees|twist_min:Twist minimum in degrees|twist_max:Twist maximum in degrees" },
	{ "model_ragdoll", "Preview the model as a ragdoll: its physics joints become a chain of bodies that falls under gravity onto the ground below the model, with joint lengths and swing limits held, then the skinned mesh is posed by the result. Deterministic for a given time.", "seconds:Simulated time, default 2" },
	{ "model_export_gltf", "Export the open model, with its edits, as a glTF 2.0 binary (.glb): LOD 0 meshes with normals and UVs, materials by name, the skeleton as a skin, and every embedded animation. Opens in Blender and other tools.", "path!:Full path of the .glb to write" },
	{ "model_import_gltf", "Import a .glb back into the open model: vertex positions from the file replace the model's, so a model exported with model_export_gltf, reshaped in another tool and exported again comes back with its edits. One undo step.", "path!:Full path of the .glb to read" },
	{ "model_key", "Set a rotation key on a bone of the playing game clip at a frame (degrees about X, Y, Z, applied on top of the clip's own rotation). Keys are interpolated with slerp between frames and held before the first and after the last; the clip is encoded again at once and can be saved with model_clip_save. Use op clear to remove a bone's keys (or all keys with no bone).", "bone:Bone name|frame#:Frame number|rx:Rotation about X in degrees|ry:Rotation about Y|rz:Rotation about Z|tx:Translation along X in the parent's space|ty:Translation along Y|tz:Translation along Z|op:set or clear, default set" },
	{ "model_keys", "List the keyed bones of the playing game clip and their key frames.", "" },
	{ "model_retarget", "Retarget the playing game clip (with its keys) onto another skeleton and bake it as a new .vnmclip_c: bones are matched by name, rotations are copied, translations are scaled by the two skeletons' reference bone lengths, and unmatched bones keep the target's reference pose. A clip of the target skeleton serves as the template. The result is written under the folder as <template folder>/<source>_retargeted.vnmclip_c and can be played with model_game_clip.", "template!:A clip of the target skeleton, game path or file|folder!:Folder to write into" },
	{ "model_new_clip", "Start a new clip from scratch for the model's skeleton: every bone in the reference pose for the given frame count. A playing game clip is used as the template; with none, Kiln writes its own .vnmskel for the model's bones and a .vnmclip on it, with no archive needed. Key it with model_key and save it with model_clip_save, which writes the skeleton too.", "frames#!:Number of frames|fps:Frames per second, default 30" },
	{ "model_camera", "Switch the viewport between the orbit camera and the viewmodel camera, which looks along +X from an eye point behind, beside and above the model origin like the first-person view, with a horizontal field of view in degrees (68 is a common first-person value at 16:9). Turning it off returns to the previous orbit view.", "mode!:viewmodel or orbit|fov:Horizontal field of view in degrees, default 68|x:Eye X relative to the model origin in Source units, default -18 (behind)|y:Eye Y, default -5|z:Eye Z, default 3.5 (up)" },
	{ "model_turntable", "Export a turntable of the open model: the camera turns once around it in the given number of frames at 640x360, written as numbered PNG files into a folder or as an H.264 .mp4 (Kiln's own writer). Runs over the next frames of the app; the status line reports when it is done.", "path!:Folder for PNG frames, or a path ending in .mp4|frames#:Frame count, default 72" },
	{ "model_fork", "Fork the open model to a new game path: later saves write it there (for example models/mine/crate_red.vmdl), so a game model can be the start of a new one without touching the original.", "path!:New game path ending in .vmdl" },
	{ "model_export_vmdl", "Write the open model as ModelDoc-style .vmdl source (KV3 text) under a folder at its game path: render mesh, material group, attachments with parent bones and offsets, hitbox sets with boxes and capsules, body groups and animations, with the mesh and animations exported beside it as .glb.", "folder!:Folder to write into" },
	{ "model_save_vpk", "Save the open model, and the edited game clip if there is one, into a .vpk at their game paths, so the package mounts like game content. The VPK is opened again with Kiln's reader before reporting.", "path!:Path of the .vpk to write" },
	{ "model_diff", "Compare the open model with the file as it was opened: every changed, added or removed field in each structured block by its path with old and new values, and every raw block (mesh buffers) whose bytes changed.", "" },
	{ "model_checks", "Check the open model for problems: names of bones the skeleton does not have, skin weights that do not sum to one, hitboxes with no size, materials missing from the archive, joints on bodies that do not exist, and missing meshes.", "" },
	{ "model_autosave", "Write the open model now as an autosave (.vmdl_c plus a .txt beside it holding the game path), or restore one. The editor also autosaves to the settings folder a minute after the last edit; with no path these use that file.", "op!:save or restore|path:File to write or read, default the settings-folder autosave" },
	{ "model_ab", "A/B compare: mark copies the current model and its undo history as B, swap trades the shown model with B (each keeps its own undo history), clear forgets B.", "op!:mark, swap or clear" },
	{ "model_export_file", "Export the open model by file type: .fbx (binary FBX 7.4 mesh with normals, UVs and per-part materials, Y-up, for Roblox, Unity, Unreal, Maya and others), .glb (glTF with skeleton and animations), .obj (Y-up, every vertex in order, LOD 0 faces grouped by part with usemtl) .smd (Valve SMD in Source Z-up axes with nodes, the bind skeleton and weighted triangles), .dmx (keyvalues2 DmeModel with joints, vertex data, weights and face sets), .stl, .ply, .dae (Collada 1.4.1, Y-up, inches), .usda (USD text, Y-up, inches), .usdc (binary USD crate, Y-up, inches) or .abc (Alembic, with the scene).", "path!:Path ending in .glb, .fbx, .obj, .smd, .dmx, .stl, .ply, .dae, .usda, .usdc or .abc" },
	{ "model_import_file", "Import vertex positions from a .glb, .obj or .smd edited in another tool into the open model as one undoable step. The file must have the model's vertices (.glb, .obj) or LOD 0 triangles (.smd) in the exported order; positions within rounding of the current ones are kept exactly.", "path!:Path ending in .glb, .obj or .smd" },
	{ "model_new", "Start a new model from a template: the matching game model is opened and forked to the new game path, so edits and saves never touch the game file. Templates: prop (static prop with hull and LODs), character (skinned agent with hitboxes, joints, body groups), weapon (world rifle), knife, chicken (small animated creature), hostage (civilian character).", "template!:prop, character, weapon, knife, chicken or hostage|path:New game path ending in .vmdl" },
	{ "model_preset", "Hitbox presets: save writes every hitbox of the open model (bone, box bounds, capsule radius) to a text file; apply sets the hitboxes of the open model on the same bones (case-insensitive, in order) from such a file as one undoable step, for example to carry tuned hitboxes from one agent to its variants.", "op!:save or apply|path!:Preset file" },
	{ "model_decimate", "Reduce triangles for a lighter LOD with Kiln's own quadric decimation: vertices are collapsed into neighbors by least quadric error, open edges and UV seams stay locked so no holes open, collapses that would flip a face are refused, and removed triangles become degenerate so draw ranges stay valid. One undoable step; reports triangles before and after and the max and mean error in units.", "keep#!:Share of triangles to keep, between 0 and 1|mesh#:Mesh number, default every mesh" },
	{ "model_view", "Set the viewport render mode: lit, albedo, normals, uv, clay or wireframe (wireframe shows the result of model_decimate).", "mode!:lit, albedo, normals, uv, clay or wireframe" },
	{ "model_geometry", "Change mesh topology on the selected vertices as one undo step: extrude (faces outward by amount units, with side walls), inset (border pulled in by fraction amount), bevel (inset by amount, then out by depth; with segments above 1 the edge is rounded along a quarter circle in that many steps), split (detach faces), weld or merge (merge vertices within amount units), mirror (copy whole draw calls across axis amount: 0 x, 1 y, 2 z), bridge (join two face groups with a tube), flip (reverse winding) normals (recompute smooth normals and tangents of the selected vertices in the game's own compressed format), loopcut (with the two vertices of one edge selected, cut the quad ring across it into amount new loops; neighboring triangles take the new vertices so no seam opens), fill (close every hole whose border runs through the selected vertices), knife (split the selected faces where they cross the plane at offset amount on axis depth: 0 x, 1 y, 2 z) gridfill (fill a hole with an even border count with a grid of quads; amount sets the columns, 0 picks them), poke (a center vertex fanned into each selected face), collapse (each connected group of selected vertices merged at its center), dissolve (remove the selected vertices and fill the hole), connect (a new edge between two selected vertices across a quad), spin (sweep the selected faces around axis depth through the origin by amount degrees in segments steps; 360 closes the ring), rip (tear the surface along the selected line of vertices), sharp (split the shading along the selected line of vertices so it reads as a hard edge, without moving anything), slide (move the selected vertices along their edges by fraction amount, negative for the other side), degenerate (collapse selected edges shorter than amount units and drop faces flatter than that), coarsen (lower the detail: collapse each selected edge shorter than amount units onto one of its ends, skipping any collapse that would fold a face over, open a hole or pinch the surface), symmetrize (delete the selected faces on one side and rebuild them as a mirror of the other half, welded along the plane; amount 0, 1, 2 copies +x, +y, +z onto the minus side and 3, 4, 5 the other way) or snapsymmetry (keep the topology and move each selected vertex on one side onto the mirror of its nearest partner on the other, with the same amount codes; vertices on the plane snap onto it). Faces count as selected when all three corners are. New vertices get recomputed normals and become the selection.", "op!:extrude, inset, bevel, split, weld, merge, mirror, bridge, flip, normals, loopcut, fill, knife, gridfill, poke, collapse, dissolve, connect, spin, rip, sharp, slide, refine (split selected edges longer than amount units), coarsen (collapse selected edges shorter than amount units), degenerate, symmetrize or snapsymmetry|amount#:Distance, fraction, axis, cut count, plane offset, grid columns, spin degrees or symmetry side|depth#:Bevel depth, knife axis or spin axis|segments#:Bevel segments (1 to 16) or spin steps" },
	{ "model_brush", "One weight brush dab as one undo step: adds strength times a smooth falloff, (1 - (d/r)^2)^2, of the bone's weight to every vertex within radius units of a vertex, or removes it with subtract. Weights stay at four bones summing to one.", "bone!:Bone name|vertex#!:Center vertex number|radius#:Brush radius in units|strength#:Weight added at the center|subtract?:Remove weight instead" },
	{ "model_import_mesh", "Import new geometry from a .fbx, .glb, .obj, .smd or .dmx (keyvalues2 text or binary) into a draw call of the open model as one undo step: the file's vertices are appended to the vertex buffer (copying the layout of the call's first vertex), its triangles replace the call's, and positions, UVs, normals (or recomputed ones) and skin weights are written in the game's own formats. Bones are matched by name; with skeleton true, bones the model lacks are added at the file's bind positions under their parents.", "path!:.glb, .obj, .smd or .dmx file|mesh#:Mesh number, default 0|call#:Draw call number in that mesh, default 0|skeleton?:Add the file's missing bones, default true" },
	{ "model_physics_mesh", "Edit a physics part's triangle mesh as one undo step: rebuild builds its bounding-volume tree again with Kiln's own builder (median splits on the longest axis, four triangles per leaf) and recomputes the bounds; selection replaces the mesh with the selected render faces in the part bone's space first and estimates its orthographic coverage on a 9x9 grid.", "row#!:Physics row from model_outline|from:rebuild or selection, default rebuild" },
	{ "model_root_motion", "Report or edit the root motion of the playing game clip: scale multiplies every frame's root translation per axis, offset adds a straight-line drift that grows to the given amount by the last frame, flatten drops the vertical motion. The total delta and linear velocity are recomputed; Valve's stored angular velocity is kept, scaled by how much the turning changed. Save with model_clip_save.", "op:report, scale, offset or flatten, default report|x#:X factor or offset|y#:Y factor or offset|z#:Z factor or offset" },
	{ "model_events", "List or edit the events of the playing game clip (sound, particle, ID, orientation warp, material attribute, legacy, float curve). Times are fractions of the clip from 0 to 1. add makes an ID event, move sets an event's start and duration, remove deletes one. Save with model_clip_save.", "op:list, add, move or remove, default list|index#:Event number for move and remove|id:ID for add|start#:Start as a fraction of the clip|duration#:Duration as a fraction of the clip" },
	{ "model_blend_clip", "Blend another clip of the same skeleton into the playing game clip and bake the result as <clip>_blend.vnmclip_c under a folder: override slerps every bone toward the other clip by the weight; additive adds the other clip's motion relative to its first frame on top (layering a recoil or breathing on a walk). A mask bone limits the blend to that bone and everything under it, like an upper-body layer. The other clip is resampled to this clip's length.", "path!:The clip to blend in, game path or file|weight#:Weight from 0 to 1, default 0.5|mode:override or additive, default override|mask:Bone whose subtree is blended, default every bone|folder!:Folder to write into" },
	{ "model_onion", "Onion skin for the playing clip: draws ghost skeletons of the poses count frames-steps before and after the current frame (wrapping for looping clips). Step 0 turns it off.", "step#!:Frames between ghost poses, 0 to turn off|count#:Ghost poses each way, 1 to 4, default 2" },
	{ "model_companion", "Show other models with the open one, for display only: add loads a model from the archive or disk and either follows the open model's bones by name (gloves on arms, a variant's parts on its agent) or, with attach, rides rigidly on one bone (a weapon on the arms' wpn bone). Companions are skinned by the open model's animation and pose. list and clear manage them; at most four.", "op!:add, list or clear|path:Model path for add|attach:Bone to ride on instead of following bones by name" },
	{ "model_viewmodel", "First-person preview: with a weapon model path, opens the first-person arms, puts the weapon on the wpn bone and a glove on the hands. With fire, reload, draw, inspect or idle, plays that clip of the weapon's viewmodel graph on the arms; fire also plays a muzzle flash (or the given effect) on the weapon's muzzle attachment.", "action!:A weapon model path, or fire, reload, draw, inspect or idle|extra:Glove model path for setup, or an effect path for fire" },
	{ "model_curve", "Curve editor for a bone of the playing game clip: report lists its rotation curves (x, y, z in degrees, Euler ZYX) by frame; set keys one channel to a value at a frame, keeping the other two, which bakes the clip like model_key; show opens the curve pane in the viewport and off closes it.", "bone!:Bone name|op:report, set, show or off, default report|frame#:Frame for set|channel#:0 x, 1 y, 2 z|degrees#:New value for set" },
	{ "model_graph_edit", "Edit the open animation graph and save it: fields lists a node's number, bool and string fields (one level into sub-objects, like m_transitionDuration.m_flValue); text prints the whole node as KV3 with its arrays, such as a state machine's states and transitions, or with no node the graph's parameters, referenced graph slots and resources; set changes one; resource replaces a clip the graph plays (index into m_resources) with another clip path; save writes .vnmgraph_c under a folder at its game path and checks it reloads identically. add appends a copy of node (value names its path) for you to rewire with set; remove deletes an unused node and renumbers every node index after it across the graph (control parameters and nodes still in use are refused); link adds a transition to a state machine node from state to target when the condition node is true, blended by the blend (transition) node; unlink removes transition number transition from state. The graph pane updates at once.", "op!:fields, text, set, resource, add, remove, link, unlink or save|node#:Node number for fields, text, set, add, remove, and the state machine for link and unlink|field:Field key for set|value:New value for set, clip path for resource, or node path for add|index#:Resource number for resource|state#:State for link and unlink|target#:Target state for link|condition#:Condition node for link|blend#:Transition node for link|transition#:Transition number for unlink|folder:Folder for save" },
	{ "model_uv", "UV editor for one draw call: show opens a UV pane with the call's triangles in texture space; unwrap makes new UVs as one undoable step: faces are grouped into charts by their dominant axis, vertices shared by two charts are split so each chart has its own seam, every chart is projected along its axis at one shared scale and the charts are shelf-packed into the unit square with a margin. With method angle, each chart is flattened by angle-based flattening instead: the chart's 3D angles are corrected so every triangle sums to 180 degrees and every inner vertex to 360 with the least weighted change, and the UVs are rebuilt from those angles by least-squares conformal mapping, then scaled to the chart's area. move shifts, scales and turns the UVs of the selected vertices about their UV center as one undo step. off closes the pane.", "op!:show, unwrap, move or off|mesh#:Mesh number, default 0|call#:Draw call in that mesh, default 0|margin#:Gap between charts as a share of the largest chart, default 0.02|method:box (default) or angle|du#:UV shift for move|dv#:UV shift for move|scale#:UV scale for move, default 1|turn#:UV rotation in degrees for move" },
	{ "model_render", "Render the open model offline with Kiln's own path tracer: a studio with a key, fill and rim area light and a seamless floor, game textures, soft shadows, a few bounces of indirect light, an edge-aware denoiser and filmic tone mapping. A .png, .jpg or .exr path writes one still (.exr keeps the linear light); a .mp4 path or a folder with frames above 1 writes a turntable (turn degrees over the frames) or, with animate, the playing clip frame by frame through Kiln's own H.264 writer. Finishes set roughness, metalness, sheen, tint, an optional PNG texture and an optional tangent-space normal map PNG per material whose path contains the match.", "path!:Output .png, .mp4 or folder|width#:Pixels, default 1920|height#:Pixels, default 1080|samples#:Samples per pixel, default 128|bounces#:Light bounces, default 4|frames#:Frame count, default 1|first#:First clip frame, default 0|step#:Clip frames per rendered frame, default 1|yaw#:Camera angle around the model in degrees, default 35|pitch#:Camera height angle in degrees, default 8|zoom#:Distance multiple, default 1|turn#:Degrees the camera turns over all frames, default 0|field#:Vertical field of view in degrees, default 30|exposure#:Exposure multiple, default 1|focus#:Height to aim at as a share of the model's height (0 feet, 1 top), default the middle|theme:dark or light studio, default dark|animate:true renders the playing clip|denoise:false skips the denoiser|finishes:match|roughness|metalness|sheen|rrggbb|texture.png|normal.png entries separated by ;|camera:Name of a scene camera to render from|cameras:Scene cameras the view flies through over the frames, separated by commas|lights:studio (default), scene or both|aperture#:Lens radius in model units for depth of field, default 0|focus_distance#:Distance kept sharp, default the distance to the target|shutter#:Share of a frame the camera moves through, for motion blur in turntables and camera paths|region:x0 y0 x1 y1 from 0 to 1; only that part is traced|adaptive#:Stop sampling a pixel once its noise falls below this share, like 0.02|fog#:Fog density per unit, 0 for none|fog_color:r g b of the fog|fog_height#:Fog only below this height|passes:true also writes depth, normal and albedo images|quality#:JPEG quality from 1 to 100, default 92|queue:true adds it to the render queue to run in the background while you keep working|caustics:true lets light focus through glass and off mirrors onto other surfaces|transparent:true leaves the background see-through in PNG renders, with floor shadows kept|realtime:true renders with the real-time engine instead of the path tracer, false forces the path tracer; default follows model_realtime op render|gpu:true path traces on the graphics card when the scene allows it, false forces the processor; default follows model_gpu_trace" },
	{ "model_clip_file", "Move the playing game clip through SMD, glTF or DMX animation files, picked by the path's extension: export writes every frame of every bone in Source axes (.smd as local positions and Euler angles, .glb as a skeleton of nodes with one translation, rotation and scale channel per bone, .dmx as keyvalues2 with a DmeModel skeleton and a DmeChannelsClip of position and orientation logs); import reads an .smd, .glb or .dmx (keyvalues2 or binary) animation (from Blender or any DCC; glTF LINEAR, STEP and CUBICSPLINE channels and DMX logs are resampled at the clip's frame rate), matches its bones to the clip's skeleton by name, keeps the reference pose on unmatched bones, encodes it with the clip's compression layout and writes <clip>_import.vnmclip_c under a folder.", "op!:export or import|path!:.smd, .glb or .dmx file|folder:Folder for import" },
	{ "model_body", "Build a new body mesh around the open model's skeleton and import it into a draw call as one undo step, then unwrap its UVs. The description lists shapes on bones, offsets in model units (x forward, y left, z up) from the bone's bind position: auto [scale] fits a capsule to every bone from the current skin; capsule bone x y z bone x y z r0 r1; sphere bone x y z r; box bone x y z hx hy hz round [blend] [frame ux uy uz vx vy vz]; ellipsoid bone x y z rx ry rz [round] [blend] [frame ux uy uz vx vy vz] (frame turns the shape so its own x and y axes point along u and v); ring bone x y z major minor ax ay az stretch; a leading cut subtracts the shape; scale bone factor and drop bone adjust auto shapes; mirror copies later _l/_r shapes to the other side; cell, blend, falloff and smooth tune the mesh. Shapes blend smoothly, the surface is meshed with surface nets and projected onto it, and each vertex is weighted to the bones of its nearest shapes.", "spec!:Path to a .txt description, or lines separated by ;|mesh#:Mesh number, default 0|call#:Draw call, default 0|only:true empties every other draw call first|margin#:UV chart gap, default 0.02" },
	{ "model_paint", "Paint the texture of one draw call in 3D: every texel of the call's UV layout knows its point on the model, its normal and its bone, so operations work in model units (x forward, y left, z up) from bone bind positions. Lines: fill rrggbb [opacity]; bone rrggbb name... (name* matches a prefix, name+ includes children); sphere rrggbb bone x y z r [soft] [opacity]; box rrggbb bone x y z hx hy hz [soft]; capsule rrggbb bone x y z bone x y z r [soft]; band rrggbb x|y|z low high [soft]; plane rrggbb bone x y z nx ny nz [soft]; pattern stripes|diagonal|hex|dots|chevron|carbon|camo|noise|cracks|veins rrggbb scale width [opacity]; grime rrggbb strength scale [rays] [reach]; occlusion strength [rays] [reach] bakes ray-traced ambient occlusion; mask <shape> | mask add|cut|and <shape> | mask invert | mask none limits later operations; mirror on|off repeats shapes on the other side; base [opacity] copies the material's own texture in; tint rrggbb [contrast] [opacity] recolors it and keeps its detail; relief raise depth | relief groove depth | relief noise scale depth | relief pattern kind scale width depth build a height map inside the mask, which becomes the canvas's normal map; size n sets the canvas; save path.png writes the image. The canvas shows in the viewport and in model_render.", "spec!:Path to a .txt description, or lines separated by ;|mesh#:Mesh number, default 0|call#:Draw call, default 0|size#:Canvas size in texels, default 2048|fresh:true starts a new canvas" },
	{ "model_subdivide", "Loop-subdivide one draw call as one undo step, one to three levels: every triangle becomes four, edge points take 3/8 of their two ends and 1/8 of the two opposite corners, and every vertex moves by Loop's rule toward its neighbors, so the surface smooths and gains detail to sculpt. Vertices are welded by position first, so UV seams stay closed; open and non-manifold edges stay creases and their corners stay put. New vertices interpolate UVs and skin weights from the edge they split, and their normals and tangents are recomputed in the game's compressed format.", "mesh#:Mesh number, default 0|call#:Draw call in that mesh, default 0|levels#:1 to 3, default 1" },
	{ "model_sculpt", "Sculpt one draw call as one undo step with a brush stroke: points are x y z centers in model units (Source axes, x forward, y left, z up), joined into dabs a quarter radius apart. Each dab moves the position-welded vertices within radius by a smooth (1 - (d/r)^2)^2 falloff, so UV seams never open: draw raises along the area normal, clay builds toward a raised plane, inflate pushes along each vertex normal, blob swells into a ball, smooth relaxes toward neighbors, flatten and scrape level to the area plane (scrape only cuts peaks), pinch pulls toward the stroke, crease cuts a pinched groove, grab moves by delta, layer raises to a fixed height once per stroke, snake_hook pulls a tendril along delta, thumb slides sideways, rotate twists, elastic grabs softly, pose bends like a joint, boundary moves only open edges, cloth drags while smoothing, multiplane carves a crisp edge, fill raises hollows, mask paints protection from other brushes and face_set paints a face set. subtract inverts the direction; mirror takes one or more axes like xz. The alpha, stroke method, face set limit and dyntopo come from model_sculpt_options. Normals and tangents are recomputed in the game's compressed format.", "brush!:draw, clay, inflate, blob, smooth, flatten, scrape, pinch, crease, grab, layer, snake_hook, thumb, rotate, elastic, pose, boundary, cloth, multiplane, fill, mask or face_set|points!:x y z centers, several for a stroke|radius#:Brush radius in units, default 1|strength#:0 to 1, default 0.5|mirror:Axes to mirror across, like x or xz|delta:x y z drag for grab, snake_hook, thumb, elastic, pose and cloth|subtract?:Invert the brush|mesh#:Mesh number, default 0|call#:Draw call, default 0" },
	{ "model_remesh", "Voxel-remesh one draw call as one undo step into an even, closed, manifold surface: the call is turned into a signed distance field on a grid (inside decided by six ray-crossing votes per grid corner, so overlapping shells merge and small holes are bridged), meshed with surface nets and every vertex projected exactly onto the nearest original triangle. UVs and skin weights are carried over from that triangle by barycentric interpolation, which voxel remeshers usually throw away, and normals and tangents are recomputed in the game's compressed format.", "resolution#:Cells across the longest side, 8 to 400, default 96|smooth#:Relax passes after meshing, default 0|project?:Snap vertices onto the original surface, default true|mesh#:Mesh number, default 0|call#:Draw call, default 0" },
	{ "model_boolean", "Combine one draw call with another draw call in the same vertex buffer, or with a sphere or box, as one undo step: union keeps both, subtract carves the second out of the first, intersect keeps only the overlap. Both are turned into signed distance fields on one grid, combined, meshed with surface nets into a closed surface, and every vertex is projected exactly onto whichever original surface or shape it lies on. UVs and skin weights carry over from the nearest original triangle. Shapes are in model units (Source axes: x forward, y left, z up). The other draw call keeps its own faces.", "op!:union, subtract or intersect|other#:Other draw call in the same mesh, or -1 to use the shape|shape:sphere x y z r, or box x y z hx hy hz (half sizes)|resolution#:Cells across the longest side, 8 to 400, default 96|mesh#:Mesh number, default 0|call#:Draw call, default 0" },
	{ "model_new_empty", "Start a new model from nothing, with no game archive or template: Kiln writes every block of the .vmdl_c itself (render mesh, vertex and index buffers, control, external references, compile info and model data) around one primitive, then opens it for editing. Model units are Source axes (x forward, y left, z up).", "shape:box, sphere, cylinder, plane, cone or torus, default box|size#:Edge length or diameter in units, default 32|path:Game path ending in .vmdl, default models/kiln/untitled.vmdl|material:Material game path, default materials/dev/graygrid.vmat" },
	{ "model_import_new", "Start a new model from a mesh file: a .fbx, .glb, .obj, .smd, .dmx, .stl, .ply, Collada .dae, USD .usda, .usdc or .usdz, or Alembic .abc becomes the only draw call of a .vmdl_c that Kiln writes from nothing, with its positions, UVs and normals (recomputed when the file has none).", "file!:Path to a .glb, .gltf, .fbx, .obj, .smd, .dmx, .stl, .ply, .dae, .usda, .usdc, .usdz or .abc file|path:Game path ending in .vmdl, default models/kiln/untitled.vmdl|material:Material game path" },
	{ "model_transform_selection", "Move, rotate and scale the selected vertices about their center as one undo step, with proportional editing: vertices that are not selected but lie within radius of a selected one follow with a smooth falloff. The move can snap to an increment. Rotation is in degrees about the Source axes (x forward, y left, z up). Normals and tangents of every moved vertex are recomputed in the game's compressed format.", "x#:Move along x|y#:Move along y|z#:Move along z|rx#:Rotate about x in degrees|ry#:Rotate about y|rz#:Rotate about z|scale#:Scale, default 1|radius#:Proportional falloff radius, 0 for none|snap#:Snap the move to this increment, 0 for none" },
	{ "model_select_mode", "Set the selection mode. vertex keeps every picked vertex; edge keeps only vertices joined by a triangle edge to another picked vertex; face keeps only the corners of triangles whose three corners are all picked. The current selection is filtered at once and every later box or rule selection follows the mode. Returns the vertices kept.", "mode!:vertex, edge or face" },
	{ "model_gizmo", "Show the move, rotate or scale gizmo on the selection in the viewport, or hide it, and set how it works: space global or local (the selection's normal or the object's own turn), pivot median, bounds, origin, cursor or each (each picked scene item about its own origin, each connected piece of the selection about its own middle), and the Shift snap step for moves. With axis and amount it applies an exact move (units), turn (degrees) or scale (times) along that axis, the same as typing a number while dragging. Each change is one undo step.", "mode:off, move, rotate or scale, default keeps the current one|space:global or local|pivot:median, bounds, origin, cursor or each|step#:Shift snap for moves, in units|axis#:0 x, 1 y, 2 z, to apply an exact amount|amount#:Units, degrees or times for axis" },
	{ "model_bake", "Bake a high-detail mesh down onto a draw call's UVs: a tangent-space normal map and an ambient occlusion map, traced through the path tracer's tree on every core. Each texel casts a ray inward from a cage around the low surface to find the high surface; occlusion is a cosine-weighted hemisphere of rays from there. Edges are padded. The occlusion darkens the draw call's paint canvas in the viewport. With a folder, color, normal and occlusion PNGs and a .vmat source referencing them are written, and the draw call is pointed at that material in the model (one undo step).", "high!:call <mesh> <call> for another draw call of this model, or a .glb, .obj, .smd or .dmx file|mesh#:Mesh of the low draw call, default 0|call#:Low draw call, default 0|size#:Map size in texels, default 1024|samples#:Occlusion rays per texel, default 48|folder:Folder for the PNGs and .vmat|material:Game path of the new material, default materials/kiln/<model>_baked.vmat|mode:cage (default: the outermost high surface inside the cage) or nearest (the closest high surface either side)" },
	{ "model_multires", "Multiresolution on one draw call. add keeps the game level as level 0 and subdivides one level at a time up to levels (1 to 4), keeping each level, and leaves you on the top one to sculpt. level switches to another kept level; the level you leave keeps its sculpting, and the switch is one undo step. bake traces the top level down onto level 0's UVs as normal and occlusion maps (as model_bake, nearest-surface mode), ends on level 0, and with a folder writes the PNGs and .vmat and points the draw call at it. clear forgets the levels.", "op!:add, level, bake or clear|mesh#:Mesh for add, default 0|call#:Draw call for add, default 0|levels#:Levels for add, default 2|level#:Level for level|size#:Map size for bake, default 1024|samples#:Occlusion rays for bake, default 48|folder:Folder for bake output|material:Material game path for bake" },
	{ "model_quad_remesh", "Retopologize one draw call into quads that follow the surface's curvature, as one undo step. The call is voxel-remeshed into a closed quad surface; a four-way cross field is built from the principal curvature direction at every vertex and smoothed over the surface; the vertices are then relaxed so quad edges line up with the field and keep an even length, each step projected exactly back onto the original surface. UVs and skin weights carry over from the nearest original triangle. Reports how well edges follow the field before and after relaxing.", "mesh#:Mesh, default 0|call#:Draw call, default 0|resolution#:Voxel cells across the longest side, default 64|relax#:Relaxation rounds, default 30" },
	{ "model_shrinkwrap", "Move every vertex of a draw call onto the nearest point of another surface (another draw call of this model or a mesh file), optionally pushed out along that surface's normal, as one undo step; normals are recomputed. Used to fit a low-poly cage or retopology onto a sculpted high-res mesh.", "target!:call <mesh> <call>, or a .fbx, .glb, .obj, .smd or .dmx file|mesh#:Mesh to move, default 0|call#:Draw call to move, default 0|offset#:Distance out along the target's normal, default 0" },
	{ "model_workspace", "Switch the workspace: Layout, Model, Sculpt, Weights, Rig, Animate, Physics, Ship or Effects. Each model workspace keeps its own panel layout, camera, selection mode, gizmo and shading: leaving one stores them, coming back restores them, and a workspace you have not visited starts from its own default panels. Effects is the particle editor.", "name!:Layout, Model, Sculpt, Weights, Rig, Animate, Physics, Ship or Effects" },
	{ "model_project", "Save or open a .kiln project: the model with every edit, its painted canvases with their baked normal detail, PBR materials, scene cameras, lights and objects, the playing clip with Kiln's own skeleton, and the whole undo history (model_undo_history). A saved project opens to the same state and saves again to the same bytes. Open works with no model open.", "op!:save or open|path!:Path ending in .kiln" },
	{ "model_material", "Set plain PBR values for every material whose name contains match: base color, roughness, metallic, sheen and emission. model_render uses them over the material's own values; a painted canvas or texture still gives the color detail.", "op:set (default), list or clear|match:Part of the material name, like body or graygrid|color:r g b from 0 to 1|roughness#:0 to 1|metallic#:0 to 1|sheen#:0 to 1|emission:r g b light the surface gives off, 0 for none|transmission#:0 to 1; 1 is clear glass tinted by the color|ior#:Index of refraction for glass, default 1.45|clearcoat#:0 to 1, a clear lacquer layer on top|clearcoat_roughness#:Roughness of the clear layer, default 0.05|anisotropy#:-1 to 1, stretches highlights along the surface|subsurface#:0 to 1, softer light wrap like skin or wax|subsurface_color:r g b of light under the surface|subsurface_radius#:How far light travels under the surface in scene units; above 0 the render walks light through the inside (skin, wax, marble), 0 keeps the quick surface-only look|subsurface_spread:r g b, how far each color travels under the surface as a share of the radius, like 1 0.5 0.25 for skin where red reaches deepest; default 1 1 1|priority#:Nesting priority for glass and liquids that overlap or touch: where two meet, the higher one fills the shared space and the lower one's surface there is skipped, and light bends by the ratio of their indices; default 0|volume#:Density of a medium inside the object, 0 for none; light scatters inside, so use it with transmission 1 for smoke, juice, marble or fog in glass|volume_color:r g b the medium keeps at each scatter, like 1 0.4 0.2 for orange juice" },
	{ "model_scene_camera", "Add, move, remove or list named scene cameras in model units (x forward, y left, z up). model_render renders from one with camera, or flies through several with cameras, on a smooth path that passes every camera.", "op:add (default), remove, list or clear|name:Camera name|eye:x y z of the camera|target:x y z it looks at|field#:Vertical field of view in degrees, default 30" },
	{ "model_scene_light", "Add, move, remove or list square area lights in model units. model_render uses them with lights = scene (instead of the studio lights) or both.", "op:add (default), remove, list or clear|name:Light name|position:x y z of the light|target:x y z it faces|color:r g b, default 1 1 1|power#:Light at the target, default 3|size#:Edge length for area lights, diameter for point, spot and disk lights, angle in degrees for the sun, default 10|kind:area (default), point, spot, sun or disk|cone#:Spot cone angle in degrees, default 45|blend#:Spot edge softness from 0 to 1, default 0.2" },
	{ "model_scene_object", "Place other models in the scene: a .glb, .gltf, .fbx, .obj, .smd or .dmx file read with Kiln's importers, moved, turned (degrees about x, y, z) and scaled in model units, with its own color and roughness. Objects render with the model and are saved in the .kiln project with their geometry.", "op:add (default), move, remove, list or clear|name:Object name|path:Mesh file for add|position:x y z|turn:Degrees about x y z|scale#:Default 1|color:r g b, default 0.7 0.7 0.7|roughness#:Default 0.6" },
	{ "model_starter", "Start a model from a starter that needs no game files: biped (a human-proportioned character with a skeleton and a skinned body), quadruped (a four-legged animal with a tail) or scene (a gold torus with PBR material, lights and two cameras). Each sets up a material, scene cameras and a key light so model_render works at once. Works with no model open.", "kind!:biped, quadruped or scene|path:Game path ending in .vmdl, default models/kiln/<kind>.vmdl" },
	{ "model_overlay", "Turn viewport overlays on or off: the floor grid under the model (sized to it, heavier every fifth line, red along x and green along y), bones, hitboxes and physics shapes. With no name, lists their state.", "name:grid, bones, hitboxes or physics|value:on, off or toggle, default on" },
	{ "model_scene_node", "Work with the scene's objects, cameras, lights and empties as a hierarchy: list shows the tree; pick selects one in the outliner; place sets its position (and for objects and empties a turn and scale); parent and unparent build the hierarchy (children follow their parent's transform); hide and show, lock and unlock; collection groups items; rename, duplicate (a full copy) and instance (a linked copy sharing geometry); remove; look views the scene through a camera; empty adds an empty; join merges an object into a draw call of the model; separate moves the picked faces out into a new object.", "op:list (default), pick, place, parent, unparent, hide, show, lock, unlock, collection, rename, duplicate, instance, remove, look, empty, join or separate|name:Scene item name, or the new object name for separate|value:Parent name, collection, new name, or numbers: x y z [turn x y z [scale]] for place and empty, mesh call for join" },
	{ "model_modifier", "Live modifier stack on a scene object: the object keeps its own geometry and the stack is evaluated for the viewport, renders and joins. Kinds: mirror, array, solidify, bevel, boolean, subdivision, decimate, remesh, shrinkwrap, displace, smooth, weld, screw, skin, wireframe, triangulate, curve, lattice and armature (op kinds explains each). add puts one at the end with its default values; set changes values; enable, disable, up, down, remove and apply (bakes the stack up to that modifier into the geometry) take an index.", "op:list (default), kinds, add, set, enable, disable, up, down, remove, apply or clear|object:Object name|kind:Modifier kind for add, like mirror or bevel|values:Numbers in the modifier's order, like 0 0.001 for mirror axis and merge|target:Object, empties or bone the modifier uses|index#:Position in the stack, from 0" },
	{ "model_simulate", "Physics on scene objects: set gives an object a simulation (rigid bodies fall, tumble and collide; passive objects are obstacles; cloth drapes and can be pinned; soft bodies squash and spring back; particles and hair grow from the surface; fluid fills the object and pours; smoke and fire rise from it). field turns an empty into a force field (wind, vortex, attract, turbulence). bake runs every simulation together for a number of frames; frame, play and stop scrub through the result in the viewport and renders. op kinds explains every kind and value.", "op:list (default), kinds, set, field, bake, frame, play, stop or clear|name:Object for set, empty for field|kind:Simulation kind for set (rigid, passive, cloth, soft, particles, hair, fluid, smoke or none) or field kind|values:Numbers in the kind's order, see op kinds|number#:Frames for bake (default 72) or the frame to show" },
	{ "model_render_queue", "The background render queue: model_render with queue true adds a job, and jobs render one after another on their own threads while the editor stays usable. list shows the running job's frame and progress, the waiting jobs and the finished ones; cancel stops the running job at once; remove drops a waiting job; clear empties the queue and cancels the running job; wait blocks until every job is done.", "op:list (default), cancel, remove, clear or wait|index#:Waiting job index for remove, from 0" },
	{ "model_script", "Run script commands, one per line, the same words a capture script or the in-app console (Shift+F4) takes: modelselect mesh 0, modelgeometry bevel 0.25, simulate bake 48 and so on. Lines starting with # are skipped. Returns what each line reported.", "text!:Script lines, one command per line" },
	{ "model_sculpt_options", "Set how sculpting works, for strokes in the viewport and model_sculpt alike: the brush, an alpha that shapes each dab (none, noise, square, ring, stripes, dots, or image: a .png or .jpg picture loaded with alpha_image, laid across the brush, white sculpting fully and black not at all), the stroke method (space, dots, airbrush, line, anchored), symmetry on any axes like xz, face set only (brushes stay inside the face set under the pointer), the face set the Face set brush paints, and dyntopo (while the stroke goes on, split the edges under the brush longer than detail units and remove sliver edges shorter than a tenth of it, so later dabs work on the new detail; the stroke stays one undo step). mask runs a mask command: clear, fill, invert, selection (mask the selected vertices), next_set or clear_sets.", "brush:Brush name|alpha:none, noise, square, ring, stripes, dots or image|alpha_image:A .png or .jpg file to use as the image alpha|method:space, dots, airbrush, line or anchored|symmetry:Axes like x, xz or none|face_set_only:on or off|face_set#:Face set number to paint|dyntopo:on or off|detail#:Longest edge dyntopo keeps, in units|mask:clear, fill, invert, selection, next_set or clear_sets" },
	{ "model_scene_animate", "Animate scene objects, empties, cameras and lights over the scene timeline. key stores a property's value at a frame (location, rotation, scale, color, a camera's target and field, a light's power, size and cone, or shape:<name> for shape keys), with an interpolation (constant, linear, smooth, ease_in, ease_out, bounce). extend repeats a curve (hold, cycle, cycle_offset, linear), noise adds wobble, and driver sets a property from an expression like sin(frame/10)*20 or Cube.z*2. constrain adds copy_location, copy_rotation, copy_scale, track_to, damped_track, follow_path (along empties), limit_location or floor. shape_add makes a shape key from another object or by inflate, squash or twist. action groups an item's channels and strip places an action on the NLA timeline, repeated, scaled and blended. marker names a frame. selectkeys picks the keys of one property inside a box of frames and values (values: frame low, frame high, value low, value high; number 1 adds to the picks), as Ctrl+drag does in the graph editor; movekeys moves the picked keys by frames and a value, never past their neighbors; deletekeys removes them. frame, range, play and stop move through time; renders with frames step through it.", "op:list (default), key, unkey, interpolate, extend, noise, driver, mute, unmute, constrain, unconstrain, shape_add, action, strip, unstrip, marker, unmarker, selectkeys, movekeys, deletekeys, frame, range, play, stop or clear|name:Scene item, or the marker name|property:Property, a group (location, rotation, target, color), a constraint kind or a shape name|values:Frame and value for key, a curve setting, an expression, a constraint target and numbers, or strip settings: action start scale repeat influence add|number#:Frame for frame, key and marker, or strip index" },
	{ "model_generate", "Generated objects that rebuild themselves when their inputs change: curve (a smooth tube through control points, Catmull-Rom or B-spline, with radius, sides, taper and closed loops), nurbs (a NURBS surface over a grid of control points with optional weights), text (solid 3D lettering), metaball (blobs that melt together; negative radius carves) and ocean (a tiling patch of deep-water waves built from a wind spectrum with Kiln's own FFT: size, grid, wind in m/s, choppiness, average wave height and seed; it moves with the scene time, so playing or rendering frames animates the sea). Control points come from a comma list of empties in source, so moving or animating the empties reshapes the object, or from numbers in points. convert turns it into a plain mesh. Modifiers, simulations and renders all use the generated mesh.", "op:kinds (default), add, set, point, bezier or convert; bezier turns a curve into a Bezier curve whose points each get two tangent handles (stored as handle, point, handle); point moves one control point (values: point number then x y z), like dragging its handle in the viewport when the object is picked|name:Object name|kind:curve, nurbs, text, metaball, ocean or none|source:Text for text, or empties for control points like p1, p2, p3|values:Numbers in the kind's order, see op kinds; for point, the point number then x y z|points:Control points as numbers: x y z for curves and nurbs (x y z w with weights), x y z radius for metaballs" },
	{ "model_library", "Bring items in from another .kiln project. list shows the objects, lights, cameras, empties and materials a file holds. append copies them into this scene (renamed if a name is taken, parents kept). link adds objects, lights, cameras and empties that keep following the file: an object's mesh, color, modifiers and settings, a light's kind, color, power, size and cone, a camera's field of view and an empty's force field are read from it every time this project opens, while their place and parent are kept here. append_collection and link_collection do the same for every item in the named collections. list also shows each item's tags and the file's collections. reload reads every linked item again, local turns linked items into ordinary ones, and override or clear_override (path: the parts) keep chosen parts of linked objects as edited here; model_library_override does the same for the picked object.", "op:list (default), append, link, append_collection, link_collection, reload, local, override or clear_override|path:The .kiln file to read, for list, append and link|names:Comma list of item names to take (all when empty), or collection names for the collection ops; for local, the linked items to make local" },
	{ "model_assets", "The asset browser's list: every object, light, camera, empty, material and collection saved in the .kiln projects of a folder, with what each is (triangles, generated kind, light kind, material kind, item count), its tags and the project it lives in. query narrows by name, project, detail or tag (a query starting with # matches one tag exactly) and kind by type. In the app, File > Asset browser (Shift+F1) shows the same with previews and tag chips; model_library appends or links what you find, and model_asset_tags tags items before you save.", "folder!:Folder holding .kiln projects|query:Words to match in names, projects, details or tags, or #tag|kind:object, light, camera, empty, material or collection" },	{ "model_cursor", "The 3D cursor: a point in the scene where new generated objects and empties appear, and a pivot the gizmo can turn and scale about (model_gizmo pivot=cursor). In the viewport, Alt+click places it on the surface under the pointer, or on the ground. get reports where it is; set takes x y z; origin puts it back at 0 0 0; selection moves it to the selected vertices or the picked scene item; bring moves the selection or picked item to it; show and hide toggle its mark. Saved with the project.", "op:get (default), set, origin, selection, bring, show or hide|values:x y z for set" },
	{ "model_edge_weights", "Crease and bevel weights on a scene object's edges, from 0 to 1. A subdivision modifier keeps creased edges sharper (fully sharp at 1); a bevel modifier with weights 1 chamfers only edges with a bevel weight, each by width times the weight. sharp gives the weight to every edge whose faces meet at more than angle degrees, all to every edge, edges to the listed ones, selected to the edges clicked in edge mode while the object is open for editing (model_edit_object); clear removes a kind (or both when kind is empty); list shows them. In the app, the picked object's inspector has an Edge weights panel and the viewport draws marked edges (magenta crease, blue bevel).", "op:list (default), sharp, all, edges, selected or clear|name!:Scene object|kind:crease (default) or bevel|value#:Weight from 0 to 1, default 1|angle#:For sharp: edges whose faces meet at more than this many degrees, default 30|edges:For edges: six numbers per edge, ax ay az bx by bz in the object's own space" },
	{ "model_pose_library", "Named poses of the model's skeleton. save stores every bone's current pose (from IK, aim or a playing clip, or the rest pose) under a name, apply poses the skeleton with one, mixed with the current pose by blend (1 replaces, 0.5 goes halfway), remove deletes one, rest goes back to the rest pose, list shows them. Poses match bones by name, so a pose works on any skeleton that shares those names. Saved with the project. In the app, pick a bone: the inspector has a Pose library panel.", "op:list (default), save, apply, remove or rest|name:Pose name|blend#:For apply: 0 to 1, default 1" },
	{ "model_bone_constraints", "Constraints on the model's own bones, worked out every frame on top of clips or the rest pose, parents first so children follow: copy_location, copy_rotation, track_to (aim the bone's length axis and keep its side axis level), damped_track (aim by the shortest turn), stretch_to (aim and stretch to reach), limit_location (a box in Source units), limit_rotation (values is the widest angle in degrees from the parent's direction, or six numbers: min x, max x, min y, max y, min z, max z, the turn about each axis from the rest pose), child_of (follow a target as if parented), ik (bend the bone's parent and grandparent so it reaches the target, with the joint toward an optional pole) and spline_ik (lay this bone and the bones above it along a curve object named in target, values: how many bones (0 or left out for the whole chain), 1 to stretch the chain over the whole curve or 0 to keep bone lengths, and the twist in degrees at the root and at the tip). Targets are other bones or scene items such as empties, so animating an empty drives the rig. In the app, pick a bone: the inspector has a Constraints panel. Saved with the project.", "op:kinds, list (default), add, set, enable, disable, remove or clear|bone:Bone the constraint is on (add, or clear just that bone)|kind:Constraint kind for add|target:Bone or scene item name|pole:For ik: bone or scene item the joint points toward|influence#:0 to 1, default 1|values:For limit_location: min x y z max x y z; for limit_rotation: an angle, or min/max per axis; for spline_ik: bones stretch twist_root twist_tip|index#:Constraint number from list, for set, enable, disable and remove" },
	{ "model_material_slots", "Material slots on a scene object: extra materials, each with a color, roughness and metal, given to some of its faces. Faces not given a slot use the object's own color (the base slot). assign gives a slot the faces matching a rule: all, up, down or sides (by the face's direction, z is up), facing x y z [angle], or above / below axis value (axis 0 x, 1 y, 2 z, in the object's own space), or selected for the faces clicked in face mode while the object is open for editing (model_edit_object). Modifiers carry the slots to the faces they make. The viewport and renders show each slot; a model_material match of scene/<object>/<slot> sets the rest of its PBR values. In the app, the picked object's inspector has a Material slots panel.", "op:list (default), add, set, remove, assign or clear|name!:Scene object|slot:Slot name (base for the object's own material)|color:r g b from 0 to 1, or hex like e07b39|roughness#:0 to 1|metallic#:0 to 1|rule:For assign: all, up, down, sides, facing x y z [angle], above axis value, below axis value, selected" },
	{ "model_edit_object", "Edit a scene object's own mesh in place with every model tool (select, gizmo, extrude, bevel, sculpt and the rest). begin sets the open model aside (it stays drawn in the viewport, but cannot be picked or changed) and opens the object's mesh where it stands in the scene; clicks in the viewport then pick its vertices, edges or faces; done puts the edited mesh back into the object (its place, parent, modifiers, slots and weights stay) and reopens the model; cancel drops the edits. Generated objects become plain meshes when edited. In the app: the object's Edit mesh button, and the Done / Cancel bar over the viewport.", "op:begin (default), done, cancel or state|name:Scene object, for begin" },
	{ "model_pencil", "Grease pencil: strokes drawn into the 3D scene. on turns drawing on (in the app, drag in the viewport to draw on a sheet through the 3D cursor facing the camera), off turns it off. set chooses the layer, color and thickness for new strokes; keyed makes new strokes belong to the current frame (a layer shows the strokes of its latest drawn frame, so drawing on several frames animates), unkeyed shows them on every frame. draw adds a stroke from points, list shows them, erase removes one, clear removes a layer or all, convert makes a scene object from the strokes shown now. fill with an index closes that stroke into a shape filled with its color (or opens it again); fill without one makes every new stroke a filled shape. surface makes strokes drawn in the viewport land on the surface of the model or a scene object under the pointer instead of the flat sheet (or switches that off). fill_style sets how a stroke's fill is shaded (index) or how new strokes fill (no index): layer names the style (flat, linear, radial or picture), color is the second color of a gradient, points is the angle in degrees for linear or the .png/.jpg path for picture. eraser turns the viewport eraser on or off (drag over strokes to rub parts out), and rub does the same at one point: every stroke point within thickness of points is removed and the stroke is split around it. Strokes render as thin tubes, fills as flat two-sided shapes, and both are saved with the project.", "op:list (default), on, off, toggle, set, keyed, unkeyed, draw, fill, fill_style, surface, eraser, rub, erase, clear or convert|points:For draw: x y z; x y z; ... in scene units. For rub: one point x y z. For fill_style: the angle or the picture path|layer:Layer name, or the fill style for fill_style|color:r g b from 0 to 1, or hex|thickness#:Stroke width in scene units, or the rub radius|index#:Stroke number from list, for erase, fill and fill_style" },
	{ "model_compositor", "The compositor: a node graph every render passes through before it is saved, working on the linear image. Nodes: render, albedo, depth, blur, glare, exposure, color_balance, vignette, invert, mix (mix, add, multiply, screen), fog (by depth), lens (distortion and dispersion), key (cuts out a color so a second image shows through), spill (takes the key color's light off what it spilled onto) and output. sequence runs the graph over every saved .png, .jpg or .exr frame in the from folder, in frame-number order, using each frame's _albedo.png pass when it is there, and writes the results with the same names into the to folder (default a composited folder inside from). add makes a node (kind, at x y), set changes its values, link joins node's output into target's input socket, unlink frees an input, remove deletes a node, reset goes back to render into output, list shows the graph, kinds explains each node. show opens the node editor under the viewport, where nodes drag, link by dragging between dots and are set in the side column. Saved with the project.", "op:list (default), kinds, show, hide, toggle, add, set, move, link, unlink, remove, reset or sequence|kind:Node kind for add|node#:Node number (the source for link)|target#:Node number to link into or unlink|socket#:Input number of the target, default 0|values:Numbers in the node's field order|x#:Where to place a new node|y#:Where to place a new node|from:For sequence: the folder of saved frames|to:For sequence: the folder to write into" },
	{ "model_shader", "Shader nodes for a material: a node graph the path tracer runs at every point it hits, feeding the material's color, roughness, metallic, emission and normal. Nodes: coordinates (position, UV or normal), value, color, checker, noise, wave, gradient, voronoi, ramp, mix, math, facing (rims), mapping (offset and scale a vector), bump (dents from a height, into the output's normal), image (the material's .png or .jpg picture by UV, one picture per material, set with op image and the path in values) and output; an open output input keeps the material's own value. material picks the material by its match text and makes it if it is new. preset loads an example (marble, checker, rust, rim, hammered) by kind; add, set, move, link, unlink, remove and list edit the graph like model_compositor; clear removes the shader; materials lists which materials have one; show opens it in the node editor under the viewport. Saved with the project.", "op:list (default), kinds, materials, show, hide, toggle, add, set, move, link, unlink, remove, preset, reset, clear or image|material:Material match text, such as scene/torus|kind:Node kind for add, or the preset name|node#:Node number (the source for link)|target#:Node number to link into or unlink|socket#:Input number of the target, default 0|values:Numbers in the node's field order, or the picture path for image|x#:Where to place a new node|y#:Where to place a new node" },
	{ "model_paint_brush", "Interactive texture painting with brushes on the model's first painted material (a 1024 canvas is made if it has none). on turns painting on: dragging on the model in the viewport paints where the mouse hits the surface, with a ring showing the size; off gives the viewport back. set changes the brush: mode draw (the color), erase (back to the texture underneath), soften (blur), smear (drag color along the stroke) clone (copy from clone x y texels away) or stencil (paints protection the other modes leave alone, shown pink), plus color, radius in model units, strength and hardness from 0 to 1. dab paints once at x y z on the model, or u v from 0 to 1 to paint the texture flat; dabs in a row form a stroke until lift. object switches painting to a scene object named in at, which gets its own canvas (it needs UVs) shown in the viewport and used in renders; model switches back. The canvas is saved with the project and renders with it.", "op:state (default), on, off, toggle, object, model, set, dab, lift, stencil_clear, stencil_invert, stencil_image (at is a .png: white takes paint, black is protected) or modes|mode:draw, erase, soften, smear, clone or stencil|color:Hex like cc3319 or r g b from 0 to 1|radius#:Brush radius in model units (in 64ths of the image for u v dabs)|strength#:0 to 1|hardness#:0 soft to 1 hard edge|clone:x y texel offset clone copies from|at:x y z on the model or object, u v, or the scene object for object" },
	{ "model_scene_history", "The scene's undo history: changes to scene objects, lights, cameras, empties, materials and shaders, grease pencil, animation channels, constraints, strips, markers, poses, bone constraints, the compositor, the 3D cursor and painted textures are recorded as steps beside the model's own edits, so Ctrl+Z (model_undo) steps back through both in the order they happened. Each tool call or finished mouse action is one step. list shows the steps; undo and redo step through both histories; clear forgets the scene steps.", "op:list (default), undo, redo or clear" },
	{ "model_uv_edit", "UV tools on the selected vertices: align_u or align_v lines their U or V up on the average; stitch closes a UV seam, giving vertices at the same 3D point on both sides of it one shared UV; pin remembers the selected vertices' UVs so the next unwrap (model_uv op unwrap) fits each chart holding pins back onto them by moving, turning and scaling it; unpin forgets the pins; pins counts them. Each change is one undo step.", "op:pins (default), align_u, align_v, stitch, pin or unpin" },
	{ "model_addons", "Add-ons: .addon text files in the add-ons folder (Kiln's settings folder, addons) that become commands of their own in the finder and console as addon_<name>. A file has name:, about:, menu: and input: name default description lines, then one command per line: any model_ tool with key=value arguments or any script command, with $input for an input's value, {expression} for maths, and repeat N command for loops with $i counting up. list shows them, folder reads another folder, reload reads it again, run runs one with values as key=value pairs, enable and disable turn one on or off.", "op:list (default), folder, reload, run, enable or disable|name:Add-on name for run, enable and disable|folder:Folder of .addon files for folder|values:key=value inputs for run" },
	{ "model_geometry_nodes", "Geometry nodes for a scene object: a node graph that builds its mesh before its modifiers run. Nodes: object (its own mesh), grid, cube, sphere, transform, join, subdivide, smooth, solidify, wireframe, noise (push along normals), scatter (random points on the surface), instance (a shape on every point, standing along the normal), merge and output. preset loads scatter, rocky or beads by kind; add, set, move, link, unlink, remove and list edit the graph like model_compositor; apply bakes the result into the object's own mesh; clear removes the nodes; show opens them in the node editor. Saved with the project.", "op:list (default), kinds, show, hide, toggle, add, set, move, link, unlink, remove, preset, reset, apply or clear|name:Scene object, default the picked one|kind:Node kind for add, or the preset name|node#:Node number (the source for link)|target#:Node number to link into or unlink|socket#:Input number of the target, default 0|values:Numbers in the node's field order|x#:Where to place a new node|y#:Where to place a new node" },
	{ "model_sequencer", "The video sequencer: strips on eight channels laid out over time and rendered to an .mp4 or numbered .png frames. Strip kinds: image (one .png held for its length), sequence (numbered .png frames, # marks the digits, such as frames rendered by model_render), color (a plain color from values as hex or r g b), sound (a .wav mixed into the .mp4), text (a title in capital letters: the words go in path, the color in values, and set's offset is its height in percent from the top) and video (the frames of an .avi or baseline .mp4, one per sequence frame; set's offset skips frames at the start). add places one (kind, path, channel 0 to 7, start frame, length); set changes the picked or given strip from values: opacity fade_in fade_out blend(0 over, 1 add, 2 multiply) offset, and length; place moves and sizes it on the picture from values: x y (fractions of the frame from the center) scale wipe (0 fade, 1 wipe across, 2 wipe down, which turns its fades into a sweeping edge); move sets channel and start; mute, unmute and remove act on a strip; size sets width height fps from values; frame moves the playhead to start; render writes path. show opens it under the viewport, where strips drag and the ruler scrubs. Saved with the project.", "op:list (default), kinds, show, hide, toggle, size, add, set, place, crop, font, volume, move, mute, unmute, remove, clear, frame or render|kind:image, sequence, color, sound, text or video|path:A .png, a .png pattern with #, a .wav, an .avi or .mp4, the words of a text strip, the .ttf for font, or the render path (.mp4 or .png with #)|index#:Strip number, default the picked one|channel#:0 to 7, higher covers lower|start#:First frame, or the frame for op frame|length#:Frames the strip lasts|values:color for add, the five numbers for set, x y scale wipe turn for place, left top right bottom for crop, the height in percent for font, the level for volume, or width height fps for size" },
	{ "model_mesh_modifiers", "A live modifier stack on the open model itself: mirror, array, solidify, bevel, subdivision, decimate, remesh, displace, smooth, weld, screw, skin, wireframe and triangulate run on every level of detail every time it is shown or rendered, and the vertices they make follow the skeleton, without changing the mesh you edit. add appends one (kind, values in its field order), set changes values of index, enable and disable turn it on and off, remove drops it, clear empties the stack, apply writes what the modifiers that are on make into the model's own draw calls (every level of detail, skin weights carried from the nearest original vertex) as one undo step and takes them off the stack, kinds and list explain them. Picking a mesh in the outline shows the same stack in the inspector. Saved with the project; scene objects keep their own stacks in model_modifier.", "op:list (default), kinds, add, set, enable, disable, remove, apply or clear|kind:Modifier kind for add|index#:Modifier number from list|values:Numbers in the modifier's field order" },
	{ "model_environment", "The render environment: an equirectangular Radiance .hdr image of a real place that lights the model from every direction and shows behind it, in place of the studio sky. load reads path; set changes strength (brightness), turn (degrees around the up axis), shown (on to see it behind the model, off to light only) and studio (on to keep the three studio lights as well); clear goes back to the studio; state reports it. The render panel has the same path, Load and Clear. Saved with the project.", "op:state (default), load, set or clear|path:A .hdr file for load|strength#:Brightness, default 1|turn#:Degrees around the up axis|shown:on or off|studio:on or off" },
		{ "model_paint_layers", "Paint layers on the texture being painted (turn texture painting on first with model_paint_brush). Each layer holds its own color and coverage; the brush paints the picked layer, and the visible layers blend over the bottom texture by coverage times opacity into the texture you see and save. add stacks a new empty layer on top and picks it; pick chooses which layer the brush paints (-1 for the bottom); opacity sets index's opacity from value 0 to 1; show and hide toggle a layer; remove drops it; merge flattens every layer into the texture. The texture paint panel has the same list. Layers live until merged; saving the project saves the composited texture.", "op:list (default), add, pick, opacity, show, hide, remove or merge|name:Name for add|index#:Layer number from list, default the picked one; -1 for the bottom with pick|value#:Opacity 0 to 1" },
		{ "model_vertex_colors", "Vertex colors on the open model: a color per vertex that blends across each face and tints the model in the Lit and Albedo views (Clay ignores it). on, off and toggle switch vertex paint in the viewport, where dragging on the model colors the vertices under the brush. set changes color (six hex digits or three numbers 0 to 1), radius and strength; fill colors the selected vertices, or all of them, by strength; paint dabs the brush at a point; clear makes every vertex white; state reports it. Colors follow the vertices through edits, are saved with the project and undo with Ctrl+Z.", "op:state (default), set, on, off, toggle, fill, paint or clear|color:Six hex digits like d23c1e, or r g b from 0 to 1|radius#:Brush radius in model units|strength#:0 to 1, how far each dab moves towards the color|at:x y z on the model for paint, Z up" },
	{ "model_here", "What can I do here? Lists what makes sense for whatever is picked right now (nothing open, the model, selected vertices, sculpting, texture or vertex paint, grease pencil, a scene object, a bone, an attachment, a hitbox, a mesh, a material, physics or an animation): a one-line explanation, then each action with its shortcut and action id. show, hide and toggle open the panel at the top of the inspector, whose rows run the actions when clicked.", "op:list (default), show, hide or toggle|place:List another place instead of the current one: empty, model, selection, sculpt, paint, vertex_paint, pencil, scene_object, bone, attachment, hitbox, mesh, material, physics or animation" },
	{ "model_send_to_game", "Send the open model straight into a game or engine in one step, in that target's format, units and folders. cs2: the compiled .vmdl_c (and an edited clip) into game/csgo_addons/<addon> of the CS2 install, reloaded and compared, the ModelDoc .vmdl source into content/csgo_addons/<addon>, and a list of materials the game does not have yet; the install is found from the open pak01_dir.vpk when no folder is given. godot: a .glb in meters under models/kiln of the project. unity: an .fbx under Assets/Kiln. unreal: an .fbx under Content/Kiln. roblox: an .fbx in the folder, checked against the 20,000-triangle mesh limit. gmod and tf2: a compiled Source 1 .mdl, .vvd and .vtx with a .vmt and .vtf per material, under the garrysmod or tf folder of the install. The project folder is checked to be that kind of project first.", "game!:cs2, godot, unity, unreal, roblox, gmod or tf2|folder:Game install folder or project folder|addon:CS2 addon name, default kiln" },
	{ "model_timeline_sound", "A sound on the scene timeline, drawn as a waveform under the ruler. It plays in step with the scene animation (resyncing whenever playback drifts or loops), a short piece plays when you click the ruler to scrub, and .mp4 renders of the scene carry it as their audio track. load reads a .wav, .mp3 or a game .vsnd_c and places it at frame start; start moves it to another frame (dragging the waveform does the same); volume sets its loudness (0 to 4); mute, unmute and clear; state reports its length and where it sits. Saved with the project.", "op:state (default), load, start, volume, mute, unmute or clear|path:Sound file for load|start#:Frame where the sound begins|volume#:Loudness, 1 is as recorded" },
	{ "model_undo_history","Undo history with no limit on its length, saved inside the .kiln project so a reopened project can still undo and redo every model edit and scene change it ever had (model steps keep their changed blocks; scene steps keep their states, paint patches, layers and new canvases, each distinct scene state stored once). state reports the counts and the memory they take; keep (or on) and off choose whether projects carry the history; forget drops every step without changing the model or the scene.", "op:state (default), keep, on, off or forget" },
	{ "model_motion_paths", "Motion paths and onion ghosts for the scene. on, off and toggle trace every object, light, camera and empty that moves over the frame range as a line in the viewport, sampled every `every` frames, with a large mark on each keyed frame and a small one on the rest; the picked item's path is in the accent color. ghosts shows count ghosts each way, step frames apart: scene objects as their bounding boxes where they will be, and grease pencil drawings from neighboring pencil frames, gray before the current frame and accent after (count 0 hides them). state reports how many items move.", "op:state (default), on, off, toggle or ghosts|every#:Frames between path samples, default 1|count#:Ghosts each way for op ghosts, 0 hides them|step#:Frames between ghosts" },
	{ "model_ocean", "An ocean surface: a tiling patch of deep-water waves made from a Phillips wind spectrum and Kiln's own FFT, with choppy crests from horizontal displacement. It moves with the scene time, so playing the timeline or rendering frames animates it, and it tiles without seams. add places one at the 3D cursor; set changes size (patch width in units), grid (16 to 256 cells per side), wind (m/s), choppiness, height (average wave height in units) and seed; height reports the water height at x y on the current frame; state lists its settings.", "op:state (default), add, set or height|name:Ocean object, default the first one|size#:Patch width in units|grid#:Cells per side|wind#:Wind speed in m/s|choppiness#:Crest sharpness, 0 for round waves|height#:Average wave height in units|seed#:Another sea with the same settings|x#:x for height|y#:y for height" },
	{ "model_fracture", "Break a scene object into Voronoi pieces: random points inside its bounds split it along the planes halfway between neighbors, every cut is capped so each piece is a closed solid, and the pieces keep the object's transform, color and surface. Each piece becomes its own object centered on itself (name_piece_1, ...), optionally a rigid body so Simulate > Bake drops them, with a small gap between pieces; the original is hidden. The report gives the piece count and how much of the volume they hold.", "name:Object to break, default the picked one|pieces#:2 to 64, default 12|seed#:Another pattern with the same count|gap#:Fraction each piece shrinks toward its center, default 0.02|rigid:yes (default) or no" },
	{ "model_cloth", "Pinning and sewing for cloth objects (an object that is not cloth yet becomes cloth). pin adds a pin sphere at x y z in scene units, or at the 3D cursor, with a radius: every cloth vertex inside stays where it is while the rest falls and folds; the spheres show as rings in the viewport and are saved with the project. clear removes the pins. sew sets the sewing distance: open borders closer than it to another border are tied with zero-length springs that pull the panels together until they meet, like stitching garment panels (0 turns sewing off). Bake the simulation to see the result.", "op:state (default), pin, clear or sew|name:Cloth object, default the picked one|at:x y z for pin, default the 3D cursor|radius#:Pin sphere radius, default 2|sewing#:Sewing distance in units for op sew" },
	{ "model_dynamic_paint", "Dynamic paint: scene objects act as brushes that color the open model's vertices wherever they pass. Kiln steps the scene through the frame range (keys, constraints and paths all apply), and every model vertex within radius of a brush's surface on any frame blends toward the color with a smooth falloff, so a moving object leaves a trail. The result is the model's vertex colors, saved with the project and one undo step.", "brushes:Comma list of brush objects, default the picked one|color:r g b from 0 to 1, default red|radius#:Reach from the brush surface in units, default 3|strength#:0 to 1 per frame, default 0.5|first#:First frame, default the scene start|last#:Last frame, default the scene end" },
	{ "model_hair", "Groom an object's hair (Simulate > Hair). comb pulls the strands within radius of a point toward direction, more at the tips, keeping every segment's length; cut shortens each strand at the first point that lies inside the radius; reset grows the hair back. comb_brush and cut_brush turn on brushing in the viewport, where dragging across the hair combs or cuts it under the ring, and off stops it. The grooming is stored per strand, used by every bake and saved with the project.", "op:state (default), comb, cut, reset, comb_brush, cut_brush or off|name:Hair object, default the picked one|at:x y z in scene units for comb and cut, default the 3D cursor|direction:x y z, how far and which way to comb|radius#:Brush radius in units, default 4|strength#:0 to 1, default 0.8" },
	{ "model_curve_text", "Bevel profiles, text on a curve and per-letter fonts for generated objects. profile sets the shape a curve sweeps along its path: round (the default tube), square, star, diamond, gear or half, sized by the curve's radius, or the name of another curve object whose control points (x and y) draw the profile at their own size. follow makes a text object's letters stand on a curve object's path, each letter placed at its distance along the curve and turned with it; an empty value sets the text straight again. fonts gives a text object a list of .ttf or .otf files separated by | and letters one digit per character: 0 is the interface font and 1 to 9 pick from the list, so each letter can have its own font. state reports the settings.", "op:state (default), profile, follow or fonts|name:Curve or text object, default the picked one|value:Profile shape or curve name, curve to follow, or the font list|letters:Font digit per letter for op fonts" },
	{ "model_retopo", "Snap-to-surface retopology: draw a new, clean mesh on the surface of a detailed reference object. draw turns on viewport drawing on target (default the picked object) into object (default <target>_retopo): every click lands on the surface, four clicks make a quad and the strip carries on from its last edge, Shift+click the third point for a triangle, Ctrl+click starts a new strip, and clicks near an existing corner reuse it. face adds a triangle or quad from points (three or four x y z corners, snapped onto the surface and merged with corners within the merge distance, default 0.4% of the reference size). point and triangle add one point the way a click does. relax evens out the inner corners over value rounds (default 10) and keeps them on the surface; snap pulls every corner onto the surface, with value as the lift above it. back drops the last waiting point, clear_points drops all, off stops drawing, state reports quads, triangles, open borders and the largest gap.", "op:state (default), draw, off, face, point, triangle, back, clear_points, relax or snap|target:Reference object to draw on|object:Mesh being drawn, default <target>_retopo|points:x y z corners in scene units|value:Merge distance for draw, rounds for relax, lift for snap" },
	{ "model_view_layer", "View layers: named sets of hidden collections. add makes a layer (collections it hides, separated by commas) and switches to it; use switches (all or empty shows everything); exclude and include hide or show collections in a layer (default the current one); remove deletes one; list reports every layer and what it hides. The viewport, renders, overlays and simulations only use objects whose collection the current layer shows. Saved with the project.", "op:list (default), add, use, exclude, include or remove|name:View layer name|collections:Collection names separated by commas" },
	{ "model_render_layers", "Render layers: renders each view layer with the render panel's settings to its own file, the layer's name added before the extension (shot.png gives shot_front.png, shot_back.png), then switches back to the layer that was in use.", "path:Output file, default the render panel's output|layers:Only these view layers, separated by commas" },
	{ "model_library_override", "Library overrides for linked objects: override keeps chosen parts of a linked object as edited in this project (color, materials, modifiers, simulation, shapes or all) while its mesh and every other part still follow the library file on each open and reload. clear drops overrides so those parts follow the file again.", "op:override (default) or clear|name:Linked object, default the picked one|parts:color, materials, modifiers, simulation, shapes or all, separated by commas" },
	{ "model_pencil_modifier", "Grease pencil modifiers and effects: a stack that changes how strokes look without touching the drawing, applied top to bottom to every layer or one. Kinds: smooth (strength, passes), subdivide (levels), simplify (tolerance), noise (amount, scale, seed, speed; speed boils it over frames), thickness (factor), tint (r g b amount), offset (x y z), array (count, x y z step), mirror (axis 0/1/2, center), build (start frame, length in frames: draws the lines on over time); effects shadow (x y z, darkness), glow (width, strength: a halo that lights renders) and outline (width, r g b) add copies behind the lines. The viewport, renders and To mesh all use the result; the stack saves with the project and undoes.", "op:list (default), kinds, add, set, on, off, toggle, up, down or remove|kind:Modifier kind for add|layer:Layer it applies to, empty for every layer|values:Up to four numbers in the kind's order|index:Modifier number from list, default the picked one" },
	{ "model_panes","Collapse and reopen the side panes. toggle (default), show or hide one pane: outliner, inspector, history or timeline. A collapsed pane leaves its icon on a slim rail at that edge of the window; clicking the icon brings it back. Hovering a pane divider also shows a button that collapses that side. focus collapses every side pane, or brings them all back when none is showing; all shows them all; list reports which are shown.", "op:toggle (default), show, hide, focus, all or list|name:outliner, inspector, history or timeline" },
	{ "model_line_art", "Line-art rendering: inks outlines over every render, from the depth, normal and material buffers of the path tracer. Silhouettes mark where a surface ends against something farther away, creases mark edges sharper than the crease angle, borders mark where two materials or objects meet, including where objects cut into each other. on, off and toggle switch it; set takes kinds (silhouette, crease, border or all, separated by commas), values (thickness in pixels, crease angle in degrees, paper 0 to 1 that fades the shading to white for a pure drawing, depth gap) and color (the ink, r g b or hex). It is saved with the project and applies to PNG, JPG, EXR and MP4 renders.", "op:state (default), on, off, toggle or set|kinds:silhouette, crease, border or all|values:thickness [crease angle] [paper] [depth gap]|color:Ink color" },
	{ "model_light_link", "Light linking: choose which objects a scene light reaches in renders. only lights just the listed objects, except lights everything but them, clear lights everything again, state reports it. Objects are scene object names separated by commas; model is the open model and floor the studio floor. Unlinked objects get no direct light from it, so a rim light can touch only the hero.", "op:state (default), only, except or clear|light:Scene light, default the picked one|objects:Object names separated by commas, plus model or floor" },
	{ "model_holdout", "Holdouts and shadow catchers for compositing. holdout makes an object cut a see-through hole in renders (it still hides what is behind it); catcher makes it show only the shadows falling on it, over the background, or as see-through shadows in transparent PNGs; normal undoes either; state reports it.", "op:state (default), holdout, catcher or normal|name:Scene object, default the picked one" },
	{ "model_light_paths", "Caustics and a transparent background for the render settings. caustics lets light focus through glass and bounce off mirror-like metal onto other surfaces (paths from a diffuse surface through glass or mirrors that reach a light); transparent leaves the background see-through in PNG renders and turns the studio floor into a shadow catcher. Without value each op flips the setting; value on or off sets it. state also counts linked lights, holdouts and shadow catchers.", "op:state (default), caustics or transparent|value:on or off; empty flips it" },
	{ "model_live_trace", "Live viewport path tracing: the Traced view runs Kiln's path tracer on the viewport camera with the render settings, lights, materials and scene, one sample per frame, and starts over the moment the view moves or anything changes, so the final look refines while you edit. on, off and toggle switch it (the other shading modes switch it off); samples sets where it stops refining (1 to 1024, default 256); scale sets the share of viewport pixels traced (0.1 to 1, default 0.4); state reports progress.", "op:state (default), on, off, toggle, samples or scale|value#:Sample limit or resolution scale" },
	{ "model_udim", "UDIM tiled textures: UVs past the first unit square land on further tiles (1001 is the first, 1002 to its right, 1011 above it), each with its own image. tiles lists the tiles a material's UVs reach; new gives every reached tile a blank image (value is the tile size in texels, default 512) and paints them together; load reads one PNG per tile from a pattern holding <UDIM> or 1001 (missing tiles stay blank); save writes each tile back the same way; move sends the selected vertices' UVs into the tile given as value; spread gives every UV island its own tile, 1001, 1002 and on; clear goes back to plain UVs. The viewport, painting and renders all use the tiles, and the sets save with the project.", "op:state (default), tiles, new, load, save, move, spread or clear|material:Material name, default the first draw call's|pattern:File pattern with <UDIM> or 1001, like C:\\art\\body.<UDIM>.png|value#:Tile size for new and load, tile number for move" },
	{ "model_auto_rig", "One-click auto-rig for humans and animals. biped (human), quadruped (animal) or auto (reads the shape: taller than long is two-legged) places a skeleton inside the open model from its shape: for two legs it finds the crotch where the legs join, the torso width and the hands at the widest reach, and builds pelvis, spine, neck, head, clavicles, arms, hands, legs, feet and toes; for four legs it finds the head end and the four feet and builds spine, neck, head, tail and four three-part legs. The skin gets heat weights, and with controls (default on) an empty for the body and one per hand, foot or paw drive the rig through copy-location and IK constraints, each limb with a pole empty that aims its elbow or knee; the empties sit in the rig_controls collection. state previews where the joints would go; remove takes the rig, its constraints and controls away.", "op:state (default), biped, quadruped, auto, build or remove|body:biped, quadruped or auto, for state and build|controls#:1 adds control empties and IK (default), 0 leaves them out" },
	{ "model_alembic", "Alembic .abc files (Ogawa layout), read and written by Kiln's own code. export writes the open model, every shown scene object as a polygon mesh in world space with UVs and normals, and the scene cameras; with frames above 1 (default: the scene frame range when anything is keyed, else the baked simulation's length) every frame's vertex positions are stored as a point cache, and camera moves as transform samples. import adds the file's polygon meshes and cameras to the scene: transforms are applied, faces triangulated, and meshes whose points or transforms change over time play back as point caches with the simulation frame (model_simulate op play or frame). state says what an export would hold.", "op:state (default), export or import|file:Path ending in .abc, for export and import|frames#:Frames to sample on export, default automatic" },
	{ "model_source1", "Compile the open model for Source 1 games (Garry's Mod, Team Fortress 2 and the rest of that engine family) with Kiln's own compiler, no studiomdl: a version 48 .mdl, a .vvd with positions, normals, UVs, tangents and up to three bone weights per vertex, and .dx90.vtx, .dx80.vtx and .sw.vtx strip files, written under models/kiln in the given content folder (the garrysmod or tf folder), plus a VertexLitGeneric .vmt and a .vtf per material under materials/models/kiln/<name>, taken from the painted texture when there is one. A model without a skeleton becomes a static prop with one bone; a skinned model keeps its bones and bind pose with an idle sequence. Large meshes are split at 65,535 vertices or 53 bones per strip. The files are read back and checked before anything is written. state says what would be written.", "op:state (default) or export|folder:The game's content folder, like C:/Steam/steamapps/common/GarrysMod/garrysmod|name:Model name, default the open model's" },
	{ "model_realtime", "The real-time render engine: a fast deferred renderer beside the path tracer, sharing its scene, lights, materials and sky. Each frame finds the surface under every pixel, lights it from every light with soft shadows (several shadow samples a light, sized by the light), adds bounced light from a grid of light probes baked through the scene, darkens creases with screen-space ambient occlusion, adds screen-space reflections that fall back to the sky, and blooms very bright areas; a few frames are averaged for smooth edges. on, off and toggle show it in the viewport (the Realtime chip beside Traced); render with value 1 makes pictures and video use it instead of the path tracer, 0 switches back; reflections, occlusion, bloom, shadows and probes turn one effect on (1), off (0) or flip it (no value); samples sets the shadow samples a frame, 1 to 16. state reports all of it.", "op:state (default), on, off, toggle, render, samples, reflections, occlusion, bloom, shadows or probes|value#:1 or 0 for render and the effects, 1 to 16 for samples" },
	{ "model_track_camera", "Camera tracking: follow features through filmed footage and solve how the real camera moved. load reads a video file (.avi with Motion-JPEG or uncompressed frames, or .mp4/.mov with baseline H.264 as Kiln's own renders use; H.264 with CABAC or B-frames is refused with a clear reason) or a numbered PNG or JPEG sequence starting at the given first frame. mask adds a box (left top right bottom, 0 to 1) where features are never detected or kept, for moving things like people or cars; mask with text clear removes them. detect finds strong corners on the first frame (value = how many, default 160). track follows every feature frame to frame with a coarse-to-fine search that is checked backwards, and adds new features as old ones leave. solve (value = lens focal length in mm on a 36 mm sensor, default 35) picks two frames with the most sideways motion, finds the camera move between them, places the features in 3D, then adds every other frame and refines cameras and points together; it reports the average error in pixels. apply puts a tracked_camera in the scene with a key on every solved frame and empties at tracked points, scaled so the points sit about 100 units away. view shows the footage with its features in the viewport, frame picks the footage frame, state reports, clear forgets the footage.", "op:state (default), load, mask, detect, track, solve, apply, view, frame or clear|text:The video's path or the first frame's path for load; left top right bottom, or clear, for mask|value#:Feature count for detect and track, focal length in mm for solve, frame number for frame, 1 or 0 for view" },
	{ "model_gpu_trace", "Path tracing on the graphics card. Kiln's path tracer also runs as a compute program on the graphics card (Direct3D 11 on Windows; Vulkan, or OpenGL 4.3 where there is no Vulkan driver, through the kiln-gpu helper on Linux): the same BVH, lights, surface model and sampling as the processor tracer, one sample a pass in tiles so long renders never stall the display driver, and the same color, albedo, normal, depth and material buffers come back, so denoising, passes and line art work unchanged. on, off and toggle set whether renders and the Traced view use it; state names the device and says why the last picture fell back to the processor, if it did. Color textures, normal maps, cutouts, fog and media inside objects are traced on the card. Light linking, holdouts, caustics and the subsurface walk are too. HDR skies, smoke and fire are as well. Shader node materials run on the card too. On Linux the kiln-gpu helper beside the program holds the Vulkan or OpenGL device.", "op:state (default), on, off or toggle" },
	{ "model_scene_pick", "Pick several scene items at once and click them in the viewport. The last item picked is the active one the inspector shows; the gizmo moves, turns and scales all of them together (pivot median, bounds, origin or cursor), or each about its own origin (pivot each). list shows the picks; set picks the named items (the last named is active); add and remove change the picks; clear drops them; click clicks the viewport at a point given as fractions across and down, picking the nearest object, camera, light or empty under it (add keeps the others, like Shift+click). While a scene object is open for editing (model_edit_object), click picks its vertices, edges or faces instead, by the select mode. In the app: click in the viewport, Shift+click to add or let go, Shift+click in the outliner.", "op:list (default), set, add, remove, clear or click|names:Scene item names, separated by commas|at:For click: two fractions of the viewport, across and down, such as 0.5 0.5|add?:For click: add to the picks instead of replacing them" },
	{ "model_asset_tags", "Tags on this project's objects, lights, cameras, empties and materials, saved with the project so the asset browser can filter by them. list shows one item's tags, or every tag in the project when no item is named or picked; add and remove change them, set replaces them, clear removes them all. The inspector's tags field does the same for the picked item.", "op:list (default), add, remove, set or clear|name:Item name, or a material's match text; default the picked item|tags:Comma list of tags" },
	{ "model_material_compile", "Compile a game material with Kiln's own writers, no resource compiler needed: the color picture (.png or .jpg, sized down to a power of two) becomes a BC7 sRGB .vtex_c beside the material, and a .vmat_c is written from a game material used as the template (the open archive's, by default the black hardknuckle glove leather), its shader and settings kept, with the new color, the game's flat normal and white occlusion. textures replaces any of the template's texture slots (name=file;...): a .png or .jpg is encoded (a normal map into the game's hemi-octahedral layout), a game .vtex path is used as it is. values sets its int, float and vector settings (name=numbers;...), and dynamic replaces its dynamic expressions with bytecode given as hex bytes (name=bytes;...). With mesh and call, that draw call of the open model now uses the material as one undo step, so model_save writes the model pointing at it.", "material!:Game path of the new material, ending in .vmat|color:Color picture, .png or .jpg|folder!:Folder to write under, at the game paths|template:Game material to start from, default the black glove leather|textures:Texture slots to replace, name=file;name=file|values:Settings to change, name=numbers;name=numbers|dynamic:Dynamic expressions to replace, name=hex bytes|mesh#:Mesh whose draw call should use it, default none|call#:Draw call in that mesh, default none|size#:Largest texture side, default 2048" }
};

const wchar_t* const models::model_kind_names [ model_kind_count ] = { L"group", L"mesh", L"material", L"body", L"lod", L"bone", L"attachment", L"hitboxset", L"hitbox", L"physics", L"animation", L"sequence" };

void models::list_model_fields ( const assets::kv3_tree& tree, int32_t node, mcp_args::mcp_output& text, int32_t limit ) {

	base::list < int32_t > items;
	base::list < base::text > paths;
	int32_t lines = 0;

	items.push ( node );
	paths.push ( base::text ( L"" ) );

	while ( !items.empty ( ) && lines < limit ) {

		int32_t item = items [ static_cast < size_t > ( items.count ( ) - 1 ) ];
		base::text path = paths [ static_cast < size_t > ( paths.count ( ) - 1 ) ];
		const assets::kv3_item& at = tree.items [ static_cast < size_t > ( item ) ];

		items.pop ( );
		paths.pop ( );

		if ( at.kind == assets::kv3_kind::OBJECT || at.kind == assets::kv3_kind::ARRAY ) {

			if ( at.kind == assets::kv3_kind::ARRAY && at.children.empty ( ) && path.get ( ) && *path.get ( ) ) {

				text.add ( path.get ( ) ).add ( L" = []\n" );
				lines++;

			}

			for ( int32_t k = at.children.count ( ) - 1; k >= 0; k-- ) {

				int32_t child = at.children [ static_cast < size_t > ( k ) ];
				const assets::kv3_item& part = tree.items [ static_cast < size_t > ( child ) ];
				base::writer name;

				if ( !part.alive )
					continue;

				name.add ( path.get ( ) ? path.get ( ) : L"" );

				if ( path.get ( ) && *path.get ( ) )
					name.add ( L"." );

				if ( part.keyed )
					name.add ( part.key.get ( ) );
				else
					name.number ( k );

				items.push ( child );
				paths.push ( base::text ( name.text ( ) ) );

			}

			continue;

		}

		base::writer value;

		kv3_value_text ( tree, item, value );
		text.add ( path.get ( ) && *path.get ( ) ? path.get ( ) : L"(value)" ).add ( L" = " ).add ( value.text ( ) ).add ( L'\n' );
		lines++;

	}

	if ( !items.empty ( ) )
		text.add ( L"(more fields not shown)\n" );

}

int32_t models::editor::model_field ( int32_t row, const wchar_t* path ) const {

	if ( row < 0 || row >= model_outline.count ( ) || !path || !*path )
		return -1;

	const assets::outline_item& picked = model_outline [ static_cast < size_t > ( row ) ];

	if ( picked.block < 0 || picked.node < 0 || !model.blocks [ static_cast < size_t > ( picked.block ) ].structured )
		return -1;

	const assets::kv3_tree& tree = model.blocks [ static_cast < size_t > ( picked.block ) ].tree;
	const wchar_t* cursor = path;
	int32_t at = picked.node;
	bool first = true;

	while ( *cursor && at >= 0 ) {

		wchar_t part [ 128 ] = { };
		int32_t n = 0;
		int64_t index = 0;

		while ( *cursor && *cursor != L'.' && n < 127 )
			part [ n++ ] = *cursor++;

		if ( *cursor == L'.' )
			cursor++;

		const assets::kv3_item& node = tree.items [ static_cast < size_t > ( at ) ];

		if ( node.kind == assets::kv3_kind::ARRAY && base::parse_integer ( part, index ) ) {

			at = index >= 0 && index < node.children.count ( ) ? node.children [ static_cast < size_t > ( index ) ] : -1;

		} else if ( first ) {

			int32_t found = -1;
			base::list < int32_t > stack;

			stack.push ( at );

			while ( !stack.empty ( ) && found < 0 ) {

				int32_t look = stack [ static_cast < size_t > ( stack.count ( ) - 1 ) ];

				stack.pop ( );

				if ( look != at && tree.items [ static_cast < size_t > ( look ) ].keyed && base::same_text ( tree.items [ static_cast < size_t > ( look ) ].key.get ( ), part ) )
					found = look;

				for ( int32_t k = tree.items [ static_cast < size_t > ( look ) ].children.count ( ) - 1; k >= 0; k-- )
					stack.push ( tree.items [ static_cast < size_t > ( look ) ].children [ static_cast < size_t > ( k ) ] );

			}

			at = found;

		} else
			at = assets::tree_child ( tree, at, part );

		first = false;

	}

	return at;

}

int32_t models::editor::mcp_tool_count ( ) const {

	return model_mcp_count;

}

const plugin::mcp_tool_info* models::editor::mcp_tool ( int32_t index ) const {

	return index >= 0 && index < model_mcp_count ? &model_mcp_tools [ index ] : nullptr;

}

bool models::editor::mcp_call ( int32_t index, const plugin::mcp_argument* args, int32_t count, wchar_t* out, int32_t room ) {

	sync ( );

	if ( !model_archive_override && model_local_archive.ready )
		model_archive_override = &model_local_archive;

	mcp_args::mcp_output text;
	bool ok = true;

	auto fail = [ & ] ( const wchar_t* why ) {

		text.add ( why ).add ( L'\n' );
		ok = false;

	};

	auto stats = [ & ] ( ) {

		text.add ( L"model " ).add ( model.path.get ( ) ).add ( model_steps.at ? L", unsaved edits" : L"" ).add ( L'\n' );
		text.number ( model_mesh.vertices.count ( ) ).add ( L" vertices, " ).number ( model_mesh.indices.count ( ) / 3 ).add ( L" triangles, " ).number ( model_mesh.parts.count ( ) ).add ( L" draw parts, " ).number ( model_mesh.bones.count ( ) ).add ( L" bones, " ).number ( model_mesh.lod_count ).add ( L" LODs, " ).number ( model_mesh.mesh_groups.count ( ) ).add ( L" mesh groups, " ).number ( model_mesh.material_groups.count ( ) ).add ( L" material groups, " ).number ( model.blocks.count ( ) ).add ( L" blocks, " ).number ( model_outline.count ( ) ).add ( L" outline rows\n" );

		float low [ 3 ];
		float high [ 3 ];

		assets::view_to_source ( model_mesh.low, low );
		assets::view_to_source ( model_mesh.high, high );
		text.add ( L"bounds in model units (x forward, y left, z up): x " ).fixed ( low [ 0 ], 2 ).add ( L" to " ).fixed ( high [ 0 ], 2 ).add ( L", y " ).fixed ( base::min ( low [ 1 ], high [ 1 ] ), 2 ).add ( L" to " ).fixed ( base::max ( low [ 1 ], high [ 1 ] ), 2 ).add ( L", z " ).fixed ( low [ 2 ], 2 ).add ( L" to " ).fixed ( high [ 2 ], 2 ).add ( L'\n' );

	};

	if ( index >= 3 && index != 10 && index != 60 && index != 85 && index != 86 && index != 95 && index != 100 && !model_open ) {

		fail ( L"No model is open. Call model_open first." );
		base::copy_text ( text.text ( ), out, room );

		return false;

	}

	bool journaled = !model_journal_hold && index != 8 && index != 9 && index != 122;

	if ( journaled )
		model_scene_watch ( nullptr );

	switch ( index ) {

		case 0: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );

			if ( !path || !model_local_archive.open ( path ) ) {

				fail ( L"That archive could not be opened." );

				break;

			}

			model_archive_override = &model_local_archive;
			model_stage.forget ( );

			int32_t found = 0;

			for ( const assets::asset_entry& entry : model_local_archive.files.entries )
				found += base::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) ? 1 : 0;

			text.add ( L"Opened " ).add ( path ).add ( L": " ).number ( model_local_archive.files.entries.count ( ) ).add ( L" files, " ).number ( found ).add ( L" models." );

			break;

		}

		case 1: {

			services::archive_access* archive = archive_service ( );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"limit", 100.0 ) ), 1, model_mcp_list_limit );
			int32_t shown = 0;

			if ( !archive || !archive->archive ( ) ) {

				fail ( L"No archive is open. Call model_archive first." );

				break;

			}

			for ( const assets::asset_entry& entry : archive->archive ( )->entries ) {

				if ( shown >= limit )
					break;

				if ( !base::ends_with_folded ( entry.path.get ( ), L".vmdl_c" ) || ( filter && *filter && !base::contains_folded ( entry.path.get ( ), filter ) ) )
					continue;

				text.add ( entry.path.get ( ) ).add ( L'\n' );
				shown++;

			}

			text.add ( L"listed " ).number ( shown ).add ( shown >= limit ? L" (limit reached)" : L"" );

			break;

		}

		case 2: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			services::archive_access* archive = archive_service ( );
			int32_t entry = -1;
			bool opened = false;

			if ( !path || !*path ) {

				fail ( L"Give a path." );

				break;

			}

			if ( archive && archive->archive ( ) )
				entry = archive->find ( base::writer ( ).add ( path ).add ( base::ends_with_folded ( path, L"_c" ) ? L"" : L"_c" ).text ( ) );

			if ( entry >= 0 )
				opened = open_model_entry ( entry );
			else {

				base::list < uint8_t > bytes;
				const wchar_t* game = disk::game_path_start ( path );

				if ( disk::read_bytes_from_disk ( path, bytes ) )
					opened = open_model_bytes ( bytes.data ( ), static_cast < uint64_t > ( bytes.count ( ) ), game ? game : path );

			}

			if ( !opened ) {

				fail ( model_problem.get ( ) && *model_problem.get ( ) ? model_problem.get ( ) : L"That model could not be found in the archive or on disk." );

				break;

			}

			model_steps.clear ( );
			stats ( );

			break;

		}

		case 3: {

			const wchar_t* kind = mcp_args::mcp_text ( args, count, L"kind" );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t shown = 0;

			for ( int32_t r = 0; r < model_outline.count ( ) && shown < model_mcp_list_limit; r++ ) {

				const assets::outline_item& item = model_outline [ static_cast < size_t > ( r ) ];
				int32_t kind_index = static_cast < int32_t > ( item.kind );
				const wchar_t* kind_name = kind_index >= 0 && kind_index < model_kind_count ? model_kind_names [ kind_index ] : L"?";

				if ( ( kind && *kind && !base::same_text ( kind, kind_name ) ) || ( filter && *filter && !base::contains_folded ( item.name.get ( ), filter ) ) )
					continue;

				text.number ( r ).add ( L"  " );

				for ( int32_t d = 0; d < item.depth && d < 24; d++ )
					text.add ( L"  " );

				text.add ( kind_name ).add ( L"  " ).add ( item.name.get ( ) ? item.name.get ( ) : L"" );

				if ( item.count > 0 )
					text.add ( L"  (" ).number ( item.count ).add ( L")" );

				text.add ( L'\n' );
				shown++;

			}

			text.add ( L"rows " ).number ( shown ).add ( shown >= model_mcp_list_limit ? L" (limit reached, use kind or filter)" : L"" );

			break;

		}

		case 4: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );

			if ( row < 0 || row >= model_outline.count ( ) || model_outline [ static_cast < size_t > ( row ) ].block < 0 || model_outline [ static_cast < size_t > ( row ) ].node < 0 ) {

				fail ( L"That row has no fields. model_outline lists the rows." );

				break;

			}

			const assets::outline_item& item = model_outline [ static_cast < size_t > ( row ) ];

			outline_pick = row;
			list_model_fields ( model.blocks [ static_cast < size_t > ( item.block ) ].tree, item.node, text, model_field_line_limit );

			break;

		}

		case 5: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );
			const wchar_t* field = mcp_args::mcp_text ( args, count, L"field" );
			const wchar_t* value = mcp_args::mcp_text ( args, count, L"value" );
			int32_t item = model_field ( row, field );

			if ( item < 0 ) {

				fail ( L"That field is not under the row. model_fields lists them." );

				break;

			}

			int32_t block = model_outline [ static_cast < size_t > ( row ) ].block;

			if ( !model_set_value ( block, item, value ? value : L"", base::writer ( ).add ( L"Set " ).add ( field ).text ( ) ) ) {

				fail ( L"That value does not fit the field." );

				break;

			}

			base::writer now;

			kv3_value_text ( model.blocks [ static_cast < size_t > ( block ) ].tree, item, now );
			text.add ( field ).add ( L" = " ).add ( now.text ( ) );

			break;

		}

		case 6: stats ( ); break;

		case 7: {

			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );

			for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

				const assets::model_bone& bone = model_mesh.bones [ static_cast < size_t > ( b ) ];

				if ( filter && *filter && !base::contains_folded ( bone.name.get ( ), filter ) )
					continue;

				float world [ 3 ];
				float axes [ 3 ] [ 3 ];
				const float local_y [ 3 ] = { -bone.world [ 8 ], -bone.world [ 9 ], -bone.world [ 10 ] };

				assets::view_to_source ( bone.world + 12, world );
				assets::view_to_source ( bone.world, axes [ 0 ] );
				assets::view_to_source ( local_y, axes [ 1 ] );
				assets::view_to_source ( bone.world + 4, axes [ 2 ] );
				text.number ( b ).add ( L"  " ).add ( bone.name.get ( ) ).add ( L"  parent " ).number ( bone.parent ).add ( L"  at " ).fixed ( bone.position [ 0 ], 3 ).add ( L" " ).fixed ( bone.position [ 1 ], 3 ).add ( L" " ).fixed ( bone.position [ 2 ], 3 ).add ( L"  model " ).fixed ( world [ 0 ], 2 ).add ( L" " ).fixed ( world [ 1 ], 2 ).add ( L" " ).fixed ( world [ 2 ], 2 );

				for ( int32_t a = 0; a < 3; a++ ) {

					text.add ( a == 0 ? L"  axes " : L" / " );

					for ( int32_t k = 0; k < 3; k++ )
						text.add ( k ? L" " : L"" ).fixed ( axes [ a ] [ k ], 3 );

				}

				text.add ( L'\n' );

			}

			break;

		}

		case 8: text.add ( model_undo_any ( ) ? model_save_note.get ( ) : L"Nothing to undo." ); break;

		case 9: text.add ( model_redo_any ( ) ? model_save_note.get ( ) : L"Nothing to redo." ); break;

		case 10: {

			text.add ( model_steps.at == 0 ? L"> " : L"  " ).add ( L"Opened\n" );

			for ( int32_t k = 0; k < model_steps.steps.count ( ); k++ )
				text.add ( k + 1 == model_steps.at ? L"> " : L"  " ).add ( model_steps.steps [ static_cast < size_t > ( k ) ].label.get ( ) ).add ( L'\n' );

			break;

		}

		case 11:
		case 12: {

			const wchar_t* folder = mcp_args::mcp_text ( args, count, L"folder" );
			base::writer path;
			assets::editable_compare compared;

			if ( !folder || !model_output_path ( folder, model.path.get ( ), path ) ) {

				fail ( L"Give a folder." );

				break;

			}

			if ( index == 11 && !save_model_to ( model, path.text ( ) ) ) {

				fail ( L"The file could not be written." );

				break;

			}

			bool same = verify_saved_model ( model, path.text ( ), compared );

			text.add ( index == 11 ? L"Wrote " : L"Checked " ).add ( path.text ( ) ).add ( L'\n' );
			text.add ( same ? L"Reloaded identically: " : L"Differs after reload: " ).number ( compared.blocks ).add ( L" blocks, " ).number ( compared.differing ).add ( L" differing." );
			ok = same;

			break;

		}

		case 13: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );

			if ( !model_fit_hitbox ( row ) ) {

				fail ( L"That row is not a hitbox, or no vertices are weighted to its bone." );

				break;

			}

			outline_pick = row;
			list_model_fields ( model.blocks [ static_cast < size_t > ( model_outline [ static_cast < size_t > ( row ) ].block ) ].tree, model_outline [ static_cast < size_t > ( row ) ].node, text, 12 );

			break;

		}

		case 14: {

			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );

			for ( const assets::anim_clip& clip : model_anims.clips ) {

				if ( filter && *filter && !base::contains_folded ( clip.name.get ( ), filter ) )
					continue;

				text.add ( clip.name.get ( ) ).add ( L"  " ).number ( clip.frames ).add ( L" frames at " ).fixed ( clip.fps, 1 ).add ( L" fps" ).add ( clip.looping ? L", loops" : L"" ).add ( clip.delta ? L", delta" : L"" ).add ( L'\n' );

			}

			text.number ( model_anims.clips.count ( ) ).add ( L" clips" );

			break;

		}

		case 15: {

			const wchar_t* name = mcp_args::mcp_text ( args, count, L"clip" );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t frame = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frame", 0.0 ) );

			if ( !name || !*name ) {

				model_pick_animation ( -1 );
				text.add ( L"Back to the bind pose." );

				break;

			}

			int32_t clip = model_clip_index ( name );

			if ( clip < 0 ) {

				fail ( L"The model has no clip with that name. model_animations lists them." );

				break;

			}

			const assets::anim_clip& chosen = model_anims.clips [ static_cast < size_t > ( clip ) ];

			model_pick_animation ( clip );
			model_anim_playing = false;
			model_anim_time = static_cast < double > ( base::clamp ( frame, 0, base::max ( chosen.frames - 1, 0 ) ) ) / static_cast < double > ( chosen.fps > 0.0f ? chosen.fps : 30.0f );
			advance_model_animation ( );
			text.add ( chosen.name.get ( ) ).add ( L" frame " ).number ( model_anim_frame ).add ( L" of " ).number ( chosen.frames ).add ( L'\n' );

			for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

				const wchar_t* bone = model_mesh.bones [ static_cast < size_t > ( b ) ].name.get ( );
				const float* world = bone_world ( b );

				if ( filter && *filter && !base::contains_folded ( bone, filter ) )
					continue;

				text.add ( bone ).add ( L"  " ).fixed ( world [ 12 ], 3 ).add ( L" " ).fixed ( world [ 13 ], 3 ).add ( L" " ).fixed ( world [ 14 ], 3 ).add ( L'\n' );

			}

			break;

		}

		case 16: {

			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"limit", 40.0 ) ), 1, model_mcp_list_limit );
			base::list < base::text > found;
			base::list < int32_t > matched;

			model_find_game_clips ( filter, limit, found, matched );

			for ( int32_t k = 0; k < found.count ( ); k++ )
				text.add ( found [ static_cast < size_t > ( k ) ].get ( ) ).add ( L"  " ).number ( matched [ static_cast < size_t > ( k ) ] ).add ( L" bones match\n" );

			text.number ( found.count ( ) ).add ( found.count ( ) >= limit ? L" clips (limit reached)" : L" clips" );

			break;

		}

		case 17: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			const wchar_t* filter = mcp_args::mcp_text ( args, count, L"filter" );
			int32_t frame = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frame", 0.0 ) );

			if ( !model_play_game_clip ( path ) ) {

				fail ( L"That clip could not be played: it is not in the archive, or none of its skeletons share bones with this model." );

				break;

			}

			base::text clip_name;
			int32_t clip_frames = 0;
			float clip_fps = 30.0f;
			bool clip_loops = true;
			int32_t mapped = 0;

			model_current_clip ( clip_name, clip_frames, clip_fps, clip_loops );

			for ( int32_t bone : model_game_map )
				mapped += bone >= 0 ? 1 : 0;

			model_anim_playing = false;
			model_anim_time = static_cast < double > ( base::clamp ( frame, 0, base::max ( clip_frames - 1, 0 ) ) ) / static_cast < double > ( clip_fps );
			advance_model_animation ( );
			text.add ( clip_name.get ( ) ).add ( L": skeleton " ).add ( model_game_clip.parts [ static_cast < size_t > ( model_game_part ) ].skeleton.get ( ) ).add ( L", " ).number ( mapped ).add ( L" of " ).number ( model_game_map.count ( ) ).add ( L" tracks on model bones, frame " ).number ( model_anim_frame ).add ( L" of " ).number ( clip_frames ).add ( L" at " ).fixed ( clip_fps, 1 ).add ( L" fps\n" );

			for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

				const wchar_t* bone = model_mesh.bones [ static_cast < size_t > ( b ) ].name.get ( );
				const float* world = bone_world ( b );

				if ( filter && *filter && !base::contains_folded ( bone, filter ) )
					continue;

				text.add ( bone ).add ( L"  " ).fixed ( world [ 12 ], 3 ).add ( L" " ).fixed ( world [ 13 ], 3 ).add ( L" " ).fixed ( world [ 14 ], 3 ).add ( L'\n' );

			}

			break;

		}

		case 18: {

			int32_t mesh = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", -1.0 ) );
			float offset [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };
			float scale = static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) );

			if ( !model_transform_mesh ( mesh, offset, scale ) ) {

				fail ( L"That mesh could not be edited. Mesh numbers start at 0 and the mesh needs float positions." );

				break;

			}

			stats ( );

			break;

		}

		case 19: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );
			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );

			if ( !path || !*path ) {

				model_stop_effect ( );
				text.add ( L"Stopped." );

				break;

			}

			if ( !model_play_effect ( row, path ) ) {

				fail ( L"The effect could not be played. The row must be an attachment and the path a particle system in the archive or on disk." );

				break;

			}

			outline_pick = row;

			int32_t particles = 0;
			float point [ 3 ] = { };
			float source [ 3 ] = { };

			if ( model_attachment_point ( row, point ) ) {

				view_to_source ( point, source );

				for ( int32_t i = 0; i < 3; i++ ) {

					model_effect.control [ 0 ] [ i ] = source [ i ];
					model_effect.control_base [ 0 ] [ i ] = source [ i ];

				}

				text.add ( L"Attachment at " ).fixed ( source [ 0 ], 2 ).add ( L" " ).fixed ( source [ 1 ], 2 ).add ( L" " ).fixed ( source [ 2 ], 2 ).add ( L" (Source axes)\n" );

			}

			float center [ 3 ] = { };
			float reach = 0.0f;
			float size = 0.0f;

			for ( int32_t k = 0; k < 120; k++ ) {

				assets::step_particle_scene ( model_effect, assets::particle_step );

				int32_t live = assets::live_particles ( model_effect );

				if ( live <= particles )
					continue;

				particles = live;

				float sum [ 3 ] = { };
				float radius_sum = 0.0f;
				int32_t counted = 0;

				for ( const assets::particle_instance& instance : model_effect.instances ) {

					for ( const assets::particle& item : instance.particles ) {

						if ( item.dead )
							continue;

						for ( int32_t i = 0; i < 3; i++ )
							sum [ i ] += item.position [ i ];

						radius_sum += item.radius;
						counted++;

					}

				}

				for ( int32_t i = 0; i < 3 && counted; i++ )
					center [ i ] = sum [ i ] / static_cast < float > ( counted );

				size = counted ? radius_sum / static_cast < float > ( counted ) : 0.0f;
				reach = 0.0f;

				for ( const assets::particle_instance& instance : model_effect.instances )
					for ( const assets::particle& item : instance.particles )
						if ( !item.dead )
							reach = base::max ( reach, math::sqrt ( ( item.position [ 0 ] - center [ 0 ] ) * ( item.position [ 0 ] - center [ 0 ] ) + ( item.position [ 1 ] - center [ 1 ] ) * ( item.position [ 1 ] - center [ 1 ] ) + ( item.position [ 2 ] - center [ 2 ] ) * ( item.position [ 2 ] - center [ 2 ] ) ) );

			}

			assets::reset_particle_scene ( model_effect );
			text.add ( L"Playing " ).add ( path ).add ( L" on " ).add ( model_outline [ static_cast < size_t > ( row ) ].name.get ( ) ).add ( L": " ).number ( model_effect.entries.count ( ) ).add ( L" systems, up to " ).number ( particles ).add ( L" live particles in the first 120 steps" );

			if ( particles > 0 )
				text.add ( L", centered at " ).fixed ( center [ 0 ], 2 ).add ( L" " ).fixed ( center [ 1 ], 2 ).add ( L" " ).fixed ( center [ 2 ], 2 ).add ( L" within " ).fixed ( reach, 2 ).add ( L", mean radius " ).fixed ( size, 2 );

			text.add ( L"." );

			break;

		}

		case 20: {

			const wchar_t* rule = mcp_args::mcp_text ( args, count, L"rule" );
			const wchar_t* add = mcp_args::mcp_text ( args, count, L"add" );
			double value = mcp_args::mcp_number ( args, count, L"value", 0.0 );

			if ( rule && base::same_text ( rule, L"clear" ) ) {

				model_selection.clear ( );
				redraw ( 2 );

			} else if ( rule && ( base::same_text ( rule, L"mesh" ) || base::same_text ( rule, L"above" ) || base::same_text ( rule, L"below" ) || base::same_text ( rule, L"grow" ) || base::same_text ( rule, L"loop" ) || base::same_text ( rule, L"ring" ) || base::same_text ( rule, L"linked" ) || base::same_text ( rule, L"more" ) || base::same_text ( rule, L"less" ) || base::same_text ( rule, L"similar" ) || base::same_text ( rule, L"path" ) ) )
				model_select_rule ( rule, value, base::same_text ( rule, L"grow" ) || ( add && base::same_text ( add, L"true" ) ) );
			else {

				fail ( L"Unknown rule. Use mesh, above, below, grow, loop, ring, linked, more, less, similar, path or clear." );

				break;

			}

			text.number ( model_selection.count ( ) ).add ( L" vertices selected" );

			break;

		}

		case 21: {

			float offset [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };

			if ( !model_move_selection ( offset, static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) ) ) ) {

				fail ( L"Nothing was moved: select vertices with model_select first." );

				break;

			}

			text.add ( L"Moved " ).number ( model_selection.count ( ) ).add ( L" vertices." );

			break;

		}

		case 22: {

			int32_t before = count_live_triangles ( model_mesh );
			int32_t removed = model_delete_faces ( );

			if ( removed <= 0 ) {

				fail ( L"No faces have all three corners selected." );

				break;

			}

			text.add ( L"Deleted " ).number ( removed ).add ( L" faces; triangles drawn " ).number ( before ).add ( L" -> " ).number ( count_live_triangles ( model_mesh ) );

			break;

		}

		case 23: {

			int32_t bone = model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) );
			int32_t bound = bone >= 0 ? model_bind_selection ( bone ) : 0;

			if ( bound <= 0 ) {

				fail ( bone < 0 ? L"The model has no bone with that name." : L"Nothing was bound: select vertices first; the mesh needs blend indices and a bone remapping table." );

				break;

			}

			text.add ( L"Bound " ).number ( bound ).add ( L" vertices to " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) );

			break;

		}

		case 24: {

			int32_t limit = base::clamp ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"limit", 40.0 ) ), 1, model_mcp_list_limit );
			base::list < int32_t > touched;
			base::list < float > summed;

			for ( int32_t b = 0; b < model_mesh.bones.count ( ); b++ ) {

				touched.push ( 0 );
				summed.push ( 0.0f );

			}

			for ( const assets::model_vertex& vertex : model_mesh.vertices ) {

				for ( int32_t k = 0; k < 4; k++ ) {

					int32_t bone = vertex.bones [ k ];

					if ( vertex.weights [ k ] <= 0.0f || bone >= model_mesh.bones.count ( ) )
						continue;

					touched [ static_cast < size_t > ( bone ) ]++;
					summed [ static_cast < size_t > ( bone ) ] += vertex.weights [ k ];

				}

			}

			for ( int32_t shown = 0; shown < limit; shown++ ) {

				int32_t best = -1;

				for ( int32_t b = 0; b < summed.count ( ); b++ )
					if ( summed [ static_cast < size_t > ( b ) ] > 0.0f && ( best < 0 || summed [ static_cast < size_t > ( b ) ] > summed [ static_cast < size_t > ( best ) ] ) )
						best = b;

				if ( best < 0 )
					break;

				text.add ( model_mesh.bones [ static_cast < size_t > ( best ) ].name.get ( ) ).add ( L"  " ).number ( touched [ static_cast < size_t > ( best ) ] ).add ( L" vertices, weight " ).fixed ( summed [ static_cast < size_t > ( best ) ], 1 ).add ( L'\n' );
				summed [ static_cast < size_t > ( best ) ] = 0.0f;

			}

			break;

		}

		case 25: {

			int32_t bone = model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) );
			const wchar_t* mode = mcp_args::mcp_text ( args, count, L"mode" );
			float source [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };
			float view [ 3 ] = { };

			source_to_view ( source, view );

			if ( mode && base::same_text ( mode, L"aim" ) ) {

				base::writer note;

				ok = model_solve_aim ( bone, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"chain", 3.0 ) ), mcp_args::mcp_text ( args, count, L"attachment" ), view, note );

				if ( !ok )
					fail ( note.text ( ) );
				else
					text.add ( note.text ( ) );

				break;

			}

			if ( !model_solve_ik ( bone, view, mode && base::same_text ( mode, L"look_at" ) ) ) {

				fail ( L"IK failed: check the bone name; two_bone needs a bone with a parent and grandparent." );

				break;

			}

			const float* world = bone_world ( bone );
			float back [ 3 ] = { };

			view_to_source ( world + 12, back );
			text.add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) ).add ( L" now at " ).fixed ( back [ 0 ], 3 ).add ( L" " ).fixed ( back [ 1 ], 3 ).add ( L" " ).fixed ( back [ 2 ], 3 ).add ( L" (Source axes)" );

			break;

		}

		case 26:
		case 27: {

			bool opened = index == 26 ? model_open_graph ( mcp_args::mcp_text ( args, count, L"path" ) ) : model_set_graph_value ( mcp_args::mcp_text ( args, count, L"parameter" ), mcp_args::mcp_text ( args, count, L"value" ) );

			if ( !opened ) {

				fail ( index == 26 ? L"That graph could not be read from the archive or disk." : L"No graph is open, or it has no parameter with that name." );

				break;

			}

			text.add ( L"parameters:" );

			for ( int32_t p = 0; p < model_graph.parameters.count ( ); p++ ) {

				const wchar_t* value = model_graph_values.text [ static_cast < size_t > ( p ) ].get ( );

				text.add ( L" " ).add ( model_graph.parameters [ static_cast < size_t > ( p ) ].get ( ) ).add ( L"=" ).add ( value && *value ? value : L"-" );

			}

			text.add ( L"\nactive:" );

			for ( int32_t node : model_graph_active ) {

				const wchar_t* path = model_graph.nodes [ static_cast < size_t > ( node ) ].path.get ( );

				text.add ( L" > " ).add ( model_graph.nodes [ static_cast < size_t > ( node ) ].kind.get ( ) );

				if ( path && *path )
					text.add ( L" (" ).add ( path ).add ( L")" );

			}

			const wchar_t* clip_path = assets::graph_clip_path ( model_graph, model_graph_values, model_graph_clip );

			text.add ( L"\nclip: " ).add ( clip_path ? clip_path : L"none" ).add ( model_game_active ? L", playing on the model" : L", not playable on this model" );

			break;

		}

		case 28: {

			int32_t bone = model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) );
			float axis [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };

			base::list < float > before = model_pose_world;

			if ( !model_rotate_clip_bone ( bone, axis, static_cast < float > ( mcp_args::mcp_number ( args, count, L"degrees", 0.0 ) ) ) ) {

				fail ( L"Nothing was edited: play a game clip first (model_game_clip), and name a bone the clip animates." );

				break;

			}

			advance_model_animation ( );

			float moved = 0.0f;
			int32_t moved_bones = 0;

			for ( int32_t b = 0; b < model_mesh.bones.count ( ) && before.count ( ) == model_pose_world.count ( ); b++ ) {

				float d [ 3 ] = { model_pose_world [ static_cast < size_t > ( b * 16 + 12 ) ] - before [ static_cast < size_t > ( b * 16 + 12 ) ], model_pose_world [ static_cast < size_t > ( b * 16 + 13 ) ] - before [ static_cast < size_t > ( b * 16 + 13 ) ], model_pose_world [ static_cast < size_t > ( b * 16 + 14 ) ] - before [ static_cast < size_t > ( b * 16 + 14 ) ] };
				float distance = math::sqrt ( d [ 0 ] * d [ 0 ] + d [ 1 ] * d [ 1 ] + d [ 2 ] * d [ 2 ] );

				moved = base::max ( moved, distance );
				moved_bones += distance > 0.001f ? 1 : 0;

			}

			text.add ( L"Rotated " ).add ( model_mesh.bones [ static_cast < size_t > ( bone ) ].name.get ( ) ).add ( L" in " ).add ( model_game_path.get ( ) ).add ( L"; at frame " ).number ( model_anim_frame ).add ( L" " ).number ( moved_bones ).add ( L" bones moved, up to " ).fixed ( moved, 2 ).add ( L" units" );

			break;

		}

		case 29: {

			base::writer note;

			ok = model_save_clip ( mcp_args::mcp_text ( args, count, L"folder" ), note );
			text.add ( note.text ( ) );

			break;

		}

		case 30: {

			int32_t row = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) );
			float offset [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };

			if ( !model_transform_physics ( row, offset, static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) ) ) ) {

				fail ( L"That row is not a physics part with hulls, spheres or capsules." );

				break;

			}

			text.add ( L"Transformed " ).add ( model_outline [ static_cast < size_t > ( row ) ].name.get ( ) );

			break;

		}

		case 31: {

			base::writer report;

			if ( !model_buffer_report ( report ) )
				fail ( L"The open model has no readable mesh buffers." );
			else
				text.add ( report.text ( ) );

			break;

		}

		case 32:
		case 33:
		case 34:
		case 35:
		case 36:
		case 37: {

			const int32_t ops [ 6 ] = { 0, 1, 2, 3, 4, 5 };
			const wchar_t* first_keys [ 6 ] = { L"bone", L"name", L"bone", L"bone", L"bone", L"name" };
			const wchar_t* second_keys [ 6 ] = { L"name", L"parent", L"parent", L"", L"", L"bone" };
			const wchar_t* number_keys [ 6 ] = { L"x", L"y", L"z", L"rx", L"ry", L"rz" };
			int32_t pick = index - 32;
			float values [ 6 ] = { };
			int32_t given = 0;
			const wchar_t* first_text = mcp_args::mcp_text ( args, count, first_keys [ pick ] );
			const wchar_t* second_text = *second_keys [ pick ] ? mcp_args::mcp_text ( args, count, second_keys [ pick ] ) : nullptr;
			base::text first ( first_text ? first_text : L"" );
			base::text second ( second_text ? second_text : L"" );

			for ( int32_t k = 0; k < 6; k++ ) {

				const wchar_t* number = mcp_args::mcp_text ( args, count, number_keys [ k ] );

				values [ k ] = static_cast < float > ( mcp_args::mcp_number ( args, count, number_keys [ k ], 0.0 ) );

				if ( number && *number )
					given = k + 1;

			}

			if ( pick == 4 && given < 3 )
				given = 3;

			if ( given > 3 && given < 6 )
				given = 6;

			base::writer note;

			ok = model_skeleton_edit ( ops [ pick ], first.get ( ), second.get ( ), values, given, note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 39: {

			const wchar_t* from = mcp_args::mcp_text ( args, count, L"from" );
			base::writer note;

			ok = model_hull_edit ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) ), from && base::same_text ( from, L"selection" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 40: {

			base::writer report;

			if ( !model_joint_report ( report ) )
				fail ( L"The open model has no physics data." );
			else
				text.add ( report.text ( ) );

			break;

		}

		case 41: {

			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			const float limits [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"swing", 15.0 ) / 57.2957795 ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"twist_min", -30.0 ) / 57.2957795 ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"twist_max", 30.0 ) / 57.2957795 ) };
			base::writer note;

			ok = model_joint_edit ( op ? op : L"", static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"body1", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"body2", -1.0 ) ), limits, note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 42: {

			base::writer note;

			ok = model_ragdoll ( static_cast < float > ( mcp_args::mcp_number ( args, count, L"seconds", 2.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 43:
		case 44: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			base::writer note;

			ok = index == 43 ? model_export_gltf ( path, note ) : model_import_gltf ( path, note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 45: {

			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			const wchar_t* bone_text = mcp_args::mcp_text ( args, count, L"bone" );
			int32_t bone = bone_text && *bone_text ? model_bone_index ( bone_text ) : -1;
			int32_t frame = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frame", -1.0 ) );
			base::writer note;

			if ( op && base::same_text ( op, L"clear" ) )
				ok = model_clear_keys ( bone, frame, note );
			else if ( bone < 0 ) {

				ok = false;
				note.add ( L"A key needs a bone name from model_bones." );

			} else {

				const float degrees [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"rx", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"ry", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"rz", 0.0 ) ) };
				const float shift [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"tx", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"ty", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"tz", 0.0 ) ) };

				ok = model_set_key ( bone, frame, degrees, shift, note );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 46: {

			base::writer report;

			model_key_report ( report );
			text.add ( report.text ( ) );

			break;

		}

		case 47: {

			base::writer note;

			ok = model_retarget_clip ( mcp_args::mcp_text ( args, count, L"template" ), mcp_args::mcp_text ( args, count, L"folder" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 48: {

			base::writer note;

			ok = model_new_clip ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frames", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"fps", 30.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 49: {

			const wchar_t* mode = mcp_args::mcp_text ( args, count, L"mode" );
			bool viewmodel = mode && base::same_text ( mode, L"viewmodel" );
			float fov = static_cast < float > ( mcp_args::mcp_number ( args, count, L"fov", 68.0 ) );
			const wchar_t* eye_keys [ 3 ] = { L"x", L"y", L"z" };

			for ( int32_t k = 0; k < 3; k++ )
				model_viewmodel_eye [ k ] = static_cast < float > ( mcp_args::mcp_number ( args, count, eye_keys [ k ], model_viewmodel_eye [ k ] ) );

			if ( viewmodel && model_viewmodel_camera )
				model_set_viewmodel_camera ( false, fov );

			model_set_viewmodel_camera ( viewmodel, fov );
			text.add ( viewmodel ? L"Viewmodel camera at the eye, looking along +X" : L"Orbit camera" );

			break;

		}

		case 50: {

			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			base::writer note;

			ok = model_turntable_begin ( path, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frames", 72.0 ) ), path && base::ends_with_folded ( path, L".mp4" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 51: {

			base::writer note;

			ok = model_fork ( mcp_args::mcp_text ( args, count, L"path" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 52: {

			base::writer note;

			ok = model_export_vmdl ( mcp_args::mcp_text ( args, count, L"folder" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 53: {

			base::writer note;

			ok = model_save_vpk ( mcp_args::mcp_text ( args, count, L"path" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 54: {

			base::writer report;

			if ( !model_diff_report ( report ) )
				fail ( L"No model is open." );
			else
				text.add ( report.text ( ) );

			break;

		}

		case 55: {

			base::writer report;

			if ( !model_check_report ( report ) )
				fail ( L"No model is open." );
			else
				text.add ( report.text ( ) );

			break;

		}

		case 60:
		case 61: {

			base::writer note;

			if ( index == 60 )
				ok = model_new_from_template ( mcp_args::mcp_text ( args, count, L"template" ), mcp_args::mcp_text ( args, count, L"path" ), note );
			else
				ok = model_preset ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 80: {

			base::writer note;
			const wchar_t* fresh = mcp_args::mcp_text ( args, count, L"fresh" );

			ok = model_paint ( mcp_args::mcp_text ( args, count, L"spec" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"size", 2048.0 ) ), fresh && ( base::same_text ( fresh, L"true" ) || base::same_text ( fresh, L"1" ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 79: {

			base::writer note;
			const wchar_t* only = mcp_args::mcp_text ( args, count, L"only" );

			ok = model_body ( mcp_args::mcp_text ( args, count, L"spec" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), only && ( base::same_text ( only, L"true" ) || base::same_text ( only, L"1" ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"margin", 0.02 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 77: {

			base::writer note;
			studio_request request;
			const wchar_t* theme = mcp_args::mcp_text ( args, count, L"theme" );
			const wchar_t* animate = mcp_args::mcp_text ( args, count, L"animate" );
			const wchar_t* finishes = mcp_args::mcp_text ( args, count, L"finishes" );

			request.width = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"width", 1920.0 ) );
			request.height = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"height", 1080.0 ) );
			request.samples = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"samples", 128.0 ) );
			request.bounces = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"bounces", 4.0 ) );
			request.frames = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frames", 1.0 ) );
			request.first_frame = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"first", 0.0 ) );
			request.frame_step = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"step", 1.0 ) );
			request.yaw = static_cast < float > ( mcp_args::mcp_number ( args, count, L"yaw", 35.0 ) );
			request.pitch = static_cast < float > ( mcp_args::mcp_number ( args, count, L"pitch", 8.0 ) );
			request.zoom = static_cast < float > ( mcp_args::mcp_number ( args, count, L"zoom", 1.0 ) );
			request.turn = static_cast < float > ( mcp_args::mcp_number ( args, count, L"turn", 0.0 ) );
			request.field = static_cast < float > ( mcp_args::mcp_number ( args, count, L"field", 30.0 ) );
			request.exposure = static_cast < float > ( mcp_args::mcp_number ( args, count, L"exposure", 1.0 ) );
			request.focus = static_cast < float > ( mcp_args::mcp_number ( args, count, L"focus", -1.0 ) );
			request.light = theme && base::same_text ( theme, L"light" );
			request.animate = animate && ( base::same_text ( animate, L"true" ) || base::same_text ( animate, L"1" ) );

			const wchar_t* denoise = mcp_args::mcp_text ( args, count, L"denoise" );

			request.denoise = !denoise || !( base::same_text ( denoise, L"false" ) || base::same_text ( denoise, L"0" ) );

			if ( finishes )
				request.finishes = base::text ( finishes );

			const wchar_t* camera = mcp_args::mcp_text ( args, count, L"camera" );
			const wchar_t* cameras = mcp_args::mcp_text ( args, count, L"cameras" );
			const wchar_t* lights = mcp_args::mcp_text ( args, count, L"lights" );

			if ( camera )
				request.camera = base::text ( camera );

			if ( cameras )
				request.camera_path = base::text ( cameras );

			request.lights = lights && base::same_text ( lights, L"scene" ) ? 1 : ( lights && base::same_text ( lights, L"both" ) ? 2 : 0 );

			request.realtime = model_render_settings.realtime;
			request.gpu = model_render_settings.gpu;

			for ( const wchar_t* key : studio_option_keys )
				studio_option ( request, key, mcp_args::mcp_text ( args, count, key ) );

			ok = model_render ( mcp_args::mcp_text ( args, count, L"path" ), request, note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 78: {

			base::writer note;

			ok = model_clip_file ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_text ( args, count, L"folder" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 76: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			int32_t mesh = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) );
			int32_t call = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) );

			if ( op && base::same_text ( op, L"off" ) ) {

				model_uv_mesh = -1;
				note.add ( L"UV pane closed" );

			}
			else if ( op && base::same_text ( op, L"unwrap" ) )
				ok = model_unwrap ( mesh, call, static_cast < float > ( mcp_args::mcp_number ( args, count, L"margin", 0.02 ) ), note, mcp_args::mcp_text ( args, count, L"method" ) && base::same_text ( mcp_args::mcp_text ( args, count, L"method" ), L"angle" ) );
			else if ( op && base::same_text ( op, L"move" ) )
				ok = model_move_uvs ( static_cast < float > ( mcp_args::mcp_number ( args, count, L"du", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"dv", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"turn", 0.0 ) ), note );
			else {

				model_uv_mesh = mesh;
				model_uv_call = call;
				model_uv_revision = -1;
				note.add ( L"UV pane open" );

			}

			redraw ( 2 );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 75: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			int32_t node = static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"node", -1.0 ) );

			if ( op && base::same_text ( op, L"fields" ) ) {

				ok = model_graph_open && node >= 0 && node < model_graph.nodes.count ( );

				if ( ok ) {

					base::list < assets::graph_field > fields;

					assets::graph_node_fields ( model_graph.tree, model_graph.nodes [ static_cast < size_t > ( node ) ].item, fields );
					note.add ( model_graph.nodes [ static_cast < size_t > ( node ) ].kind.get ( ) );

					for ( const assets::graph_field& field : fields ) {

						note.add ( L"\n" ).add ( field.key.get ( ) ).add ( L" = " );
						assets::graph_field_text ( model_graph.tree, field.item, note );

					}

					model_graph_pick = node;
					model_graph_fields_node = -1;

				} else
					note.add ( L"Open a graph and give a node number." );

			}
			else if ( op && base::same_text ( op, L"text" ) ) {

				ok = model_graph_open && node < model_graph.nodes.count ( );

				if ( ok && node < 0 ) {

					text.add ( L"graph" );

					for ( int32_t child : model_graph.tree.items [ static_cast < size_t > ( model_graph.tree.root ) ].children ) {

						const assets::kv3_item& entry = model_graph.tree.items [ static_cast < size_t > ( child ) ];

						if ( !entry.keyed || base::same_text ( entry.key.get ( ), L"m_nodes" ) || base::same_text ( entry.key.get ( ), L"m_nodePaths" ) )
							continue;

						base::list < wchar_t > kv3;

						assets::kv3_text_item ( model_graph.tree, child, 1, kv3 );
						kv3.push ( 0 );
						text.add ( L"\n" );
						text.add ( entry.key.get ( ) );
						text.add ( L" = " );
						text.add ( kv3.data ( ) );

					}

				} else if ( ok ) {

					base::list < wchar_t > kv3;

					assets::kv3_text_item ( model_graph.tree, model_graph.nodes [ static_cast < size_t > ( node ) ].item, 0, kv3 );
					kv3.push ( 0 );
					text.add ( model_graph.nodes [ static_cast < size_t > ( node ) ].kind.get ( ) );
					text.add ( L"\n" );
					text.add ( kv3.data ( ) );

				} else
					note.add ( L"Open a graph and give a node number." );

			}
			else if ( op && base::same_text ( op, L"set" ) )
				ok = model_graph_set_field ( node, mcp_args::mcp_text ( args, count, L"field" ), mcp_args::mcp_text ( args, count, L"value" ), note );
			else if ( op && base::same_text ( op, L"resource" ) )
				ok = model_graph_set_resource ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), mcp_args::mcp_text ( args, count, L"value" ), note );
			else if ( op && base::same_text ( op, L"save" ) )
				ok = model_save_graph ( mcp_args::mcp_text ( args, count, L"folder" ), note );
			else if ( op && ( base::same_text ( op, L"add" ) || base::same_text ( op, L"remove" ) || base::same_text ( op, L"link" ) || base::same_text ( op, L"unlink" ) ) ) {

				int32_t numbers [ 5 ] = { node, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"state", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, base::same_text ( op, L"unlink" ) ? L"transition" : L"target", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"condition", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"blend", -1.0 ) ) };

				ok = model_graph_change ( op, numbers, mcp_args::mcp_text ( args, count, L"value" ), note );

			} else {

				ok = false;
				note.add ( L"Use fields, text, set, resource, add, remove, link, unlink or save." );

			}

			redraw ( 2 );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 74: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			int32_t bone = model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) );

			if ( op && base::same_text ( op, L"off" ) ) {

				model_curve_bone = -1;
				note.add ( L"Curve editor closed" );

			}
			else if ( op && base::same_text ( op, L"show" ) ) {

				model_curve_bone = bone;
				ok = bone >= 0;
				note.add ( ok ? L"Curve editor open" : L"No such bone" );

			}
			else if ( op && base::same_text ( op, L"set" ) )
				ok = model_set_curve ( bone, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frame", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"channel", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"degrees", 0.0 ) ), note );
			else
				ok = model_curve_report ( bone, note );

			redraw ( 2 );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 72:
		case 73: {

			base::writer note;

			if ( index == 72 )
				ok = model_companion_op ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_text ( args, count, L"attach" ), note );
			else {

				const wchar_t* action = mcp_args::mcp_text ( args, count, L"action" );
				const wchar_t* extra = mcp_args::mcp_text ( args, count, L"extra" );
				bool verb = action && ( base::same_text ( action, L"fire" ) || base::same_text ( action, L"reload" ) || base::same_text ( action, L"draw" ) || base::same_text ( action, L"inspect" ) || base::same_text ( action, L"idle" ) );

				ok = verb ? model_viewmodel_action ( action, extra, note ) : model_viewmodel_pair ( action, extra, note );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 71: {

			base::writer note;

			ok = model_set_onion ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"step", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"count", 2.0 ) ), note );
			text.add ( note.text ( ) );

			break;

		}

		case 70: {

			base::writer note;
			const wchar_t* mode = mcp_args::mcp_text ( args, count, L"mode" );

			ok = model_blend_clip ( mcp_args::mcp_text ( args, count, L"path" ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"weight", 0.5 ) ), mode && base::same_text ( mode, L"additive" ), mcp_args::mcp_text ( args, count, L"mask" ), mcp_args::mcp_text ( args, count, L"folder" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 68:
		case 69: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );

			if ( index == 68 ) {

				bool scaling = op && base::same_text ( op, L"scale" );
				float values [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", scaling ? 1.0 : 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", scaling ? 1.0 : 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", scaling ? 1.0 : 0.0 ) ) };

				ok = model_root_motion ( op, values, note );

			}
			else
				ok = model_clip_events ( op, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), mcp_args::mcp_text ( args, count, L"id" ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"start", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"duration", 0.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 67: {

			base::writer note;
			const wchar_t* from = mcp_args::mcp_text ( args, count, L"from" );

			if ( !model_physics_mesh ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"row", -1.0 ) ), from && base::same_text ( from, L"selection" ), note ) )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 66: {

			base::writer note;
			const wchar_t* skeleton = mcp_args::mcp_text ( args, count, L"skeleton" );

			if ( !model_import_mesh ( mcp_args::mcp_text ( args, count, L"path" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), !skeleton || !base::same_text ( skeleton, L"false" ), note ) )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 65: {

			base::writer note;

			if ( model_brush_at ( model_bone_index ( mcp_args::mcp_text ( args, count, L"bone" ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"vertex", -1.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"radius", 4.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"strength", 0.25 ) ), mcp_args::mcp_text ( args, count, L"subtract" ) && base::same_text ( mcp_args::mcp_text ( args, count, L"subtract" ), L"true" ), note ) <= 0 )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 64: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			double fallback = geometry_default_amount ( op );
			double steps = base::same_text ( op ? op : L"", L"spin" ) ? 12.0 : 1.0;

			if ( model_geometry_op ( op, static_cast < float > ( mcp_args::mcp_number ( args, count, L"amount", fallback ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"depth", 1.0 ) ), note, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"segments", steps ) + 0.5 ) ) <= 0 )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 62:
		case 63: {

			base::writer note;

			if ( index == 62 )
				ok = model_decimate ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", -1.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"keep", 0.5 ) ), note );
			else
				ok = model_set_view ( mcp_args::mcp_text ( args, count, L"mode" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 58:
		case 59: {

			base::writer note;

			ok = index == 58 ? model_export_file ( mcp_args::mcp_text ( args, count, L"path" ), note ) : model_import_file ( mcp_args::mcp_text ( args, count, L"path" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 56:
		case 57: {

			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			const wchar_t* path = mcp_args::mcp_text ( args, count, L"path" );
			base::writer note;

			if ( index == 57 )
				ok = model_ab_op ( op, note );
			else if ( base::same_text ( op, L"restore" ) )
				ok = model_restore ( path, note );
			else if ( base::same_text ( op, L"save" ) )
				ok = model_autosave ( path, note );
			else {

				ok = false;
				note.add ( L"Use save or restore." );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 38: {

			const wchar_t* op_text = mcp_args::mcp_text ( args, count, L"op" );
			const wchar_t* bone_text = mcp_args::mcp_text ( args, count, L"bone" );
			int32_t op = -1;

			for ( int32_t k = 0; k < weight_op_count && op_text; k++ )
				if ( base::same_text ( op_text, weight_op_names [ k ] ) )
					op = k;

			if ( op < 0 ) {

				fail ( L"op must be add, subtract, set, smooth, normalize, mirror, auto, transfer or heat." );

				break;

			}

			int32_t bone = bone_text && *bone_text ? model_bone_index ( bone_text ) : -1;

			if ( op <= 2 && bone < 0 ) {

				fail ( L"add, subtract and set need a bone name from model_bones." );

				break;

			}

			base::writer note;

			ok = model_weight_op ( op, bone, static_cast < float > ( mcp_args::mcp_number ( args, count, L"amount", 0.25 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), note ) > 0;

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 81: {

			base::writer note;

			ok = model_subdivide ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"levels", 1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 82: {

			base::writer note;

			ok = model_sculpt ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), mcp_args::mcp_text ( args, count, L"brush" ), mcp_args::mcp_text ( args, count, L"points" ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"radius", 1.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"strength", 0.5 ) ), mcp_args::mcp_text ( args, count, L"mirror" ), mcp_args::mcp_text ( args, count, L"delta" ), mcp_args::mcp_text ( args, count, L"subtract" ) && base::same_text ( mcp_args::mcp_text ( args, count, L"subtract" ), L"true" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 83: {

			base::writer note;
			const wchar_t* project = mcp_args::mcp_text ( args, count, L"project" );

			ok = model_remesh ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"resolution", 96.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"smooth", 0.0 ) ), !project || !base::same_text ( project, L"false" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 84: {

			base::writer note;

			ok = model_boolean ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), mcp_args::mcp_text ( args, count, L"op" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"other", -1.0 ) ), mcp_args::mcp_text ( args, count, L"shape" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"resolution", 96.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 85:
		case 86: {

			base::writer note;

			if ( index == 85 )
				ok = model_new_empty ( mcp_args::mcp_text ( args, count, L"shape" ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"size", 32.0 ) ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_text ( args, count, L"material" ), note );
			else
				ok = model_import_new ( mcp_args::mcp_text ( args, count, L"file" ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_text ( args, count, L"material" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 87: {

			base::writer note;
			const float offset [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"x", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"y", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"z", 0.0 ) ) };
			const float rotate [ 3 ] = { static_cast < float > ( mcp_args::mcp_number ( args, count, L"rx", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"ry", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"rz", 0.0 ) ) };

			ok = model_transform_selection ( offset, rotate, static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"radius", 0.0 ) ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"snap", 0.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 88: {

			int32_t mode = assets::select_mode_index ( mcp_args::mcp_text ( args, count, L"mode" ) );

			if ( mode < 0 )
				fail ( L"mode must be vertex, edge or face" );
			else
				text.add ( L"Select mode " ).add ( assets::select_mode_names [ mode ] ).add ( L", " ).number ( model_set_select_mode ( mode ) ).add ( L" vertices kept" );

			break;

		}

		case 89: {

			const wchar_t* modes [ 4 ] = { L"off", L"move", L"rotate", L"scale" };
			const wchar_t* asked = mcp_args::mcp_text ( args, count, L"mode" );
			int32_t mode = -1;

			for ( int32_t k = 0; k < 4; k++ )
				if ( asked && base::same_text ( asked, modes [ k ] ) )
					mode = k;

			if ( asked && *asked && mode < 0 ) {

				fail ( L"mode must be off, move, rotate or scale" );

				break;

			}

			base::writer note;

			if ( mode >= 0 )
				model_gizmo_mode = mode;

			ok = model_gizmo_options ( mcp_args::mcp_text ( args, count, L"space" ), mcp_args::mcp_text ( args, count, L"pivot" ), mcp_args::mcp_number ( args, count, L"step", 0.0 ), note );

			double axis = mcp_args::mcp_number ( args, count, L"axis", -1.0 );

			if ( ok && axis >= 0.0 ) {

				note.clear ( );
				ok = model_gizmo_apply ( static_cast < int32_t > ( axis ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"amount", model_gizmo_mode == 3 ? 1.0 : 0.0 ) ), note );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( L"Gizmo " ).add ( modes [ model_gizmo_mode ] ).add ( L". " ).add ( note.text ( ) );

			redraw ( 2 );

			break;

		}

		case 94: {

			const wchar_t* names [ workspace_slots ] = { L"Layout", L"Model", L"Sculpt", L"Weights", L"Rig", L"Animate", L"Physics", L"Ship" };
			const wchar_t* asked = mcp_args::mcp_text ( args, count, L"name" );
			int32_t found = -1;

			for ( int32_t k = 0; k < workspace_slots; k++ )
				if ( asked && base::same_text ( asked, names [ k ] ) )
					found = k;

			if ( asked && base::same_text ( asked, L"Effects" ) ) {

				model_workspace_request = workspace_slots;
				text.add ( L"Workspace Effects" );

			} else if ( found < 0 )
				fail ( L"name must be Layout, Model, Sculpt, Weights, Rig, Animate, Physics, Ship or Effects" );
			else {

				model_workspace_request = found;
				text.add ( L"Workspace " ).add ( names [ found ] );

			}

			break;

		}

		case 92:
		case 93: {

			base::writer note;

			if ( index == 92 )
				ok = model_quad_remesh ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"resolution", 64.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"relax", 30.0 ) ), note );
			else
				ok = model_shrinkwrap ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), mcp_args::mcp_text ( args, count, L"target" ), static_cast < float > ( mcp_args::mcp_number ( args, count, L"offset", 0.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 128: {

			base::writer note;

			ok = model_environment ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_number ( args, count, L"strength", 0.0 ), mcp_args::mcp_number ( args, count, L"turn", -1e30 ), mcp_args::mcp_text ( args, count, L"shown" ), mcp_args::mcp_text ( args, count, L"studio" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 129: {

			base::writer note;

			ok = model_paint_layers ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), mcp_args::mcp_number ( args, count, L"value", 1.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 133: {

			base::writer note;

			ok = model_timeline_sound ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_number ( args, count, L"start", -1e30 ), mcp_args::mcp_number ( args, count, L"volume", 1.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 143: {

			base::writer note;

			ok = model_view_layer ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"collections" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 144: {

			base::writer note;

			ok = model_render_layers ( mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_text ( args, count, L"layers" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 146: {

			base::writer note;

			ok = model_pencil_modifier ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"kind" ), mcp_args::mcp_text ( args, count, L"layer" ), mcp_args::mcp_text ( args, count, L"values" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 149: {

			base::writer note;

			ok = model_light_link ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"light" ), mcp_args::mcp_text ( args, count, L"objects" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 160: {

			base::writer note;

			ok = model_scene_pick_op ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"names" ), mcp_args::mcp_text ( args, count, L"at" ), mcp_args::mcp_text ( args, count, L"add" ) && base::same_text ( mcp_args::mcp_text ( args, count, L"add" ), L"true" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 161: {

			base::writer note;

			ok = model_asset_tags ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"tags" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 150: {

			base::writer note;

			ok = model_holdout ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 159: {

			base::writer note;

			ok = model_gpu_trace ( mcp_args::mcp_text ( args, count, L"op" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 158: {

			base::writer note;

			ok = model_track_camera ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"text" ), mcp_args::mcp_number ( args, count, L"value", -1.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 157: {

			base::writer note;

			ok = model_realtime ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_number ( args, count, L"value", -1.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 156: {

			base::writer note;

			ok = model_source1 ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"folder" ), mcp_args::mcp_text ( args, count, L"name" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 155: {

			base::writer note;

			ok = model_alembic ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"file" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"frames", 0.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 154: {

			base::writer note;

			ok = model_auto_rig ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"body" ), mcp_args::mcp_number ( args, count, L"controls", 1.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 153: {

			base::writer note;

			ok = model_udim ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"material" ), mcp_args::mcp_text ( args, count, L"pattern" ), mcp_args::mcp_number ( args, count, L"value", 0.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 152: {

			base::writer note;

			ok = model_live_trace ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_number ( args, count, L"value", 0.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 151: {

			base::writer note;

			ok = model_light_paths ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"value" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 148: {

			base::writer note;

			ok = model_line_art_op ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"kinds" ), mcp_args::mcp_text ( args, count, L"values" ), mcp_args::mcp_text ( args, count, L"color" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 147: {

			base::writer note;

			ok = model_panes_op ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 145: {

			base::writer note;

			ok = model_library_override ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"parts" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 142: {

			base::writer note;

			ok = model_retopo ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"target" ), mcp_args::mcp_text ( args, count, L"object" ), mcp_args::mcp_text ( args, count, L"points" ), mcp_args::mcp_number ( args, count, L"value", 0.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 141: {

			base::writer note;

			ok = model_curve_text ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"value" ), mcp_args::mcp_text ( args, count, L"letters" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 140: {

			base::writer note;

			ok = model_hair ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"at" ), mcp_args::mcp_text ( args, count, L"direction" ), mcp_args::mcp_number ( args, count, L"radius", 0.0 ), mcp_args::mcp_number ( args, count, L"strength", 0.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 139: {

			base::writer note;

			ok = model_dynamic_paint ( mcp_args::mcp_text ( args, count, L"brushes" ), mcp_args::mcp_text ( args, count, L"color" ), mcp_args::mcp_number ( args, count, L"radius", 0.0 ), mcp_args::mcp_number ( args, count, L"strength", 0.0 ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"first", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"last", -1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 138: {

			base::writer note;

			ok = model_cloth ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"at" ), mcp_args::mcp_number ( args, count, L"radius", 0.0 ), mcp_args::mcp_number ( args, count, L"sewing", 0.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 137: {

			base::writer note;
			const wchar_t* rigid = mcp_args::mcp_text ( args, count, L"rigid" );

			ok = model_fracture ( mcp_args::mcp_text ( args, count, L"name" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"pieces", 12.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"seed", 1.0 ) ), mcp_args::mcp_number ( args, count, L"gap", 0.02 ), !rigid || !base::same_text ( rigid, L"no" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 136: {

			base::writer note;
			const wchar_t* keys [ 6 ] = { L"size", L"grid", L"wind", L"choppiness", L"height", L"seed" };
			double settings [ 6 ] = { };

			for ( int32_t k = 0; k < 6; k++ )
				settings [ k ] = mcp_args::mcp_number ( args, count, keys [ k ], -1e30 );

			ok = model_ocean ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), settings, mcp_args::mcp_number ( args, count, L"x", 0.0 ), mcp_args::mcp_number ( args, count, L"y", 0.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 135: {

			base::writer note;

			ok = model_motion_paths ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_number ( args, count, L"every", 0.0 ), mcp_args::mcp_number ( args, count, L"count", 2.0 ), mcp_args::mcp_number ( args, count, L"step", 0.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 134: {

			base::writer note;

			ok = model_undo_history ( mcp_args::mcp_text ( args, count, L"op" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 132: {

			base::long_writer note;

			ok = model_send_to_game ( mcp_args::mcp_text ( args, count, L"game" ), mcp_args::mcp_text ( args, count, L"folder" ), mcp_args::mcp_text ( args, count, L"addon" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 131: {

			base::long_writer note;

			ok = model_here ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"place" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 130: {

			base::writer note;

			ok = model_vertex_colors ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"color" ), mcp_args::mcp_number ( args, count, L"radius", 0.0 ), mcp_args::mcp_number ( args, count, L"strength", -1.0 ), mcp_args::mcp_text ( args, count, L"at" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 127: {

			base::writer note;

			ok = model_mesh_modifiers ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"kind" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), mcp_args::mcp_text ( args, count, L"values" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 126: {

			base::writer note;

			ok = model_sequencer ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"kind" ), mcp_args::mcp_text ( args, count, L"path" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"channel", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"start", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"length", 0.0 ) ), mcp_args::mcp_text ( args, count, L"values" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 125: {

			base::writer note;

			ok = model_geometry_nodes ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"kind" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"node", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"target", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"socket", 0.0 ) ), mcp_args::mcp_text ( args, count, L"values" ), mcp_args::mcp_number ( args, count, L"x", 60.0 ), mcp_args::mcp_number ( args, count, L"y", 60.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 124: {

			base::writer note;

			ok = model_addon_tool ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"folder" ), mcp_args::mcp_text ( args, count, L"values" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 123: {

			base::writer note;

			ok = model_uv_edit ( mcp_args::mcp_text ( args, count, L"op" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 122: {

			base::writer note;

			ok = model_scene_history ( mcp_args::mcp_text ( args, count, L"op" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 121: {

			base::writer note;

			ok = model_paint_brush ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"mode" ), mcp_args::mcp_text ( args, count, L"color" ), mcp_args::mcp_number ( args, count, L"radius", 0.0 ), mcp_args::mcp_number ( args, count, L"strength", -1.0 ), mcp_args::mcp_number ( args, count, L"hardness", -1.0 ), mcp_args::mcp_text ( args, count, L"clone" ), mcp_args::mcp_text ( args, count, L"at" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 120: {

			base::writer note;

			ok = model_shader_op ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"material" ), mcp_args::mcp_text ( args, count, L"kind" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"node", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"target", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"socket", 0.0 ) ), mcp_args::mcp_text ( args, count, L"values" ), mcp_args::mcp_number ( args, count, L"x", 60.0 ), mcp_args::mcp_number ( args, count, L"y", 60.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 119: {

			base::writer note;

			if ( base::same_text ( mcp_args::mcp_text ( args, count, L"op" ), L"sequence" ) )
				ok = model_compositor_sequence ( mcp_args::mcp_text ( args, count, L"from" ), mcp_args::mcp_text ( args, count, L"to" ), note );
			else
				ok = model_compositor_op ( mcp_args::mcp_text ( args, count, L"op" ),mcp_args::mcp_text ( args, count, L"kind" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"node", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"target", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"socket", 0.0 ) ), mcp_args::mcp_text ( args, count, L"values" ), mcp_args::mcp_number ( args, count, L"x", 60.0 ), mcp_args::mcp_number ( args, count, L"y", 60.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 118: {

			base::writer note;

			ok = model_pencil ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"points" ), mcp_args::mcp_text ( args, count, L"layer" ), mcp_args::mcp_text ( args, count, L"color" ), mcp_args::mcp_number ( args, count, L"thickness", 0.0 ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 117: {

			base::writer note;

			ok = model_edit_object ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 116: {

			base::writer note;

			ok = model_material_slots ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"slot" ), mcp_args::mcp_text ( args, count, L"color" ), mcp_args::mcp_number ( args, count, L"roughness", -1.0 ), mcp_args::mcp_number ( args, count, L"metallic", -1.0 ), mcp_args::mcp_text ( args, count, L"rule" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 115: {

			base::writer note;

			ok = model_bone_constraint ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"bone" ), mcp_args::mcp_text ( args, count, L"kind" ), mcp_args::mcp_text ( args, count, L"target" ), mcp_args::mcp_text ( args, count, L"pole" ), mcp_args::mcp_number ( args, count, L"influence", -1.0 ), mcp_args::mcp_text ( args, count, L"values" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 114: {

			base::writer note;

			ok = model_pose_library ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_number ( args, count, L"blend", 1.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 113: {

			base::writer note;

			ok = model_edge_marks ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"kind" ), mcp_args::mcp_number ( args, count, L"value", 1.0 ), mcp_args::mcp_number ( args, count, L"angle", 30.0 ), mcp_args::mcp_text ( args, count, L"edges" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 112: {

			base::writer note;

			ok = model_cursor ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"values" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 111: {

			base::writer note;

			ok = model_assets ( mcp_args::mcp_text ( args, count, L"folder" ), mcp_args::mcp_text ( args, count, L"query" ), mcp_args::mcp_text ( args, count, L"kind" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 110: {

			base::writer note;

			ok = model_library ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"path" ), mcp_args::mcp_text ( args, count, L"names" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 109: {

			base::writer note;

			ok = model_generate ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"kind" ), mcp_args::mcp_text ( args, count, L"source" ), mcp_args::mcp_text ( args, count, L"values" ), mcp_args::mcp_text ( args, count, L"points" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 108: {

			base::writer note;

			ok = model_scene_animate ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"property" ), mcp_args::mcp_text ( args, count, L"values" ), mcp_args::mcp_number ( args, count, L"number", -1.0 ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 107: {

			base::writer note;
			const wchar_t* keys [ 9 ] = { L"brush", L"alpha_image", L"alpha", L"method", L"symmetry", L"face_set_only", L"face_set", L"dyntopo", L"detail" };
			bool any = false;

			ok = true;

			for ( const wchar_t* key : keys ) {

				const wchar_t* value = mcp_args::mcp_text ( args, count, key );

				if ( !value )
					continue;

				note.clear ( );
				ok = ok && model_sculpt_options ( key, value, note );
				any = true;

			}

			const wchar_t* mask = mcp_args::mcp_text ( args, count, L"mask" );

			if ( mask ) {

				base::writer masked;

				ok = ok && model_sculpt_mask_op ( mask, masked );
				note.add ( any ? L"\n" : L"" ).add ( masked.text ( ) );
				any = true;

			}

			if ( !any ) {

				base::writer current;

				current.number ( model_sculpt_face_set_value );
				ok = model_sculpt_options ( L"face_set", current.text ( ), note );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 106: {

			base::list < wchar_t > report;

			ok = model_script ( mcp_args::mcp_text ( args, count, L"text" ), report );

			if ( !ok )
				fail ( report.count ( ) > 1 ? report.data ( ) : L"Give at least one script line." );
			else
				text.add ( report.data ( ) );

			break;

		}

		case 105: {

			base::writer note;
			studio_request unused;

			ok = model_render_queue ( mcp_args::mcp_text ( args, count, L"op" ), nullptr, unused, static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 104: {

			base::writer note;

			ok = model_simulate ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"kind" ), mcp_args::mcp_text ( args, count, L"values" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"number", -1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 103: {

			base::writer note;

			ok = model_modifier ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"object" ), mcp_args::mcp_text ( args, count, L"kind" ), mcp_args::mcp_text ( args, count, L"values" ), mcp_args::mcp_text ( args, count, L"target" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"index", -1.0 ) ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 100:
		case 101:
		case 102: {

			base::writer note;

			if ( index == 100 )
				ok = model_new_starter ( mcp_args::mcp_text ( args, count, L"kind" ), mcp_args::mcp_text ( args, count, L"path" ), note );
			else if ( index == 101 )
				ok = model_view_set ( mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"value" ), note );
			else
				ok = model_scene_node ( mcp_args::mcp_text ( args, count, L"op" ), mcp_args::mcp_text ( args, count, L"name" ), mcp_args::mcp_text ( args, count, L"value" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 95:
		case 96:
		case 97:
		case 98:
		case 99: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );
			auto vector = [ & ] ( const wchar_t* key, float* out, int32_t room ) {

				const wchar_t* value = mcp_args::mcp_text ( args, count, key );

				if ( value )
					parse_floats ( value, out, room );

			};
			auto name_of = [ & ] ( const wchar_t* key ) {

				const wchar_t* value = mcp_args::mcp_text ( args, count, key );

				return base::text ( value ? value : L"" );

			};

			if ( index == 95 )
				ok = op && base::same_text ( op, L"open" ) ? model_project_open ( mcp_args::mcp_text ( args, count, L"path" ), note ) : model_project_save ( mcp_args::mcp_text ( args, count, L"path" ), note );
			else if ( index == 96 ) {

				pbr_material value;

				value.match = name_of ( L"match" );
				vector ( L"color", value.color, 3 );
				vector ( L"emission", value.emission, 3 );
				value.roughness = static_cast < float > ( mcp_args::mcp_number ( args, count, L"roughness", 0.55 ) );
				value.metallic = static_cast < float > ( mcp_args::mcp_number ( args, count, L"metallic", 0.0 ) );
				value.sheen = static_cast < float > ( mcp_args::mcp_number ( args, count, L"sheen", 0.0 ) );
				value.transmission = static_cast < float > ( mcp_args::mcp_number ( args, count, L"transmission", 0.0 ) );
				value.ior = static_cast < float > ( mcp_args::mcp_number ( args, count, L"ior", 1.45 ) );
				value.clearcoat = static_cast < float > ( mcp_args::mcp_number ( args, count, L"clearcoat", 0.0 ) );
				value.clearcoat_roughness = static_cast < float > ( mcp_args::mcp_number ( args, count, L"clearcoat_roughness", 0.05 ) );
				value.anisotropy = static_cast < float > ( mcp_args::mcp_number ( args, count, L"anisotropy", 0.0 ) );
				value.subsurface = static_cast < float > ( mcp_args::mcp_number ( args, count, L"subsurface", 0.0 ) );
				vector ( L"subsurface_color", value.subsurface_color, 3 );
				value.subsurface_radius = static_cast < float > ( mcp_args::mcp_number ( args, count, L"subsurface_radius", 0.0 ) );
				vector ( L"subsurface_spread", value.subsurface_scale, 3 );
				value.priority = static_cast < float > ( mcp_args::mcp_number ( args, count, L"priority", 0.0 ) );
				value.volume_density = static_cast < float > ( mcp_args::mcp_number ( args, count, L"volume", 0.0 ) );
				vector ( L"volume_color", value.volume_color, 3 );
				ok = model_material_set ( op, value, note );

			} else if ( index == 97 ) {

				scene_camera value;

				value.name = name_of ( L"name" );
				vector ( L"eye", value.eye, 3 );
				vector ( L"target", value.target, 3 );
				value.field = static_cast < float > ( mcp_args::mcp_number ( args, count, L"field", 30.0 ) );
				ok = model_scene_camera ( op, value, note );

			} else if ( index == 98 ) {

				scene_light value;

				value.name = name_of ( L"name" );
				vector ( L"position", value.position, 3 );
				vector ( L"target", value.target, 3 );
				vector ( L"color", value.color, 3 );
				value.power = static_cast < float > ( mcp_args::mcp_number ( args, count, L"power", 3.0 ) );
				value.size = static_cast < float > ( mcp_args::mcp_number ( args, count, L"size", 10.0 ) );
				value.cone = static_cast < float > ( mcp_args::mcp_number ( args, count, L"cone", 45.0 ) );
				value.blend = static_cast < float > ( mcp_args::mcp_number ( args, count, L"blend", 0.2 ) );

				const wchar_t* kind_name = mcp_args::mcp_text ( args, count, L"kind" );
				const wchar_t* kinds [ 5 ] = { L"area", L"point", L"spot", L"sun", L"disk" };

				for ( int32_t k = 0; kind_name && k < 5; k++ )
					if ( base::same_text ( kind_name, kinds [ k ] ) )
						value.kind = k;
				ok = model_scene_light ( op, value, note );

			} else {

				scene_object value;

				value.name = name_of ( L"name" );
				value.path = name_of ( L"path" );
				vector ( L"position", value.position, 3 );
				vector ( L"turn", value.turn, 3 );
				vector ( L"color", value.color, 3 );
				value.scale = static_cast < float > ( mcp_args::mcp_number ( args, count, L"scale", 1.0 ) );
				value.roughness = static_cast < float > ( mcp_args::mcp_number ( args, count, L"roughness", 0.6 ) );

				if ( op && base::same_text ( op, L"move" ) )
					for ( const scene_object& item : model_objects )
						if ( base::same_text ( item.name.get ( ), value.name.get ( ) ) ) {

							if ( !mcp_args::mcp_text ( args, count, L"color" ) )
								for ( int32_t k = 0; k < 3; k++ )
									value.color [ k ] = item.color [ k ];

							if ( !mcp_args::mcp_text ( args, count, L"roughness" ) )
								value.roughness = item.roughness;

						}

				ok = model_scene_object ( op, value, note );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 91: {

			base::writer note;
			const wchar_t* op = mcp_args::mcp_text ( args, count, L"op" );

			if ( op && base::same_text ( op, L"add" ) )
				ok = model_multires_add ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"levels", 2.0 ) ), note );
			else if ( op && base::same_text ( op, L"level" ) )
				ok = model_multires_level ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"level", 0.0 ) ), note );
			else if ( op && base::same_text ( op, L"bake" ) )
				ok = model_multires_bake ( static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"size", 1024.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"samples", 48.0 ) ), mcp_args::mcp_text ( args, count, L"folder" ), mcp_args::mcp_text ( args, count, L"material" ), note );
			else if ( op && base::same_text ( op, L"clear" ) ) {

				model_multires_clear ( );
				note.add ( L"Levels forgotten." );

			} else {

				ok = false;
				note.add ( L"op must be add, level, bake or clear" );

			}

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 90: {

			base::writer note;

			ok = model_bake ( mcp_args::mcp_text ( args, count, L"high" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", 0.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"size", 1024.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"samples", 48.0 ) ), mcp_args::mcp_text ( args, count, L"folder" ), mcp_args::mcp_text ( args, count, L"material" ), note, mcp_args::mcp_text ( args, count, L"mode" ) && base::same_text ( mcp_args::mcp_text ( args, count, L"mode" ), L"nearest" ) );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		case 162: {

			base::writer note;

			ok = model_material_compile ( mcp_args::mcp_text ( args, count, L"material" ), mcp_args::mcp_text ( args, count, L"color" ), mcp_args::mcp_text ( args, count, L"template" ), mcp_args::mcp_text ( args, count, L"folder" ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"mesh", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"call", -1.0 ) ), static_cast < int32_t > ( mcp_args::mcp_number ( args, count, L"size", 2048.0 ) ), mcp_args::mcp_text ( args, count, L"textures" ), mcp_args::mcp_text ( args, count, L"values" ), mcp_args::mcp_text ( args, count, L"dynamic" ), note );

			if ( !ok )
				fail ( note.text ( ) );
			else
				text.add ( note.text ( ) );

			break;

		}

		default: fail ( L"Unknown tool." ); break;

	}

	if ( ok && journaled && index >= 0 && index < model_mcp_count ) {

		wchar_t label [ 512 ] = { };

		base::copy_first_line ( text.text ( ), label, 512 );

		for ( int32_t k = 0; !label [ 0 ] && k < 63 && model_mcp_tools [ index ].name [ k ]; k++ )
			label [ k ] = static_cast < wchar_t > ( model_mcp_tools [ index ].name [ k ] );

		model_scene_watch ( label );

	}

	base::copy_text ( text.text ( ), out, room );

	return ok;

}