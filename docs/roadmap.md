# Roadmap

Kiln's aim is a general-purpose professional modeler with more mesh tools than Blender and faster on large meshes: for renders and video, for any game engine, and for Counter-Strike 2, which is one output format among others rather than the core. Done items are in the [README](../README.md) and [docs/models](models/README.md).

## Next

1. **General models first.** A native `.kiln` scene file (meshes, materials, skeletons, clips, cameras, lights) that saves and reloads exactly, with CS2 `.vmdl_c` as an export like any other; plain PBR materials (colour, normal, roughness, metal, occlusion, emission) instead of CS2 `.vmat` slots; FBX import and export (binary 7.4) next to glTF, OBJ, SMD and DMX; start-page templates and wording that are not CS2-specific; scene objects with transforms, so a scene can hold many models; and render output for video: cameras and lights in the scene, animated camera paths, path-traced frame sequences and MP4.
2. **Retopology.** Quad remesh that follows curvature; shrinkwrap onto a high-res mesh.
3. **Speed.** Sculpting and remeshing on all cores; viewport updates that rewrite only the touched vertex ranges.
4. **Linux.** The Linux build of the shell (X11 window and software renderer) and the gates under Linux.
5. **Workspaces.** Each workspace keeps its own panel layout, camera and selection mode.

## Open from the model editor

- importing animations;
- angle-based unwrapping and hand-moving UVs in the UV pane; dropping vertices that decimation leaves unused;
- adding and removing graph nodes and transitions;
- matching the game's exact orthographic coverage for physics meshes; writing the 49 hulls whose true hull needs more than 255 half-edges exactly; one morph mesh whose grid is full.