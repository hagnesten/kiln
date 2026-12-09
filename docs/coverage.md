# Coverage against Blender

Every item of the goal, where it lives in Kiln, and how it is checked. "Done" means it works, is reachable from a menu, the finder and an inspector panel, has its own `model_` tool and script command, a self-test, and a picture in the [README](../README.md). "Partial" says what is missing; the [roadmap](roadmap.md) has the detail.

## Learnable UI

| Item | State | Where |
|---|---|---|
| Command finder in plain words, forms, inline results, suggestions | Done | Ctrl+K, F3, title-bar search; [learning](learning/README.md) |
| Menus per workspace with shortcuts | Done | Menu bar of every workspace |
| Inspector property panels | Done | Right column for every picked item |
| Adjust Last Operation | Done | Bottom-left after any model edit; [learning](learning/README.md) |
| Tips, status hints, empty-view prompts | Done | Every control, status bar |
| Searchable shortcuts tab with rebinding | Done | F1; click a shortcut and press keys |
| Skippable first-run tour | Done | Help > Take the tour |
| Recent commands and favourites (pins) | Done | Finder with nothing typed; pin icon on a command |

## Objects

| Item | State | Where |
|---|---|---|
| Objects, transforms, parenting, collections, hide, lock, outliner | Done | Scene outliner, `model_scene_node` |
| Meshes, cameras, lights, empties | Done | Add menu, `model_scene_object`, `model_scene_camera`, `model_scene_light` |
| Gizmo with snapping, pivots, local and global axes | Done | Viewport, `model_gizmo`, `model_cursor` |
| Instancing, linked duplicates, join, separate | Done | Object menu, `model_scene_node` |
| Camera and light gizmos, look through camera | Done | Object menu, `model_scene_camera` |

## Modeling

| Item | State | Where |
|---|---|---|
| Live modifiers on scene objects (19 kinds) | Done | Inspector, `model_modifier` |
| Live modifiers on the model itself | Partial: first level of detail, bind pose | Inspector on a picked mesh, `model_mesh_modifiers` |
| Edit tools (spin, slide, dissolve, collapse, rip, poke, connect, marks, weights, select tools) | Done | Mesh and Select menus, `model_geometry`, `model_select`, `model_edge_weights` |
| Numeric input | Done | Fields in every panel, Adjust Last Operation |
| Curves, NURBS surfaces, text, metaballs | Done | Add menu, `model_generate`; points drag in the viewport |
| Bezier curves with tangent handles | Done | Add menu, `model_generate` op bezier; handles drag in the viewport |
| Lattices | Done | Lattice modifier |
| Geometry nodes | Partial: no attribute fields | Inspector button, `model_geometry_nodes` |

## Materials

| Item | State | Where |
|---|---|---|
| Node shader editor (textures, noise, voronoi, ramps, bump, mapping) | Done | Material inspector, `model_shader` |
| Glass, subsurface wrap, clearcoat, anisotropy | Done | `model_material` |
| Volumes inside objects | Done | `model_material` volume |
| Material slots per face | Done | Object inspector, `model_material_slots` |
| Real-time PBR viewport | Done | Lit view shows Material panel values |
| HDRI lighting | Partial: renders only | Render panel, `model_environment` |

## Texturing

| Item | State | Where |
|---|---|---|
| Brush painting in 3D and 2D | Done | UV menu, `model_paint_brush`; Paint flat in the UV pane |
| Stencils | Done | Stencil brush mode, Stencil image in the paint panel |
| Clone and smear | Done | Brush modes |
| Paint layers | Partial: flattened when the project is saved; layer edits are not undo steps | Layers list in the paint panel, UV menu, `model_paint_layers` |
| Vertex colours | Missing | The viewport's vertex format has no colour yet |
| UV seams, pin, stitch, align, smart and box projections | Done | UV menu and pane, `model_uv`, `model_uv_edit` |
| Baking | Done | `model_bake` |

## Sculpting

| Item | State | Where |
|---|---|---|
| Dyntopo, masks, face sets | Done | Sculpt menu, `model_sculpt_options` |
| 22 brushes incl. snake hook, thumb, rotate, elastic, pose, boundary, cloth, multiplane, fill, mask | Done | Sculpt workspace, `model_sculpt` |
| Alphas, stroke methods, symmetry on every axis | Done | `model_sculpt_options` |

## Animation

| Item | State | Where |
|---|---|---|
| Bone constraints including IK with a pole | Done | Bone inspector, `model_bone_constraints` |
| Drivers, shape keys, NLA strips | Done | Object inspector shape keys and strips, `model_scene_animate` |
| Graph editor and dope sheet (interpolation, handles, markers) | Done | Timeline under the viewport |
| Pose library, heat weights, weight transfer | Done | `model_pose_library`, `model_weights` |
| Object, camera and light animation, follow path | Done | Animation menu, `model_scene_animate` |

## Simulation

| Item | State | Where |
|---|---|---|
| Rigid bodies, cloth, soft bodies, particles, hair, fluid, smoke, fire | Done | Simulate menu, object inspector, `model_simulate` |
| Force fields | Done | Simulate menu, empties' inspector |

## Rendering

| Item | State | Where |
|---|---|---|
| Depth of field, camera motion blur, fog | Done | Render panel, `model_render` |
| Object motion blur | Partial: scene objects, not the skeleton within a frame | Render panel shutter |
| Volumetrics | Done | Fog, smoke and fire, media inside objects |
| Point, spot, sun, area and disk lights | Done | `model_scene_light` |
| Passes and AOVs | Done | Render panel passes |
| Adaptive sampling, render region, queue with cancel | Done | Render panel, `model_render_queue` |
| GPU tracing | Missing | The tracer runs on every CPU core |
| PNG, EXR, JPG | Done | Render panel output |
| MP4 with audio | Done | Sequencer sound strips, `model_sequencer` |

## Compositing and video

| Item | State | Where |
|---|---|---|
| Compositor nodes | Done | Render menu, `model_compositor` |
| Video sequence editor | Done | Render menu, `model_sequencer` |

## Grease pencil

| Item | State | Where |
|---|---|---|
| 2D drawing and animation in 3D | Done | Add menu, `model_pencil` |

## Files

| Item | State | Where |
|---|---|---|
| STL, PLY, Collada, text USD | Done | File menu, `model_export_file`, `model_import_file` |
| Binary USD, Alembic | Missing | |
| Append and link from .kiln | Done | File menu, `model_library` |
| Asset browser | Done | Shift+F1, `model_assets` |

## Other

| Item | State | Where |
|---|---|---|
| Embedded scripting console | Done | Shift+F4, `model_script` |
| Add-on system | Done | Help menu, `model_addons`; [add-ons](addons/README.md) |
| Full undo history | Partial: new paint canvases, stencil strokes, sequencer edits and simulation bakes are not steps | Ctrl+Z, History panel, `model_scene_history` |