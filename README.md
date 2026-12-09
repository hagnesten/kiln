# Kiln

Kiln is a 3D modeling studio: model, sculpt, rig, animate, bake and render meshes for stills, video and any game engine. It opens and saves FBX, glTF, OBJ, SMD and DMX, renders with its own path tracer and writes MP4, and also reads and writes compiled Counter-Strike 2 `.vmdl_c` models directly. It is written in C++ without the C runtime or third-party libraries and ships as a single executable.

![Kiln with the chicken open in the Layout workspace](docs/media/kiln-layout.png)

## Workspaces

The top bar switches between workspaces. Each one sets up the viewport and panels for one job and keeps its own panel layout, camera, selection mode, gizmo and shading; the model and its history are shared.

| Workspace | Set up for |
| --- | --- |
| Layout | Outline, viewport, inspector and history |
| Model | Selection, mesh edits, subdivision, voxel remesh and decimation, in clay shading |
| Sculpt | Eleven brushes with mirror, stroke spacing and front-face masking |
| Weights | Painting skin weights on the picked bone |
| Rig | Bones, attachments and hitboxes in the viewport |
| Animate | Clips, the animation graph, curves, keys and onion skins |
| Physics | Collision hulls, spheres, capsules, triangle meshes and ragdoll joints |
| Ship | Model checks, then `.vmdl_c`, VPK, ModelDoc `.vmdl` or glTF output |

![Sculpt workspace with the brush panel](docs/media/kiln-sculpt.png)
## Modeling

| Tool | What it does |
| --- | --- |
| Subdivision | Loop subdivision, one to three levels. Open and non-manifold edges stay sharp, UV seams stay closed, and UVs and skin weights are interpolated. |
| Sculpting | Draw, clay, inflate, blob, smooth, flatten, scrape, pinch, crease, grab and layer. Vertices are welded by position so seams never open, and each stroke is one undo step. |
| Voxel remesh | Rebuilds a draw call as one closed, even surface. Inside is decided by six ray-crossing votes per grid corner, the surface is meshed with surface nets, every vertex is projected onto the nearest original triangle, and UVs and skin weights carry over by barycentric interpolation. |
| Booleans | Union, subtract and intersect between two draw calls or a call and a sphere or box, on the same distance fields as the remesher: closed results, cuts that follow the shapes exactly, attributes carried over. |
| Body builder | Builds a skinned body around a skeleton from capsules, spheres, boxes, ellipsoids and rings that blend smoothly, then unwraps it. |
| Mesh edits | Vertex, edge and face selection, edge loops and rings, a move/turn/scale gizmo with proportional falloff, extrude, inset, rounded bevels, loop cut, knife, bridge, fill, grid fill, split, merge, mirror and flip, with normals and tangents recomputed. |
| Baking | High-to-low tangent-space normal and ambient occlusion maps through the path tracer's tree, on every core, with PNG and material output. |
| Multiresolution | Kept subdivision levels: sculpt on the top level, switch levels with exact undo, bake down to the level you ship. |
| Retopology | Quad remeshing that follows a smoothed curvature field with every vertex on the original surface, and shrinkwrap onto another surface. |
| Decimation | Quadric edge collapse that keeps seams and open edges. |
| UV unwrapping | Seam detection, flattening and chart packing, shown in a UV pane. |
| Texture painting | Fill, masks, patterns, grime, baked ambient occlusion and relief that becomes a normal map. |
| Rendering | An offline path tracer for studio renders and turntables written as H.264 MP4. |

## Counter-Strike 2

- Start a model from nothing (a box, sphere, cylinder, plane, cone or torus, or any `.fbx`, `.glb`, `.obj`, `.smd` or `.dmx`): Kiln writes every block of the `.vmdl_c` itself, with no game files needed.
- Open `game\csgo\pak01_dir.vpk` (Ctrl+Shift+O) to browse every model, or start from a prop, character, rifle, knife, creature or civilian template.
- Edit meshes, materials, skeletons, weights, hitboxes, physics, attachments, animations, animation graphs and events.
- Save as `.vmdl_c` at the model's game path. The saved file is read back and compared block by block.
- Pack models and clips into a `.vpk` that mounts like game content, or write ModelDoc `.vmdl` source with its meshes as `.glb`.
- Meshopt vertex and index buffers, compressed normals and tangents, KV3 in all its encodings and convex hulls are read and written by Kiln itself. Binary KV3 is written as version 5, the layout the game ships: a string and side buffer, a main buffer with member counts, values and types, blob sizes and the 0xFFEEDD00 end marker, LZ4 buffers, and blobs in 16 KB LZ4 frames.

Formats: FBX (binary, 7.4 written, 7.x read), glTF 2.0 (`.glb`), Wavefront OBJ, Valve SMD and DMX (keyvalues2 text and binary), for both import and export.

## MCP

`Kiln.exe --mcp` runs an MCP server on standard input and output. It exposes 95 `model_` tools: open archives and models, read and set any field, every modeling and sculpting tool, rigging, physics, animation, painting, rendering, checks and saving. Add it to a client as a stdio server:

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

## Tests

Each test runs headless against the game archive and writes a report.

| Command | Checks |
| --- | --- |
| `--model-remesh-all <pak01_dir.vpk> --model-out <report>` | Every 5th model remeshed into a closed surface with every vertex on the original surface, an identical reload and an exact undo |
| `--model-subdivide-all` | Every model subdivided once with four times the triangles, no opened seams, identical reload, exact undo |
| `--model-sculpt-all` | Every 10th model takes a stroke of each brush; nothing outside the brush moves and every stroke undoes exactly |
| `--model-edit-all`, `--model-mesh-all`, `--model-hull-all`, `--model-weights-all` and more | The full list is in [docs/models](docs/models/README.md#gates) |

`--capture <prefix> --script-file <file>` renders the interface headless and writes PNG screenshots; the scripts in `docs/models/captures` make the images in this repository.

## Source layout

| Folder | Contents |
| --- | --- |
| `src/base` | Lists, text, math, sorting, compression and file helpers |
| `src/platform` | Windows and Linux system calls, files, threads and windows |
| `src/render` | Direct3D 11 renderer, canvas, fonts, path tracer, PNG and H.264 |
| `src/assets` | Source 2 resources, KV3, models, meshes, hulls, remeshing, sculpting and file formats |
| `src/editor` | The model editor: views, tools, MCP table and test modes |
| `src/shell` | Window, widgets, theme, workspaces, start page, capture and MCP server |