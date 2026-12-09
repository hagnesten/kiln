# Roadmap

Kiln's aim is a general-purpose professional modeler with more mesh tools than Blender and faster on large meshes: for renders and video, for any game engine, and for Source 2, which is one output format among others rather than the core. Done items are in the [README](../README.md) and [docs/models](models/README.md).

## Next

1. **Scenes in the viewport.** Scene cameras and lights drawn as gizmos, objects picked and moved with the gizmo, and PBR materials shown in the viewport, not only in renders.

## Not yet at Blender's level

Kiln covers mesh editing, sculpting, retopology, baking, UVs, rigging, weights, clips, physics shapes and path-traced stills and video. Blender still has these, and Kiln does not:

- **Objects:** scene objects are placed props. They cannot be edited, parented or given their own modifiers. There is no object hierarchy in the outliner.
- **Modifiers:** edits are destructive. There is no live stack of array, mirror, solidify, bevel, boolean or subdivision modifiers.
- **Procedural modeling:** no node-based geometry, curves, NURBS, text or metaballs.
- **Materials:** PBR values and painted canvases, but no node shader editor, glass, subsurface scattering, volumes or layered materials.
- **Rendering:** no depth of field, motion blur, hair or volumetrics, and no real-time PBR viewport mode.
- **Simulation:** ragdolls only. No cloth, fluids, smoke, particles or soft bodies.
- **Painting:** texture painting is script-driven (fills, masks, decals, grime). There are no interactive paint brushes on the canvas.
- **Animation:** keys, curves, layers and retargeting, but no constraints beyond IK, no drivers, no NLA strips and no shape-key editor.
- **Other:** no grease pencil, compositor or video sequencer. Scripting is Kiln's script commands and MCP tools, with no embedded language.

## Open from the model editor

- matching the game's exact orthographic coverage for physics meshes.