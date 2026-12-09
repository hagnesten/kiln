# Roadmap

Kiln's aim is a general-purpose professional modeler with more mesh tools than Blender and faster on large meshes: for renders and video, for any game engine, and for Source 2, which is one output format among others rather than the core. Done items are in the [README](../README.md) and [docs/models](models/README.md).

## Next

1. **Objects.** "Each origin" for several objects, keeping the model visible while a scene object is edited, picking items by clicking them in the viewport, and PBR materials shown in the viewport. Gizmo axes, median, bounds, origin and 3D cursor pivots, snap steps and typed amounts are in.
2. **Modifiers on the model.** Scene objects have a live stack. The model's own meshes still change only through destructive edits.

## Not yet at Blender's level

Kiln covers mesh editing, sculpting, retopology, baking, UVs, rigging, weights, clips, physics shapes and path-traced stills and video. Blender still has these, and Kiln does not:

- **Objects:** scene items form a hierarchy with hide, lock, collections, instances, join and separate, and a scene object's mesh opens for editing in place. While it is open the model's own mesh is set aside (not drawn), the model's undo history starts over when it comes back, and edge weights and material slots are still placed by rule rather than by clicking edges or faces.
- **Modifiers:** scene objects have a live stack of nineteen modifiers, but the model's own meshes do not.
- **Edit tools:** poke, collapse, dissolve, connect, spin, rip, slide, mark sharp and select linked, more, less, path and similar are in. Crease and bevel weights per edge are in for scene objects. Still missing: picking single edges to weight by clicking (weights go on by angle, on every edge, or by exact coordinates until scene meshes are edited in place), a bevel that splits the ends of a lone bevelled edge, and connect across faces bigger than quads.
- **Procedural modeling:** curves (tubes and ribbons), NURBS surfaces, solid text and metaballs are in as generated scene objects, with control points that can follow empties. Still missing: node-based geometry, editing curve handles in the viewport, bevel profiles along a curve, text on a path, and per-letter fonts and styles.
- **Materials:** PBR values, glass, clearcoat, anisotropy, a subsurface wrap, painted canvases and node shaders (fifteen node kinds including mapping and bump, driving colour, roughness, metallic, emission and normal in renders) are in. Missing: shader nodes in the real-time viewport (they show only in renders), an image texture node, true subsurface scattering, volumes inside objects, and picking single faces for a material slot by clicking (slots take faces by direction or height until scene meshes are edited in place). Per-face material slots on scene objects are in.
- **Rendering:** depth of field, camera motion blur, fog, five light kinds, passes, regions, adaptive sampling and EXR/JPEG output are in. A background render queue with cancel is in. Still missing: object motion blur, GPU tracing, audio in MP4s, and a real-time PBR viewport mode.
- **Simulation:** rigid bodies, cloth, soft bodies, particles, hair, fluid, smoke and fire, and four force fields are in. Still missing: exact collision shapes (bodies collide as boxes on the ground and as spheres with each other, and passive objects are spheres or a raised ground), cloth self-collision, a fluid surface mesh, smoke shadows on surfaces, and keyframed emitters.
- **Sculpting:** 22 brushes, masks, face sets, alphas, stroke methods, symmetry and dyntopo splitting are in. Still missing: dyntopo collapsing short edges, live splitting during a stroke (it runs after the stroke ends), image alphas, and a mask that survives an edit that changes the vertex count.
- **Painting:** texture painting is script-driven (fills, masks, decals, grime). There are no interactive paint brushes on the canvas.
- **Animation:** scene items have keys with six interpolations, cycling curves, noise, drivers, eight constraints, follow path, shape keys, NLA strips, markers, a dope sheet and a graph editor with draggable, breakable handles. The model's skeleton has a pose library with blended apply. Bone constraints (copy location and rotation, track to, stretch to, limit location, child of, IK with a pole) are in. Still missing for the model's own skeleton: limit rotation, damped track, spline IK, constraints on top of a hand-made IK pose, pose library thumbnails, a visibility test in heat weights (a bone hidden behind other surface still heats it), and shape keys on the model's draw calls; the graph editor has no F-curve modifiers beyond noise and no box select of keys.
- **Files:** STL, PLY, Collada and text USD read and write; objects, lights, cameras, empties and materials append from other .kiln projects, and objects can be linked so they follow their file. Still missing: binary USD (.usdc), Alembic, linking lights and cameras, and linking whole collections. The asset browser reads whole folders of projects with mesh previews; it does not yet catalogue assets with tags or rendered material previews.
- **Grease pencil:** strokes with layers, colour, thickness and per-frame keys are in. Still missing: fills, an eraser brush, onion skinning of pencil frames, and drawing onto surfaces.
- **Compositing:** a node compositor runs on every render (blur, glare, exposure, colour balance, vignette, invert, mix, depth fog). Still missing: a live preview of the composited image inside the editor, lens distortion, keying, and compositing a sequence of saved frames.
- **Other:** no video sequencer. An in-app console runs every tool and script command with values, loops and script files, but there is no full programming language (no conditions or functions) and no add-on system yet.

## Open from the model editor

- matching the game's exact orthographic coverage for physics meshes.