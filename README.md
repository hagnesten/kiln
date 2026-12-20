# Kiln

Kiln is a 3D modeling studio: model, sculpt, rig, animate, bake and render meshes for stills, video and any game engine. It opens and saves FBX, glTF, OBJ, SMD, DMX, STL, PLY, Collada, USD and Alembic, renders with its own path tracer on the processor or the graphics card and writes MP4, and also reads and writes compiled Source 2 `.vmdl_c` models directly. It is written in C++ without the C runtime or third-party libraries. On Windows it is a single executable; on Linux it is one static program plus a small helper for the graphics card.

![Kiln with the chicken open in the Layout workspace](docs/media/kiln-layout.png)

## Workspaces

The top bar switches between workspaces. Each one sets up the viewport and panels for one job and keeps its own panel layout, camera, selection mode, gizmo and shading; the model and its history are shared.

| Workspace | Set up for |
| --- | --- |
| Layout | Outline, viewport, inspector and history |
| Model | Selection, mesh edits, subdivision, voxel remesh and decimation, in clay shading |
| Sculpt | Twenty-two brushes with symmetry, masks, face sets, alphas (built in or from a picture), stroke methods and dyntopo during the stroke |
| Weights | Painting skin weights on the picked bone, and heat weights (Weights > Heat weights for the selected vertices): each bone's influence spreads over the surface like heat from the bone, so joints bend smoothly and nearby limbs do not grab each other the way straight-line distance does. A bone only heats the surface it can see from inside the mesh, so an arm hanging against the body does not pull at the hip. `model_weights op=heat`. |
| Rig | Bones, attachments and hitboxes in the viewport, and a pose library: pick a bone, name the current pose and save it, then apply any saved pose, mixed with the current one by a blend amount, or go back to rest. Each saved pose shows a small front picture of the model in that pose. Poses match bones by name and are saved with the project (`model_pose_library`, `poselibrary` in the console). Bone constraints sit in the same panel: copy location, copy rotation, track to, damped track, stretch to, limit location, limit rotation (a cone around the parent's direction, or a range of turn about each axis), child of, two-bone IK with a pole, and spline IK, which lays a chain of bones along a curve object, keeping every bone's length or stretching the chain over the whole curve, and twisting it from root to tip (tails, spines, tentacles), aimed at other bones or scene empties, worked out on top of clips or the rest pose so animating an empty drives the rig (`model_bone_constraints`). |
| Animate | Clips, the animation graph, curves, keys and onion skins |
| Physics | Collision hulls, spheres, capsules, triangle meshes and ragdoll joints |
| Ship | Model checks, then Send to a game (CS2, Godot, Unity, Unreal, Roblox, Garry's Mod, Team Fortress 2), or `.vmdl_c`, VPK, ModelDoc `.vmdl`, glTF, Alembic or Source 1 output |
| Effects | The particle editor: Source 2 particle effects with a module tree, typed inspector, module library, child systems, a live preview and timeline, saved as `.vpcf` and `.vpcf_c`. Its own guide is [docs/effects](docs/effects/README.md). |

![The Effects workspace with an explosion template and its three child systems](docs/media/kiln-effects.png)

![The Sculpt workspace with the brush panel beside a torus](docs/media/kiln-sculpt.png)

![The pose library under a picked bone, with three saved poses](docs/media/kiln-pose-library.png)

![Heat weights on the biped template: the left upper arm's influence covers the shoulder and arm only](docs/media/kiln-heat-weights.png)

![An IK constraint with a pole reaching the biped's hand to an empty, and the head tracking it](docs/media/kiln-bone-constraints.png)

![Spline IK laying the biped's spine, neck and head along an S-shaped curve](docs/media/kiln-spline-ik.png)

## Finding commands

Ctrl+K, F3 or the search box in the title bar opens the command finder. Describe what you want in plain words ("light", "smooth", "export"). Each command shows what it does, and a form lists every input with what it means and whether it is required. Enter or Run carries the command out, and the result shows in the finder. Tab moves between inputs, the arrow keys move through the list and Esc closes it. With nothing typed, the finder starts with your recent and pinned commands, then the ones suggested for the current workspace, then every command. Every command in the finder is also an MCP tool.

![The command finder with the Scene light form](docs/media/kiln-finder.png)

Inputs take the shape their description gives them, so nothing has to be typed from memory:

- **Choices** such as "vertex, edge or face" become chips, with the default already lit.
- **Yes or no** inputs become two chips.
- **Numbers** show their default and change when dragged sideways; clicking one types a value.
- **Colors** ("r g b") get a swatch that opens a shade square and a hue bar.

![A color input with its picker open](docs/media/kiln-form.png)

Under the title bar, each workspace has its own menus (Model has File, Edit, View, Add, Object, Select, Mesh, UV and Help), and every item shows its shortcut. Hovering an item explains what it does. An item that needs inputs, such as Render (F12) or Save project (Ctrl+S), opens its form in the finder with the inputs it already knows filled in.

F1, or Help > Keyboard shortcuts, opens the shortcuts tab: every action with its menu and up to two shortcuts, searchable by name, menu or key. Click a shortcut and press new keys to rebind it. Backspace removes it, and a shortcut taken from another action is cleared there. Rebound keys are saved in `%APPDATA%\Kiln\keys.txt`.

After an operation that changes the model, such as Inset (I) or Bevel (Ctrl+B), the Adjust panel in the bottom left shows its settings. Change one and press Apply: the operation is undone and done again with the new values. The status bar says what you can do next: on the start page, how to begin; in Model with nothing picked, how to pick; with a selection, the keys for move, rotate, scale, extrude and delete, always with the keys as currently bound.

**What can I do here?** sits at the top of the inspector. Its header names what is picked right now (the model, selected vertices, sculpting, texture or vertex paint, the grease pencil, a scene object, a bone, an attachment, a hitbox, a mesh, a material, physics or an animation). F2, a click on the header or Help > What can I do here? opens it: one line on what that thing is for, then the actions that fit it with their current shortcuts. Clicking a row runs it, the same as its menu item. `here list` in the console and the `model_here` tool give the same list as text, with each action's id.

![What can I do here? open over a selection of vertices](docs/media/kiln-here.png)

The first time Kiln starts, a nine-step tour runs along the bottom of the window. It covers looking around, picking, workspaces, menus, the finder, editing, sculpting, rendering and saving. Skip ends it, and Help > Take the tour shows it again. Pinned and recent finder commands are kept in `%APPDATA%\Kiln\finder.txt`.

![The Adjust panel after an inset](docs/media/kiln-adjust.png)

![The tour](docs/media/kiln-tour.png)

![The Mesh menu with shortcuts](docs/media/kiln-menus.png)

![The keyboard shortcuts tab](docs/media/kiln-shortcuts.png)

### Console

The console (Shift+F4, or Help > Scripting console) runs anything by typing it: a tool as `model_geometry op=bevel amount=0.5` (quote values with spaces), or any script command such as `modelselect mesh 0` or `simulate bake 48`. `help` explains it, `tools bevel` lists matching tools, and `help model_geometry` shows a tool's inputs. While you type a tool's name, the line under the input shows what it does and which inputs it takes. Tab completes names, and Up and Down bring back earlier lines. `set name value` keeps a value for `$name`, `repeat N command` runs a line N times with `$i` counting, and `run file.txt` runs a script file, which can also hold `if` / `elif` / `else`, `while` and `repeat` blocks, and functions with arguments and return values (see [docs/addons](docs/addons/README.md)). The `model_script` tool runs the same scripts over MCP.

![The console after help, a search, a loop and a tool call](docs/media/kiln-console.png)

Every interface picture on this page exists in both themes; [docs/themes.md](docs/themes.md) shows the 104 views side by side, dark and light.

## Showcase

Ember is an original character built from nothing in Kiln, made only through `Kiln.exe --mcp`. [docs/models/showcase/ember.json](docs/models/showcase/ember.json) is the full list of 75 calls; sent in order by any MCP client from the repository folder, it makes everything below.

- **Modeled:** an empty model, seventeen bones, and a skinned body built from shapes on the skeleton ([ember_body.txt](docs/models/showcase/ember_body.txt)).
- **Sculpted:** a multiresolution level of 358,000 triangles, sculpted with crease, draw, inflate, layer, pinch and smooth for the belly grate, brows, cheeks, tail ridge and ear tips.
- **Baked:** normal and occlusion maps from that level down to the 89,000-triangle base.
- **Painted:** the texture is painted in 3D ([ember_paint.txt](docs/models/showcase/ember_paint.txt)).
- **Rigged, weighted and animated:** weights come from the body builder and are then smoothed, and a 48-frame idle clip is keyed on a skeleton Kiln writes itself.
- **Saved:** `.vmdl_c`, `.vnmskel_c` and `.vnmclip_c`. The model reloads identically, model checks find no problems, and it packs into a VPK at its game paths. It also exports as `.glb`, `.obj`, `.smd`, `.dmx` and ModelDoc `.vmdl` source.

The stills come from Kiln's path tracer, and the videos are encoded by Kiln's own H.264 encoder: [turntable](docs/media/showcase/ember-turntable.mp4) and [idle clip](docs/media/showcase/ember-idle.mp4).

![Ember, dark studio](docs/media/showcase/ember-dark.png)

![Ember, light studio](docs/media/showcase/ember-light.png)

The same way, [colosseum.json](docs/models/showcase/colosseum.json) builds an amphitheater from about 1,400 shapes on one bone: three tiers of 80 arches with pilasters, attic windows, cornices, seven terraced seating rings and a broken section on one side. The result is 1.7 million triangles, painted and path-traced ([turntable](docs/media/showcase/colosseum-turntable.mp4)).

![Colosseum built in Kiln](docs/media/showcase/colosseum-dark.png)

## Tools

The tables below are grouped by what the tools work on. Pictures of them follow the last table.

### Mesh editing

| Tool | What it does |
| --- | --- |
| Mesh edits | Vertex, edge and face selection, edge loops and rings, a move/turn/scale gizmo with proportional falloff, extrude, inset, rounded bevels, loop cut, knife, bridge, fill, grid fill, split, merge, mirror and flip, with normals and tangents recomputed. |
| More edits | Poke (a center vertex in each face), collapse (Alt+M, each connected group to its center), dissolve (Ctrl+X, remove vertices and fill the hole), connect (J, a new edge across a quad), spin (sweep faces around the vertical axis; 360 degrees closes the ring), rip (V, tear along a line of vertices), slide (Shift+V, along the edges by a fraction) and mark sharp (a hard shading edge along a line). New vertices take blended UVs, and each edit is one undo step. |
| Selection | Linked (Ctrl+L), more (Ctrl+=) and less (Ctrl+-), shortest path between two vertices, and similar (faces facing within an angle of a selected face). All of them treat vertices split at UV seams as one. |
| Gizmo | Move, turn and scale handles with Global or Local axes (Local follows the selection's normal, or a scene object's own turn) and a Median, Bounds, Origin, Cursor or Each pivot, chosen from chips above the viewport's mode shelf. Each turns and scales every picked scene item about its own origin, and every connected piece of a vertex selection about its own middle. Shift snaps moves to 0.1, 1 or 10 units and turns to 15 degrees. While dragging, type a number for an exact amount (Backspace corrects it); `model_gizmo` takes the same settings and an exact axis and amount. |
| 3D cursor | Alt+click in the viewport places the 3D cursor on the surface under the pointer, or on the ground. The Cursor pivot chip turns and scales vertices and scene items about it, new generated objects and empties appear at it, and the Object menu has Cursor to selection, Cursor to world origin and Selection to cursor. It is saved with the project; `model_cursor` and the `cursor` console command do the same. |
| Subdivision | Loop subdivision, one to three levels. Open and non-manifold edges stay sharp, UV seams stay closed, and UVs and skin weights are interpolated. |
| Booleans | Union, subtract and intersect between two draw calls or a call and a sphere or box, on the same distance fields as the remesher: closed results, cuts that follow the shapes exactly, attributes carried over. |
| Voxel remesh | Rebuilds a draw call as one closed, even surface. Inside is decided by six ray-crossing votes per grid corner, the surface is meshed with surface nets, every vertex is projected onto the nearest original triangle, and UVs and skin weights carry over by barycentric interpolation. |
| Decimation | Quadric edge collapse that keeps seams and open edges. |
| Mesh cleanup | Merge by distance, fill holes, degenerate dissolve, symmetrize (rebuild one half as a welded mirror) and snap to symmetry. |
| Retopology | Quad remeshing that follows a smoothed curvature field with every vertex on the original surface, and shrinkwrap onto another surface. |
| Multiresolution | Kept subdivision levels: sculpt on the top level, switch levels with exact undo, bake down to the level you ship. Picking a mesh shows the levels in the inspector's Multires section, next to Retopology (quad remesh) and Bake. |
| Body builder | Builds a skinned body around a skeleton from capsules, spheres, boxes, ellipsoids and rings that blend smoothly, then unwraps it. |
| Live modifiers on the model | Pick the mesh in the outline and the inspector shows the model's own modifier stack: mirror, array, solidify, bevel, subdivision, decimate, remesh, displace, smooth, weld, screw, skin, wireframe and triangulate run live on every level of detail in the viewport and in renders, while the mesh you edit stays as it is. The vertices they make take the bones, weights and colors of the nearest original vertex, so a posed or animated model still bends with its skeleton. Each can be turned off or removed; Mesh menu entries add the common ones. Apply into the model writes what the modifiers that are on make into the model's own draw calls as one undo step, with the skin weights carried the same way, and takes them off the stack. Saved with the project and undoable; `model_mesh_modifiers`. |
| Edge weights | Crease and bevel weights from 0 to 1 on a scene object's edges. Subdivision keeps creased edges sharper, fully sharp at 1, and passes the weights down every level; a bevel modifier with weights at 1 chamfers only edges with a bevel weight, each by width times the weight. The inspector's Edge weights panel marks every edge sharper than an angle, or every edge, or clears them, and the viewport draws marked edges (magenta crease, blue bevel). While the object is open for editing, edges clicked in edge mode get the weight with Weight the clicked edges. `model_edge_weights` also takes exact edges. |

### Sculpting, UVs and painting

| Tool | What it does |
| --- | --- |
| Sculpting | Twenty-two brushes: draw, clay, inflate, blob, smooth, flatten, scrape, fill, pinch, crease, grab, layer, snake hook, thumb, rotate, elastic, pose, boundary, cloth, multiplane, mask and face set. Masks protect the surface from every other brush (clear, fill, invert, or from the selection), and face sets with "face set only" keep a stroke inside one part. Symmetry works on any mix of x, y and z, up to eight copies of each dab. Alphas (noise, square, ring, stripes, dots, or any .png or .jpg picture loaded in the panel's Image field) shape each dab, and strokes can space dabs evenly, place one per pointer move, airbrush while held, draw a straight line or make one anchored dab. Dyntopo works while the stroke goes on: it splits the edges under the brush longer than a detail size and collapses those shorter than four tenths of it, so later dabs of the same stroke already work on the new detail, even on a face far larger than the brush, so detail goes down as well as up; a collapse that would fold a face over, open a hole or pinch the surface is skipped. The same split is the Refine edit and the same collapse is the Coarsen edit (Mesh > Coarsen, `model_geometry op=coarsen`). It runs on strokes dragged in the viewport and on strokes sent with `model_sculpt`, which add detail ahead of every few points. Vertices are welded by position so seams never open, and each stroke is one undo step. Every option is in the sculpt panel with a tip, and in `model_sculpt_options`. |
| UV unwrapping | Seam detection, flattening and chart packing, shown in a UV pane. |
| UV align, stitch and pins | The UV pane has Align U and Align V (line selected vertices up on their average), Stitch seam (vertices at one 3D point get one shared UV, joining their charts) and Pin: an unwrap afterwards fits every chart that holds pins back onto them by moving, turning and scaling it. UV menu, finder and `model_uv_edit`; each change is one undo step. |
| Texture painting | Fill, masks, patterns, grime, baked ambient occlusion and relief that becomes a normal map. |
| Paint brushes | UV > Texture paint turns the viewport into a brush: drag on the model to paint its texture where the mouse meets the surface, with a ring showing the brush size. With a scene object picked, Paint the object in the panel paints that object's own texture instead (it needs UVs: Edit mesh, then UV > Unwrap); its canvas follows the object, is saved with the project and is used in renders. Modes draw, erase (back to the texture underneath), soften, smear (drags color along the stroke), clone (copies from an offset) and stencil (paints protection, shown pink, that the other modes leave alone; Clear and Invert stencil in the panel, and Stencil image turns any .png into the stencil, white open and black protected); color, radius, strength and hardness sit in the inspector. Only surfaces facing the stroke take paint. Paint flat opens the UV pane with the texture laid out flat, and dragging there paints it in 2D. `model_paint_brush` also paints by coordinates, or flat in UV space. |
| Paint layers | The texture paint panel's Layers list (or UV > Add a paint layer, `model_paint_layers`) stacks up to 16 layers on the texture being painted. Each keeps its own paint and coverage; the brush paints the picked layer, or the bottom texture, and the visible layers blend over it by coverage times opacity. Hide, remove, opacity and Merge all change the blend without repainting. The texture you see and render is always the blended result. The project keeps the layers apart, and every layer change is one undo step. |
| Vertex colors | UV > Vertex paint (or `model_vertex_colors`) turns the viewport into a vertex brush: dragging on the model blends the brush color into the vertices under the ring, and the color shades smoothly across each face in the Lit and Albedo views. The inspector sets color, radius and strength, fills the selected vertices (or all of them) and clears them. Colors are keyed to vertex positions, so they survive edits that rebuild the mesh; vertices an edit adds take the blend of the colored vertices around them, and live modifiers carry the colors onto the vertices they make; they save with the project and every stroke is one undo step. |
| Baking | High-to-low tangent-space normal and ambient occlusion maps through the path tracer's tree, on every core, with PNG and material output. |

### Objects and procedural modeling

| Tool | What it does |
| --- | --- |
| Editing scene objects | A scene object's Edit mesh button opens its own mesh where it stands, with every model tool: select, gizmo, extrude, bevel, sculpt and the rest. The model stays drawn around it, but cannot be picked or changed until Done. A bar over the viewport says what is being edited, and clicks in the viewport pick single vertices, edges or faces by the select mode (Shift+click adds or lets go); Done puts the mesh back (place, parent, modifiers, slots and weights stay) and reopens the model, Cancel drops the edits. Generated objects become plain meshes when edited. `model_edit_object`. |
| Generated objects | Add > Curve, NURBS surface, Text or Metaballs makes a scene object whose mesh is rebuilt from a few settings. Curves are tubes or flat ribbons through control points (Catmull-Rom or B-spline), with sides, resolution, closing and taper. NURBS surfaces are a grid of weighted control points with a chosen degree. Text is solid lettering in the interface font, holes and all, with size, depth and spacing. Metaballs melt into each other, and a negative radius carves. Curve and NURBS points can be other scene empties, so moving an empty reshapes the object. The inspector's "Generated from" panel switches the kind and edits every value; Convert to mesh (Object menu) freezes it into ordinary triangles. `model_generate` does the same over MCP. |
| Control point handles | Picking a curve, NURBS surface or metaball shows its control points as handles in the viewport, joined in order; drag one and the shape follows, moving in the plane facing you. Add > Bezier curve (`model_generate` op bezier, or curve mode 2) gives each point of a curve two round tangent handles that bend it on either side; dragging the point carries its handles along. Each drag is one undo step. `model_generate` op point moves a point to exact coordinates. |
| Geometry nodes | A picked scene object's Geometry nodes button (or Add > Geometry nodes) opens a node graph that builds its mesh before its modifiers: object, grid, cube and sphere sources; transform, join, subdivide, smooth, solidify, wireframe, noise and merge; scatter for random points on a surface and instance for a shape on every point, standing along its normal. Field nodes give a value for every point: position, normal, index, random, noise field and field math (add, subtract, multiply, divide, minimum, maximum) feed set position, which moves each point by its value, and delete where, which removes points above a threshold. Scatter, rocky, beads, terrain (a grid lifted by a noise field) and sparse (scattered cubes thinned by a random field) examples load from the side column, and Apply to the mesh bakes the result. Saved with the project; `model_geometry_nodes`. |
| Material slots | A scene object can carry up to 16 extra materials, each with a color, roughness and metal. The inspector's Material slots panel adds them and gives the picked one the faces pointing up, sideways or down, or all faces, or the faces clicked in face mode while the object is open for editing (Give the clicked faces); `model_material_slots` also takes faces facing a direction or above or below a height. Modifiers carry slots onto the faces they make, and the viewport shows each object's color and every slot's color. |
| Grease pencil | Add > Draw with the grease pencil turns drawing on: drag in the viewport to draw strokes on a sheet through the 3D cursor, facing you, with a layer, color and thickness. Key to this frame makes a layer show its latest drawn frame, so drawing on several frames animates. Fill shapes closes each new stroke into a shape filled with its color, or with a linear or radial blend to a second color or a .png/.jpg picture laid on the shape's own plane. Eraser rubs out the parts of strokes you drag over, splitting them, and On surface makes strokes land on the model or a scene object under the pointer. Strokes draw over the viewport, render as thin tubes, turn into a mesh object with To mesh, and are saved with the project. `model_pencil`. |

### Materials and rendering

| Tool | What it does |
| --- | --- |
| Rendering | A path tracer for studio renders and turntables written as H.264 MP4. It runs on the processor, or on the graphics card (Direct3D 11 on Windows, Vulkan on Linux) with color textures, normal maps, cutouts, fog, media inside objects, smoke and fire, HDR skies, caustics, light linking and shader node materials. The Traced view path traces the viewport while you work, and the Realtime view and render mode draw reflections, ambient occlusion, bloom, soft shadows and light probes without tracing. |
| PBR viewport | The Lit view shades with the same physically based model as renders (GGX highlights, Fresnel, image-based ambient light and a soft shadow from the key light), and the color, roughness and metal set for a material in the Material panel or `model_material` show in it straight away; clearing the material brings back the material's own textures. |
| HDRI environment | The render panel's environment row (or Render > Light renders with an .hdr environment, `model_environment`) loads an equirectangular Radiance .hdr: it lights the model from every direction, shows behind it where rays miss, tints the floor, and turns, brightens, hides behind the model or keeps the studio lights on request. The processor tracer finds the image's bright sun and samples it directly from every rough surface, so sunny skies come out clean at low sample counts; the graphics card tracer still finds the sun only by chance. The viewport's Lit view uses the same image: it shows behind the model and lights it from prefiltered levels, sharp in glossy reflections and soft in rough ones. Background renders keep their own copy, and the project remembers it. |
| Shader nodes | Pick a material in the outline and press Shader nodes (or Render > Shader nodes) to edit its node graph under the viewport. The path tracer runs it at every point it hits: coordinates (position, UV or normal), value, color, checker, noise, wave, gradient, voronoi, ramp, mix, math, facing (rims), mapping (offset and scale), bump (dents from any height, into the normal) and image (one .png or .jpg per material, read by UV; `model_shader op=image` sets the file) feed the output's color, roughness, metallic, emission and normal; an open output input keeps the material's own value. Marble, checker, rust, rim and hammered examples load from the side column. Saved with the project; `model_shader`. |
| Volumes inside objects | A material's volume density and volume color (`model_material` volume and volume_color, in the finder's Material form) fill a clear object with a medium that light scatters through, picking up the color at each scatter: milk, juice, wax, marble or smoke under glass. Media nest: the tracer keeps track of which objects a light path is inside, so an object sitting in a medium is dimmed and tinted by it, and a clear object inside it (an air bubble, an ice cube) lets light travel free until it leaves again. Alongside the scene's fog and simulated smoke and fire, this covers Kiln's volumetrics. |
| Object motion blur | With the render panel's shutter above 0 and more than one frame, moving scene objects blur along their path: each frame traces twelve moments across the shutter, sharing its samples, and blends them, on top of the camera's own motion blur. When a clip is rendered, the skinned model blurs too: each moment moves every vertex from this frame's pose toward the next. |
| Compositor | Render > Compositor nodes opens a node editor under the viewport. Every render passes through its graph before it is saved, on the linear image: render, albedo and depth inputs; blur, glare, exposure, color balance (lift, gamma, gain, saturation), vignette, invert, mix (mix, add, multiply, screen), depth fog, lens distortion with dispersion, a color key that cuts out a color such as a green screen so a second image shows through, and spill removal that takes the key color's light off the subject; and the output. Click a chip to add a node, drag from a right dot to a left dot to link, click a linked dot to unlink, drag titles to move and the grid to pan; the side column explains the picked node and sets its values. With no node picked, the side column runs the graph over a folder of saved .png, .jpg or .exr frames (plain, RLE or zip compressed) in frame-number order, uses each frame's `_albedo.png` pass when it is there, and writes the results under the same names. Saved with the project; `model_compositor`. |
| Video sequencer | Render > Video sequencer opens a strip editor under the viewport: color strips, single pictures, numbered picture sequences (such as rendered frames, with # for the digits) and .wav sound strips, text strips (titles in any TrueType font drawn by Kiln's own rasterizer with soft edges, or the built-in capital-letter face) and video strips (.avi or baseline .mp4, with their PCM sound track at the strip's volume) on eight channels, each placed, scaled, turned and cropped on the picture, with fades or wipes across or down, opacity, fade in and out, over, add and multiply blends, offsets and mutes. Drag strips in time and between channels, click the ruler to scrub with a live preview, and Render writes an .mp4 (with a 48 kHz stereo sound track mixed from the sound strips and the video strips' own sound, stored as plain 16-bit PCM, which VLC, ffmpeg and QuickTime play but most web browsers do not) or numbered .png frames. Saved with the project; `model_sequencer`. |

### Animation

| Tool | What it does |
| --- | --- |
| Shape keys and strips | A picked scene object's inspector lists its shape keys with 0, 0.5 and 1 weights and a Key button for the current frame, and makes new ones that inflate, squash or twist it. Below, Keys into action gathers its keys into a named action and Strip at this frame places that action as an NLA strip, which the timeline shows as its own row. Animation > Shape key entries and Sculpt > Dyntopo on and off are in the menus and the finder. |

### Files and sharing

| Tool | What it does |
| --- | --- |
| FBX round trip | Exporting to .fbx writes the skeleton as LimbNode bones with a skin of one cluster per bone, every material, and the playing clip as translation and rotation curves. Importing an .fbx as a new model reads its materials into parts, its skin clusters into bones and vertex weights, and its first animation stack into a clip. |
| glTF round trip | Exporting to .glb writes each material's color, roughness, metal and emission and, when a clip is playing, that clip as a glTF animation. Importing a .glb as a new model keeps each material as its own part with those values, places every bone at its bind position from the skin, and turns the first animation into a clip you can play, key and save. |
| OBJ with materials | Exporting to .obj writes a .mtl beside it with every material's color, roughness, metal, emission and glass, saves each game color texture as a .png it points to, and writes vertex colors. Importing an .obj as a new model reads its .mtl: each material becomes its own part with those values, so a red, a gold and a glass block arrive as three materials. |
| Send to a game | One step into a CS2 addon (compiled model, clip and ModelDoc source), a Godot project (.glb in meters), Unity or Unreal (.fbx in the project), or Roblox (.fbx with its triangle budget). |

### Finding your way and extending

| Tool | What it does |
| --- | --- |
| Finding your way | Find a command (Ctrl+K, F3 or the title-bar search) with workspace suggestions, recent and pinned commands and a form for every input; a skippable first-run tour; Adjust Last Operation; a searchable shortcuts tab where any shortcut can be changed. See [docs/learning](docs/learning/README.md). |
| Coverage | [docs/coverage.md](docs/coverage.md) lists every Blender feature Kiln aims to match, its state and any stated limit, and where to find it. |
| Undo history | Ctrl+Z steps back through everything in the order it happened: model edits and scene changes alike (objects, lights, cameras, empties, materials and shaders, grease pencil, animation channels, constraints, strips, markers, poses, bone constraints, the compositor, the 3D cursor, sequencer strips, paint layers, stencils, new paint textures, painted texels, vertex colors and simulation bakes). A finished drag or a tool call is one step. The History panel lists both, with scene steps marked by an icon and undone ones grayed until redone; Edit > Undo history and `model_scene_history` list them too. |
| Add-ons | `.addon` text files in the add-ons folder become commands of their own: the finder lists each with a form for its inputs, the console runs it, and `model_addons` lists, reloads, runs, enables and disables them. Lines are tools or script commands with `$inputs`, `{maths}`, `repeat` and `while` loops, `if` conditions and functions; one run is one undo step. See [docs/addons](docs/addons/README.md). |

![The sculpt panel with a noise alpha, x and y symmetry and a mask on the top half](docs/media/kiln-sculpt-panel.png)

![Fluid poured from a box, shown as one surface around a passive block](docs/media/kiln-fluid-surface.png)

![Two filled pencil shapes and a line split by the eraser](docs/media/kiln-pencil-fill.png)

![A lens node and a color key in the compositor](docs/media/kiln-compositor-key.png)

![The image node with its picture field in the shader editor](docs/media/kiln-image-node.png)

![The Mesh menu with every edit and its shortcut, after poking a box](docs/media/kiln-edit-tools.png)

![Local axes and the bounds pivot on the gizmo](docs/media/kiln-gizmo-options.png)

![The turn gizmo pivoting about the 3D cursor beside a box](docs/media/kiln-3d-cursor.png)

![The same subdivided text with and without crease weights on its sharp edges](docs/media/kiln-edge-weights.png)

![Material slots: orange letter fronts on text and a blue cap on metaballs](docs/media/kiln-material-slots.png)

![Editing a scene object's mesh in place, with the Done and Cancel bar](docs/media/kiln-object-edit.png)

![Grease pencil strokes drawn around and over the torus](docs/media/kiln-grease-pencil.png)

![The finder showing the Light ring add-on with its inputs, after it put eight lights around the torus](docs/media/kiln-addons.png)

![The UV pane after stitching a box's top corners: the side charts pulled up onto the top face](docs/media/kiln-uv-stitch.png)

![Shape keys and an action strip on a text object, with each step in the history](docs/media/kiln-shape-keys.png)

![The History panel after two undos: the shader change and the blue stroke are grayed, ready to redo](docs/media/kiln-undo-history.png)

![A striped .png used as the stencil: the red stroke lands only in the open stripes](docs/media/kiln-stencil-image.png)

![A pink stencil band the red stroke skips, and a blue stroke painted flat in the UV pane](docs/media/kiln-paint-stencil.png)

![Brush strokes painted on the torus: a red wave smeared down into a blue band](docs/media/kiln-texture-paint.png)

![An .obj with three .mtl materials imported as a new model: blue glass, gold metal and red paint blocks](docs/media/kiln-obj-materials.png)

![The same blocks path traced](docs/media/kiln-obj-materials-render.png)

![Vertex paint: a red band and a blue band painted onto the torus's vertices, blending across its faces](docs/media/kiln-vertex-paint.png)

![Vertex paint in the light theme](docs/media/kiln-vertex-paint-light.png)

![Paint layers: the blue band on the Rust layer at 60% opacity over the red wave on the bottom texture](docs/media/kiln-paint-layers.png)

![Paint layers in the light theme](docs/media/kiln-paint-layers-light.png)

![The model with a live array and wireframe, its stack in the inspector](docs/media/kiln-model-modifiers.png)

![A curve's control point dragged upward, the tube following it](docs/media/kiln-curve-handles.png)

![A Bezier curve with a tangent handle pulled down, bending the tube](docs/media/kiln-bezier-handles.png)

![Geometry nodes: spheres scattered over the text, joined back onto it](docs/media/kiln-geometry-nodes.png)

![Geometry node fields: a grid lifted into hills by a noise field through field math and set position](docs/media/kiln-geometry-fields.png)

![Geometry node fields in the light theme](docs/media/kiln-geometry-fields-light.png)

![The video sequencer: a title color, a rendered turntable sequence fading in, an orange multiply strip and a sound strip, with the preview at frame 27](docs/media/kiln-sequencer.png)

![The compositor: render through glare, vignette and depth fog into the output](docs/media/kiln-compositor.png)

![The KILN text sliding past the torus during the shutter, blurred along its path](docs/media/kiln-object-motion-blur.png)

![The chicken's trick clip at frame 40: sharp with the shutter closed, and with the shutter open its legs and tail feathers blur along their motion](docs/media/kiln-skeleton-blur.png)

![The gold torus lit by a sunset .hdr: the sky behind and the sun's highlight on the metal](docs/media/kiln-hdri-render.png)

![The same sunset .hdr in the viewport's Lit view: the sky behind the torus and its reflection on the glossy top](docs/media/kiln-hdri-viewport.png)

![The HDRI viewport in the light theme](docs/media/kiln-hdri-viewport-light.png)

![The Lit view showing a gold metal material set from the Material panel](docs/media/kiln-viewport-pbr.png)

![A clear torus filled with a milky medium, rendered in the light studio at 16 bounces](docs/media/kiln-volume-inside.png)

![Shader nodes opened from a picked material: wave into ramp into the output color](docs/media/kiln-shader-nodes.png)

![The marble, rust, checker and rim shader examples rendered on the torus](docs/media/kiln-shader-presets.png)

![The hammered example: voronoi cells through a bump node into the normal of a gold torus](docs/media/kiln-shader-bump.png)

![Metaballs, a NURBS sheet, a tapered curve and text, with the Generated from panel](docs/media/kiln-generated-objects.png)

## Scenes and projects

A `.kiln` project holds the whole working state in one file: the model, painted canvases, PBR material overrides, scene cameras, lights and objects, and the open clip. Saving the same scene twice gives the same bytes.

- **Materials:** plain PBR values (color, roughness, metal, sheen, emission), plus glass (transmission and index of refraction), a clearcoat layer, anisotropic highlights and subsurface scattering. They are set on any material, or scene object (`scene/<name>`), whose name contains a match. Subsurface has two modes. With `subsurface_radius` at 0, light wraps further around the surface and takes the subsurface color, which is quick. With a radius above 0, the render walks each light path through the inside of the object: it enters, scatters every `subsurface_radius` scene units on average, and leaves somewhere else on the same surface, so thin parts glow when lit from behind. A subsurface spread per color (`subsurface_spread`, like 1 0.5 0.25 for skin) lets red travel further than green and blue. Glass and liquids that touch or overlap take a nesting priority: the higher one fills the shared space, the lower one's surface there is skipped, and light bends by the ratio of the two indices, so water in a glass needs no gap. The walk and the priorities are traced on the processor or the graphics card.

Picking a material in the outline opens the Material panel in the inspector, with a field for every one of these values and a hover explanation on each.

![The Material panel with a field for every material value](docs/media/kiln-material-panel.png)

![A picked mesh with its Multires levels, Retopology and Bake sections](docs/media/kiln-detail-panel.png)

![Glass, clearcoat, subsurface wrap and anisotropic metal](docs/media/kiln-materials.png)

| Subsurface wrap (radius 0) | Subsurface walk (radius 3), same light from behind |
| --- | --- |
| ![A backlit sphere with the subsurface wrap](docs/media/kiln-subsurface-wrap.png) | ![The same sphere with light scattered through the inside](docs/media/kiln-subsurface-walk.png) |

![A ball of amber medium with a solid cube and a clear bubble inside it](docs/media/kiln-nested-media.png)

- **Objects:** any `.fbx`, `.glb`, `.obj`, `.smd` or `.dmx` placed in the scene with a position, turn and scale, its own color and roughness. Objects show in the viewport and render next to the model.
- **Append and link:** File > Append from another project copies objects, lights, cameras, empties and materials out of any `.kiln` file, renaming them when a name is taken and keeping parents. File > Link objects from another project adds objects, lights, cameras and empties that keep following their file: an object's mesh, color, modifiers and settings, a light's kind, color, power, size and cone, a camera's field of view and an empty's force field are read again every time the project opens, while place and parent stay in this project. File > Link whole collections brings every item of the named collections the same way. The inspector shows which file a linked object comes from, with Reload and Make local. File > See what another project holds lists a file's contents first. `model_library` does all of this over MCP, and `library append path=... names=...` in the console.

![A linked metaball object with its Linked from panel](docs/media/kiln-linked-object.png)
- **Asset browser:** File > Asset browser (Shift+F1) shows every object, light, camera, empty, material and collection saved in the `.kiln` projects of a folder, as tiles with shaded previews of each mesh (generated objects included) and material swatches. Items carry tags typed in the inspector's tags field (or set with `model_asset_tags`), saved with the project; the browser shows them under each tile and as chips that filter the grid. Search by name, project, detail or tag (`#tag` matches one tag exactly), filter by kind, pick a tile, then Append or Link. It starts in the open project's folder. `model_assets` gives the same list over MCP, and `assetlist folder=...` in the console.

![The asset browser with metaballs, a curve, a NURBS sheet, text, lights, cameras and a material](docs/media/kiln-asset-browser.png)
- **Picking files and folders:** every field that takes a file or a folder has a browse button beside it. On Windows it opens the system dialog. On Linux, where Kiln is one static program with no toolkit, it opens Kiln's own chooser inside the window: folders first, files filtered to the types the field takes (or every file), the folder path editable at the top, Up and Down to pick, Enter to open and Esc to close. File > Open uses the same chooser there.

![Kiln's own file chooser, used on Linux](docs/media/kiln-chooser.png)
- **Lights:** area, disk, point, spot (cone and soft edge) and sun lights with a position, target, color and power, used instead of or next to the studio lights.
- **Renders:** depth of field, camera motion blur, fog, smoke and fire volumes, render regions, adaptive sampling, depth, normal and albedo passes, and PNG, JPEG, 32-bit EXR and MP4 output.
- **Render settings:** with nothing picked, the inspector shows every render setting as a named field with a tip: output file with .png, .jpg, .exr and .mp4 chips, size, samples, bounces, frames, turn, exposure, field of view, aperture and focus, shutter, fog, adaptive noise, JPEG quality, studio or scene lights, the camera to render through, and denoise, passes and animate toggles. Render runs it in the background; Render and wait blocks until it is done.

![Render settings in the inspector](docs/media/kiln-render-panel.png)
- **Render queue:** with queue on, a render waits its turn and runs on background threads while you keep editing. The inspector shows the frame, a progress bar and Cancel (Shift+F12), which stops at once and writes nothing half-done. The Render menu lists, removes and clears jobs.

![A turntable rendering in the background with a still waiting](docs/media/kiln-render-queue.png)
- **Cameras:** named cameras with an eye, target and field of view. A render can use one camera, or fly a smooth path through several over its frames for video.
- **Templates:** the start page builds a biped character, a four-legged animal or a lit scene from nothing, each with a material, cameras and a key light ready to render.
- **Hierarchy:** objects, cameras, lights and empties form a tree, and children follow their parent's move, turn and scale. Every item can be hidden, locked and put in a named collection. Instances are linked copies that share one set of triangles.
- **Join and separate:** Join (Ctrl+J) merges an object into a draw call of the model, keeping the call's weights and UVs. Separate (P) moves the picked faces out into a new object.

The outliner lists the scene under the model, with eye and lock toggles on each row. Picking an item opens its fields in the inspector (name, parent, collection, position, turn, scale, color, light power and size, camera field), and Enter applies a field. Clicking an object, camera, light or empty in the viewport picks it too, and Shift+click in the viewport or the outliner adds more items or lets one go; clicking empty space lets go of them all. The last one picked is the one the inspector shows. With nothing else selected, the move, rotate and scale gizmo moves every picked item together, about their middle or each about its own origin, and the Object menu duplicates, instances, hides, joins and separates. Cameras show as frustums in the viewport, lights as squares facing their target, and empties as three axes. Look through (Numpad 0) puts the viewport where a camera is.

![An emissive torus beside a K text object, lit by a blue area light and a warm spot light](docs/media/scene-wide.png)

![Depth of field, fog, a spot light and a sun, written as JPEG](docs/media/kiln-render-lens.jpg)

![The scene in the outliner, a light in the inspector and a camera frustum](docs/media/kiln-scene-outliner.png)

### Modifiers

Each scene object has a live modifier stack. The object keeps its own triangles, and the stack is worked out again whenever it or something it uses changes, for the viewport, renders and Join. The inspector lists the stack with named fields for every value. Each modifier can be turned off, moved up or down, applied (baked into the object's triangles) or removed, and the chips under the stack add any of the nineteen kinds:

| Modifier | What it does |
| --- | --- |
| mirror | Mirrored copy across the object's x, y or z plane, seam welded |
| array | Repeated copies, each shifted by an offset |
| solidify | Thickness: an inner shell joined at open edges |
| bevel | Chamfers edges sharper than an angle, with corner caps |
| boolean | Union, subtract or intersect with another object, through a voxel grid |
| subdivision | Loop subdivision, one to three levels |
| decimate | Quadric collapse to a share of the triangles |
| remesh | One even, closed voxel surface |
| shrinkwrap | Every vertex onto another object's surface |
| displace | Along the normals, by noise or a constant |
| smooth | Toward the average of the neighbors |
| weld | Merges vertices closer than a distance |
| screw | Sweeps the edges around an axis, rising as it turns |
| skin | Round tubes on edges and joints on vertices |
| wireframe | Square struts along every edge |
| triangulate | Kept for stacks from other tools; Kiln meshes are already triangles |
| curve | Bends the object along a path through empties |
| lattice | Free-form 2x2x2 cage whose corners follow eight empties |
| armature | Follows a bone of the model's skeleton as it is posed |

A modifier that cannot run, such as a boolean with no target, is skipped, and the inspector says which one and why.

![An object with array, bevel and displace modifiers](docs/media/kiln-modifiers.png)

### Scene animation

Objects, empties, cameras and lights animate over a scene timeline. Key the picked item's location (Ctrl+Shift+I), rotation or scale from the Object or Animation menu, or key any property with `model_scene_animate`: position, turn, scale, color, roughness, a camera's target and field of view, a light's power, size and cone, or `shape:<name>` for shape keys. Shift+Space plays.

- **Curves:** each key has an interpolation (constant, linear, smooth, ease in, ease out, bounce). A curve can hold, cycle, cycle with offset or continue linearly past its ends, and noise adds wobble.
- **Drivers:** a property can follow an expression such as `sin(frame/8)*2+3` or `Cube.z*2`, with `frame`, `time`, any `Item.property`, and sin, cos, abs, min, max, clamp, lerp, noise, pow, sqrt, floor and round.
- **Constraints:** copy location, rotation or scale; track to and damped track (cameras and lights aim their target); follow path along a comma list of empties, optionally turning along it; limit location; floor.
- **Shape keys:** made from another object with the same vertices, or by inflate, squash or twist, and animated through their weight.
- **NLA:** `action` groups an item's channels, and `strip` places an action on the timeline with a start, speed, repeat count and influence, replacing or adding.
- **Markers** name frames on the ruler.

When the scene has animation, a dope sheet sits under the viewport. Click the ruler to scrub, drag a key to retime it, and X removes the picked key. Graph shows the picked channel as a curve, and keys drag up and down too. Ctrl+drag a box over keys to pick several (Shift adds to them); dragging any picked key moves them all together, never past their neighbors, and X removes them. `model_scene_animate` ops `selectkeys`, `movekeys` and `deletekeys` do the same. A picked smooth key shows two square handles: dragging one sets the slope on both sides, Shift sets one side only, and handles set by hand stay put when other keys move. `model_scene_animate op=handles` sets exact slopes, or `auto` hands them back to the curve. Video renders step through the animation one frame at a time, and all of it is saved in the `.kiln` project.

![The dope sheet with a driver, a marker and keys on a light and a camera](docs/media/kiln-dope-sheet.png)

![The graph editor with a key's handles set by hand](docs/media/kiln-graph-editor.png)

### Simulation

Any scene object can be simulated. Pick it, choose a kind in the inspector's Simulation section or the Simulate menu, then Bake (Ctrl+Shift+B). Every simulation bakes together, so they bump into each other. Play (Ctrl+Shift+P) loops the result in the viewport, and video renders step through it one frame at a time. Gravity is 386 units per second squared (inches), and the ground is the floor at height 0.

| Kind | What it does | Values |
| --- | --- | --- |
| rigid | Falls, tumbles and bounces as a solid box, with friction on the ground and collisions with other bodies | mass, bounce, friction, spin |
| passive | An obstacle that does not move. Flat ones raise the ground; cloth, particles, hair and fluid rest on the true faces of any other shape, and rigid bodies bump into a sphere around it | bounce, friction |
| cloth | Position-based cloth with stretch and bending that keeps its points off its own faces. Pin holds the top share still | stiffness, bending, pin, damping, iterations, thickness, friction |
| soft | Cloth plus shape matching, so the object squashes and springs back | stiffness, shape, pin, damping, iterations, thickness, friction |
| particles | Points shot from the surface over a frame range, falling and bouncing | count, start, end, lifetime, speed, spread, size, bounce |
| hair | Strands grown along the normals that sway and droop | strands, length, segments, stiffness, thickness, damping, jitter |
| fluid | Position-based fluid filling the object's volume, held in a container a few times its width, and shown and rendered as one smoothed surface wrapped around its drops | spacing, stiffness, viscosity, size, container |
| smoke | A smoke and fire grid (up to 64 cells a side) that rises from the object with buoyancy and fades out | resolution, density, heat, buoyancy, dissipation, height, fire |

Empties become force fields: wind blows along the empty's z axis, vortex spins around it, attract pulls toward it (a negative strength pushes away), and turbulence adds noisy gusts. Each field has a strength and a falloff, and fields push every kind. Smoke renders as a real volume: light scatters in it, it shades itself, and fire glows by heat. In the viewport, smoke, particles and fluid show as small markers.

Simulation kinds and field settings are saved in the `.kiln` project. The baked frames are not saved: bake again after opening.

![Cloth in the inspector's Simulation section](docs/media/kiln-simulate.png)

![Particles, a draped cloth and rigid crates in the viewport](docs/media/kiln-sim-viewport.png)

![Smoke and fire rising from the starter scene's torus](docs/media/kiln-smoke.png)

## More tools

Each of these has its own section, with pictures, in [docs/models](docs/models/README.md).

| Tool | What it does | Where | Details |
| --- | --- | --- | --- |
| Auto-rig | Places a skeleton in a human or four-legged mesh, skins it with heat weights and adds IK controls | Rig > Auto-rig, `model_auto_rig` | [One-click auto-rig](docs/models/README.md#one-click-auto-rig) |
| Camera tracking | Finds and follows features in footage, solves the camera and puts it in the scene | View > Track camera, `model_track_camera` | [Camera tracking](docs/models/README.md#camera-tracking) |
| Graphics card tracing | Runs the path tracer as a compute program | View > Path trace on the graphics card, `model_gpu_trace` | [Path tracing on the graphics card](docs/models/README.md#path-tracing-on-the-graphics-card) |
| Real-time render | Reflections, ambient occlusion, bloom, soft shadows and light probes without tracing | The Realtime view chip, `model_realtime` | [Real-time render](docs/models/README.md#real-time-render) |
| Live path tracing | Path traces the viewport while you work | The Traced view chip, `model_live_trace` | [Live path tracing](docs/models/README.md#live-path-tracing-in-the-viewport) |
| Light paths | Light linking, caustics, holdouts and shadow catchers | Render menu, `model_light_link`, `model_light_paths`, `model_holdout` | [Light linking](docs/models/README.md#light-linking-caustics-holdouts-and-shadow-catchers) |
| Line art | Inks silhouettes, creases and borders over a render | Render > Line art, `model_line_art` | [Line-art rendering](docs/models/README.md#line-art-rendering) |
| View layers | Named sets of collections that render apart | View > New view layer, `model_view_layer`, `model_render_layers` | [View layers](docs/models/README.md#view-layers-and-render-layers) |
| Library overrides | Local changes on top of a linked object | File menu, `model_library_override` | [Library overrides](docs/models/README.md#library-overrides) |
| UDIM | Textures spread over numbered UV tiles | UV menu, `model_udim` | [UDIM tiled textures](docs/models/README.md#udim-tiled-textures) |
| Curve profiles and text | Bevel profiles along a curve, text on a path, a font per letter | Add menu, `model_curve_text` | [Bevel profiles and text on curves](docs/models/README.md#bevel-profiles-and-text-on-curves) |
| Retopology drawing | Draws new faces that snap onto the surface | Object > Draw retopology, `model_retopo` | [Drawing retopology](docs/models/README.md#drawing-retopology-on-a-surface) |
| Pencil modifiers | Smooth, noise, build, shadow, glow and outline on pencil strokes | Add menu, `model_pencil_modifier` | [Grease pencil modifiers](docs/models/README.md#grease-pencil-modifiers-and-effects) |
| Hair grooming | Comb, cut and regrow hair in the viewport | Simulate menu, `model_hair` | [Grooming hair](docs/models/README.md#grooming-hair) |
| Cloth pins and sewing | Pins cloth at the 3D cursor and sews nearby borders | Simulate menu, `model_cloth` | [Cloth pins and sewing](docs/models/README.md#cloth-pins-and-sewing) |
| Dynamic paint | A moving object paints the model along its path | Simulate menu, `model_dynamic_paint` | [Dynamic paint](docs/models/README.md#dynamic-paint) |
| Fracture | Breaks an object into pieces that fall as rigid bodies | Simulate menu, `model_fracture` | [Fracture](docs/models/README.md#fracture) |
| Ocean | A wave surface that moves with the scene's time | Add > Ocean, `model_ocean` | [Ocean](docs/models/README.md#ocean) |
| Motion paths and ghosts | The path of moving items, and neighboring frames drawn faintly | View menu, `model_motion_paths` | [Motion paths and ghosts](docs/models/README.md#motion-paths-and-ghosts) |
| Timeline sound | A .wav on the timeline, heard while scrubbing and mixed into video | Animation menu, `model_timeline_sound` | [Timeline sound](docs/models/README.md#timeline-sound) |
| Alembic and binary USD | Meshes, cameras and point caches in and out | File menu, `model_alembic` | [Alembic](docs/models/README.md#alembic), [Binary USD](docs/models/README.md#binary-usd) |
| Source 1 export | `.mdl`, `.vvd`, `.vtx` and `.vtf` for Garry's Mod and Team Fortress 2 | Ship menu, `model_source1` | [Source 1 models](docs/models/README.md#source-1-models) |

![A blocky figure rigged in one step](docs/media/model-auto-rig.png)

![The solved camera and tracked features over the footage](docs/media/model-track-camera.png)

![The real-time engine in the viewport](docs/media/model-realtime.png)

![Line art over a render](docs/media/model-line-art.png)

## Source 2

- Start a model from nothing (a box, sphere, cylinder, plane, cone or torus, or any `.fbx`, `.glb`, `.obj`, `.smd` or `.dmx`): Kiln writes every block of the `.vmdl_c` itself, with no game files needed.
- Open `game\csgo\pak01_dir.vpk` (Ctrl+Shift+O) to browse every model, or start from a prop, character, rifle, knife, creature or civilian template.
- Edit meshes, materials, skeletons, weights, hitboxes, physics, attachments, animations, animation graphs and events.
- Save as `.vmdl_c` at the model's game path. The saved file is read back and compared block by block.
- Pack models and clips into a `.vpk` that mounts like game content, or write ModelDoc `.vmdl` source with its meshes as `.glb`.
- Meshopt vertex and index buffers, compressed normals and tangents, KV3 in all its encodings and convex hulls are read and written by Kiln itself. Binary KV3 is written as version 5, the layout the game ships: a string and side buffer, a main buffer with member counts, values and types, blob sizes and the 0xFFEEDD00 end marker, LZ4 buffers, and blobs in 16 KB LZ4 frames.

Formats: FBX (binary, 7.4 written, 7.x read), glTF 2.0 (`.glb`), Wavefront OBJ, Valve SMD and DMX (keyvalues2 text and binary), STL (binary and ASCII read, binary written, z up), PLY (ASCII and binary read, binary written, y up), Collada `.dae` (triangles, polylists and polygons read with their unit and up axis; 1.4.1 written in inches, y up) and USD text `.usda` (every Mesh prim read with vertex, face-varying or indexed UVs and normals, metersPerUnit and upAxis honored; written in inches, y up), binary USD `.usdc` (crate 0.4 and later read, with compressed integer and float arrays, transform operations, indexed primvars and the first time sample of animated attributes; 0.8 written) and `.usdz` packages (read), and Alembic `.abc` (the Ogawa layout: polygon meshes, transforms, cameras and per-frame point caches, read and written), for both import and export. Alembic's old HDF5 layout is not read.

## MCP

`Kiln.exe --mcp` runs an MCP server on standard input and output. It exposes 161 `model_` tools (open archives and models, read and set any field, every modeling and sculpting tool, rigging, physics, animation, painting, scenes, rendering, checks, projects and saving) and 24 `particle_` tools for the Effects workspace. Add it to a client as a stdio server:

```json
{ "mcpServers": { "kiln": { "command": "C:\\path\\to\\Kiln.exe", "args": [ "--mcp" ] } } }
```

The tool list is in [docs/mcp](docs/mcp/README.md).

## Building

Open `kiln.vcxproj` in Visual Studio 2022 with the ClangCL toolset, or run:

```
msbuild kiln.vcxproj /p:Configuration=Release /p:Platform=x64
```

The executable is written to `build\release\windows\Kiln.exe`. Debug builds also contain the test modes below.

### Linux

The `Makefile` builds a static x86-64 ELF with clang and lld, with no C runtime and no libraries, not even libc or Xlib:

```
make -j16 CONFIG=release
```

`ARCH=arm64` builds the same program for 64-bit ARM Linux with clang's cross target; no sysroot is needed for `kiln` itself because it links nothing. The self-tests pass on that build under QEMU's user-mode emulation (137 at the last ARM64 run). It has not been run on ARM hardware, and its `kiln-gpu` helper needs an ARM64 `libc.so.6` to link against (`LIBC=`).

The binary is written to `build/linux/release/kiln`; `CONFIG=debug` (the default) adds the test modes. On Linux Kiln opens its own window by talking the X11 protocol over the display socket, with the same undecorated frame as on Windows. Moving, resizing, maximizing and minimizing go through the window manager. The interface and the 3D viewport are drawn by the software renderer (`render/software`, `render/software_scene`), which shades the viewport like the Direct3D path: all view modes, textured materials and overlay lines, without shadows. Fonts come from the system font folders. Pass a model or mesh path on the command line, and `--archive <pak01_dir.vpk>` for a game archive, or use File > Open, which opens Kiln's own file chooser.

The build also writes `kiln-gpu` next to `kiln`. Kiln itself loads no libraries, so it cannot reach a graphics driver; `kiln-gpu` is a small helper that can, and Kiln starts it when a render or the Traced view is set to use the graphics card. It path traces with Vulkan compute, using SPIR-V that Kiln's own shader compiler writes, or with OpenGL 4.3 compute where there is no Vulkan driver, and needs no window. Keep the two files together; without the helper, renders use the processor.

![Kiln on Linux, its software renderer lighting the torus with the sunset .hdr](docs/media/kiln-linux.png)

## Tests

`--self-test <report>` runs 150 checks of the tools, file formats, renderers and interface helpers, then 38 of the particle editor and 32 of its MP4 writer, and writes one line per failure; all pass on Windows and on Linux. The other tests run headless against the game archive and write a report.

| Command | Checks |
| --- | --- |
| `--model-remesh-all <pak01_dir.vpk> --model-out <report>` | Every 5th model remeshed into a closed surface with every vertex on the original surface, an identical reload and an exact undo |
| `--model-subdivide-all` | Every model subdivided once with four times the triangles, no opened seams, identical reload, exact undo |
| `--model-sculpt-all` | Every 10th model takes a stroke of each brush; nothing outside the brush moves and every stroke undoes exactly |
| `--model-edit-all`, `--model-mesh-all`, `--model-hull-all`, `--model-weights-all` and more | The full list is in [docs/models](docs/models/README.md#gates) |
| `--particle-edit-all <pak01_dir.vpk> --particle-out <report> --particle-work <folder>` | Every particle system opened with its children, edited, given a child, played with a moving control point, saved as `.vpcf` and `.vpcf_c` and reloaded identically from both (2,622 of 2,622) |

`--capture <prefix> --script-file <file>` renders the interface headless and writes PNG screenshots; the scripts in `docs/models/captures` make the images in this repository.

## Source layout

| Folder | Contents |
| --- | --- |
| `src/base` | Lists, text, math, sorting, compression and file helpers |
| `src/platform` | Windows and Linux system calls, files, threads and the X11 protocol |
| `src/render` | Direct3D 11 renderer, software renderer, canvas, fonts, path tracer, PNG and H.264 |
| `src/assets` | Source 2 resources, KV3, models, meshes, hulls, remeshing, sculpting and file formats |
| `src/editor` | The model editor: views, tools, MCP table and test modes |
| `src/effects` | The particle editor: views, tools, MCP table, test modes and its module schema |
| `src/shell` | Window, widgets, theme, workspaces, start page, capture and MCP server |
| `tools/gpu_helper` | `kiln-gpu`, the Linux helper that path traces through Vulkan or OpenGL compute |
| `tools/vulkan_trace` | The helper's Vulkan side |