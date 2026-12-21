# MCP server

`Kiln.exe --mcp` runs a Model Context Protocol server over standard input and output, with the same code the app uses. The client starts it when it needs it and stops it when the session ends. It prints only JSON-RPC on standard output and never writes the app's settings.

## Connecting a client

Claude Code:

```bash
claude mcp add kiln --scope user -- "C:\tools\kiln\Kiln.exe" --mcp
```

Any client that takes a JSON server list:

```json
{ "mcpServers": { "kiln": { "command": "C:\\tools\\kiln\\Kiln.exe", "args": [ "--mcp" ] } } }
```

A session usually starts with `model_archive` on `game\csgo\pak01_dir.vpk`, then `model_open` or `model_new`. Every edit is one undo step (`model_undo`, `model_redo`), and `model_save` writes the `.vmdl_c`. Use full paths: the server's working directory is whatever the client picks.

## Example: a longer AK-47 hitbox

```
model_archive    path = C:\...\game\csgo\pak01_dir.vpk
model_open       path = weapons/models/ak47/weapon_rif_ak47.vmdl
model_outline    kind = hitbox
model_fields     row = 41
model_set        row = 41, field = m_vMaxBounds.2, value = 8*2
model_save       folder = C:\mods
```

## Tools

Start with `model_archive`, then `model_open`. `model_outline` numbers every row, and the other tools take those numbers.

