# Coverage against Blender

Every item of the goal, where it lives in Kiln, and how it is checked. "Done" means it works, is reachable from a menu, the finder and an inspector panel, has its own `model_` tool and script command, a self-test, and a picture in the [README](../README.md) or in [docs/models](models/README.md). No row is Partial or Missing. A row that says "Done" with a limit names the limit in the same row, and the [roadmap](roadmap.md) lists everything still open inside the done features.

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
| Recent commands and favorites (pins) | Done | Finder with nothing typed; pin icon on a command |
| Collapsing and reopening side panes | Done: a divider button collapses a side, a rail of icons at the window edge reopens each pane, focus folds them all | View menu, Ctrl+[, Ctrl+], Ctrl+Alt+], Ctrl+\, `model_panes`, `panes`; [learning](learning/README.md) |

## Objects

| Item | State | Where |
|---|---|---|
| Objects, transforms, parenting, collections, hide, lock, outliner | Done: click items in the viewport to pick them, Shift+click in the viewport or outliner to pick several | Scene outliner, viewport, `model_scene_node`, `model_scene_pick` |
| Meshes, cameras, lights, empties | Done | Add menu, `model_scene_object`, `model_scene_camera`, `model_scene_light` |
| Gizmo with snapping, pivots, local and global axes | Done: median, bounds, origin, cursor and each-origin pivots, on vertices and on several picked scene items | Viewport, `model_gizmo`, `model_cursor` |
| Instancing, linked duplicates, join, separate | Done | Object menu, `model_scene_node` |
| Camera and light gizmos, look through camera | Done | Object menu, `model_scene_camera` |

## Modeling

