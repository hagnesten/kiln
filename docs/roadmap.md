# Roadmap

Kiln is a general-purpose modeler: for renders and video, for any game engine, and for Source 2, which is one output format among others. What works today is in the [README](../README.md), [docs/models](models/README.md) and the [coverage table](coverage.md). This page lists what is still open inside features that are otherwise in.

## Next

1. **Objects.** An "each origin" pivot for several objects, keeping the model drawn while a scene object's mesh is edited, and picking scene items by clicking them in the viewport.
2. **Modifiers on the model.** Applying the live stack into the model file.
3. **Clicking instead of rules.** Edge weights and material slots are placed by angle, direction, height or exact coordinates; clicking single edges and faces of an object opened for editing is next.

## Open items by area

| Area | Still open |
| --- | --- |
| Objects | The model's own mesh is set aside (not drawn) while a scene object is edited |
| Edit tools | Edge weights by clicking single edges |
| Materials | More than one picture per material in the image node (it reads one .png or .jpg, in renders only), a separate scatter distance per color and the subsurface walk on the graphics card (the walk uses one radius and the processor), index of refraction priorities for overlapping glass (nested media are tracked for scattering only), material slots by clicking faces |
| Rendering | Textures, shader nodes, volumes, fog, HDR skies, caustics, light linking, holdouts and motion blur on the graphics card (those scenes trace on the processor); importance sampling of bright suns in .hdr images, which stay noisy at low sample counts |
| Simulation | Exact collision shapes (rigid bodies collide as boxes on the ground and as spheres with each other; cloth, particles, hair and fluid rest on the true faces of a box-shaped passive object, and on a sphere around any other shape), exact cloth self-collision (cloth keeps its own points apart, which stops folds passing through each other at the mesh's density but not between points and faces), a smoother fluid surface (the surface wraps the drops at up to 72 cells across, so thin sheets look lumpy) |
| Sculpting | Dyntopo that lowers detail (it splits long edges and removes slivers under a tenth of the detail size, but does not collapse merely short edges: a wider collapse creased the surface in testing); dyntopo during a stroke (it runs after the stroke ends); image alphas |
| Painting | Brush painting on scene objects (brushes paint the model's texture) |
| Animation | Per-axis limits in limit rotation (it is one cone angle); twist and stretch along the curve in spline IK (bones keep their length and roll); pose library thumbnails; a visibility test in heat weights (a bone hidden behind other surface still heats it); box select of keys in the graph editor |
| Files | Linking lights, cameras and whole collections from another project (objects link today); asset tags |
| Grease pencil | Drawing onto scene objects (strokes land on the model's own surface or on the sheet through the 3D cursor); fills are one flat color with no gradient or texture |
| Compositing | Compositing a sequence of saved frames; spill removal after a color key |
| Video | Compressed audio (AAC), turning and cropping strips (they move, scale and wipe), fonts for text strips (titles use one built-in capital-letter face), the sound track of a video strip (only its pictures are used) |
| Camera tracking | H.264 footage with CABAC or B-frames (baseline H.264, Motion-JPEG, uncompressed AVI and picture sequences are read) |
| Scripting | Conditions and functions in scripts and add-ons (values, maths and loops are in) |
| Physics meshes | Matching the game's exact orthographic coverage (it is estimated on a 9x9 grid) |
| Platforms | macOS is not built or tested (no Apple hardware here). ARM64 Linux builds and passes the self-tests under QEMU emulation but has not run on ARM hardware; ARM64 Windows is not built: it needs the MSVC ARM64 build tools component, which is not installed on the build machine. The graphics card tracer on Linux was run on Mesa's software driver only |

## Checked only by round trip

Alembic, binary USD and Source 1 files are written and read back by Kiln's own readers. They have not been opened in another application or loaded in the games, because none of those are installed on the machine Kiln is developed on.