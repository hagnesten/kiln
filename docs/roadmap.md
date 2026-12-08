# Roadmap

Kiln's aim is a modeler with more mesh tools than Blender, faster on large meshes, that writes Counter-Strike 2 models directly. Done items are in the [README](../README.md) and [docs/models](models/README.md).

## Next

1. **Polygon modeling.** Done: edge loops and rings, loop cut, knife, hole fill, proportional move/turn/scale with grid snapping. Next: bevel with segments, grid fill, merge by distance in the panel, a move/rotate/scale gizmo in the viewport, and vertex, edge and face selection modes.
2. **Baking.** High-to-low normal and ambient occlusion maps through the path tracer's tree, written as textures the paint canvas and material slots use.
3. **Multiresolution.** Keep subdivided levels, sculpt on the high one and bake down to the game level.
4. **Speed.** Sculpting and remeshing on all cores; viewport updates that rewrite only the touched vertex ranges.
5. **Linux.** The Linux build of the shell (X11 window and software renderer) and the gates under Linux.

## Open from the model editor

- importing animations;
- angle-based unwrapping and hand-moving UVs in the UV pane; dropping vertices that decimation leaves unused;
- adding and removing graph nodes and transitions;
- matching the game's exact orthographic coverage for physics meshes; writing the 49 hulls whose true hull needs more than 255 half-edges exactly; one morph mesh whose grid is full.