| Item | State | Where |
|---|---|---|
| Live modifiers on scene objects (19 kinds) | Done | Inspector, `model_modifier` |
| Live modifiers on the model itself | Done: live on every level of detail, and applied into the model's own mesh on request | Inspector on a picked mesh, `model_mesh_modifiers` |
| Edit tools (spin, slide, dissolve, collapse, rip, poke, connect, marks, weights, select tools) | Done | Mesh and Select menus, `model_geometry`, `model_select`, `model_edge_weights` |
| Numeric input | Done | Fields in every panel, Adjust Last Operation |
| Curves, NURBS surfaces, text, metaballs | Done | Add menu, `model_generate`; points drag in the viewport |
| Bezier curves with tangent handles | Done | Add menu, `model_generate` op bezier; handles drag in the viewport |
| Lattices | Done | Lattice modifier in the inspector's Modifiers panel, `model_modifier` |
| Geometry nodes with attribute fields | Done | Inspector button, `model_geometry_nodes` |
| Multiresolution sculpting with levels | Done | Mesh inspector Multires section (levels, add, bake, clear), `model_multires`; [models](models/README.md#multiresolution) |
| Retopology: quad remeshing | Done | Mesh inspector Retopology section, Mesh menu, `model_quad_remesh`, shrinkwrap |
| Retopology: snap-to-surface drawing | Done: clicks land on a reference surface and build quad strips into a new object, shared corners, relax and snap that keep it on the surface | Object menu, inspector Retopology, `model_retopo`, `retopo`; wire overlay in the viewport |
| Bevel profiles along curves, text on a curve, per-letter fonts | Done: built-in or drawn profiles swept with capped ends, letters standing on a curve's path, a font per letter | Add menu, curve and text inspector sections, `model_curve_text`, `curvetext` |
| Mesh cleanup: merge by distance, fill holes, degenerate dissolve, symmetrize | Done | Mesh menu, selection panel, `model_geometry` ops merge, fill, degenerate, symmetrize, snapsymmetry; [models](models/README.md#geometry) |
| Collections | Done | Outliner, `model_scene_node` op collection |
| View layers, library overrides | Done: named layers of hidden collections that switch the viewport, renders and simulations; linked objects keep chosen parts as edited while the rest follows the file | View menu, File menu, inspector View layers and Overrides, `model_view_layer`, `model_library_override`, `viewlayer`, `override` |

## Materials

| Item | State | Where |
|---|---|---|
| Node shader editor (textures, noise, voronoi, ramps, bump, mapping) | Done | Material inspector, `model_shader` |
| Glass, subsurface scattering (wrap or a random walk through the inside), clearcoat, anisotropy | Done | Material panel in the inspector (pick a material in the outline), `model_material` |
| Volumes inside objects, nested inside each other | Done | Material panel volume fields, `model_material` volume |
| Subsurface spread per color | Done: each color walks its own distance, on the processor and the graphics card | Material panel, `model_material` `subsurface_spread` |
| Index of refraction priorities for nested glass | Done: the higher priority fills shared space and light bends by the ratio of the two indices | Material panel, `model_material` `priority` |
| Several pictures per material | Done: up to eight, each image node picks one | Shader editor image node, `model_shader` `image` |
| Sampling bright suns in .hdr skies | Done on the processor tracer | Render panel environment, `model_environment` |
| Material slots per face | Done: by rule, or by clicking faces of an object open for editing | Object inspector, `model_material_slots` |
| Real-time PBR viewport | Done | Lit view shows Material panel values |
| HDRI lighting | Done | Render panel, `model_environment`; the Lit view uses it too |

## Texturing

| Item | State | Where |
|---|---|---|
| Brush painting in 3D and 2D | Done: on the model and on scene objects, each with its own texture | UV menu, `model_paint_brush`; Paint flat in the UV pane |
| Stencils | Done | Stencil brush mode, Stencil image in the paint panel |
| Clone and smear | Done | Brush modes in the texture paint panel, `model_texture_paint` |
| Paint layers | Done | Layers list in the paint panel, UV menu, `model_paint_layers` |
| Vertex colors | Done | UV menu Vertex paint, inspector panel, `model_vertex_colors` |
| UV seams, pin, stitch, align, smart and box projections | Done | UV menu and pane, `model_uv`, `model_uv_edit` |
| Baking | Done | Mesh inspector Bake section with file and folder pickers, `model_bake` |

## Sculpting

| Item | State | Where |
|---|---|---|
| Dyntopo (splits long edges and collapses short ones), masks, face sets | Done: dyntopo works during the stroke | Sculpt menu, `model_sculpt_options` |
| 22 brushes incl. snake hook, thumb, rotate, elastic, pose, boundary, cloth, multiplane, fill, mask | Done | Sculpt workspace, `model_sculpt` |
| Alphas, stroke methods, symmetry on every axis | Done: built-in alphas and picture alphas from .png or .jpg | Sculpt panel chips in the Sculpt workspace, Sculpt menu, `model_sculpt_options` |

## Animation

| Item | State | Where |
|---|---|---|
| Bone constraints including IK with a pole and spline IK | Done: limit rotation as a cone or per axis, spline IK keeping lengths or stretching, with twist from root to tip | Bone inspector, `model_bone_constraints` |
| Drivers, shape keys, NLA strips | Done | Object inspector shape keys and strips, `model_scene_animate` |
| Graph editor and dope sheet (interpolation, handles, markers) | Done: box select of keys, moving and removing them together | Timeline under the viewport |
| Pose library, heat weights, weight transfer | Done: pose thumbnails, heat weights from visible bones only | Pose library panel on a picked bone, weight buttons in the selection panel of the Weights workspace, `model_pose_library`, `model_weights` |
| Object, camera and light animation, follow path | Done | Animation menu, `model_scene_animate` |
| One-click auto-rig for humans and animals, with controls | Done | Rig > Auto-rig, `autorig`, `model_auto_rig`: a two-legged or four-legged skeleton placed from the mesh's shape, heat weights, IK controls with poles |
| Grease pencil modifiers and effects | Done: a per-layer stack of smooth, subdivide, simplify, noise, thickness, tint, offset, array, mirror and build, plus shadow, glow and outline effects, used by the viewport, renders and To mesh | Add menu, inspector Pencil modifiers and effects, `model_pencil_modifier`, `pencilmod` |
| Onion skin for skeletons | Done | Clock button in the viewport, `model_onion` |
| Motion paths, onion skin for scene objects and pencil frames | Done | View menu, Shift+Alt+P, inspector Motion paths and ghosts, `model_motion_paths`, `motionpaths` |
| Timeline that plays sound | Done: waveform under the ruler, plays in step with the scene, scrubs, goes into .mp4 renders, saved with the project; Windows plays through waveOut, Linux through the ALSA PCM device | Animation menu, inspector Timeline sound, `model_timeline_sound`, `timelinesound` |

## Simulation

| Item | State | Where |
|---|---|---|
| Rigid bodies, cloth, soft bodies, particles, hair, fluid, smoke, fire | Done | Simulate menu, object inspector, `model_simulate` |
| Force fields | Done | Simulate menu, empties' inspector |
| Ocean | Done: wind-spectrum waves with Kiln's own FFT, choppy crests, tiling, moving with the scene time | Add and Simulate menus, generator inspector, `model_ocean`, `model_generate` kind ocean, `ocean` |
| Fracture | Done: Voronoi cells clipped exactly from the mesh with capped cuts, closed pieces that keep the whole volume, as rigid bodies | Simulate menu, object inspector Fracture, `model_fracture`, `fracture` |
| Cloth sewing and pinning | Done: pin spheres hold vertices, sewing ties nearby open borders with springs that pull them together | Simulate menu, cloth inspector Pins and sewing, `model_cloth`, `cloth`; rings in the viewport |
| Collision with the true faces of passive objects | Done for cloth, particles, hair and fluid, with a cell grid over the faces and crossing checks so fast points cannot pass through | Passive objects, `model_simulate` |
| Cloth self-collision between points and faces | Done: points are kept off the cloth's own faces as well as off its other points | Cloth, `model_simulate` |
| Smoother fluid surface | Done: a finer grid, a blurred field and Taubin relaxation | Fluid, `model_simulate` |
| Dynamic paint | Done: moving scene objects paint the model's vertex colors along their path over the frame range | Simulate menu, object inspector Dynamic paint, `model_dynamic_paint`, `dynamicpaint` |
| Hair editing with combing and cutting brushes | Done: viewport comb and cut brushes, groom kept per strand and used by every bake | Simulate menu, hair inspector Grooming, `model_hair`, `hair` |

## VFX

| Item | State | Where |
|---|---|---|
| Camera tracking and solving from video, with masks | Done | View > Camera tracking, `trackcamera`, `model_track_camera`: feature detection, tracking, masks, the camera solve and a keyed scene camera. Footage: AVI (Motion-JPEG or uncompressed), MP4/MOV with baseline H.264, and PNG or JPEG sequences, all decoded by Kiln. Limit: H.264 with CABAC or B-frames, which most phones and cameras record, is refused with a reason and has to be converted first |

## Rendering

| Item | State | Where |
|---|---|---|
| Depth of field, camera motion blur, fog | Done | Render panel, `model_render` |
| Object motion blur | Done: scene objects and the skeleton of a rendered clip | Render panel shutter |
| Volumetrics | Done | Fog field in the render panel, smoke and fire in the Simulate panel, media inside objects in the Material panel |
| Point, spot, sun, area and disk lights | Done | Add menu, light fields in the scene inspector when a light is picked, `model_scene_light` |
| Passes and AOVs | Done | Render panel passes |
| Adaptive sampling, render region, queue with cancel | Done | Render panel, `model_render_queue` |
| GPU tracing (Direct3D 11 compute on Windows, Vulkan on Linux) | Done: the "graphics card" render chip, View > Path trace on the graphics card, `gputrace`, `model_gpu_trace` and `gpu=true` on `model_render` run the path tracer as a compute program and match the processor's picture on both systems. One shader source serves all of them: on Linux Kiln's own compiler turns `trace.hlsli` into SPIR-V for Vulkan 1.1, and also rewrites it as GLSL so OpenGL 4.3 compute can stand in where there is no Vulkan driver. On Linux the static program cannot load a driver, so a small `kiln-gpu` helper beside it holds the device and traces for it; without the helper or a driver the render uses the processor and says so. Every feature of the processor tracer runs on the card, shader node materials included | View menu, render chip, `gputrace`, `model_gpu_trace`; self-test compares card and processor pictures on Windows (Direct3D, an RTX 4070) and on Linux (Vulkan and OpenGL on Mesa llvmpipe); no Linux machine with a real card was available, so only the software drivers were run there |
| Real-time render mode (reflections, ambient occlusion, bloom, soft shadows, light probes) | Done | The Realtime view chip, View > Real-time, `realtime`, `model_realtime`: a deferred engine on the tracer's scene with all five effects, for the viewport and for renders (`realtime` option of `model_render`). It runs on the CPU across all cores, on Windows and Linux alike |
| Denoiser written from scratch | Done | Edge-aware à-trous on lighting over albedo; render panel denoise |
| Light linking, caustics, holdout and shadow catcher | Done: lights reach only or all but listed objects, light focuses through glass and off mirrors, holdouts cut alpha, shadow catchers and a transparent background keep only shadows in PNGs | Light and object inspectors, render panel chips, Render menu, `model_light_link`, `model_holdout`, `model_light_paths`, `lightlink`, `holdout`, `lightpaths` |
| Render layers and view layers | Done: every view layer renders to its own file in one step | Render menu, inspector View layers, `model_render_layers`, `renderlayers` |
| Line-art rendering | Done: silhouettes, creases from face normals and material or object borders found in the path tracer's depth, normal and ID buffers, inked at any thickness and color over PNG, JPG, EXR and MP4 renders, or alone on paper | Render menu, render panel Line art, `model_line_art`, `lineart` |
| PNG, EXR, JPG | Done | Render panel output |
| MP4 with audio | Done | Sound button and Render in the sequencer view under the viewport, `model_sequencer` |

## Compositing and video

| Item | State | Where |
|---|---|---|
| Compositor nodes | Done | Render menu, `model_compositor` |
| Spill removal after a color key | Done: the spill node holds the key color's strongest channel to the average of the other two | Compositor, `model_compositor` |
| Compositing a sequence of saved frames | Done: .png, .jpg and .exr frames (plain, RLE and zip), in frame-number order, with their albedo passes | Compositor side column, `model_compositor` `sequence` |
| Video sequence editor | Done | Render menu, `model_sequencer` |
| TrueType fonts for text strips | Done: Kiln's own TrueType reader and rasterizer, with kerning and soft edges | Sequencer side column, `model_sequencer` `font` |
| Turning and cropping strips | Done: any strip turns about its middle and crops each edge | Sequencer side column, `model_sequencer` `place`, `crop` |
| Sound track of video strips | Done for PCM tracks in .mp4, .mov and .avi files, mixed at the strip's volume; AAC tracks are not decoded | Sequencer side column, `model_sequencer` `volume` |

## Grease pencil

| Item | State | Where |
|---|---|---|
| 2D drawing and animation in 3D | Done | Add menu, `model_pencil` |
| Drawing onto the model and scene objects | Done: with On surface, strokes land on the nearest of the model and the scene objects under the pointer | Inspector Grease pencil, `model_pencil` `surface` |
| Gradient and picture fills | Done: flat, linear (any angle), radial and picture fills, mapped on the shape's own plane, in the viewport and in renders | Inspector Grease pencil, `model_pencil` `fill_style` |

## Files

| Item | State | Where |
|---|---|---|
| STL, PLY, Collada, text USD | Done | File menu, `model_export_file`, `model_import_file` |
| Binary USD (.usdc) | Done | File > Import and Export with a `.usdc` path (`.usd` is sniffed, `.usdz` is read): Kiln's own crate reader and writer. Checked by round trip and hand-built files, not yet against files from another app |
| Alembic (meshes, transforms, animation, cameras) | Done | File > Alembic, `alembic`, `model_alembic`: Ogawa `.abc` read and written; animation as per-frame point caches and transform samples. Checked by round trip only, not yet against files from another app |
| glTF/GLB with skeletons, animation and materials | Done: export writes colors, emission and the playing clip; a new-model import keeps materials as parts, the skin's bind positions and the first animation as a clip | File menu, `model_export_file`, `model_new` file |
| FBX with skeletons, animation and materials | Done: export writes bones, skin clusters, materials and the playing clip as curves; a new-model import reads them all back | File menu, `model_export_file`, `model_new` file |
| OBJ and MTL with materials | Done: one part per material, color, roughness, metal, emission and glass both ways, color textures written as .png, vertex colors | File menu, `model_export_file`, `model_new` file |
| UDIM tiled textures | Done: UVs reach tiles 1001 and on, every tile gets its own image painted together on one grid, islands spread one per tile, tiles load and save as name.1001.png and so on, and the viewport, painting and renders use them | UV menu, UV pane tile grid, inspector UDIM tiles, `model_udim`, `udim` |
| Append and link from .kiln | Done | File menu, `model_library` |
| Linking lights, cameras and collections | Done: lights, cameras and empties link like objects, and whole collections append or link at once | File menu, asset browser, `model_library` `link`, `link_collection` |
| Asset browser | Done | Asset browser view, Shift+F1, File menu, `model_assets` |
| Asset tags | Done: tags on objects, lights, cameras, empties and materials, saved with the project, shown and filtered in the asset browser | Inspector tags field, asset browser tag chips, `model_asset_tags` |

## Other

| Item | State | Where |
|---|---|---|
| Embedded scripting console | Done: values, maths, loops, conditions and functions in scripts | Console view, Shift+F4, Edit and Help menus, `model_script`; [language](addons/README.md) |
| Add-on system | Done | Help menu, `model_addons`; [add-ons](addons/README.md) |
| Full undo history | Done | Ctrl+Z, History panel, `model_scene_history`, no step limit |
| Script command for every tool | Done | `tool <name> key=value` in the console and capture scripts |

## Beyond Blender

| Item | State | Where |
|---|---|---|
| Live viewport path tracing that refines while you edit | Done: the Traced view path traces the viewport camera with the render settings one sample per frame, shows its progress, and restarts the moment the view or scene changes | Traced chip in the viewport, View menu, Shift+Alt+Z, inspector Live path tracing, `model_live_trace`, `livetrace` |
| One-step export into CS2/Source 2 | Done: compiled model and clip into a CS2 addon, ModelDoc source beside it, missing materials named; the same step sends to Godot, Unity, Unreal and Roblox in their formats, units and folders | Ship menu, Ctrl+Shift+G, inspector Send to a game, `model_send_to_game`, `sendtogame` |
| Export to Source 1 games (Garry's Mod, TF2) as compiled .mdl/.vvd/.vtx | Done | Send to a game with `gmod` or `tf2`, File > Source 1, `source1`, `model_source1`: Kiln's own compiler writes .mdl, .vvd, .vtx, .vmt and .vtf. Read back and checked inside Kiln; not yet loaded in the games |
| A "what can I do here?" panel for whatever is picked | Done | Top of the inspector, F2, Help menu, `model_here`, `here` in the console; 15 places, each with its explanation and runnable actions |
| Unlimited undo saved with the project | Done | No step limit; the .kiln project keeps every model and scene step; History panel lock, Edit menu, `model_undo_history`, `undohistory` |
| Source 2 particle effect editor (.vpcf, .vpcf_c) | Done: module tree, typed inspector with curves and gradients, module library and presets, child systems, live preview with timeline and control points, A/B, checks, save as text and compiled; every CS2 particle system reloads identically after editing | Effects workspace (Ctrl+9), Effect menu, `particle_` tools, [docs/effects](effects/README.md), `--particle-edit-all` |