| Tool | Arguments | What it does |
| --- | --- | --- |
| `model_archive` | `path` | Opens a Source 2 archive such as `pak01_dir.vpk`. |
| `model_list` | `filter`, `limit` (100) | Models in the archive. |
| `model_open` | `path` | A game path such as `weapons/models/ak47/weapon_rif_ak47.vmdl`, or a `.vmdl_c` file on disk. |
| `model_outline` | `kind`, `filter` | Numbered rows: meshes, materials, body groups, LODs, bones, attachments, hitbox sets, hitboxes, physics parts, animations and sequences. |
| `model_fields` | `row` | Every field under a row as dotted paths, such as `m_vMaxBounds.2 = 1.547`. |
| `model_set` | `row`, `field`, `value` | Sets a field. The first path part is searched for under the row; later parts are child keys or array positions. Numbers take a number or a sum. |
| `model_stats` | | Vertices, triangles, draw parts, bones, LODs, mesh and material groups, blocks. |
| `model_bones` | `filter` | Every bone with its index, parent and bind position, its position in model units and its own X, Y and Z axes in model space (the axes `model_key` rotates about). |
| `model_undo`, `model_redo`, `model_history` | | The edit history. |
| `model_save` | `folder` | Writes the `.vmdl_c` under `folder` at its game path, then reloads and compares every block. |
| `model_verify` | `folder` | Reopens what `model_save` wrote and compares it. |
| `model_animations` | `filter` | Clips with frame count, rate, and whether they loop or are delta clips. |
| `model_pose` | `clip`, `frame`, `filter` | Plays a clip paused at a frame and returns every bone's animated world position. An empty clip returns to the bind pose. |
| `model_game_clips` | `filter`, `limit` (40) | Standalone `.vnmclip` clips whose skeleton shares bones with the open model. |
| `model_game_clip` | `path`, `frame`, `filter` | Plays a `.vnmclip` on the model, with tracks mapped to bones by name, paused at a frame, and returns the animated bone positions. |
| `model_effect` | `row`, `path` | Plays a particle system with control point 0 on an attachment row, and reports how many particles it reaches and where they are. An empty path stops it. |
| `model_fit_hitbox` | `row` | Fits a hitbox to the vertices weighted to its bone. Boxes take the bounds; capsules run along the longest side. |
| `model_transform_mesh` | `mesh`, `x`, `y`, `z`, `scale` (1) | Moves and scales one mesh about its bounds center, in Source units. One undo step. |
| `model_select` | `rule`, `value`, `add` | Selects vertices: `mesh` (mesh number), `above` or `below` (a height), `grow`, `clear`, `loop` or `ring` (through the edge between the first two selected vertices). Returns the count. |
| `model_move_selection` | `x`, `y`, `z`, `scale` (1) | Moves and scales the selected vertices about their center. |
| `model_delete_faces` | | Deletes the faces whose three corners are all selected. |
| `model_bind_vertices` | `bone` | Binds the selected vertices fully to a bone, adding it to the mesh's remapping table when needed. |
| `model_bone_weights` | `limit` (40) | Vertex count and summed weight per bone, largest first. |
| `model_ik` | `bone`, `x`, `y`, `z`, `mode` (`two_bone`), `chain`, `attachment` | Two-bone IK, `look_at`, or `aim` (a chain of bones turned until the axis from an attachment points at the target) toward a target, shown on the skinned mesh. |
| `model_graph` | `path` | Opens a `.vnmgraph`, evaluates it and plays the clip it reaches. Returns the parameters and the active node chain. |
| `model_graph_set` | `parameter`, `value` | Sets a graph parameter, evaluates again and plays the new clip. |
| `model_clip_rotate` | `bone`, `x`, `y`, `z`, `degrees` | Rotates a bone about an axis on every frame of the playing game clip. |
| `model_clip_save` | `folder` | Saves the playing clip as `.vnmclip_c` and compares every frame after a reload. |
| `model_transform_physics` | `row`, `x`, `y`, `z`, `scale` (1) | Moves and scales a physics part: hulls with their planes, spheres and capsules. |
| `model_buffers` | | Every vertex and index buffer with count, stride, compression, stored size and the size of Kiln's meshopt encoding, each checked to decode back exactly. |
| `model_rename_bone` | `bone`, `name` | Renames a bone in every block that names it, recomputing physics name hashes. |
| `model_add_bone` | `name`, `parent`, `x`, `y`, `z`, `rx`, `ry`, `rz` | Adds a bone under a parent at a local offset and rotation (degrees). |
| `model_reparent_bone` | `bone`, `parent` | Moves a bone under a new parent, keeping its world pose. |
| `model_remove_bone` | `bone` | Removes a bone nothing uses; says what blocks it otherwise. |
| `model_bind_pose` | `bone`, `x`, `y`, `z`, `rx`, `ry`, `rz` | Sets a bone's bind pose and updates the inverse bind matrices below it. |
| `model_attachment` | `name`, `bone`, `x`, `y`, `z` | Adds an attachment on a bone, or moves an existing one. |
| `model_export_gltf` | `path` | Writes the open model as `.glb`: LOD 0, skin, bone names, animations. |
| `model_import_gltf` | `path` | Reads a `.glb` with the model's vertices and takes its positions, as one undo step. |
| `model_key` | `bone`, `frame`, `rx`, `ry`, `rz`, `tx`, `ty`, `tz`, `op` (`set`) | Keys a bone's rotation and translation on the playing game clip, or clears keys (`op` = `clear`). |
| `model_keys` | | The keyed bones and their key frames. |
| `model_diff` | | Every field and raw block that differs from the model as it was opened. |
| `model_checks` | | Problems in the open model: missing bones, uneven weights, empty hitboxes, missing materials, broken joints. |
| `model_autosave` | `op` (save or restore), `path` | Writes the model as an autosave now, or reopens one at its game path. |
| `model_ab` | `op` (mark, swap or clear) | A/B compare between the model and a marked state, each with its own undo history. |
| `model_export_file` | `path` | Exports the model as `.glb`, `.obj` (Y-up) or `.smd` (Source axes, skeleton and weights). |
| `model_import_file` | `path` | Imports vertex positions from a `.glb`, `.obj` or `.smd` as one undo step. `model_export_file` also writes `.dmx`. |
| `model_new` | `template` (prop, character, weapon, knife, chicken, hostage), `path` | Opens the template's game model and forks it to the new game path. |
| `model_preset` | `op` (save or apply), `path` | Saves the model's hitboxes, attachments and joint limits as a preset file, or applies one as one undo step. |
| `model_decimate` | `keep`, `mesh` | Quadric decimation to the share of triangles, seams and open edges locked; reports the error in units. |
| `model_subdivide` | `mesh`, `call`, `levels` | Loop subdivision of one draw call, one to three levels; seams welded, open edges kept as creases, UVs and skin weights interpolated, normals recomputed. |
| `model_sculpt` | `brush`, `points`, `radius`, `strength`, `mirror`, `delta`, `subtract`, `mesh`, `call` | One sculpt stroke: draw, clay, inflate, blob, smooth, flatten, scrape, pinch, crease, grab or layer, on front faces with a smooth falloff; seams welded, normals recomputed. |
| `model_view` | `mode` | Viewport mode: lit, albedo, normals, uv, clay or wireframe. |
| `model_geometry` | `op`, `amount`, `depth` | Extrude, inset, bevel (`segments` above 1 rounds it), split, weld or merge, mirror, bridge, flip, normals, loopcut (amount = cuts), fill (closes holes bordering the selection), knife (amount = offset, depth = axis), gridfill (amount = columns), poke, collapse, dissolve, connect, spin, rip, sharp, slide, refine, coarsen (amount = shortest edge kept; collapses that would fold or open the surface are skipped), degenerate (amount = shortest edge kept), symmetrize (rebuild one half as a mirror; amount 0 to 5 picks the axis and side) or snapsymmetry (move vertices onto their mirror partners) on the selected vertices as one undo step; new vertices get recomputed normals and become the selection. |
| `model_brush` | `bone`, `vertex`, `radius`, `strength`, `subtract` | One weight brush dab around a vertex with a smooth falloff, as one undo step. |
| `model_import_mesh` | `path`, `mesh`, `call`, `skeleton` | Imports new geometry from a `.glb`, `.obj`, `.smd` or `.dmx` into a draw call, adding the file's missing bones. |
| `model_physics_mesh` | `row`, `from` | Rebuilds a physics mesh's tree, or builds the mesh from the selected faces. |
| `model_root_motion` | `op` (report, scale, offset, flatten), `x`, `y`, `z` | Reports or edits the game clip's root motion, recomputing delta and velocities. |
| `model_events` | `op` (list, add, move, remove), `index`, `id`, `start`, `duration` | Lists or edits the game clip's events; times are fractions of the clip. |
| `model_clip_file` | `op` (export, import), `path`, `folder` | Exports the game clip as an SMD, glTF (`.glb`) or DMX animation, or imports one by bone name into a new `.vnmclip_c`; on a model with no clip playing the clip goes onto a skeleton Kiln writes for the model. |
| `model_uv` | `op` (show, unwrap, move, off), `mesh`, `call`, `margin`, `method` (box or angle), `du`, `dv`, `scale`, `turn` | UV pane; box-projection or angle-based unwrap with split seams; moving the selected UVs and shelf packing. |
| `model_graph_edit` | `op` (fields, text, set, resource, save), `node`, `field`, `value`, `index`, `folder` | Lists and edits graph node fields, prints a node as KV3, swaps clips, and saves `.vnmgraph_c`. |
| `model_curve` | `bone`, `op` (report, set, show, off), `frame`, `channel`, `degrees` | Reports a bone's rotation curves, keys one channel, or opens and closes the curve pane. |
| `model_onion` | `step`, `count` | Onion skin: ghost poses step frames apart, count each way; step 0 turns it off. |
| `model_companion` | `op` (add, list or clear), `path`, `attach` | Shows other models with the open one, following its bones by name or riding on one bone. |
| `model_viewmodel` | `action`, `extra` | With a weapon path, opens the first-person arms with the weapon and a glove; with fire, reload, draw, inspect or idle, plays that viewmodel clip, fire with a muzzle flash. |
| `model_render` | `path`, `width`, `height`, `samples`, `bounces`, `frames`, `first`, `step`, `yaw`, `pitch`, `zoom`, `turn`, `field`, `exposure`, `theme`, `animate`, `finishes`, `camera`, `cameras`, `lights` (studio, scene or both) | Renders the model and scene objects with Kiln's path tracer: one PNG, numbered PNGs, or an MP4 turntable, clip or camera path through the named `cameras`. |
| `model_body` | `spec`, `mesh`, `call`, `only`, `margin` | Builds a skinned body mesh from shapes on the skeleton, imports it into a draw call and unwraps its UVs. |
| `model_paint` | `spec`, `mesh`, `call`, `size`, `fresh` | Paints a draw call's texture in 3D with fills, bone regions, shapes, projected decals, patterns, grime and baked occlusion. |
| `model_blend_clip` | `path`, `weight`, `mode` (override, additive), `mask`, `folder` | Blends or layers another clip of the same skeleton into the game clip, optionally on one bone's subtree, and bakes it. |
| `model_save_vpk` | `path` | Packs the model, and the edited game clip, into a VPK at their game paths. |
| `model_export_vmdl` | `folder` | Writes the model as ModelDoc-style `.vmdl` source with its mesh and animations in a `.glb` beside it. |
| `model_fork` | `path` | Gives the open model a new game path, so saves never touch the original. |
| `model_turntable` | `path`, `frames` (72) | Turns the camera once around the model and writes 640×360 PNG frames to a folder or an `.mp4`. |
| `model_camera` | `mode`, `fov` (68), `x`, `y`, `z` | Switches the viewport to the viewmodel camera at the given eye point, or back to the orbit camera. |
| `model_new_clip` | `frames`, `fps` (30) | Starts a new clip for the model's skeleton in the reference pose, ready for keys. With no game clip playing, Kiln writes its own `.vnmskel_c` for the model's bones and a `.vnmclip_c` on it, so no archive is needed. |
| `model_retarget` | `template`, `folder` | Bakes the playing game clip onto the skeleton of the template clip and writes it as a new `.vnmclip_c`. |
| `model_joints` | | Every physics joint with its bones, limits and anchor. |
| `model_joint` | `op`, `index`, `body1`, `body2`, `swing`, `twist_min`, `twist_max` | `limits`, `add` or `remove` a physics joint; angles in degrees. |
| `model_ragdoll` | `seconds` (2) | Simulates the joints as a ragdoll and poses the skinned mesh with the result. |
| `model_hull` | `row`, `from` (`part`) | Rebuilds a physics part's hulls with Kiln's quickhull, or replaces its first hull with the hull of the selected vertices (`from` = `selection`). |
| `model_weights` | `op`, `bone`, `amount` (0.25), `mesh` (0) | Edits the selected vertices' weights: `add`, `subtract`, `set`, `smooth`, `normalize`, `mirror`, `auto`, `transfer` or `heat` (bone heat diffusion over the surface). |


