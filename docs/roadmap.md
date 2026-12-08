# Roadmap

Kiln's aim is a modeler with more mesh tools than Blender, faster on large meshes, that writes Counter-Strike 2 models directly. Done items are in the [README](../README.md) and [docs/models](models/README.md).

## Next

1. **Models from nothing.** A native writer for a whole `.vmdl_c` (model data, meshes, skeleton, physics and materials blocks), so a new prop or character starts as an empty document with no game template and no archive open.
2. **Booleans.** Union, subtract and intersect between two draw calls or a call and a primitive, on the remesh distance field, with attributes carried over from the nearest source surface.
3. **Baking.** High-to-low normal and ambient occlusion maps through the path tracer's tree, written as textures the paint canvas and material slots use.
4. **Multiresolution.** Keep subdivided levels, sculpt on the high one and bake down to the game level.
5. **Speed.** Sculpting and remeshing on all cores; viewport updates that rewrite only the touched vertex ranges.
6. **Linux.** The Linux build of the shell (X11 window and software renderer) and the gates under Linux.

## Open from the model editor

- importing animations;
- angle-based unwrapping and hand-moving UVs in the UV pane; dropping vertices that decimation leaves unused;
- adding and removing graph nodes and transitions;
- matching the game's exact orthographic coverage for physics meshes; writing the 93 hulls whose true hull needs more than 255 half-edges exactly; one morph mesh whose grid is full.