### Modeling tools added in Kiln

| Tool | Does |
| --- | --- |
| `model_remesh` | Voxel-remesh one draw call as one undo step into an even, closed, manifold surface: the call is turned into a signed distance field on a grid (inside decided by six ray-crossing votes per grid corner, so overlapping shells merge and small holes are bridged), meshed with surface nets and every vertex projected exactly onto the nearest original triangle. |
| `model_boolean` | Combines a draw call with another call in the same vertex buffer, or a sphere or box, by union, subtract or intersect into one closed surface as one undo step; vertices on a shape lie exactly on it and attributes come from the nearest original triangle. |
| `model_new_empty` | Starts a model from nothing: a box, sphere, cylinder, plane, cone or torus in a `.vmdl_c` that Kiln writes block by block, with no archive or template. |
| `model_import_new` | Turns a `.fbx`, `.glb`, `.gltf`, `.obj`, `.smd`, `.dmx`, `.stl`, `.ply`, `.dae`, `.usda`, `.usdc`, `.usdz` or `.abc` file into a new model written from nothing. |
| `model_scene_node` | Scene hierarchy (`op`, `name`, `value`): `list`, `pick`, `place`, `parent`, `unparent`, `hide`, `show`, `lock`, `unlock`, `collection`, `rename`, `duplicate`, `instance`, `remove`, `look`, `empty`, `join` and `separate`. `pick` with `value` add adds the item to the picks. |
| `model_scene_pick` | Several picked scene items (`op`, `names`, `at`, `add`): `list`, `set` (the last named is active), `add`, `remove`, `clear`, and `click`, which clicks the viewport at `at` (fractions across and down) like a mouse click, Shift+click with `add`. While an object is open for editing, `click` picks its vertices, edges or faces by the select mode. |
| `model_modifier` | Modifier stack on a scene object (`op`, `object`, `kind`, `values`, `target`, `index`): `kinds`, `list`, `add`, `set`, `enable`, `disable`, `up`, `down`, `remove`, `apply` and `clear`. |
| `model_overlay` | Turns the floor grid, bones, hitboxes or physics overlay on, off or over (`name`, `value`); with no name, lists them. |
| `model_starter` | Starts a `biped`, `quadruped` or lit `scene` from nothing, with a skeleton and skinned body where it has one, a PBR material, two scene cameras and a key light. Works with no model open. |
| `model_bake` | Bakes a tangent-space normal map and an occlusion map from another draw call or a mesh file onto a draw call's UVs, on every core; can write PNGs and a `.vmat` and point the draw call at it. `mode` = `cage` or `nearest`. |
| `model_material_compile` | Compiles a game material with Kiln's own writers: `color` (a `.png` or `.jpg`, sized to a power of two up to `size`, default 2048) becomes a BC7 sRGB `.vtex_c`, and `material` (a game path ending in `.vmat`) is written as a `.vmat_c` from `template` (a game material in the open archive, default the black hardknuckle glove leather) with the new color, the game's flat normal and white occlusion. Both land under `folder` at their game paths. With `mesh` and `call`, that draw call uses the new material as one undo step. `textures` (`slot=file.png;...`, or a game `.vtex` path) replaces any texture slot, `values` (`name=number` or four numbers) sets settings, and `dynamic` (`name=hex bytes`) replaces a setting's expression code; see the models guide under Game materials. |
| `model_multires` | `op` = `add` (keep levels up to 4), `level` (switch, one undo step), `bake` (top level down onto level 0) or `clear`. |
| `model_quad_remesh` | Rebuilds a draw call as quads that follow a smoothed curvature cross field, every vertex on the original surface, attributes carried over. |
| `model_shrinkwrap` | Moves a draw call's vertices onto another draw call or a mesh file, optionally offset along its normal. |
| `model_select_mode` | Sets vertex, edge or face selection; the current selection is filtered at once and later box and rule selections follow the mode. |
| `model_gizmo` | Shows the move, rotate or scale gizmo on the selection in the viewport, or hides it. `space` = global or local, `pivot` = median, bounds, origin, cursor or each (each picked scene item about its own origin, each connected piece of the selection about its own middle), `step` sets the Shift snap for moves, and `axis` with `amount` applies an exact move (units), turn (degrees) or scale (times). |
| `model_workspace` | Switches the workspace. Each workspace keeps its own panels, camera, selection mode, gizmo and shading. |
| `model_project` | `op` = `save` or `open` a `.kiln` project at `path`: the model, painted canvases, materials, cameras, lights, objects and the open clip. Works with no model open. |
| `model_material` | `op` = `set`, `list` or `clear`; `set` takes `match`, `color`, `roughness`, `metallic`, `sheen` and `emission` for every material whose name contains the match, plus `transmission`, `ior`, `clearcoat`, `clearcoat_roughness`, `anisotropy`, `volume`, `volume_color`, `subsurface`, `subsurface_color` and `subsurface_radius` (above 0, light is walked through the inside of the object instead of wrapped around its surface), `subsurface_spread` (r g b share of the radius each color travels) and `priority` (nesting priority for glass and liquids that overlap or touch). |
| `model_scene_camera` | `op` = `add`, `move`, `remove`, `list` or `clear` a named camera with `eye`, `target` and `field`. |
| `model_scene_light` | `op` = `add`, `move`, `remove`, `list` or `clear` a named area light with `position`, `target`, `color`, `power` and `size`. |
| `model_scene_object` | `op` = `add`, `move`, `remove`, `list` or `clear` a named mesh file placed with `position`, `turn` (degrees), `scale`, `color` and `roughness`. |
| `model_simulate` | `op` = `list`, `kinds`, `set`, `field`, `bake`, `frame`, `play`, `stop` or `clear`. `set` gives an object rigid, passive, cloth, soft, particles, hair, fluid or smoke physics with `values` in the kind's order; `field` turns an empty into wind, vortex, attract or turbulence; `bake` runs every simulation for `number` frames. |
| `model_render_queue` | `op` = `list`, `cancel`, `remove` (a waiting job by `index`), `clear` or `wait` on the background render queue that `model_render` with `queue` fills. |
| `model_script` | Runs script lines in `text`, one command per line, the same words the console (Shift+F4) and capture scripts take, and returns what each line reported. Scripts can hold `set` values, `if` / `elif` / `else`, `repeat` and `while` blocks, and functions ([language](../addons/README.md)). |
| `model_sculpt_options` | Sets the `brush`, `alpha` (or `alpha_image` with a .png or .jpg path), stroke `method`, `symmetry` axes, `face_set_only`, the `face_set` to paint and `dyntopo` (detail added while the stroke goes on) with its `detail`; `mask` runs clear, fill, invert, selection, next_set or clear_sets. |
| `model_scene_animate` | Keys, curve extension, noise, drivers, constraints, shape keys, actions, NLA strips, markers and playback for scene items, and `selectkeys` (keys of `name`/`property` inside `values` frame low, frame high, value low, value high; `number` 1 adds), `movekeys` (`values` frames and value) and `deletekeys` for picked keys. `op` names the action; `name`, `property`, `values` and `number` carry its inputs. `op` = `help` lists them. |
| `model_generate` | `op` = `kinds`, `add`, `set`, `point`, `bezier` or `convert`. Makes curve, nurbs, text, metaball or ocean objects (`kind`) from `values` in the kind's order and control `points`, or from empties named in `source` (the lettering for text). `convert` freezes one into a plain mesh. `point` moves one control point (`values`: number then x y z). |
| `model_library` | `op` = `list`, `append`, `link`, `append_collection`, `link_collection`, `reload` or `local`. Reads another `.kiln` at `path`: list its items with their tags and its collections, append objects, lights, cameras, empties and materials (all, or the comma list in `names`), or link objects, lights, cameras and empties that keep following the file. The collection ops take collection names in `names`. `reload` reads linked items again; `local` makes the linked items in `names` ordinary ones. |
| `model_assets` | Lists every object, light, camera, empty, material and collection saved in the `.kiln` projects of `folder`, with what each is, its tags and which project holds it; `query` (words, or `#tag` for one tag) and `kind` narrow the list. The same list the asset browser (Shift+F1) shows. |
| `model_asset_tags` | `op` = `list` (default), `add`, `remove`, `set` or `clear`; `name` an object, light, camera, empty or material match text (default the picked item); `tags` a comma list. Tags save with the project and drive the asset browser's tag chips. |
| `model_cursor` | `op` = `get`, `set` (`values` x y z), `origin`, `selection` (cursor to the selection or picked item), `bring` (the selection or picked item to the cursor), `show` or `hide`. The gizmo uses it as a pivot with `model_gizmo pivot=cursor`. |
| `model_edge_weights` | `op` = `list`, `sharp` (edges sharper than `angle`), `all`, `edges` (six numbers per edge), `selected` (the edges clicked while the object is open for editing) or `clear`, on the scene object `name`, with `kind` crease or bevel and `value` from 0 to 1. Subdivision reads crease weights; bevel with weights 1 reads bevel weights. |
| `model_pose_library` | `op` = `list`, `save` (the current or rest pose under `name`), `apply` (mixed by `blend`, 0 to 1), `remove` or `rest`. Poses match bones by name and are saved with the project. |
| `model_bone_constraints` | `op` = `kinds`, `list`, `add`, `set`, `enable`, `disable`, `remove` or `clear`. Adds copy_location, copy_rotation, track_to (aims and keeps the bone from rolling), damped_track (aims by the shortest turn), stretch_to, limit_location (`values` min x y z max x y z), limit_rotation (`values` the widest angle in degrees from the parent's direction, or six numbers min x, max x, min y, max y, min z, max z for each axis), child_of, ik (with an optional `pole`) or spline_ik (`target` a curve object, `values` how many bones of the chain to lay along it, 1 to stretch the chain over the whole curve, and the twist in degrees at the root and the tip) on `bone`, aimed at a bone or scene item `target`, with `influence`. Worked out every frame, parents first. |
| `model_material_slots` | `op` = `list`, `add`, `set`, `remove`, `assign` or `clear` on the scene object `name`. Slots have a `color` (r g b or hex), `roughness` and `metallic`; `assign` gives `slot` the faces matching `rule`: all, up, down, sides, facing x y z [angle], above or below axis value, or selected (the faces clicked while the object is open for editing). |
| `model_edit_object` | `op` = `begin` (with `name`), `done`, `cancel` or `state`. Opens a scene object's mesh for editing with every model tool, then puts it back. The model stays drawn meanwhile. |
| `model_pencil` | Grease pencil. `op` = `on`, `off`, `toggle`, `set` (`layer`, `color`, `thickness`), `keyed`, `unkeyed`, `draw` (`points` x y z, ...), `fill` (with `index`: that stroke becomes a filled shape or a line again; without: new strokes are filled), `surface` (viewport strokes land on the surface of the model or a scene object, on or off), `fill_style` (`layer` = `flat`, `linear`, `radial` or `picture`; `color` the second gradient color; `points` the angle in degrees for linear or the .png/.jpg path for picture; with `index` for that stroke, without for new strokes), `eraser` (the viewport eraser on or off), `rub` (`points` one x y z, `thickness` the radius: removes stroke points there and splits the strokes), `list`, `erase` (`index`), `clear` (a `layer` or all) or `convert` (strokes shown now into a mesh object). |
| `model_compositor` | The node graph every render passes through. `op` = `kinds`, `list`, `show`, `hide`, `toggle`, `add` (`kind`, `x`, `y`, `values`), `set` (`node`, `values`), `move`, `link` (`node` into `target`'s `socket`), `unlink`, `remove`, `reset` or `sequence` (`from` a folder of saved .png, .jpg or .exr frames, `to` the folder to write into, default `composited` inside `from`). Kinds include `key` and `spill`. |
| `model_shader` | Shader nodes for a material, run by the path tracer at every hit. `material` picks it by match text (made if new); `op` = `kinds`, `materials`, `list`, `show`, `hide`, `toggle`, `preset` (`kind` = marble, checker, rust, rim or hammered), `add`, `set`, `move`, `link`, `unlink`, `remove`, `reset`, `clear` or `image` (`values` = the path of a .png or .jpg; with `node` an image node, it becomes the picture that node's picture number names, otherwise picture `socket`, default 0; a material holds up to eight pictures and each image node shows one). |
| `model_paint_brush` | Texture brushes on the model's first painted material. `op` = `on`, `off`, `toggle`, `set` (`mode` draw, erase, soften, smear, clone or stencil; `color`, `radius`, `strength`, `hardness`, `clone` x y), `dab` (`at` x y z on the model or object, or u v), `object` (`at` a scene object: paint its own texture), `model` (back to the model), `lift`, `stencil_clear`, `stencil_invert`, `stencil_image` (`at` a .png), `modes` or `state`. |
| `model_scene_history` | The joint undo history of scene changes and model edits. `op` = `list`, `undo`, `redo` or `clear`; `model_undo` and `model_redo` step through both. |
| `model_uv_edit` | UV tools on the selected vertices. `op` = `align_u`, `align_v`, `stitch`, `pin`, `unpin` or `pins`; pinned charts keep their place through the next unwrap. |
| `model_addons` | Add-ons from `.addon` files. `op` = `list`, `folder` (`folder`), `reload`, `run` (`name`, `values` as key=value inputs), `enable` or `disable`. |
| `model_geometry_nodes` | Geometry nodes that build a scene object's mesh before its modifiers. `name` picks the object; `op` = `kinds`, `list`, `show`, `hide`, `toggle`, `add`, `set`, `move`, `link`, `unlink`, `remove`, `preset` (`kind` = scatter, rocky, beads, terrain or sparse; the last two use field nodes), `reset`, `apply` or `clear`. |
| `model_sequencer` | The video sequencer. `op` = `list`, `kinds`, `show`, `hide`, `toggle`, `size` (`values` w h fps), `add` (`kind` image, sequence, color, sound, text or video; `path` a file, or the words of a text strip; `channel`, `start`, `length`, `values` color), `set` (`index`, `values` opacity fade_in fade_out blend offset, `length`), `place` (`values` x y scale wipe turn: where and how large the strip sits on the picture, whether its fades are a wipe across or down, and how many degrees it is turned), `crop` (`values` left top right bottom, each a fraction of the strip up to 0.49), `font` (text strips: `path` a .ttf file, empty for the built-in capitals; `values` the height in percent of the picture), `volume` (video strips: `values` the level of the video's own sound, 0 for off), `move`, `mute`, `unmute`, `remove`, `clear`, `frame` or `render` (`path` .mp4 or .png with #). |
| `model_mesh_modifiers` | The model's own live modifier stack. `op` = `kinds`, `list`, `add` (`kind`, `values`), `set` (`index`, `values`), `enable`, `disable`, `remove`, `apply` (write the stack that is on into the model's mesh as one undo step) or `clear`. |
| `model_environment` | The render environment from an equirectangular .hdr. `op` = `state`, `load` (`path`), `set` (`strength`, `turn` degrees, `shown` on/off, `studio` on/off) or `clear`. |
| `model_vertex_colors` | Vertex colors on the open model. `op` = `state`, `set` (`color` hex or r g b, `radius`, `strength`), `on`, `off`, `toggle` (viewport vertex paint), `fill` (selected or all), `paint` (`at` x y z, Z up) or `clear`. |
| `model_curve_text` | `op` = `state` (default), `profile` (`value` round, square, star, diamond, gear, half or a profile curve's name; for curves), `follow` (`value` a curve for a text object to stand on, empty to straighten) or `fonts` (`value` font files separated by `\|`, `letters` one digit per letter: 0 interface font, 1 to 9 from the list). `name` defaults to the picked object. |
| `model_retopo` | `op` = `state` (default), `draw` (viewport drawing on `target`, default the picked object, into `object`, default `<target>_retopo`; `value` merge distance), `off`, `face` (`points` three or four `x y z` corners), `point` or `triangle` (one point like a click), `back`, `clear_points`, `relax` (`value` rounds, default 10) or `snap` (`value` lift above the surface). |
| `model_view_layer` | `op` = `list` (default), `add` (`name`, `collections` it hides), `use` (`name`, `all` shows everything), `exclude` or `include` (`collections` in `name`, default the current layer) or `remove`. |
| `model_render_layers` | Renders each view layer with the render panel's settings; `path` is the output file (the layer's name goes before the extension), `layers` limits it to some layers. |
| `model_library_override` | `op` = `override` (default) or `clear`; `name` a linked object (default the picked one); `parts` = color, materials, modifiers, simulation, shapes or all. |
| `model_pencil_modifier` | `op` = `list` (default), `kinds`, `add` (`kind`, `layer`, `values`), `set` (`values`, `layer`), `on`, `off`, `toggle`, `up`, `down` or `remove`; `index` from list, default the picked one. Kinds: smooth, subdivide, simplify, noise, thickness, tint, offset, array, mirror, build, and the effects shadow, glow, outline. |
| `model_line_art` | `op` = `state` (default), `on`, `off`, `toggle`, `paper` (flip a pure drawing on white) or `set` (`kinds` silhouette, crease, border or all; `values` thickness, crease angle, paper, depth gap; `color` the ink). Applies to every render. |
| `model_light_link` | `op` = `state` (default), `only`, `except` or `clear`; `light` a scene light (default the picked one); `objects` names separated by commas, plus `model` and `floor`. |
| `model_holdout` | `op` = `state` (default), `holdout`, `catcher` or `normal`; `name` a scene object (default the picked one). |
| `model_light_paths` | `op` = `state` (default), `caustics` or `transparent`; `value` on or off, empty flips it. `model_render` also takes `caustics=true` and `transparent=true`. |
| `model_live_trace` | `op` = `state` (default), `on`, `off`, `toggle`, `samples` (`value` 1 to 1024) or `scale` (`value` 0.1 to 1 of the viewport's pixels). |
| `model_udim` | `op` = `state` (default), `tiles`, `new` (`value` tile size), `load` (`pattern` with `<UDIM>` or 1001), `save`, `move` (`value` a tile number, for the selected vertices), `spread` (one UV island per tile) or `clear`; `material` defaults to the first draw call's. |
| `model_auto_rig` | `op` = `state` (default, lists where the joints would go), `auto`, `biped`, `quadruped`, `build` (with `body` = auto, biped or quadruped) or `remove`; `controls` = 1 (default) adds the control empties and IK constraints, 0 leaves only the skinned bones. |
| `model_gpu_trace` | Path tracing on the graphics card (Direct3D 11 compute on Windows, Vulkan, or OpenGL 4.3 compute where there is no Vulkan driver, through the `kiln-gpu` helper on Linux). `op` = `state` (default: the device, and why the last picture used the processor if it did), `on`, `off` or `toggle`. `model_render` also takes `gpu` = true or false. |
| `model_track_camera` | Camera tracking on footage: an AVI (Motion-JPEG or uncompressed), an MP4/MOV with baseline H.264, or a numbered PNG or JPEG sequence. `op` = `state` (default), `load` (`text` = the video's or first frame's path), `mask` (`text` = left top right bottom from 0 to 1, or `clear`), `detect` and `track` (`value` = feature count, default 160), `solve` (`value` = focal length in mm, default 35), `apply` (keyed `tracked_camera` and marker empties), `view` (`value` 1 or 0, none flips), `frame` (`value` = footage frame) or `clear`. |
| `model_realtime` | The real-time render engine. `op` = `state` (default), `on`, `off`, `toggle` (the viewport), `render` (`value` 1 uses it for renders, 0 the path tracer), `samples` (`value` 1 to 16 shadow samples a frame), or `reflections`, `occlusion`, `bloom`, `shadows`, `probes` (`value` 1 on, 0 off, none flips). |
| `model_source1` | Compile for Source 1 games. `op` = `state` (default, says what would be written) or `export`; `folder` = the game's content folder (the `garrysmod` or `tf` folder); `name` = the model name, default the open model's. Writes .mdl, .vvd, .vtx, .vmt and .vtf. |
| `model_alembic` | `op` = `state` (default, says what an export would hold), `export` or `import`; `file` = a path ending in `.abc`; `frames` = how many frames to sample on export (default: the scene range when anything is keyed, else the baked simulation's length). |
| `model_panes` | `op` = `toggle` (default), `show`, `hide`, `focus` (fold every side pane, or bring them back), `all` or `list`; `name` = outliner, inspector, history or timeline. |
| `model_hair` | Hair grooming. `op` = `state` (default), `comb` (`at` x y z, `direction` x y z, `radius`, `strength`), `cut` (`at`, `radius`), `reset`, `comb_brush` and `cut_brush` (brush in the viewport) or `off`. `name` defaults to the picked hair object. |
| `model_dynamic_paint` | Scene objects as brushes: steps the scene from `first` to `last` and blends `color` into every model vertex within `radius` of a brush's surface, `strength` per frame. `brushes` is a comma list, default the picked object. The result is the model's vertex colors. |
| `model_cloth` | Pinning and sewing for cloth. `op` = `state` (default), `pin` (`at` x y z in scene units or the 3D cursor, `radius` default 2), `clear` or `sew` (`sewing` distance; 0 turns it off). `name` defaults to the picked object; an object that is not cloth becomes cloth. |
| `model_fracture` | Breaks a scene object (`name`, default the picked one) into `pieces` (2 to 64) closed Voronoi pieces, each its own object centered on itself, with `gap` shrinking each piece toward its center and `rigid` (yes by default) making them rigid bodies; `seed` picks another pattern. The original is hidden. |
| `model_ocean` | An ocean surface that moves with the scene time. `op` = `state` (default), `add` (at the 3D cursor), `set` (`size`, `grid` 16 to 256, `wind` m/s, `choppiness`, `height` average wave height, `seed`) or `height` (water height at `x` `y` on the current frame). `name` picks the ocean, default the first. |
| `model_motion_paths` | Motion paths and onion ghosts. `op` = `state` (default), `on`, `off`, `toggle` (paths of every moving object, light, camera and empty, sampled every `every` frames, with a large mark on keyed frames) or `ghosts` (`count` each way and `step` frames apart, scene objects as boxes and pencil frames as strokes; 0 hides them). |
| `model_timeline_sound` | A sound on the scene timeline. `op` = `state` (default), `load` (`path` to a .wav, .mp3 or .vsnd_c, `start` frame), `start` (move it), `volume` (0 to 4), `mute`, `unmute` or `clear`. It plays with the scene, scrubs from the ruler, is mixed into .mp4 renders and saves with the project. |
| `model_undo_history` | The undo history, which has no length limit and is saved inside .kiln projects. `op` = `state` (default; step counts and memory), `keep` or `on`, `off` (whether projects carry it) or `forget` (drop every step, model and scene unchanged). |
| `model_send_to_game` | One-step send into a game or engine. `game` = `cs2` (compiled .vmdl_c and edited clip into `game/csgo_addons/<addon>`, ModelDoc source into `content/csgo_addons/<addon>`, missing materials listed; the install is found from the open pak01_dir.vpk when `folder` is empty), `godot` (.glb in meters under `models/kiln`), `unity` (.fbx under `Assets/Kiln`), `unreal` (.fbx under `Content/Kiln`), `roblox` (.fbx, checked against the 20,000-triangle limit), or `gmod` and `tf2` (a compiled Source 1 model under the install's `garrysmod` or `tf` folder). `folder` is the install or project folder and is checked to be that kind of project; `addon` names the CS2 addon. |
| `model_here` | What can I do here? `op` = `list` (default; what is picked, one line on it, and each fitting action with its shortcut and id; `place` lists another place such as `bone` or `material`), `show`, `hide` or `toggle` (the panel at the top of the inspector). |
| `model_paint_layers` | Paint layers on the texture being painted. `op` = `list`, `add` (`name`), `pick` (`index`, -1 for the bottom), `opacity` (`index`, `value` 0 to 1), `show`, `hide`, `remove` (`index`, default the picked layer) or `merge`. |
| `model_transform_selection` | Moves, turns (degrees about x, y, z) and scales the selection about its center as one undo step, with an optional proportional falloff radius and a grid snap for the move. |