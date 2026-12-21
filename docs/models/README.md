# Editing models

Kiln opens, edits and writes Source 2 models (`.vmdl_c`) directly; the Counter-Strike 2 game files are the test set: every resource block is kept, edited blocks are rewritten, and a saved model reloads with identical blocks.

## Setup

1. Open `game\csgo\pak01_dir.vpk` with the archive button in the top bar (Ctrl+Shift+O), or start Kiln with `--archive <path>`.
2. Pick a template on the start page, or browse the archive's models and open one.
3. Switch workspaces in the top bar: Layout, Model, Sculpt, Weights, Rig, Animate, Physics and Ship each set up the viewport and panels for that job. Each workspace keeps its own panel layout (saved as `model-layout-N.txt`), camera, selection mode, gizmo and shading; a workspace not yet visited starts from its own default panels.

Most CS2 agent models (`characters/models/ctm_*`, `tm_*`) in `pak01` are 24-vertex placeholder cubes. Weapons, props and creatures such as the chicken are full models.

## Models from nothing

Kiln writes a whole `.vmdl_c` itself, with no game archive and no template (`assets/model_build`): the render mesh (`MDAT`), the vertex and index buffers (`MBUF`, float positions and UVs and CS2's packed 32-bit normal and tangent), the control block, the external references (`RERL`, each id the MurmurHash64B of the lowercase path with seed `0xEDABCDEF`), the compile info and the model data. The KV3 blocks are written as text and read with Kiln's own KV3 reader, and the document is saved with the same writer as every edited model.

- The start page's Box, Sphere, Cylinder, Plane, Cone and Torus buttons, `modelnewempty <shape> [size] [path] [material]` and `model_new_empty` start a model from a primitive. The default material is `materials/dev/graygrid.vmat`. New models are skinned from the start: every vertex is bound to a `root` bone, so bones can be added, weights painted and clips made right away.
- The start page's Biped character, Four-legged animal and Lit scene buttons, `modelstarter <biped|quadruped|scene> [path]` and `model_starter` start from a template that needs no game files. The biped has seventeen bones and a skinned body, the quadruped twenty-three bones with a tail, and the scene is a gold torus. Each one also clears the scene and sets a PBR material, two scene cameras (`front` plus `side` or `top`) and a key light, so `model_render camera=front` works at once.
- Opening a `.kiln` file opens the project. Opening a `.glb`, `.gltf`, `.obj`, `.smd` or `.dmx` with no model open, `modelimportnew <file> [path] [material]` and `model_import_new` turn the file into a new model, with normals recomputed when the file has none. A file with a skeleton (SMD, DMX or a skinned glTF) brings its bones, ordered parents first, and its vertex weights.
- Every built model gets a collision hull of its own vertices in a `PHYS` block, with mass and inertia from the hull's volume. Point sets of more than 512 vertices are first reduced to their extreme points in 40 directions. The written hull is read back and must be a valid half-edge mesh with volume; when it is not (a flat plane has no volume), the model is written without physics.
- Triangles follow CS2's winding: across 857,261 game triangles checked by the gate, the winding agrees with the stored normal for 99.7%, and every built primitive agrees.

![A sphere started from nothing, with no archive open](../media/model-new-sphere.png)

![The chicken exported to .glb and imported as a new model](../media/model-import-new.png)

## Window

- **Outliner** (left): meshes with vertex counts, materials, body groups, LODs, the bone tree, attachments, hitbox sets and their hitboxes, physics parts, animations and sequences. Groups fold.
- **Viewport** (middle): the model with its textures. Drag to orbit, Shift-drag to pan, scroll to zoom. Bones draw as lines and dots, the picked bone and attachment are highlighted, and the hitboxes of the picked set draw as boxes and capsules on their bones. A floor grid lies under the model's lowest point, with its step picked from the model's size (1, 2 or 5 times a power of ten), every fifth line heavier, and red and green lines along x and y. It is drawn before the mesh so the model always covers it. Buttons in the top left turn bones, hitboxes, physics and the grid on and off, as do `modeloverlay <grid|bones|hitboxes|physics> [on|off|toggle]` and `model_overlay`.
- **Inspector** (right): the picked item's fields. Click any number, text or flag to change it. Numbers take sums such as `8*2`. Bones show their columns from the skeleton arrays.
- **History** (below the inspector): one step per edit. Click a step to go back to it, or use Ctrl+Z and Ctrl+Y.
- **Save** (top bar, right): a folder field and a save button. The model is written as `.vmdl_c` under the folder at its game path, then read back and compared block by block.

## Hitboxes

Hitbox bounds are stored in Source's Z-up bone space, and the editor converts them for drawing. A hitbox's fit button (also `modelfit` and `model_fit_hitbox`) sizes it to the vertices whose strongest weight is its bone. If no vertex has that bone as its strongest weight, it uses every vertex the bone touches. Boxes take the bounds; capsules run along the longest side with the radius of the widest cross side. Bones that no vertex is weighted to are refused. Each fit is one undo step.

## Moving and scaling meshes

Picking a mesh shows a field taking x, y and z offsets in Source units (Z up) and a uniform scale about the mesh's bounds center, for example `0 0 6 1.4`. The check button, Enter, `modelmove <mesh> <x> <y> <z> <scale>` or `model_transform_mesh` applies it. Edited buffers that were meshopt-compressed are compressed again with Kiln's own meshopt encoder, so they stay near their original size; zstd is dropped. For `MVTX` meshes the flags in `CTRL` are updated, and for packed `MBUF` meshes the new payload is appended and the buffer descriptor repointed. Undo restores the exact original bytes. Bounds in the model data are not updated yet.

## UV editor

`modeluv show <mesh> <call>` (or `model_uv`) opens a UV pane under the viewport. It shows the draw call's triangles in texture space, and the original seams show up as gaps between islands. `modeluv unwrap <mesh> <call> [<margin>]` makes new UVs as one undo step, with Kiln's own unwrapper (`assets/uv_unwrap`):

1. Faces are grouped into charts by their dominant axis (±X, ±Y, ±Z) and by connectivity.
2. Every vertex shared by two charts is split, through the same topology writer the geometry tools use, so each chart has its own seam.
3. Each chart is projected along its axis at one shared scale, so texel density stays even.
4. The charts are shelf-packed, tallest first, into the unit square with the given margin.

The status line reports the charts, seam vertices and the share of the square in use.

`modeluv unwrap <mesh> <call> <margin> angle` (or `method` = `angle`) flattens each chart by angle-based flattening instead of projecting it (`assets/uv_angle`). The chart's 3D angles are taken as targets, inner vertices scaled to sum to 360 degrees, and corrected with the least weighted change (weights one over the angle squared) so every triangle sums to 180 degrees and every inner vertex to 360; the corrections come from one sparse system solved by conjugate gradient (`base/sparse`). The UVs are then rebuilt from the corrected angles by least-squares conformal mapping with the two farthest vertices pinned, scaled so the chart keeps its 3D area, and mirrored if needed so no chart is inside out. A chart keeps its box projection when that has less angle error, and a draw call keeps box projection outright when the packed result would be worse, so the angle method is never worse than projection.

`modeluv move <du> <dv> [scale] [turn]` (or `model_uv` with `op` = `move`) shifts, scales and turns the UVs of the selected vertices about their UV center as one undo step. In the UV pane, selected vertices show as accent points; dragging the square moves them, with the change previewed while dragging and committed on release.

![The dust crate unwrapped into packed charts](../media/model-uv.png)

## LOD decimation

`modeldecimate <mesh or all> <keep>` (or `model_decimate`) cuts triangles for a lighter LOD with Kiln's own quadric decimation (`assets/decimate`). Each vertex carries the summed, area-weighted planes of its triangles. The cheapest half-edge collapse comes off a heap and merges a vertex into an existing neighbor, so vertex buffers stay as they are. Some vertices and collapses are protected:

- open edges and UV seams are locked, so no holes open;
- collapses that would flip a face are refused, and so are collapses that break the link condition (the two vertices may share only the two neighbors across their edge).

The removed triangles are then taken out of the index buffer, draw call by draw call: the call's index count shrinks and later calls in the same buffer move down (through the same `apply_topology` the geometry ops use). Calls split into meshlets or carrying morph targets keep them as degenerate triangles, which draw nothing. Vertices that no triangle uses any more are then dropped from the vertex buffer (`assets/vertex_compact`): the remaining vertices keep their order, and every draw call on the buffer gets new indices, a new base vertex and a new vertex range, all in the same undo step. Buffers read by meshlet, morph or multi-stream draw calls, or holding indices no draw call names, are left whole. The status line reports triangles before and after, and the real error: the largest and mean distance from each removed vertex to the triangles that replace its fan. `modelview wireframe` (or `model_view`) shows the result; the modes are lit, albedo, normals, uv, clay and wireframe.

![The chicken decimated from 7,305 to 2,191 triangles in wireframe](../media/model-decimate.png)

## Subdivision surfaces

`modelsubdivide <mesh> <call> <levels>` (or `model_subdivide`) Loop-subdivides one draw call as one undo step, one to three levels. Every triangle becomes four: an edge point takes 3/8 of its two ends and 1/8 of the two opposite corners, and every vertex moves toward its neighbors by Loop's weight (3/16 with three neighbors, 3/(8n) otherwise), so the surface smooths and gains density to sculpt or paint on. Vertices are welded by position first, so UV seams stay closed. Open and non-manifold edges are creases: their points stay on the straight edge, a vertex on two of them moves along the boundary, and a vertex on one or three or more stays put. New vertices interpolate the UVs and skin weights of the edge they split, keeping at most four bones that sum to one, and their normals and tangents are recomputed in the game's compressed format. The call gets fresh vertices, so other calls that share the buffer are untouched. Morph meshes and meshlet calls cannot take new vertices and are refused.

## Sculpting

`modelsculpt <brush> <radius> <strength> <mirror> <mesh> <call> <x y z ...>` (or `model_sculpt`) sculpts one draw call as one undo step. The stroke is a list of x y z centers in model units, each snapped to the nearest point of the surface within four radii and joined into dabs a quarter radius apart. A dab moves the position-welded vertices within the radius by a smooth (1 - (d/r)^2)^2 falloff, so UV seams never open, and only vertices facing the same way as the surface under the brush (front faces), so thin sheets are not pushed through from behind. Normals are refreshed after every dab and written back in the game's compressed format at the end.

| Brush | What it does |
| --- | --- |
| `draw` | Raises along the area's average normal. |
| `clay` | Builds up to a plane raised above the area, filling dips first. |
| `inflate` | Pushes every vertex along its own normal. |
| `blob` | Swells the area into a ball around the brush center. |
| `smooth` | Moves every vertex toward the average of its neighbors (front and back). |
| `flatten` | Levels the area onto its average plane. |
| `scrape` | Levels only what sticks out above that plane. |
| `pinch` | Pulls the surface toward the stroke along it. |
| `crease` | Cuts a groove and pinches its sides in. |
| `grab` | Moves the area by a delta, fully at the center. |
| `layer` | Raises to a fixed height once per stroke, however often it passes. |

`subtract` inverts the direction of any brush, and `mirror x|y|z` repeats every dab across that plane (for grab, with the delta mirrored too).

In the viewport, the hand button turns on sculpt mode. The inspector then shows the eleven brushes, the radius in pixels, the strength and the mirror axis; dragging on the mesh sculpts the draw call under the cursor live, Shift inverts the brush, grab follows the mouse in the view plane, and each drag is one undo step in the history. `modelsculptmode <on|off> [brush] [radius] [strength] [mirror]` sets the same from a script, and [captures/sculpt.txt](captures/sculpt.txt) subdivides the chicken twice and sculpts it:

![Sculpt mode on the twice-subdivided chicken, with the brush panel in the inspector and two strokes in the history](../media/model-sculpt.png)

![The same in the light theme](../media/model-sculpt-light.png)

## Sculpting at a million triangles

A viewport stroke runs in a sculpt session (`assets/sculpt_session`): the draw call is welded once when the stroke starts, vertices are found through a uniform grid instead of a scan, each dab moves only the vertices in its brush with the same brush code the scripted stroke uses, normals are recomputed only on the ring around what moved, and only the touched vertex range is copied to the GPU (`scene_update_range`). The model is written once, when the stroke ends, as one undo step. The grid is rebuilt only when a vertex has drifted two cells from where it was filed, and queries widen by that drift so nothing in the brush is missed. Picking the vertex under the pointer projects the mesh on every core and skips vertices no triangle uses, so subdivided meshes sculpt as well.

## Voxel remesh and booleans

`modelremesh <mesh> <call> <resolution> <smooth> <project>` (or `model_remesh`) rebuilds a draw call as one closed, even surface. The call becomes a signed distance field on a grid with `resolution` cells across its longest side: distances are exact within two cells of the surface, and inside or outside is decided by six votes per grid corner, one for each direction of a ray along each axis, counting signed surface crossings. Overlapping shells merge and small holes are bridged. Surface nets mesh the field, every vertex is projected exactly onto the nearest original triangle, and the UVs and skin weights of that point carry over by barycentric interpolation, so a remeshed character still has its texture and still bends with its bones. `smooth` relaxes the result before the final projection.

![The chicken remeshed into one closed surface, in clay](../media/model-remesh.png)

`modelboolean <op> <mesh> <call> <other> <resolution> [shape]` (or `model_boolean`) combines a draw call with another draw call of the same vertex buffer, or with a sphere (`sphere x y z r`) or box (`box x y z hx hy hz`) in model units. `union` keeps both, `subtract` carves the second out of the first and `intersect` keeps the overlap. Both sides become distance fields on one grid and are combined with min and max, so the cut follows the shapes exactly: vertices on a primitive are projected onto it analytically and vertices on a mesh onto its nearest triangle, and attributes come from the nearest original triangle. Each boolean is one undo step.

![A sphere carved through the chicken's neck and a box added at its back](../media/model-boolean.png)

![The same in the light theme](../media/model-boolean-light.png)

## Baking

`modelbake <mesh> <call> <size> <samples> <folder or -> <material or -> <high>` and `model_bake` bake a high-detail mesh onto a draw call's UVs (`render/trace/bake`). The high mesh is another draw call of the model (`call <mesh> <call>`) or a `.glb`, `.obj`, `.smd` or `.dmx` file. Each texel's low-surface point and tangent frame come from rasterizing the draw call's triangles in UV space. A ray finds the high surface through the path tracer's tree: in cage mode from a cage around the low surface inward, taking the outermost surface; in nearest mode both ways, taking the closest. Back faces are skipped by excluding their triangles and tracing again, so a front face lying exactly on a back face (double-sided cards) is still found. The high normal is written in the low surface's tangent space. Ambient occlusion is a cosine-weighted hemisphere of rays, stratified and seeded per texel, so a bake on one thread and on every core gives the same bytes. Texels outside the UVs are padded from their neighbors.

The occlusion darkens the draw call's paint canvas in the viewport. With a folder, color, normal and occlusion PNGs and a `.vmat` source naming them (`TextureColor`, `TextureNormal`, `TextureAmbientOcclusion`) are written, and the draw call is pointed at the new material: its `m_material`, the model's material group and the external references are updated in one undo step (`assets/material_slot`).

## Multiresolution

`modelmultires add <mesh> <call> <levels>` (or `model_multires` with `op` = `add`) keeps the draw call as level 0 and subdivides it up to four levels, keeping a copy of the model at every level, and leaves you on the top one. Sculpt there with any brush. `modelmultires level <n>` switches levels; the level you leave keeps its sculpting, and the switch is one undo step that restores the exact blocks. `modelmultires bake <size> <samples> <folder> <material>` traces the top level down onto level 0's UVs in nearest mode, so detail above and below the smoother level 0 surface is caught, and ends on level 0, the level that ships.

## Retopology

`modelquadremesh <mesh> <call> [resolution] [relax]` and `model_quad_remesh` rebuild a draw call as quads that follow its curvature (`assets/quad_remesh`). The call is voxel-remeshed into a closed surface whose faces are the quads of surface nets. At every vertex the principal curvature direction is estimated from how the original surface's normal turns along each edge, and stored as a four-way cross field (angles times four, so a direction and its right angles are the same). The field is smoothed over the surface for 40 rounds, with strongly curved regions holding their direction and flat regions taking their neighbors'. Then each vertex moves toward the spot its neighbors ask for, one even edge length away along the field axis closest to each edge, and is projected exactly back onto the original surface through the path tracer's tree (`render/trace/nearest`), for the given number of rounds, on every core. UVs and skin weights carry over from the nearest original triangle. The report gives how well edges follow the field before and after relaxing.

`modelshrinkwrap <mesh> <call> <offset> <target>` and `model_shrinkwrap` move every vertex of a draw call onto the nearest point of another draw call (`call <mesh> <call>`) or a mesh file, optionally pushed out along that surface's normal, as one undo step (`assets/shrinkwrap`).

![A torus quad remeshed at 40 cells, shown in wireframe](../media/model-quad-remesh.png)

## Mesh buffer compression

CS2 stores most vertex and index buffers meshopt-compressed. Kiln decodes them and encodes them again with its own encoders: vertex buffers as zigzag deltas per byte lane in 16-value groups (version 0, and version 1 with 8- or 16-bit delta channels picked per 4-byte column and a 0/1/2/4/8-bit or literal mode per lane), index buffers with the edge and vertex FIFOs (versions 0 and 1, matching the original buffer). Re-encoded triangles can come back rotated (b c a instead of a b c), which keeps their winding, as in the reference codec. `modelbuffers` (or `model_buffers`) lists every buffer of the open model with its element count, stride, compression, stored size and encoded size, and checks that each one decodes back exactly.

## Selecting and moving vertices

Ctrl-drag in the viewport draws a box and selects the vertices inside it; Ctrl+Shift adds to the selection. When the model is animating, the box uses the posed vertices. Selected vertices show as accent dots. While a selection exists, a panel at the top of the inspector shows the count, a grow button (adds every vertex sharing a triangle with the selection), a clear button and a move field (x y z in Source units, then a scale about the selection's center). Moving is one undo step. The minus button deletes every face whose three corners are all selected. Deleted triangles are collapsed in the index buffer, which is written again (meshopt-compressed if it was), so draw call ranges stay valid. Scripts and MCP select by rule: `modelselect mesh <n>`, `modelselect above <height>`, `modelselect below <height>`, `modelselect grow`, `modelselect clear`, `modelmovesel <x> <y> <z> <scale>` and `modeldeletefaces`, or `model_select`, `model_move_selection` and `model_delete_faces`. `modelselect loop` and `modelselect ring` take the edge between the first two selected vertices and select the edge loop running through it or the ring of quads across it.

Loops and rings work on quads (`assets/poly_loops`): two triangles that share their longest edge and lie nearly flat (normals within about 20 degrees) count as one quad. A loop continues straight through each vertex with four quads around it; a ring crosses each quad to its opposite side. Both stop at a border, a triangle or a pole, and close when they come back around.

## Transform

`modeltransform <x> <y> <z> <rx> <ry> <rz> <scale> [<radius>] [<snap>]` and `model_transform_selection` move, turn and scale the selection about its center in one undo step: rotation in degrees about x, y and z, then the uniform scale, then the move. With a radius, vertices outside the selection follow with a smoothstep falloff by their distance to the nearest selected vertex (proportional editing), and vertices beyond it stay exactly where they were. With a snap, the move is rounded to that grid step. Normals and tangents of the moved vertices are recomputed.

The strip at the bottom left of the viewport switches between vertex, edge and face selection and turns on the move, turn or scale gizmo (`modelselectmode`, `modelgizmo`, `model_select_mode`, `model_gizmo`). In edge mode a box keeps only vertices joined by a triangle edge to another picked vertex; in face mode only the corners of triangles whose three corners are all inside (`assets/select_modes`). The gizmo sits on the selection's center with one handle per Source axis, in the axis colors of the view cube. Dragging a handle moves the selection along it, turns it about it, or scales it, with the amount shown beside the pointer, and the result is one `model_transform_selection` step on release. Shift snaps to whole units, 15 degrees or tenths.

![A box with a five-segment rounded bevel on its top, face selection and the move gizmo](../media/model-bevel-gizmo.png)

## Geometry

The geometry row of the selection panel, `modelgeometry <op> [<amount>] [<depth>]` and `model_geometry` change the mesh's topology. A face counts as selected when all three of its corners are. Every operation is one undo step:

- **extrude** moves the selected faces outward by the amount in units and closes the sides with walls;
- **inset** pulls the border of the selected faces in by the fraction, with walls joining it to the old border;
- **bevel** insets by the fraction, then raises by the depth. With more than one segment (the fourth script argument, or `segments` over MCP) the edge is rounded: the bevel is made of that many inset-and-raise steps whose heights follow the sine and whose widths follow one minus the cosine of a quarter circle, so the profile is round and the totals are exactly the asked width and height (`assets/poly_bevel`). A selection that touches an edge shared by three or more faces is refused, since no wall can close it;
- **split** gives the selected faces their own vertices;
- **weld** (or **merge**, merge by distance) merges selected vertices closer than the amount and drops triangles that collapse;
- **mirror** copies whole draw calls across axis 0, 1 or 2 with the winding reversed;
- **bridge** removes two separate groups of faces and joins their borders with a tube;
- **flip** reverses the winding of the selected faces;
- **normals** recomputes the smooth normals and tangents of the selected vertices;
- **loopcut** cuts the ring of quads across the edge between the first two selected vertices, with the amount as the number of cuts. Triangles next to the ring that touch a cut edge are split too, so the mesh stays closed;
- **fill** closes every hole in the draw call whose border runs through the selection, ear-clipping each border loop;
- **knife** cuts the selected faces along the plane through the selection's center, with the amount as the offset along the axis given by the depth (0, 1 or 2). Every new vertex lies on the plane;
- **gridfill** fills a hole whose border has an even number of vertices with a grid of quads. The border is split into four sides (the amount sets the columns, 0 picks a square-ish split) and the inner points come from a Coons patch of the four sides, so a flat hole fills flat and a curved one follows its border (`assets/grid_fill`);
- **degenerate** (degenerate dissolve) collapses every selected edge shorter than the amount onto its lower-numbered end and drops the faces that collapse, plus any selected face whose height is under half the amount, so slivers and zero-area triangles go away;
- **symmetrize** deletes the selected faces on one side of a plane through the origin and rebuilds them as a mirror of the other half (`assets/mesh_tools`). The amount picks the side: 0, 1 or 2 copies the +x, +y or +z half onto the minus side, 3, 4 or 5 copies the minus half over. A face belongs to the side its center is on; corners of kept faces that poke past the plane are moved onto it, and vertices on the plane are shared by both halves, so the seam is welded. Mirrored vertices copy UVs and weights from their partners and get recomputed normals;
- **snapsymmetry** (snap to symmetry) keeps the topology and moves each selected vertex on the minus side onto the mirror of its nearest partner on the other, within 5% of the model's size, with the same amount codes. Vertices within a thousandth of the model's size of the plane snap onto it. It suits a mesh that is nearly symmetric; a lopsided one is better rebuilt with symmetrize.

![A sphere pushed to one side, then symmetrized: the minus half is rebuilt as a mirror and welded along the plane](../media/model-symmetrize.png)

New vertices on a cut edge are blended from the endpoint with the lower position, so the two copies of a seam vertex come out bit-identical and the seam stays shut.

Vertices that share a position, such as the two sides of a UV seam, move together and count as one when finding borders, so seams inside a selection do not open. New vertices copy every attribute (UVs, weights) from the vertex they come from and get recomputed normals, then become the selection, so extrudes chain. Kiln grows the vertex and index buffers (`assets/mesh_topology`). It writes the new element counts, shifts the start index of every later draw call that shares the index buffer, and updates the draw call's index count and vertex range and its scene object's bounds. A 16-bit index buffer becomes 32-bit when a new vertex needs it. No CS2 draw call uses meshlets, and edits to one are refused. Morphing meshes (223 draw calls on agents) store their morph targets as rectangles on a grid of `m_nWidth × m_nHeight` cells, with one cell per vertex numbered across all of the mesh's vertex buffers. Every grid in the game is large enough for its mesh's vertices. So new vertices can go at the end of the mesh's last buffer, where they take no morph deltas and leave the morph rectangles untouched. When the grid is full, it grows by whole rows (`m_nHeight`): cells are numbered row by row at a fixed width and the rectangles' atlas coordinates are normalized, so every existing cell and delta stays where it was, and undo restores the old height. Edits that would renumber vertices are refused with that reason.

## Normals and tangents

CS2 packs a normal and a tangent into each vertex in one of two formats, and Kiln reads and writes both itself (`assets/normals`):

- **32-bit packed frame** (`R32_UINT`): 1 bit of tangent sign, 11 bits of tangent angle and 10 + 10 bits of an octahedral normal. The tangent angle turns around the normal from a basis built from the normal alone.
- **8-bit compressed pairs** (`R8G8B8A8`): two bytes per direction, each byte folding a sign into the top of a 7-bit value. The second byte of the tangent pair carries the bitangent sign.

Float normals are read as they are. `--model-normals-all` decodes every normal in the game against smooth normals Kiln builds from the triangles. The two compressed formats agree with the geometry as well as the uncompressed float normals do: mean dot products of 0.84 and 0.80 against 0.81. All 14.6 million packed and 10.2 million 8-bit normals encode back to the same normal and tangent. Packed normals on the octahedron's fold can come back with different bytes, which decode the same way. 11,191 stored 8-bit values (0.1%) are outside the format's own range, with both magnitudes summing past 63, so nothing can encode them.

Smooth normals average the face normals of every triangle at a position, so the two sides of a UV seam match. A face pointing the opposite way at the same position, as on double-sided glass, is left out. Recomputed tangents keep the stored tangent's direction, made perpendicular to the new normal, and its sign. Extrude, inset, bevel, mirror and bridge recompute the normals of the vertices they make, decimation recomputes every normal of the buffers it changes, and `modelgeometry normals` does it for the selection.

![The chicken's head and tail extruded 0.6 units, with the 1,974 new vertices selected and the geometry row in the selection panel](../media/model-geometry.png)

## Weight brush

With a bone picked in a skinned model, the pencil toggle in the viewport turns on the weight brush. Dragging paints that bone's weight with a 36-pixel brush, and Shift removes it. Each dab centers on the nearest camera-facing vertex under the cursor. It adds 0.08 times a smooth falloff, (1 − (d/r)²)², to every vertex within the brush's radius in units, and weights stay at four bones summing to one. The stroke shows live and becomes one undo step when the button is released. `model_brush` (bone, center vertex, radius, strength, subtract) does one dab from scripts.

## Skin weights

Picking a bone shows the vertices it moves as dots, more opaque where the weight is higher. CS2 characters often skin through `_ENV` helper bones; `model_bone_weights` lists the bones that actually carry weight. With vertices selected and a bone picked, the person button in the selection panel binds those vertices fully to that bone (`modelbind <bone>`, `model_bind_vertices`). The vertex buffers' blend indices and weights are rewritten. If the bone is not yet in the mesh's slice of `m_remappingTable`, it is inserted there and the starts of later meshes shift. The edit covers both blocks and the buffers in one undo step.

## Skeleton

Picking a bone shows a bone panel above its fields:

- **Rename** (`modelrenamebone <bone> <name>`, `model_rename_bone`) replaces the name wherever a bone is named: the model skeleton, every mesh skeleton (bone and parent names), hitboxes, attachment influences, physics bodies and embedded animation channels. Physics bodies also store a MurmurHash2 of each lower-cased bone name (seed `0x31415926`; all 1,350 in the game match), so those hashes are recomputed.
- **Parent** (`modelreparent <bone> <parent>`, `model_reparent_bone`) moves the bone under another one and keeps its world pose by recomputing its local transform. The new parent has to come earlier in the skeleton and must not be below the bone. Mesh skeletons get the new parent name. `-` or an empty field means the root.
- **Bind pose** (`modelbindpose <bone> <x> <y> <z> [<rx> <ry> <rz>]`, `model_bind_pose`) sets the bone's local offset, and its rotation in degrees when given. The inverse bind matrices of the bone and every bone below it are recomputed from the skeleton, so the mesh stays where it is at rest. Across the game, 24,544 of 24,546 stored inverse bind matrices equal the ones Kiln computes.
- **Add** (`modeladdbone <name> <parent> <x> <y> <z> [<rx> <ry> <rz>]`, `model_add_bone`) appends a bone to every skeleton array, under a parent and at a local offset.
- **Remove** (`modelremovebone <bone>`, `model_remove_bone`) deletes a bone that no vertex is skinned to and no hitbox, attachment, physics body or mesh skeleton uses, and otherwise says which one does. Its children move to its parent and keep their world pose; later parent indices and the bone remapping table shift down.

Picking an attachment shows a field to move it on its bone (`modelattach <name> <bone> <x> <y> <z>`, `model_attachment`, which also adds a new attachment when the name is new). Every skeleton edit is one undo step across all the blocks it touches.

## Painting weights

With vertices selected, the selection panel has a weights row: an amount field and eight buttons. Add, subtract and set need a picked bone.

- **Add**, **subtract** and **set** change the picked bone's weight by or to the amount. The other bones scale to fill the rest; set keeps at most three of them so the bone ends at exactly the amount.
- **Smooth** blends each vertex with its triangle neighbors, the vertex itself counting twice.
- **Normalize** keeps the four strongest bones and makes them sum to one.
- **Mirror** copies from the vertex on the other side and swaps left and right bones by name (`_L`/`_R`, `_l`/`_r`, `Left`/`Right`). The mirror axis is the one along which the named left and right bones are furthest apart.
- **Auto** weights from the distance to each deforming bone (to the segment toward its children), using the four nearest.
- **Transfer** copies from the nearest vertex of another mesh, whose number goes in the field.

Weights are stored as four 8-bit values. Kiln rounds them so they always sum to exactly 255, and new bones go into the mesh's remapping table. Scripts use `modelweights <op> [<bone>] [<amount or mesh>]` and MCP uses `model_weights`. Each edit is one undo step.

## IK

`modelik <bone> <x> <y> <z>` (or `model_ik` with mode `two_bone`) bends the bone's parent and grandparent so the bone reaches the target, like a foot or hand. The bend stays in the chain's current plane, and both bone lengths are kept. Out-of-reach targets straighten the chain toward them. `modellookat <bone> <x> <y> <z>` (mode `look_at`) turns the bone so its forward axis points at the target, like a head. Targets are in Source units. Each solve starts from the current pose, animated or bind, and the result skins the mesh like an animation frame. Picking another animation or stopping returns to normal playback. The self-test checks reach, length keeping, straightening and look-at direction.

Aim IK (`modelaim <bone> <chain> <x> <y> <z> [<attachment>]`, or `model_ik` with mode `aim`) turns a chain of bones ending at the bone. A pass goes from the top of the chain down, and each bone turns by its share of the angle between the aim axis and the target, so the turn spreads along a spine or neck. The aim axis is the bone's forward axis, starting at an attachment such as a muzzle when one is given. Passes repeat until the error is under a hundred-thousandth of a radian. The status line reports how many degrees off it ends.

![The chicken's head and neck aimed at a point to the side](../media/model-aim.png)

## Physics shapes

The shield button, or picking a physics part, draws the model's collision shapes on their bones: convex hulls from their vertex and half-edge data, spheres and capsules. The picked part is highlighted. A hull whose half-edges do not pair up (each edge's twin must point back to it) is skipped rather than drawn wrong.

Picking a physics part shows the same move field as meshes: x y z in Source units, then a scale about the part's center (`modelmovephysics`, `model_transform_physics`). Convex hulls have their vertex positions, plane offsets (each plane n·p = d becomes n·p = s·d + n·k), bounds, centroid, radii, volume, surface area and orthographic areas updated. Spheres and capsules have their centers and radii updated. Triangle meshes have their vertices and the boxes of their tree moved and scaled, so the tree stays valid. The edit is one undo step.

## Physics triangle meshes

Mesh parts hold vertices, triangles and a bounding-volume tree of 32-byte nodes (`assets/phys_mesh`). Each node is a box (minimum, then maximum) with two words. In an inner node, the top two bits of the first word give the split axis, and the rest give the right child's distance from the node, with the left child next to it. In a leaf, the top bits are 3, the rest the triangle count, and the second word the first triangle. Every one of the game's 4,918 physics meshes checks under this reading: every triangle sits in exactly one leaf, inside every box above it.

The viewport draws mesh parts as triangle outlines (up to 20,000 triangles per mesh). `modelphysmesh <row> rebuild` (or `model_physics_mesh`) builds the tree again with Kiln's own builder: median splits on the longest axis of the triangle centers, four triangles per leaf. `modelphysmesh <row> selection` replaces the part's first mesh with the selected render faces in the part bone's space. Each is one undo step. The stored orthographic areas are multiples of 1/81, so they come from a 9×9 grid. Kiln's estimates (cell centers, cell overlap and box overlap) match a quarter of the game's values, so edits keep the stored values and only meshes built from a selection get the cell-center estimate.

## Rebuilding hulls

Kiln has its own convex hull builder (`assets/quickhull`): quickhull in double precision, where each triangle keeps its three neighbors and the faces an added point sees are found by walking outward from the face it was picked for, so the visible region is always connected and its horizon is one closed loop. Collecting every face the point is above instead lets near-flat slivers far away join the region, and on some game meshes the triangle count then grew without end. Coplanar triangles merged into polygon faces, and a convexity check. Faces that still overlap on one plane (quickhull can leave a sliver polygon inside a larger one) are merged into a single polygon: every corner of each must lie within 1e-5 of the scale of the other's plane and they must share an edge, and the new face is the 2D convex hull of their corners. Without this, overlapping faces were counted twice and the volume came out up to 66% too large. A hull that fails the check, with up to 160 points, is built again exactly by enumerating supporting planes. Flat point sets get a two-sided polygon. The writer (`assets/hull_write`) turns the hull into CS2's half-edge layout: vertices with one outgoing edge each, edges as 4 bytes (next, twin, origin, face) with twins in pairs, faces as one edge each, and planes as normal and offset. It also writes volume, surface area, centroid (the average of the vertices, as CS2 stores it), bounds and the maximum radius. The support-vertex map is cleared on rebuilt hulls.

With a physics part picked, the refresh button rebuilds all its hulls from their own vertices (`modelhull`, `model_hull`). The shield button replaces the part's first hull with the hull of the selected mesh vertices, taken into the part bone's space (`modelhull selection`, `model_hull` with `from` = `selection`). A hull over the format's limit of 255 half-edges is split exactly (`assets/hull_split`): it is cut by axis planes through its vertex centroid, each side keeping its own vertices plus the points where hull edges cross the plane, until every piece fits; the pieces become sibling hulls of the part and together cover exactly the true hull. Each rebuild is one undo step.

Before writing, faces are wound to agree with their outward planes, and then with their neighbors, starting from the largest face, so sliver faces whose plane normal is unreliable are not flipped. A vertex that lies on another face's edge is inserted into that edge, and an edge that still has no twin takes the chain of vertices its neighbors run along it, so half-edges can pair. A collinear corner is dropped only where it is collinear in every face that uses it. When the floating-point hull still does not close (near-flat debris where quickhull leaves overlapping or three-way faces), `build_exact_hull` builds it again exactly: the points are snapped to a 1/65536 grid, every orientation test is an exact 128-bit integer determinant, and exactly coplanar triangles are merged into one polygon from their boundary loop, so the faces always close and pair. The only hulls left that cannot be written exactly are the 49 whose true hull needs more than the format's 255 half-edges; `store_hull` writes the hull of their support points, retrying with fewer directions (40, 26, 17, 11, 7) until one fits.

## FBX

Kiln reads and writes binary FBX itself (`assets/fbx_io`), the format Roblox Studio, Unity, Unreal, Maya and most other tools exchange. Opening a `.fbx` with no model open starts a new model from it, and `modelexport <path.fbx>` (or `model_export_file`) writes the open model. The writer produces FBX 7.4: the header extension, file id, global settings (Y up, 2.54 cm per unit so Source inches keep their size), definitions, one mesh model with its geometry (polygon vertex indices, per-corner normals, an indexed UV layer and per-polygon materials) and one Phong material per draw call material, connected in the object graph, with the standard footer. The reader takes FBX 7.x, including the 64-bit node headers of 7.5 and later and deflate-compressed arrays. It applies each mesh model's local translation, rotation (XYZ order) and scaling, converts Z-up files to Y-up and scales by the file's unit factor. Polygons are fanned into triangles and identical corners are welded. Skeletons, skin weights and animation in FBX are not read or written yet.

## glTF, OBJ and SMD export and import

The package button by the save folder exports the open model, with its edits, as `<folder>\<model>.glb` (`modelexport <path>`, `model_export_gltf`). The file holds LOD 0 with positions, normals, UVs, materials by name, the skeleton as a glTF skin with each joint named after its bone, and every embedded animation. Kiln reads glTF binaries with its own reader (`assets/gltf_read`): accessors of every component type, strides, normalized weights, the node tree and skins.

The import button reads the `.glb` of the same name back (`modelimport <path>`, `model_import_gltf`). When the file has the model's vertices, as an export reshaped in Blender does, its positions replace the model's in every buffer as one undo step.

`modelexport` and `modelimport` (and `model_export_file`, `model_import_file`) pick the format by extension:

- `.obj` holds every vertex in model order with its normal and UV, Y-up like glTF, and LOD 0 faces grouped by part with `usemtl` set to the material path.
- `.smd` is Valve's text format in Source's Z-up axes: the bone list, the bind skeleton as local positions and Euler angles, and LOD 0 triangles with up to four weighted bones per corner.

- `.dmx` is a keyvalues2 DMX `DmeModel`: joints with local transforms and children, one `DmeMesh` whose vertex data holds positions, normals, UVs and four blend weights per vertex, and one face set per part.

Kiln writes and reads them all itself (`assets/obj_io`, `assets/smd_io`, `assets/dmx`). An import into the existing vertices must have the model's vertices (`.obj`) or its LOD 0 triangles in the exported order (`.smd`). Positions within text rounding of the current ones keep their exact values, so an unchanged file moves nothing.

## Importing new meshes

`modelimportmesh <path> [<mesh>] [<call>] [noskeleton]` (or `model_import_mesh`) brings new geometry from a `.glb`, `.obj`, `.smd` or `.dmx` into a draw call, as one undo step:

1. The file becomes one list of vertices, each with a position, normal, UV and up to four weighted bones (`assets/mesh_import`). `.obj` corners with the same position, normal and UV share a vertex, and DMX polygons are split into fans.
2. The vertices are appended to the draw call's vertex buffer, each starting as a copy of the call's first vertex so every attribute in the layout has a value. Position, UV (in the buffer's float, half or 16-bit format) and normal and tangent (in the buffer's compressed format, or recomputed from the triangles when the file has none) are then written.
3. The file's triangles replace the call's. Index counts, vertex ranges, bounds and later draw calls are updated as for topology edits.
4. Bones are matched by name. Unless `noskeleton` is given, bones the model lacks are added under their parent at the file's bind position. Weights keep the four strongest bones, are rounded to sum to exactly 255, and go through the mesh's bone remapping table.

DMX is read in both encodings. keyvalues2 text is parsed with element references by id. Binary DMX versions 1 to 5 are read: the string table, element headers, and attributes of all 14 types and their arrays. Kiln writes keyvalues2 for export, and binary 5 for its own round trip. CS2's game files contain no DMX, so the reader is checked against Kiln's writer only.

## Joints and ragdolls

Physics joints join two physics bodies, numbered as in the physics block's bone names. Each joint has a type, two frames (offset, then rotation; each frame places the joint's anchor in its body's bone space), and swing and twist limits. `model_joints` lists them with their bones, limits in degrees and anchor. For 1,124 of the game's 1,134 joints, both frames put the anchor at the same place within 0.05 units. Physics bone names can differ in case from the skeleton (`leg_upper_l` against `leg_upper_L`), so bones are matched without case as a fallback.

`modeljoint limits <joint> <swing> <twist min> <twist max>` (degrees), `modeljoint add <body1> <body2>` and `modeljoint remove <joint>` edit joints, as does `model_joint`. A new joint copies the first joint's settings, takes the second body's bone as its anchor, and gets a first frame placing that anchor in the first body's space.

`modelragdoll <seconds>` (or `model_ragdoll`) previews the model as a ragdoll. Every jointed body becomes a point that falls at 386 units/s² and lands on the ground at the model's lowest vertex. The points are stepped at 60 Hz with joint lengths, swing cones and the ground solved 12 times per step. Each body's bone is then turned toward its child body and the mesh is skinned by the result. A given time always gives the same pose. Twist is not simulated.

## Editing and saving clips

The playing game clip can be edited and saved. `modelcliprotate <bone> <x> <y> <z> <degrees>` (or `model_clip_rotate`) turns one bone about an axis in its parent space on every frame. Animated tracks are decoded, rotated and encoded again frame by frame; still tracks get a new constant rotation. The model shows the edited clip at once. `modelclipsave <folder>` (or `model_clip_save`) writes the clip as `.vnmclip_c` under the folder at its game path, then reloads it and compares every frame's track rotations. The clip encoder is the inverse of the decoder: smallest-three 48-bit rotations (the largest component's index goes in the top bits), and translation and scale quantized to 16 bits within each track's range.

## Keyframes and the dope sheet

With a game clip playing, `modelkey <bone> <frame> <rx> <ry> <rz> [<tx> <ty> <tz>]` (or `model_key`) sets a key on a bone, on top of the clip's own motion: a rotation in degrees and an optional translation in the parent's space. Rotations are interpolated with slerp and translations linearly, and they hold before the first key and after the last. After every change the clip is encoded again from an untouched copy, so keys stay editable and the clip shows them at once. `model_clip_save` writes the result. A bone that does not move in the clip is turned into an animated track first. The clip's compressed pose stream is laid out again (`assets/nm_layout`), and the new track flags, read offsets and frame offsets are written back. So any bone can be keyed, even in a clip with no motion. Translation keys widen the track's quantization range to fit the new values, and the range is written back too. `modelkey clear` (or `model_key` with op `clear`) removes keys, and `model_keys` lists them. Keyed bones appear in a dope sheet above the timeline, one row each with their keys and the playhead.

## New clips

`modelnewclip <frames> [<fps>]` (or `model_new_clip`) starts a clip from scratch for the model's skeleton. When a game clip is playing it is the template, and every bone sits in the skeleton's reference pose, or the template's first frame where the reference does not match the tracks. All tracks start constant. Keys turn the bones they touch into animated tracks, and `modelclipsave` writes the clip as `new_clip.vnmclip_c` beside the template's game path.

With no game clip playing, and no archive needed, Kiln writes the animation files itself (`assets/nm_build`). The model's own bones become a `.vnmskel_c` at `animation/skeletons/kiln/<model>.vnmskel`: bone names, parents, parent-space and model-space reference poses, with the same RED2 and DATA blocks as the game's. The clip is a `.vnmclip_c` with a resource reference to that skeleton, per-track compression settings, frame offsets, the compressed pose stream, a sync track and root motion. `modelclipsave` writes both files under the folder. `modelclipfile import` also works this way: on a model with no clip playing it makes the native skeleton first, so an `.smd`, `.glb` or `.dmx` animation becomes a new clip of a model built from nothing.

## Root motion and events

`modelrootmotion [report|scale|offset|flatten] [<x> <y> <z>]` (or `model_root_motion`) works on the playing game clip's root motion:

- `scale` multiplies every frame's root translation per axis;
- `offset` adds a straight-line drift that reaches the given amount on the last frame;
- `flatten` drops the vertical motion.

The total delta and the average linear velocity are recomputed. Valve's linear velocity is the path length over the duration; Kiln's formula matches all 127 moving clips. For the average angular velocity, Kiln's summed yaw matches 80 of them. So the stored value is kept and scaled by how much the turning changed, which leaves it exact when only the translation changes.

`modelevent [list|add|move|remove] ...` (or `model_events`) lists and edits the clip's events. They are sound, particle, ID, orientation warp, material attribute, legacy and float curve events, 4,605 across 1,083 game clips. Times are fractions of the clip: `add <id> <start> <duration>` makes an ID event, `move <n> <start> <duration>` retimes one and `remove <n>` deletes one. The timeline shows each event as a tick above the scrub bar, with its duration as a thin line. `model_clip_save` writes the edited clip.

![Event ticks on the timeline of chick_feed01, with an added event spanning 0.6 to 0.75](../media/model-events.png)

## Curve editor

The curves button on the timeline opens a curve pane for the picked bone of the playing game clip. It plots the bone's rotation as X, Y and Z Euler angles in degrees, in Z·Y·X order and unwrapped so they don't jump at ±180. The bone's keys are marked with squares and the current frame with a line. Dragging a curve up or down at a frame keys that channel to the new value and keeps the other two. The key is the rotation that takes the original clip pose to the dragged angles, so the baked clip reaches exactly that value. `modelcurve <bone> [<frame> <channel> <degrees>]` and `model_curve` show, report and set curves from scripts.

![Curve editor for neck_1 with keys at frames 60 and 120](../media/model-curves.png)

## Bevel profiles and text on curves

Curves can sweep any profile and text can follow a curve (`assets/generators/profile_mesh`, `editor/tools/curve_text`). `curvetext profile <curve> <shape>`, the Bevel profile chips in a curve's inspector and `model_curve_text` op profile pick round, square, star, diamond, gear or half, sized by the curve's radius, or the name of another curve object whose points become the profile at their own size. The profile is moved along the path on frames carried from point to point, with taper, and open curves get ear-clipped caps.

`curvetext follow <text> <curve>` stands a text object's letters on a curve: each letter is placed by its center at its distance along the path, turned to the path's direction, and letters past either end carry on straight. `curvetext fonts <text> <files> <digits>` loads extra .ttf or .otf files separated by `|` and gives each letter a digit, 0 the interface font and 1 to 9 the listed fonts. All of it saves with the project and rebuilds when the curve's points move.

![A star-profile rail and the words KILN CURVES standing on an arc in alternating fonts](../media/model-curve-text.png)

## Drawing retopology on a surface

A detailed object can be redrawn with clean, light topology (`assets/retopology`, `editor/tools/retopology`). Object > Draw retopology on the picked object, Draw in the Retopology section of the inspector, `retopo draw <object>` and `model_retopo` op draw turn on drawing: every click in the viewport lands on the reference surface, four clicks make a quad, and the strip carries on from the quad's last edge, so two more clicks make the next one. Shift+click the third point to close a triangle, Ctrl+click to start a new strip, and click near an existing corner to reuse it. Alt+drag still orbits. The waiting points, the line to the pointer and the new mesh's edges are drawn over the model, with faces turned away from the camera left out.

The new mesh is its own scene object, `<reference>_retopo`, so it saves, undoes, exports and takes modifiers like any other. Each face is turned to face the same way as the surface under it and sits slightly above it, 0.8% of the reference size, so it shows over the reference. Relax evens out the inner corners while the borders stay put, then puts every corner back on the surface; Snap pulls all corners onto the surface, for example after the reference changed. `retopo face x y z ...` adds a face from three or four points, `retopo state` reports quads, triangles, open border edges and the largest gap.

![A clean quad cage drawn around an egg-shaped metaball, with three waiting points of the next quad](../media/model-retopo.png)

## UDIM tiled textures

UVs can reach past the first unit square onto further tiles, each with its own image (`assets/udim`, `editor/tools/udim_ops`). Tile 1001 is the first square, 1002 the one to its right and 1011 the one above it; the UV pane draws the tile grid with every tile's number once UVs leave the first square. UV > Give every UV island its own UDIM tile, `udim spread` and `model_udim` op spread center each island in its own tile, and op move (`udim move 1002`) sends the selected vertices' UVs into one tile.

UV > Give every UDIM tile its own image (`udim new [size]`) makes a blank image per tile the UVs reach, and UV > Load UDIM tile images (`udim load <pattern> [size]`) reads them from files named by a pattern holding `<UDIM>` or `1001`, such as `C:\art\body.<UDIM>.png`; missing tiles stay blank. Kiln packs the tiles into one painting grid and moves every triangle's UVs from its tile into its cell, so the viewport, texture painting and renders all use the right image without any change to the shaders. UV > Save UDIM tile images writes each tile back to its own file. The UDIM tiles section of the inspector, shown while painting or with the UV pane open, has the pattern field and the New tiles, Load and Save buttons; the sets save with the project.

![A box with every face on its own UDIM tile, 1001 to 1006, and the UV pane's tile grid](../media/model-udim.png)

## Binary USD

Besides USD text, Kiln reads and writes binary USD, the crate format behind `.usdc` and most `.usd` files (`assets/usd_crate` for the container, `assets/usdc_io` for meshes). File > Import, `modelimportnew` and scene objects take `.usdc`, `.usdz` and `.usd`; a `.usd` file is checked for the crate header and read as binary or text accordingly, and a `.usdz` package is opened to its first USD layer. File > Export with a `.usdc` path writes the model as a crate.

The reader handles crate versions 0.4 and later: LZ4-packed token, field, path and spec sections, the delta-coded integer arrays, float arrays stored as integers or through a lookup table, half, float and double vectors, and values stored inline. Every Mesh prim is read with its points, faces, normals and UVs (vertex, face-varying, uniform or constant, indexed or not), left-handed orientation, and the transforms of all its parents: translate, scale, the rotate operations in any axis order, orient quaternions and full matrices, inverted operations and resetXformStack. Attributes that only have time samples use their first sample. upAxis and metersPerUnit are honored. The writer stores one Mesh under an Xform as crate 0.8 with y up, in inches.

Like Alembic, this has been checked by round trip and against hand-built files inside Kiln, not yet against files written by another app.

## Alembic

Kiln reads and writes Alembic `.abc` files in the Ogawa layout with its own code (`assets/ogawa` for the container, `assets/abc_io` for objects, properties and samples, `editor/tools/alembic_ops`). The Alembic section at the end of the inspector has the path field and the Export, Import and Preview buttons; `alembic export <file> [frames]`, `alembic import <file>`, File > Alembic and `model_alembic` do the same, and File > Export with a `.abc` path exports too.

Export writes the open model, every shown scene object as a polygon mesh in world space with UVs and normals, and the scene cameras, y up. When the scene has keys or a baked simulation, every frame is sampled: vertex positions go into the file as a point cache and camera moves as transform samples, at the scene's frame rate. Import adds the file's polygon and subdivision meshes and its cameras to the scene. Transforms (matrix, translate, rotate and scale operations, inherited down the hierarchy) are applied, faces are triangulated, and indexed or per-vertex UVs and normals are read. A mesh whose points or transforms change over time comes in with a point cache that plays with the simulation frame (Simulate > Play, `model_simulate` op frame) and saves with the project. `modelimportnew` also takes a `.abc` to start a new model from its meshes.

Files in Alembic's old HDF5 layout are not read; save them again as Ogawa. The format has been checked by round trip inside Kiln, not yet against files written by another app.

![A cloth simulation exported to Alembic and imported back as a point cache, at frame 47 of 48](../media/model-alembic.png)

## One-click auto-rig

Rig > Auto-rig the model in one click, the Rig it button in the Auto-rig section of the Rig workspace's inspector, `autorig auto` and `model_auto_rig` place a whole skeleton inside a mesh that has none (`assets/auto_rig`, `editor/tools/auto_rig_ops`). Kiln reads the mesh's shape: a model taller than it is long is a two-legged body, a long one is a four-legged animal, and Human and Animal force either. For a human it slices the mesh along its height to find the crotch, the shoulders and the hands at the ends of the arms, then places pelvis, three spine bones, neck, head, clavicles, upper and lower arms, hands, thighs, calves, feet and toes. For an animal it finds the head end and the four feet and places a spine, neck, head, two tail bones and three bones per leg. Every vertex gets heat weights from the new bones.

The rig comes with controls in a rig_controls collection: ctl_body moves the whole body through the pelvis, and each hand or foot has an empty with an IK constraint and a pole empty that aims the elbow or knee. Moving the empties poses the model. Preview joints (`autorig state`) lists where each joint would go without changing anything, and Remove rig (`autorig remove`) undoes the whole rig in one step.

![A blocky human auto-rigged, posed by moving its left hand and right foot controls](../media/model-auto-rig.png)

![A blocky dog auto-rigged with a spine, tail, neck and four IK legs](../media/model-auto-rig-animal.png)

## Path tracing on the graphics card

The path tracer also runs on the graphics card as a compute program (`render/shaders/trace.hlsli`, `render/gpu_trace`): Direct3D 11 on Windows, OpenGL 4.3 on Linux. The "graphics card" chip in the render settings, View > Path trace on the graphics card, `gputrace on` and `model_gpu_trace` switch it on for renders and for the Traced view; `gpu=true` on `model_render` asks for it for one render. It uses the same BVH, lights, surface model and sampling as the processor tracer and returns the same color, albedo, normal, depth and material buffers, so denoising, passes and line art work unchanged. Each sample is drawn in 256-pixel tiles so a long render never stalls the display driver.

| Traced on the graphics card |
| --- |
| Triangles, the ground and the sky gradient |
| Color textures, normal maps and cutout holes, sampled from one packed buffer with the same filtering as the processor |
| Shader node materials, run by the same node program as on the processor, with bump and picture nodes |
| Area, point, spot, sun and disk lights with soft shadows |
| Media inside objects, nested, and smoke and fire volumes |
| Rough, metal, glass, clearcoat, sheen, anisotropy, the subsurface wrap and the subsurface walk |
| HDR environment pictures, packed with a shared exponent per pixel |
| Depth of field, scene fog, camera motion blur and caustics |
| Holdouts, shadow catchers, a transparent background and light linking |

Everything the processor tracer does is covered. A render falls back to the processor only when the scene holds more texture than the card path takes (64 million texels) or no device can be opened, and its note says why. `gputrace` names the device in use.

Both systems run the same shader source. On Linux Kiln compiles `trace.hlsli` into SPIR-V itself (`render/shader_tree` parses it, `render/shader_words` writes the SPIR-V) for Vulkan, and also rewrites it as GLSL (`render/shader_port`) for OpenGL, which is used when no Vulkan driver is there. Setting `KILN_GPU_BACKEND=opengl` before starting Kiln picks the OpenGL path even when Vulkan is present; the self-test passes both ways.

| | Windows | Linux |
| --- | --- | --- |
| Interface | Direct3D 11 compute | Vulkan 1.1 compute; OpenGL 4.3 compute through EGL as the fallback. No window needed |
| Shader | Compiled into the program at build time | Compiled to SPIR-V by Kiln at run time; for OpenGL, rewritten to GLSL and compiled by the driver |
| Where it runs | Inside Kiln | In `kiln-gpu`, a small helper beside the program |
| Without a card | The software Direct3D device | The driver's software renderer, or the processor tracer |

Kiln's shader compiler covers what the tracing program uses: structs, constant and structured buffers, functions with `out` and `inout` values, loops with `break` and `continue`, swizzles, and the math functions the tracer calls. It is not a general HLSL compiler.

Kiln on Linux is one static program with no C library, so it cannot load a graphics driver. `kiln-gpu` is the part that can: Kiln starts it the first time the card is asked for, hands it the scene and the shader through a file, and reads the finished buffers back. It keeps the compiled shader and the uploaded scene between pictures, so the Traced view does not start over on every sample. If the helper or a driver is missing, the render finishes on the processor and the note says why. `gputrace` names the interface and the device, for example "Vulkan, llvmpipe".

Both Linux paths were checked against the processor tracer on Mesa's software driver (llvmpipe): total light within 0.1% and the same material on 6133 of 6144 pixels, through Vulkan and through OpenGL. No Linux machine with a real card was available to run it on.

![The test scene path traced on the graphics card at 1920x1080 with 64 samples](../media/model-gpu-trace.png)

## Camera tracking

Camera tracking works out how a real camera moved through a filmed shot, so models can be rendered as if they were there (`assets/track_features`, `assets/track_solve`, `editor/tools/tracking_ops`). The Camera tracking section at the end of the inspector, View > Camera tracking, `trackcamera` and `model_track_camera` run the steps:

| Step | Command | What happens |
| --- | --- | --- |
| Load | `trackcamera load <file>` | Reads a video file, or a numbered picture sequence from its first frame, and shows it in the viewport |
| Mask | `trackcamera mask <left top right bottom>` | Marks a box, from 0 to 1 across the picture, where features are never detected or kept: people, cars, anything that moves on its own |
| Detect | `trackcamera detect [count]` | Finds strong corners on the first frame, spread across the picture |
| Track | `trackcamera track [count]` | Follows each feature frame to frame, from a coarse picture to a fine one, checks every step by tracking back, and adds new features as old ones leave |
| Solve | `trackcamera solve [focal mm]` | Picks the two frames with the most sideways motion, finds the camera move between them, places the features in 3D, adds the other frames one by one and refines cameras and points together. It reports the average error in pixels |
| Apply | `trackcamera apply` | Puts `tracked_camera` in the scene with a key on every solved frame, and empties at tracked points in a `tracking` collection |

The solve needs the lens focal length (35 mm on a 36 mm sensor unless given) and a camera that travels sideways; a camera that only pans has no depth to measure and is refused with that reason. The scene is scaled so the points sit about 100 units from the first camera. `trackcamera view` switches between the footage and the scene, and `trackcamera frame <n>` picks the frame shown.

Kiln decodes the footage itself (`assets/video_read`, `assets/jpeg_read`, `render/h264_decode`):

| Footage | Read |
| --- | --- |
| `.avi` with Motion-JPEG frames | Yes |
| `.avi` with uncompressed 24- or 32-bit frames | Yes |
| `.mp4`, `.mov`, `.m4v` with baseline H.264 (what Kiln's own renders use) | Yes |
| Numbered PNG or JPEG sequence, such as `plate.0001.png` | Yes |
| H.264 with CABAC or B-frames (most phone and camera files), HEVC, ProRes | No: refused with the reason; convert to Motion-JPEG AVI or a picture sequence first |

![A 16-frame shot tracked and solved: features on the cube corners, a mask in the corner, the keyed camera and its markers](../media/model-track-camera.png)

## Real-time render

The Realtime chip beside Traced, View > Show the real-time render in the viewport, `realtime on` and `model_realtime` light the viewport with Kiln's real-time engine (`render/realtime`). It shares the path tracer's scene, lights, materials and sky, so it is a fast stand-in for the final look: the picture below took about a quarter of a second a frame.

| Effect | How it works | Switch |
| --- | --- | --- |
| Soft shadows | Every light is sampled across its size and checked for blockers, so shadows soften with distance | `realtime shadows`, `realtime samples <1-16>` |
| Light probes | A grid of probes is baked through the scene; each stores the light arriving from every direction and surfaces blend the nearest eight for bounced light | `realtime probes` |
| Ambient occlusion | Points around each pixel are compared with what is on screen to darken creases and contact areas | `realtime occlusion` |
| Reflections | Smooth surfaces follow the mirrored ray across the screen and show what it meets, with the sky where it leaves the picture | `realtime reflections` |
| Bloom | Very bright areas are blurred at several sizes and added back as a glow | `realtime bloom` |

A dozen frames are averaged for smooth edges, and the view starts over whenever the camera or the scene changes. The Real-time render section of the inspector has a chip for each effect and "use for renders", which makes renders use this engine instead of the path tracer (`realtime render 1`, or `realtime=true` on `model_render`). The engine runs on the CPU across all cores and gives the same picture on Windows and Linux.

![The Realtime view: a chrome torus reflecting a crate, with soft shadows and bloom](../media/model-realtime.png)

![The same scene rendered at 1920x1080 with the real-time engine](../media/model-realtime-render.png)

## Live path tracing in the viewport

The Traced chip beside Lit, Clay and the other shading modes, View > Path trace the viewport live (Shift+Alt+Z), `livetrace on` and `model_live_trace` turn the viewport into a live render (`editor/tools/live_trace`). Kiln's path tracer renders the viewport camera with the render settings, materials, lights and scene, adding one sample every frame into a running average, so the image starts noisy and clears up in a second or two. A badge counts the samples. Moving the view, editing the model, changing a material or moving an object starts it over at once, so the final look follows every edit. The Live path tracing section under the render settings sets where it stops refining (128, 256 or 1024 samples) and how many of the viewport's pixels it traces (25%, 40% or 70%); very bright single samples are clamped so they do not leave sparkles. Picking another shading mode turns it off.

![The Traced view: a chrome torus reflecting a blue blob and an orange crate, refined to 96 samples](../media/model-live-trace.png)

## Light linking, caustics, holdouts and shadow catchers

Four render controls for lighting and compositing (`render/trace/light_paths`, `editor/tools/light_paths_ops`):

- **Light linking**: the Light linking section of a scene light's inspector, `lightlink only <light> <objects>` and `model_light_link` choose which objects a light reaches: only the listed ones, or everything except them (`model` is the open model, `floor` the studio floor). Here the orange rim light reaches only the block.
- **Caustics**: the caustics chip in the render settings, Render > Turn caustics on or off, `caustics=true` on a render and `model_light_paths` let light focus through glass and off mirror-like metal: a path that leaves a rough surface, passes through glass or bounces off a mirror and then meets a light carries that light back, which draws the bright focus under a glass ball.
- **Holdouts and shadow catchers**: the In renders chips of an object's inspector, `holdout holdout|catcher|normal <object>` and `model_holdout`. A holdout cuts a see-through hole where the object is while still hiding what is behind it; a shadow catcher shows only the shadows that fall on it.
- **Transparent background**: the transparent chip and `transparent=true` leave the background see-through in PNG renders and turn the studio floor into a shadow catcher, so a render drops straight onto a photo or a page. JPG, EXR and MP4 put the background color in the see-through parts.

![A glass ball focusing a spot light into a caustic on the floor, with an orange rim light linked to the block only](../media/model-caustics.png)

![The same scene rendered transparent, shown over a checkerboard: only the objects and their shadows remain, and the blue box is a holdout](../media/model-transparent.png)

![The Light linking section of a spot light's inspector](../media/model-light-linking.png)

## Line-art rendering

Render > Ink line art over renders, the Line art section under the render settings, `lineart on` and `model_line_art` draw outlines over every render, like Freestyle (`render/line_art`). The path tracer keeps, for each pixel, the depth, the shading normal, the face's own normal and which material it hit; line art compares every pixel with its neighbors:

- **silhouettes** where a surface ends against the background or something farther away (a depth jump bigger than the depth gap, 4% by default)
- **creases** where the face normals bend more than the crease angle, so a box shows all its edges even with smooth shading
- **borders** where two materials or objects meet at the same depth, including where objects cut into each other or touch the floor

The edges are thickened into antialiased ink of any width and color. Paper (Render > Render a pure line drawing on white, or the paper chip) fades the shading to white for a clean drawing. Line art applies to PNG, JPG, MP4 and, in linear light, EXR renders, and saves with the project.

![A cube, a torus and a ball rendered with ink outlines](../media/model-line-art-shaded.png)

![The same scene as a pure line drawing on paper](../media/model-line-art-paper.png)

![The Line art section of the render settings](../media/model-line-art.png)

## Grease pencil modifiers and effects

Pencil strokes get a modifier stack that changes how they look without touching the drawing (`assets/pencil_effects`, `editor/tools/pencil_mods`). The Pencil modifiers and effects section of the inspector (shown while drawing or once strokes exist), Add > Smooth, Noise, Build, Shadow, Glow or Outline the pencil lines, `pencilmod add <kind> [layer] [values]` and `model_pencil_modifier` add them; each applies to every layer or to one, top to bottom, and can be switched off, moved up or down and removed. Picking a row shows its values in a field.

- **smooth** (strength, passes), **subdivide** (levels, corner cutting), **simplify** (tolerance, keeps the points that stray from a straight line)
- **noise** (amount, scale, seed, speed): a hand-drawn wobble that boils from frame to frame when speed is above zero
- **thickness** (factor), **tint** (r g b amount), **offset** (x y z)
- **array** (count, step x y z) and **mirror** (axis, center) add copies
- **build** (start, length): the lines draw on over time in the order they were drawn
- effects: **shadow** (offset, darkness), **glow** (width, strength) and **outline** (width, color) add copies behind the lines, pushed back from the viewport camera so they stay behind; the glow also emits light in renders

The viewport, path-traced renders and To mesh all use the modified lines. The stack saves with the project and every change undoes.

![A sketched house with noise, an outline and a shadow, and a neon circle and cross with a glow and an array](../media/model-pencil-mods.png)

## View layers and render layers

A view layer is a named set of collections to hide (`editor/tools/view_layers`). View > New view layer, the View layers section of an object's inspector, `viewlayer add <name> <collections>` and `model_view_layer` make one and switch to it; the chips in the inspector switch between layers, and `all` shows everything again. The button under them hides or shows the picked object's collection in the current layer. The viewport, renders, overlays and simulations skip every object, light, camera and empty whose collection the layer hides, and the outliner dims them. Layers and the one in use save with the project.

Render layers renders every view layer in one step: Render > Render layers, the inspector's Render layers button, `renderlayers <file>` and `model_render_layers` use the render panel's settings and write one file per layer, with the layer's name before the extension (`shot.png` gives `shot_buildings_only.png` and `shot_plants_only.png`), then switch back to the layer that was in use.

![Two view layers, buildings_only in use: the tree in the plants collection is hidden and dimmed in the outliner](../media/model-view-layers.png)

## Library overrides

A linked object (File > Link from a project) normally takes its mesh, color, modifiers and settings from its file every time the project opens. Overrides keep chosen parts as edited here: the Overrides chips in the linked object's inspector, File > Override color or modifiers, `override override <object> <parts>` and `model_library_override` mark color, materials, modifiers, simulation or shapes. Overridden parts are saved with this project and survive opening and Reload, while the mesh and every other part still follow the file; their panels, such as the modifier stack, show under the chips. Clearing an override reads that part from the file again.

![Two links to the same crate, the right one with its color overridden to blue](../media/model-overrides.png)

## Grooming hair

Hair grown with Simulate > Hair can be combed and cut (`assets/simulate/particles`, `editor/tools/hair_groom`). Simulate > Comb the picked hair, Cut the picked hair, the Grooming section of a hair object's inspector and `hair comb_brush|cut_brush <name>` turn on a brush in the viewport: its ring sits on the strand nearest the pointer, and dragging combs the strands under it the way the pointer moves, or cuts every strand it touches. Alt+drag still orbits. `hair comb <name> x y z dx dy dz [radius]`, `hair cut <name> x y z [radius]` and `model_hair` do the same at a point.

The groom is stored per strand: one direction per segment, and a trim that shortens the whole strand. Combing moves each knot toward the stroke, more toward the tip, then walks the strand from the root keeping every segment its length; cutting trims a strand at the first knot inside the brush. Both work on the strands as grown, so combs and cuts stack and Reset grows the hair back. Every bake starts the hair from its groomed shape, the viewport refreshes as you brush, and the groom saves with the project.

![A ball of hair combed across the top and cut short on one side, with the comb brush ring](../media/model-hair-groom.png)

## Dynamic paint

`dynamicpaint <brushes> [r g b] [radius] [strength]`, Simulate > Dynamic paint, the Dynamic paint section of an object's inspector and `model_dynamic_paint` turn scene objects into brushes that paint the open model (`editor/tools/dynamic_paint`). Kiln steps the scene through the frame range, so keys, constraints and follow-path all move the brushes, and samples each brush's surface in world space. Every model vertex within the radius of a brush on any frame blends toward the color with the same smooth falloff as the vertex paint brush, so a moving object leaves a trail. The playhead goes back where it was, and the result is ordinary vertex colors: they show in the Lit and Albedo views, render, save with the project and undo as one step.

![Two small balls orbiting a sphere, one around the equator and one over the poles, leaving blue and amber trails](../media/model-dynamic-paint.png)

## Cloth pins and sewing

Cloth can be held and stitched (`editor/tools/cloth_pins`, `assets/simulate/deform`). `cloth pin <name> [x y z] [radius]`, Simulate > Pin the picked cloth at the 3D cursor, the Pins and sewing section of a cloth object's inspector and `model_cloth` add pin spheres in scene units: every cloth vertex inside one keeps its place while the rest falls, drapes and folds. The spheres show as rings in the viewport and are saved with the project, next to the older "pin" value that holds the top fraction of the cloth.

The cloth's eighth value, sewing (`cloth sew <name> <distance>`), stitches panels together. When the simulation starts, Kiln finds the open borders of the cloth, groups them into separate border loops, and ties each border vertex to the nearest vertex on a different loop within that distance. Those ties are zero-length springs solved with the cloth's own constraints, so facing edges pull toward each other over the frames until they meet, as when sewing garment panels. The self-test sews two strips five vertices long a unit apart and checks that their facing edges end up within 0.3 units.

![A cloth sheet pinned at its four corners, sagging between the pins](../media/model-cloth-pins.png)

## Fracture

Simulate > Break the picked object into pieces, the Fracture section of an object's inspector, `fracture <name> [pieces] [seed] [gap] [rigid]` and `model_fracture` split a scene object along Voronoi cells (`assets/fracture`). Kiln scatters points inside the object's bounds; each piece is the object clipped by the planes halfway between its point and every other point. A clip splits the triangles the plane crosses and joins the cut edges into loops, keyed by position so cuts through earlier caps line up, then fills each loop with an ear-clipped cap facing out of the piece. Every piece is therefore a closed solid; the self-test breaks a unit cube into pieces with no open edges whose volumes add up to exactly one. Each piece becomes its own object centered on itself, with the original's transform, color and roughness, shrunk toward its center by the gap so the cracks show. With rigid on, each piece is a rigid body, so Simulate > Bake drops them. The original is hidden, not removed.

![A block broken into 18 pieces with a small gap](../media/model-fracture.png)

## Ocean

Add > Ocean (also in the Simulate menu), `ocean add` and `model_ocean` place an ocean: a generated object whose mesh is a tiling patch of deep-water waves (`assets/generators/ocean_mesh`). Kiln draws random wave amplitudes from a Phillips spectrum for the wind speed and direction, lets each wave travel at its deep-water speed (ω = √(g k), with gravity in model units), and turns the spectrum into heights and sideways shifts with its own radix-2 FFT. The sideways shift (choppiness) gathers vertices under the crests so they sharpen. The heights are scaled so their average equals the height setting on every frame, and the patch wraps at its edges, so copies tile without seams. Because its mesh depends on the scene time, the ocean counts as animation: playing the timeline moves the sea, and rendered frames each get their own surface. `ocean height <x> <y>` (op height) reports the water height under a point on the current frame, for placing things on the water. The settings (size, grid, wind, choppiness, height, seed) are also in the generator section of the object's inspector.

![A choppy ocean patch around a box on frame 40](../media/model-ocean.png)

## Motion paths and ghosts

View > Motion paths (Shift+Alt+P), `motionpaths on [every]` and `model_motion_paths` trace every object, light, camera and empty that moves over the scene's frame range (`editor/tools/motion_paths`). Kiln steps the scene through the range, records each item's world position, drops the items that never move and puts the playhead back where it was; the samples are cached until a key, constraint, strip or the range changes. Each path is a line with a mark per sample, larger on frames that hold a key; the picked item's path is in the accent color.

`motionpaths ghosts 0 <count> <step>` (View > Onion ghosts, or the buttons in the inspector) shows ghosts around the current frame: scene objects as their bounding boxes where they are `step`, `2 × step` … frames before and after, and grease pencil drawings from neighboring pencil frames that are not shown now. Ghosts before the current frame are gray and ghosts after it are in the accent color. Skeleton poses keep their own onion skin (`model_onion`).

![A cube flying an arc: its motion path with marks per sample, and three ghosts each way](../media/model-motion-paths.png)

## Timeline sound

`timelinesound load <file> [start]` (or `model_timeline_sound`, Animation > Put a sound on the timeline, or the Timeline sound section of the inspector) puts a .wav, .mp3 or game .vsnd_c on the scene timeline, decoded by Kiln's own readers and kept as 16-bit stereo (`editor/tools/scene_sound`). The timeline shows it as a waveform row under the ruler, from its start frame to its end; drag the waveform sideways to move it. While the scene plays, the sound plays from the matching point and is restarted whenever it drifts more than 80 ms from the scene clock, which keeps it in step across loops and frame-rate hiccups. Clicking the ruler while stopped plays 120 ms from that frame, so scrubbing is heard. Volume (0 to 4) and mute apply to playback and renders alike. An .mp4 render of the scene mixes the sound in at 48 kHz, resampled so each video frame lines up with its scene frame. Projects keep the sound's path, start, volume and mute.

Playback goes through waveOut on Windows. On Linux, Kiln talks to the kernel's ALSA PCM device (`/dev/snd/pcmC*D*p`) directly: it sets the hardware parameters with its own `snd_pcm_hw_params` block, falls back to 48 kHz with its own resampling when the device does not take the file's rate, and feeds the device from a thread.

![A beat on the timeline from frame 12, with its waveform and the Timeline sound section](../media/model-timeline-sound.png)

## Onion skin

While a clip plays or is paused, the clock button in the viewport corner turns on onion skin: ghost skeletons of the poses before (gray) and after (accent) the current frame. `modelonion <step> [<count>]` (or `model_onion`) sets how many frames apart they are and how many there are each way, up to 4. Looping clips wrap around, and one-shot clips stop at their ends. Step 0 turns it off.

![Onion skin on chick_trick04, two poses each way 15 frames apart](../media/model-onion.png)

## Animation files

`modelclipfile export <path.smd>` (or `model_clip_file`) writes the playing game clip as a Valve SMD animation: the bone list, then one `time` block per frame with every bone's local position and Z·Y·X Euler angles in Source axes. Blender and other DCC tools read it. `modelclipfile import <path.smd> <folder>` reads an SMD animation with Kiln's reader and matches its bones to the clip's skeleton by name, keeping the reference pose on bones it lacks. It then encodes the result through the clip's own compression layout and writes `<clip>_import.vnmclip_c`, which `modelgameclip` plays.

A `.glb` path does the same through glTF 2.0. Export writes a skeleton of nodes (named after the bones, rest pose from the first frame, one skin listing them all) and one animation with a translation, rotation and scale channel per bone, keyed on every frame in Source axes. Import reads the first animation of any `.glb`, takes node rest poses from TRS or a matrix, and resamples LINEAR, STEP and CUBICSPLINE channels at the clip's frame rate from the first key time. Nodes then match bones by name, the same way as SMD.

A `.dmx` path uses Valve's DMX animation layout. Export writes keyvalues2 text: a `DmeModel` skeleton of `DmeJoint`s with local `DmeTransform`s, and a `DmeAnimationList` holding one `DmeChannelsClip` with its frame rate, a `DmeTimeFrame`, and a position and an orientation `DmeChannel` per joint (`DmeVector3Log` and `DmeQuaternionLog`, one layer each). Import reads keyvalues2 or binary DMX, takes the skeleton from the first `DmeModel` with a joint list, and follows each channel of the first `DmeChannelsClip` to its joint's transform. The logs are resampled at the clip's frame rate.

## Blending and layers

`modelblend <clip> <weight> <override|additive> <mask bone or -> <folder>` (or `model_blend_clip`) blends another clip of the same skeleton into the playing game clip. It bakes the result as `<clip>_blend.vnmclip_c` under the folder:

- **Override** slerps every bone toward the other clip by the weight, and moves translations and scale the same share.
- **Additive** adds the other clip's motion, measured against its own first frame, on top. Use it to layer a recoil or breathing clip onto a walk.
- **Mask bone** limits the blend to that bone and everything below it, the way an upper-body layer works.

The other clip is resampled to this clip's length. The baked clip goes through the same encoder as keys and retargeting.

## Retargeting

`modelretarget <template> <folder>` (or `model_retarget`) bakes the playing game clip, keys included, onto another skeleton. The template is any clip of the target skeleton. When the template carries several skeletons, as viewmodel clips do with the arms and the weapon, the one sharing the most bone names is used, so the AK-47's `reload_ak` retargets onto the M4A4 weapon skeleton through `idle_m4a4` (7 of 7 bones). Bones are matched by name without case. Rotations are copied, translations are scaled by the ratio of the two skeletons' reference bone lengths, and bones with no match keep the target's reference pose. The poses are written into a copy of the template as a new compressed stream (`build_nm_part`): tracks that do not change stay constant, the others get fitted ranges. The clip's frame count, duration, frame offsets and root motion frame count follow the source. The result is saved as `<template folder>/<source>_retargeted.vnmclip_c` under the folder and plays with `modelgameclip <file>`.

## Animation graphs

`modelgraph <path>` (or `model_graph`) opens a Source 2 animation graph (`.vnmgraph_c`) for the model and shows a graph pane under the viewport. The left side lists the graph's control parameters with editable values (IDs as text, bools, floats). The right side shows the active node chain from the root to the clip it reaches, with the clip highlighted. Changing a parameter (in the pane, with `modelgraphset <parameter> <value>`, or with `model_graph_set`) evaluates the graph again and plays the newly reached clip on the model. For example, `action action_squat` moves the chicken's graph from its Idle state to Squat and plays `chick_squat_start`.

The evaluator handles layer blends (their base layer), state machines, states, parameterized and ID-based selectors, 1D blends (the source nearest the parameter in its blend range), and ID-comparison, bool, Not, And and Or conditions. A state machine starts in the first state whose entry condition holds. If none holds, it starts in its default state and takes the first transition out of it whose condition holds, so setting `action` to `action_reload` on the AK-47's viewmodel graph moves it from idle to `reload_ak`, and `action_deploy` to `draw_ak`. A state that reaches no clip falls back to the first state that does. Referenced graphs are loaded with the graph and evaluated with the parent's parameters matched by name, so `action_inspect` goes through `viewmodel_inspects.vnmgraph+ak47` to `lookat01_ak`. `model_graph_edit` with `text` and no node prints the graph's header: parameters, referenced graph slots and resources. Time and event conditions and layered additive blending are not evaluated yet.

### Editing and saving graphs

Clicking a node in the active chain picks it. A field list under the chain then shows its number, bool and string fields, one level into sub-objects (such as `m_transitionDuration.m_flValue`), as editable text fields. `model_graph_edit` with `text` prints the whole node as KV3, arrays included, such as a state machine's states and their transitions. Typing a value and pressing Enter changes the field in the graph's own KV3. The graph is rebuilt and evaluated again at once. `modelgraphedit resource <n> <clip>` (or `model_graph_edit` with `resource`) replaces a clip the graph plays. The save button in the pane header (`modelgraphedit save <folder>`) writes the graph as `.vnmgraph_c` at its game path and checks that it reloads identically.

Nodes and transitions can be added and removed (`assets/graph_nodes`). `modelgraphedit add <node> [path]` appends a copy of a node at the end, with its own index and path, to rewire with `set`. `modelgraphedit remove <node>` deletes a node that nothing uses and renumbers every node reference after it across the whole graph: every field ending in `NodeIdx`, every array ending in `NodeIndices`, the root index and the graph slots. Control parameters, which are the graph's interface, and nodes still in use are refused. `modelgraphedit link <machine> <state> <target> <condition> <blend>` adds a transition to a state machine, taking its layout from an existing transition, and `modelgraphedit unlink <machine> <state> <transition>` removes one. The same operations are `add`, `remove`, `link` and `unlink` on `model_graph_edit`.

![Editing the chicken graph's clip node](../media/model-graph-edit.png)

## Panes

The outliner, inspector, history and animation graph are dockable panes. By default the outliner sits left, the inspector and history right, and the graph at the bottom while a graph is open. Each pane can be dragged by its header to any edge or beside another pane, with a preview of where it will land, and resized by the splitters between panes. The layout is saved per user as `model-layout.txt` in Kiln's settings folder. It is never read or written in capture, self-test, script or MCP runs.

## Model browser

With no model open, or after the library button in the header, Kiln lists every `.vmdl_c` in the open archive with a search field (`modelbrowse <filter>`). Each row shows a thumbnail, the file name and the game path, and clicking a row opens the model. Thumbnails are rendered one per frame for the rows in view. Each model is loaded, framed and drawn lit and textured at 128×128 through the editor's own scene, then box-filtered into a 64×64 cell of a 1024×1024 atlas with 256 cells reused in turn. They are kept for the session; they are not written to disk yet.

`modelfork <game path>` (or `model_fork`) gives the open model a new game path such as `models/mine/crate_red.vmdl`. Later saves write it there, so a game model can start a new one and the original file stays as it is.

## .vmdl source

`modelvmdl <folder>` (or `model_export_vmdl`) writes the open model as `.vmdl` source, KV3 text in the ModelDoc node layout, under the folder at its game path. It holds:

- a `RootNode` with a `RenderMeshList` pointing at a `.glb` of the mesh written beside it;
- a `MaterialGroupList` with the model's materials;
- an `AttachmentList` with each attachment's parent bone and offset;
- a `HitboxSetList` with boxes and capsules on their bones;
- a `BodyGroupList`;
- an `AnimationList` with one take per embedded clip from the same `.glb`.

## Diff

`modeldiff` (or `model_diff`) compares the open model with the file as it was opened. It lists every changed, added or removed field in each structured block by path, with old and new values, such as `DATA.m_modelSkeleton.m_boneName[7]: "head" → "chicken_head"`. Raw blocks such as mesh buffers are listed when their bytes changed. The status line shows the totals.

## Checks

`modelchecks` (or `model_checks`) looks for problems in the open model and lists one line per problem:

- names of bones the skeleton does not have, anywhere a bone is referenced;
- skin weights that do not sum to one;
- hitboxes with no size;
- materials that are not in the open archive;
- physics joints on bodies that do not exist;
- a model with no mesh the editor can read.

The status line shows the count.

## Templates

`modelnew <template> [<game path>]` (or `model_new`) starts a new model from a game model of the chosen kind. It opens that model and forks it to the new game path, so edits and saves never touch the game file:

- `prop`: a static crate prop with a hull and LODs;
- `character`: a skinned agent with hitboxes, ragdoll joints and body groups;
- `weapon`: the world AK-47 with its attachments;
- `knife`: the default CT knife;
- `chicken`: a small skinned animal with embedded animations;
- `hostage`: a skinned civilian.

## Presets

`modelpreset save <file>` (or `model_preset`) writes a rig preset of the open model to a text file, one line per item:

- `hitbox`: bone, box bounds and capsule radius;
- `attachment`: name, bone and offset;
- `joint`: the bones of its two physics bodies, swing limit and twist range.

`modelpreset apply <file>` applies everything that matches as one undo step. Hitboxes match by bone, case-insensitively and in order. Attachments match by name; a missing one is added when the model has its bone. Joints match by both body bones. Tuned hitboxes, sockets and ragdoll limits can be carried from one agent to its variants this way.

## Autosave

A minute after the last edit, the editor writes the open model to `model-autosave.vmdl_c` in the settings folder. The model's game path goes in `model-autosave.txt` beside it. `modelautosave [<file>]` (or `model_autosave` with `op` save) writes it now. `modelrestore [<file>]` (op restore) opens it again at its game path. Headless runs (captures, scripts, self-tests, MCP) never write the settings-folder file; give them an explicit file.

## A/B compare

The swap button left of the browser button, `modelab mark|swap|clear` and `model_ab` compare two states of the model. The first press marks the current state as B. Later presses swap the shown model with B, and the button stays highlighted while B is shown. Each side keeps its own undo history, so edits made after the mark can be undone on A, and B undoes back to where it was marked. Opening another model forgets B.

![A/B compare showing the marked state of the chicken](../media/model-ab.png)

## VPK output

`modelvpk <path.vpk>` (or `model_save_vpk`) packs the open model, and the edited game clip if there is one, into a VPK at their game paths, so the result mounts like game content. Kiln writes the VPK itself, as version 1 with the data inside the directory file. It opens the VPK again with its own reader before reporting. Game paths are kept whole: `agents/models/...` stays under `agents/`.

## Sending to a game

Send to a game (Ship menu, Ctrl+Shift+G, the Send to a game section at the end of the inspector, `sendtogame <game> [folder] [addon]` or `model_send_to_game`) puts the model where a game or engine picks it up, in one step (`editor/tools/send_game`). The folder is checked first, so nothing lands in the wrong place:

- **cs2** needs the install folder holding `game/csgo`; with no folder, Kiln finds it from the open `pak01_dir.vpk`. The compiled `.vmdl_c`, and the edited clip if there is one, go into `game/csgo_addons/<addon>` at their game paths and are reloaded and compared. The ModelDoc `.vmdl` source and its `.glb` go into `content/csgo_addons/<addon>`, so the Workshop Tools can rebuild it. Materials that neither the game nor the addon has are named, since Kiln does not compile materials yet. Start CS2 with `-tools -addon <addon>` to load it.
- **godot** needs `project.godot` and gets a `.glb` under `models/kiln`, scaled from Source units to meters (0.0254).
- **unity** needs `Assets` and `ProjectSettings` and gets an `.fbx` under `Assets/Kiln`; the FBX unit scale carries the size.
- **unreal** needs a `.uproject` and gets an `.fbx` under `Content/Kiln`.
- **roblox** takes any folder for Studio's 3D Importer and reports the triangle count against Roblox's 20,000-triangle limit for one mesh.

Skeletons, skin weights, materials and the playing clip travel in the `.glb` and `.fbx` files as they do for File > Export.

- **gmod** and **tf2** need the install folder holding `garrysmod` or `tf` and get a compiled Source 1 model there (see below).

![Send to a game in the inspector after sending a torus to Roblox](../media/model-send-to-game.png)

### Source 1 models

For Garry's Mod, Team Fortress 2 and the other Source 1 games, Kiln compiles the model itself, without studiomdl (`assets/studio_mdl`, `assets/vtf_io`, `editor/tools/source1_ops`). Besides the two send targets, File > Source 1, `source1 export <folder> [name]` and `model_source1` write into any content folder, and `source1 state` says what would be written.

| File | Holds |
| --- | --- |
| `models/kiln/<name>.mdl` | The version 48 header, bones with their bind pose, a hitbox, an idle sequence, the material names and search folder, one body part and its meshes |
| `models/kiln/<name>.vvd` | Positions, normals, UVs, tangents and up to three bone weights per vertex |
| `models/kiln/<name>.dx90.vtx`, `.dx80.vtx`, `.sw.vtx` | The triangle lists and the bones each strip uses |
| `materials/models/kiln/<name>/<material>.vmt` | A VertexLitGeneric material pointing at its texture |
| `materials/models/kiln/<name>/<material>.vtf` | The material's painted texture, or flat gray when it has none |

A model without a skeleton becomes a static prop with one bone. A skinned model keeps its bones; the four strongest weights are cut to the three Source 1 allows and normalized. Meshes are split at 65,535 vertices or 53 bones per strip, and models over 128 bones are refused. Kiln reads the three files back and compares the triangles before anything is written.

The files have been checked by Kiln's own reader and against the format's structure sizes, not yet by loading them in the games.

![A torus sent to Garry's Mod as a compiled Source 1 model](../media/model-source1.png)

## Turntables

The video button by the save folder exports a 72-frame turntable as `turntable.mp4` into the folder. `modelturntable <folder or .mp4> [<frames>]` and `model_turntable` take any frame count up to 720. The camera turns once around the model at its current pitch and distance. Frames render at 640×360 without overlays and go to numbered PNG files or to an H.264 MP4 written by Kiln itself. The status line counts the frames and reports when the file is written.

## Studio renders

`modelrender <.png, .mp4 or folder> [key=value ...]` (or `model_render`) renders the open model offline with Kiln's own path tracer (`src/render/trace`):

- a binned-SAH triangle tree;
- GGX specular with a Lambert diffuse and a sheen term for cloth;
- three studio area lights (key, fill and rim), sampled directly with soft shadows;
- a few bounces of indirect light with Russian roulette;
- a floor that fades into a seamless backdrop;
- an edge-aware à-trous denoiser on the lighting divided by albedo;
- ACES filmic tone mapping with dither and a light vignette.

Game textures come from each material's color map, and normal maps (`g_tNormal`, decoded as hemi-octahedral, two-channel or RGB like the viewport) bend the shading normal through a tangent frame built from each triangle's UVs. Alpha cuts holes only in materials flagged `F_ALPHA_TEST` or `F_TRANSLUCENT`. `focus` aims the camera at a share of the model's height, for close-ups such as a portrait. Companions on an attach bone ride it rigidly, even when the companion model is skinned (the karambit). `finishes` overrides roughness, metalness, sheen, tint and the texture for materials whose path contains a match (`knife|0.28|1|0;suit|0.6|0|0.5|ffffff|suit.png|suit_normal.png`, with `-` for no texture); an optional seventh field is a tangent-space RGB normal map PNG, such as one baked in Blender. A painted canvas (below) is used for its material.

One frame goes to a PNG. More frames go to numbered PNGs or to an MP4 through Kiln's H.264 writer. `turn` turns the camera over the frames for a turntable. `animate=true` renders the playing clip from `first` in steps of `step`. The camera, floor and framing are fixed from the first frame so animations do not jitter. For a skinned model, the floor sits at the bind pose's lowest point. Every core renders rows in parallel.

Keys:

- `width`, `height`, `samples`, `bounces` and `frames`;
- `yaw`, `pitch`, `zoom` and `field` (degrees) for the camera;
- `exposure`;
- `theme=dark|light`;
- `aperture` (lens radius in model units) and `focus_distance` for depth of field;
- `shutter` (share of a frame) for camera motion blur in turntables and camera paths;
- `region=x0,y0,x1,y1` to trace only part of the frame;
- `adaptive` to stop sampling a pixel once its noise falls below that share;
- `fog`, `fog_color=r,g,b` and `fog_height` for a scattering volume lit by the scene lights;
- `passes=true` to also write `_depth`, `_normal` and `_albedo` images;
- a `.jpg` path (with `quality`) or an `.exr` path (32-bit float, linear light) instead of `.png`;
- `camera=<name>` to render from a scene camera, or `cameras=a,b,c` to fly a Catmull-Rom path through them over the frames (eye, target and field are all interpolated, and the path starts and ends exactly on the first and last camera);
- `lights=studio|scene|both`.

## Scenes

`scenecamera [add|move|remove|list|clear] <name> ex ey ez tx ty tz [field]`, `scenelight [op] <name> px py pz tx ty tz [power] [size] [r g b]` and `sceneobject [op] <name> [path] x y z tx ty tz [scale]` (or `model_scene_camera`, `model_scene_light`, `model_scene_object`) build a scene around the open model, up to 64 of each. Coordinates are model units (x forward, y left, z up). Objects load from any mesh file Kiln imports; normals are computed when the file has none, and `move` keeps an object's color and roughness. Objects are drawn in the viewport with the model and path-traced with it, so they cast and take shadows.

`modelmaterial [set|list|clear] <match> r g b rough metal er eg eb` (or `model_material`) sets plain PBR values on every material whose name contains the match. They override the game material's textures in renders; emission makes a material glow and light its surroundings.

## Projects

`modelproject save|open <path.kiln>` (or `model_project`) saves the whole working state as one binary KV3 file: the model as written by the editable-document saver, every painted canvas (color, base, mask and height layers), materials, cameras, lights, objects with their geometry, and the open clip with its skeleton. Opening rebuilds the canvases and reattaches the clip. The self-test saves a project, opens it, saves it again and requires the same bytes.

The project also carries the whole undo history, which has no length limit (`editor/tools/saved_history`). Model steps keep the blocks they changed, before and after: KV3 trees as binary KV3 and raw buffers as bytes. Scene steps keep their paint patches, layer stacks and new canvases. The scene before and after each step is written with the same scene writer the project itself uses, and each distinct scene state is stored once in a pool, since one step's after is the next one's before. A reopened project undoes and redoes everything it could before it was saved, in the same order. The lock button in the History panel header, Edit > Undo history, `undohistory [state|keep|off|forget]` and `model_undo_history` show the step counts and their memory, choose whether projects keep the history, or drop it without touching the model.

![A project reopened with its history: the extrude and normals edits and the scene steps are all still there to undo](../media/model-saved-undo.png)

## Building bodies from the skeleton

`modelbody <spec.txt or lines;...> [mesh=] [call=] [only=1] [margin=]` (or `model_body`) builds a new skinned mesh around the open model's skeleton and imports it into a draw call as one undo step. A description lists shapes on bones, with offsets in model units (x forward, y left, z up) from the bone's bind position:

- `auto [scale]` fits a tapered capsule to every bone, from the median distance of the vertices it owns to the bone segment.
- `capsule`, `sphere`, `box`, `ellipsoid` and `ring` add shapes; `cut` before one subtracts it. A trailing number on a shape sets its own blend radius. `frame ux uy uz vx vy vz` after a box or ellipsoid turns it so its own x and y axes point along u and v, so muscles and straps can lie along a limb or across the chest; `mirror` mirrors the frame too.
- `scale` and `drop` adjust the auto shapes.
- `mirror` copies later shapes on `_L` or `_R` bones to the other side.
- `cell`, `blend`, `falloff` and `smooth` tune the mesh.

Shapes are joined with a smooth minimum into one distance field. Each shape only updates the grid cells inside its own bounds plus its blend radius, which gives the same field as evaluating every shape everywhere but lets a body of hundreds of shapes use a fine grid (up to 48 million cells). The field is meshed with surface nets, and every vertex is projected back onto the surface (within 0.005 units). Normals come from the field's gradient. Each vertex is weighted to the bones of its nearest shapes with an exponential falloff, at most four bones summing to one. Winding follows the model's own convention. `only` empties every other mesh after a successful import, and the new call's UVs are unwrapped. A morphing mesh cannot take new vertices (see Importing new meshes), so the body goes into a plain one.

## Painting textures

`modelpaint <spec.txt or lines;...> [mesh=] [call=] [size=] [fresh=1]` (or `model_paint`) paints a draw call's texture in 3D. Every texel of the call's UV layout is rasterized once with its point on the model, its normal and its strongest bone. Six rings of texels are then dilated so seams do not bleed.

Operations work in model units:

| Kind | Lines |
| --- | --- |
| Color | `fill`, `bone` (with `name*` prefixes and `name+` children) |
| Shapes | `sphere`, `box`, `capsule`, `band x\|y\|z`, `plane` |
| Patterns | `pattern stripes\|diagonal\|hex\|dots\|chevron\|carbon\|camo\|noise\|cracks\|veins` |
| Shading | `grime`, and `occlusion`, which bakes ambient occlusion by casting rays at the bind-pose mesh through the path tracer's tree on every core |
| Masks | `mask`, `mask add\|cut\|and`, `mask invert`, `mask none` limit later operations |
| Placement | `mirror` repeats shapes on the other side; `project x\|-x\|y\|-y\|z\|-z` flattens shapes along an axis and keeps only texels facing that way, so decals land on the surface without knowing its depth |
| Recolor | `base [opacity]` copies the material's own texture in; `tint rrggbb [contrast] [opacity]` recolors it by its luminance against the masked area's mean, so folds and stitching survive |
| Relief | `relief raise <depth>`, `relief groove <depth>` (along the mask's edge), `relief noise <scale> <depth>` and `relief pattern <kind> <scale> <width> <depth>` build a height map inside the mask. It becomes a tangent-space normal map, with slopes measured in model units between neighboring texels, which `model_render` uses |
| Output | `save <file.png>`, and `save normal <file.png>` for the relief's normal map |

The canvas replaces the material's texture in the viewport and in `model_render`.

## Game materials

`model_material_compile` turns a picture into a material the game and Source 2 viewers load, with no resource compiler. The picture becomes a BC7 sRGB `.vtex_c` with mips. The `.vmat_c` is written from a game material used as a template, keeping its shader and settings, with the new color, the game's flat normal and white occlusion. Given a mesh and draw call, it points that call at the new material, so `model_save` writes the model using it. A character from another program fits an agent this way: import it skinned to the agent's skeleton (SMD corners are welded into shared vertices), point its draw calls at the compiled material and save.

Three optional lists change more than the color, each as `name=value` pairs split by `;`:

- `textures` replaces any texture slot. A `.png` or `.jpg` is compiled next to the material as `<material>_<slot>.vtex_c`: a name with `color` in it becomes sRGB, `g_tNormal` is stored the way the game reads normals (hemi-octahedral, with roughness in the blue channel), and anything else stays linear. A `.vtex` path keeps a game texture as it is, so a knife can reuse its own metalness map.
- `values` sets numbers: one for an integer or float setting, four for a vector, for example `g_flSelfIllumBrightness=2;g_vSelfIllumTint=1 0.06 0.08 0`.
- `dynamic` replaces a setting's expression with hex bytes in the game's expression code. `07 9A 99 19 3F 06 1B 00 07 9A 99 19 40 15 06 00 00 07 00 00 00 3F 15 07 00 00 00 3F 13 07 9A 99 19 40 15 13 00` is 0.6 + 2.4 × (sin(time × 2.4) × 0.5 + 0.5), a slow pulse from 0.6 to 3.

The template has to carry the settings that change, so a glowing finish starts from a material that already has self illumination, such as `weapons/models/c4/materials/weapon_c4.vmat`. An unknown name is an error.

## Showcase recipes

[showcase](showcase) holds `ember.json`, `ember_body.txt` and `ember_paint.txt`, the call list and descriptions behind Ember in the main README: a character built from nothing with no archive, through `model_new_empty`, `model_add_bone`, `model_body`, `model_multires`, `model_sculpt`, the multires bake, `model_paint`, `model_weights`, `model_new_clip`, `model_key`, the saves and exports, and `model_render`. Baking keeps its normal map in the draw call's paint canvas and moves the canvas to the baked material, so later painting and renders use both. It also holds `redline.json` and `redline_paint.txt`, the MCP call list and paint description behind the Redline karambit in the main README. `@archive` in the call list stands for the path to `pak01_dir.vpk`; sent in order by any MCP client to `Kiln.exe --mcp`, it reproduces the Redline media in `docs/media/showcase` and writes the forked model and texture to `build/showcase`.

## Viewmodel camera

The camera button in the viewport corner switches to a viewmodel camera, as do `modelcamera viewmodel [<fov>]` and `model_camera`. It looks along +X from an eye point behind, beside and above the model origin (−18, −5, 3.5 in Source units by default, adjustable through `model_camera`). Its horizontal field of view defaults to 68 degrees, CS2's viewmodel field of view, converted to a vertical angle for 16:9. A weapon playing its viewmodel clips is seen roughly as in first person. Pressing the button again returns to the previous orbit view. For the full first-person view, with the arms carrying the weapon, use a viewmodel pair (next section).

## Companion models and viewmodels

Companion models are shown with the open model for display only, skinned by its animation and pose (`modelcompanion add <path> [<bone>]`, `modelcompanion list`, `modelcompanion clear`, or `model_companion`). Without a bone, the companion's bones follow the open model's bones by name. Bones it has that the model lacks follow their nearest named ancestor. With a bone, the whole companion rides rigidly on that bone. The open model is never changed, and up to four companions can be shown.

`modelviewmodel <weapon model> [<glove model>]` (or `model_viewmodel`) sets up a first-person view. It opens the first-person arms (`weapons/models/shared/arms/weapon_arms`), puts the weapon on the arms' `wpn` bone, and merges a glove onto the hands by bone name. `modelviewmodel fire|reload|draw|inspect|idle` then plays that clip from the weapon's viewmodel graph (`viewmodel_gun.vnmgraph+<weapon>`, which names clips such as `shoot1_ak` and `reload_ak`) on the arms. The weapon moves with the hands. `fire` also plays the first-person muzzle flash from the game's particle effects on the weapon's muzzle attachment, where it follows the animated `wpn` bone. Another effect can be given after `fire`.

`--model-companion-all` checks every pairing in the game. All 11 gloves put 100% of their skin weight on bones the arms have, and the bind poses of the shared bones agree to 0.0001 units. All 81 weapon models sit on the `wpn` bone with every vertex weighted to it. All 18 agent variants share at least nine in ten bones with their base agent.

![The AK-47 firing in the hands of the first-person arms with sporty gloves, seen through the viewmodel camera](../media/model-viewmodel-pair.png)

## Edited models and the archive

While a model is open with edits, or forked to a new path, Kiln's archive service hands out the edited copy at its game path, so effects and other models that load it see the edits.

## Particle effects on attachments

Picking an attachment shows a field for a particle system: a game path such as `particles/unified_weapon_fx/uweapon_muzzleflash_pist_fire.vpcf`, or a `.vpcf_c` file. The effect loops in the viewport with control point 0 held on the attachment, and it follows the attachment while an animation plays. The effect loader is shared with the VPK Browser, so child systems load the same way.

## Animation

Picking an animation or sequence in the outliner plays it, with a timeline under the viewport:

- play and pause, stop (back to the bind pose), scrub by dragging, and speed from 0.05x to 4x;
- frames are sampled by number, so a given frame always gives the same pose;
- bones, hitboxes, attachments and effects follow the animated skeleton.

Standalone Source 2 clips (`.vnmclip_c`, the animation-graph format) also play. `model_game_clips` or the `modelgameclip` command finds clips whose skeleton shares bones with the model and maps their tracks onto it by name. A clip with secondary skeletons (a viewmodel clip carries the weapon's skeleton) uses the part that matches best, so `weapon_rif_ak47.vmdl` plays `rifle_ak/draw_ak`, `reload_ak` and the inspect clips. Root bones keep their bind position.

## Script commands

| Command | What it does |
| --- | --- |
| `modelopen <game path>` | Opens a model from the open archive. |
| `modelpick [kind:]<name>` | Picks an outline row. Kinds: group, mesh, material, body, lod, bone, attachment, hitboxset, hitbox, physics, animation, sequence. |
| `modelset <field> <value>` | Sets a field under the picked row. |
| `modelfit` | Fits the picked hitbox. |
| `modeleffect <path>` | Plays an effect on the picked attachment; no path stops it. |
| `modelanim <clip>` | Plays an embedded clip; no name stops. |
| `modelgameclip <path>` | Plays a `.vnmclip`; no path stops. |
| `modelframe <n>` | Pauses on frame n. |
| `modelundo`, `modelredo` | Undo and redo. |
| `modelsave <folder>` | Saves and compares. |
| `modelbuffers` | Re-encodes every mesh buffer and shows the totals in the status line. |
| `modelrenamebone <bone> <name>` | Renames a bone everywhere. |
| `modeladdbone <name> <parent> <x> <y> <z> [<rx> <ry> <rz>]` | Adds a bone. |
| `modelreparent <bone> <parent>` | Moves a bone under another parent, world pose kept. |
| `modelremovebone <bone>` | Removes an unused bone. |
| `modelbindpose <bone> <x> <y> <z> [<rx> <ry> <rz>]` | Sets a bind pose. |
| `modelattach <name> <bone> <x> <y> <z>` | Adds or moves an attachment. |
| `modeljoint limits <joint> <swing> <twist min> <twist max>`, `modeljoint add <body1> <body2>`, `modeljoint remove <joint>` | Edits physics joints. |
| `modelkey <bone> <frame> <rx> <ry> <rz> [<tx> <ty> <tz>]`, `modelkey clear` | Keys a bone of the playing game clip, or clears all keys. |
| `modeldiff` | Compares the model with the file as opened. |
| `modelchecks` | Lists problems in the model. |
| `modelgeometry <op> [<amount>] [<depth>] [<segments>]` | Extrude, inset, bevel, split, weld or merge, mirror, bridge, flip, normals, loopcut, fill, knife or gridfill on the selection. |
| `modelbake <mesh> <call> <size> <samples> <folder\|-> <material\|-> <high>` | Bakes normal and occlusion maps from another draw call (`call <mesh> <call>`) or a mesh file. |
| `modelmultires add <mesh> <call> <levels>`, `level <n>`, `bake <size> <samples> <folder\|-> <material\|->`, `clear` | Multiresolution levels, switching and bake-down. |
| `modelquadremesh <mesh> <call> [resolution] [relax]` | Rebuilds the draw call as curvature-following quads. |
| `modelshrinkwrap <mesh> <call> <offset> <target>` | Moves the draw call's vertices onto another surface. |
| `modelselectmode <vertex\|edge\|face>` | Sets the selection mode and filters the current selection. |
| `modelgizmo <off\|move\|rotate\|scale>` | Shows the transform gizmo on the selection. |
| `workspace <name>` | Switches the workspace, storing the current one's panels, camera, selection mode, gizmo and shading and restoring the target's. || `modeltransform <x> <y> <z> <rx> <ry> <rz> <scale> [<radius>] [<snap>]` | Moves, turns and scales the selection, with proportional falloff and grid snapping. |
| `modelimportmesh <path> [<mesh>] [<call>] [noskeleton]` | Imports new geometry from a `.glb`, `.obj`, `.smd` or `.dmx` into a draw call. |
| `modelphysmesh <row> [rebuild or selection]` | Rebuilds a physics mesh's tree, or builds the mesh from the selected faces. |
| `modelcompanion add <path> [<bone>]`, `list`, `clear` | Shows other models with the open one, following its bones or riding on one bone. |
| `modelviewmodel <weapon> [<glove>]` | Opens the first-person arms with the weapon on `wpn` and a glove. |
| `modelviewmodel fire|reload|draw|inspect|idle [<effect>]` | Plays that viewmodel clip on the arms; fire adds a muzzle flash. |
| `modelautosave [<file>]`, `modelrestore [<file>]` | Writes an autosave now, or reopens one. |
| `modelab mark`, `modelab swap`, `modelab clear` | Marks, swaps to or forgets the B state. |
| `modelnew <template> [<game path>]` | Starts a new model from a template, forked to the game path. |
| `modelpreset save <file>`, `modelpreset apply <file>` | Saves the model's hitboxes as a preset, or applies one. |
| `modeldecimate <mesh or all> <keep>` | Decimates to the given share of triangles. |
| `modelsubdivide <mesh> <call> <levels>` | Loop-subdivides a draw call one to three levels. |
| `modelsculpt <brush> <radius> <strength> <mirror> <mesh> <call> <x y z ...>` | One sculpt stroke with any brush. |
| `modelsculptmode <on|off> [brush] [radius] [strength] [mirror]` | Turns viewport sculpt mode on or off and sets its brush. |
| `modelremesh <mesh> <call> [resolution] [smooth] [project]` | Voxel-remeshes the draw call into one closed surface as one undo step. |
| `modelboolean <op> <mesh> <call> <other call or -1> <resolution> [shape]` | Combines the draw call with another call (op: union, subtract or intersect) or a shape (`sphere x y z r` or `box x y z hx hy hz`) into one closed surface as one undo step. |
| `modelnewempty <shape> [size] [path] [material]` | Starts a new model from a box, sphere, cylinder, plane, cone or torus, written from nothing. |
| `modelimportnew <file> [path] [material]` | Turns a .glb, .obj, .smd or .dmx file into a new model written from nothing. |
| `modelaim <bone> <chain> <x> <y> <z> [<attachment>]` | Aims a chain of bones at a point. |
| `modelrootmotion [report\|scale\|offset\|flatten] [<x> <y> <z>]` | Reports or edits the game clip's root motion. |
| `modelblend <clip> <weight> <override\|additive> <mask bone or -> <folder>` | Blends or layers another clip in and bakes it. |
| `modelcurve <bone>`, `modelcurve <bone> <frame> <channel> <degrees>`, `modelcurve off` | Shows a bone's curves, keys one channel, or closes the pane. |
| `modelgraphedit pick <node\|clip>`, `modelgraphedit set <node> <field> <value>`, `modelgraphedit resource <n> <clip>`, `modelgraphedit save <folder>` | Picks, edits and saves the open animation graph. |
| `modelclipfile export <path.smd\|.glb\|.dmx>`, `modelclipfile import <path.smd\|.glb\|.dmx> <folder>` | Exports the game clip as an SMD, glTF or DMX animation, or imports one into a new clip. |
| `modeluv show <mesh> <call>`, `modeluv unwrap <mesh> <call> [<margin>]`, `modeluv off` | Shows or unwraps a draw call's UVs. |
| `modelonion <step> [<count>]` | Shows ghost poses before and after the current frame; 0 turns it off. |
| `modelevent [list\|add\|move\|remove] ...` | Lists or edits the game clip's events. |
| `modelview <mode>` | Sets the viewport mode: lit, albedo, normals, uv, clay or wireframe. |
| `modelvpk <path.vpk>` | Packs the model and edited clip into a VPK at their game paths. |
| `modelvmdl <folder>` | Writes the model as `.vmdl` source with a `.glb` beside it. |
| `modelbrowse [<filter>]` | Shows the model browser. |
| `modelfork <game path>` | Gives the open model a new game path for saving. |
| `modelturntable <folder or .mp4> [<frames>]` | Exports a turntable as PNG frames or MP4. |
| `modelrender <.png, .mp4 or folder> [key=value ...]` | Renders stills, turntables, the playing clip or a camera path with the path tracer. |
| `modelproject save\|open <path.kiln>` | Saves or opens a whole `.kiln` project. |
| `modelmaterial [set\|list\|clear] <match> r g b rough metal er eg eb` | Sets plain PBR values on matching materials. |
| `scenecamera [op] <name> ex ey ez tx ty tz [field]` | Adds, moves, removes or lists scene cameras. |
| `scenelight [op] <name> px py pz tx ty tz [power] [size] [r g b]` | Adds, moves, removes or lists scene lights. |
| `modifier <op> <object> [kind] [index] [values ...] [target=name]` | Modifier stack: kinds, list, add, set, enable, disable, up, down, remove, apply and clear. |
| `scenenode <op> <name> [value]` | Scene hierarchy: list, pick, place, parent, unparent, hide, show, lock, unlock, collection, rename, duplicate, instance, remove, look, empty, join and separate. |
| `modeloverlay [grid\|bones\|hitboxes\|physics] [on\|off\|toggle]` | Turns a viewport overlay on or off, or lists them. |
| `modelstarter <biped\|quadruped\|scene> [path]` | Starts a model and scene from a template that needs no game files. |
| `sceneobject [op] <name> [path] x y z tx ty tz [scale]` | Adds, moves, removes or lists scene objects. |
| `modelbody <spec> [mesh=] [call=] [only=1] [margin=]` | Builds a skinned body mesh from shapes on the skeleton and imports it into a draw call. |
| `modelpaint <spec> [mesh=] [call=] [size=] [fresh=1]` | Paints a draw call's texture in 3D. |
| `modelcamera viewmodel [<fov>]`, `modelcamera orbit` | Switches between the viewmodel camera and the orbit camera. |
| `modelnewclip <frames> [<fps>]` | Starts a new clip in the reference pose. |
| `modelretarget <template> <folder>` | Bakes the playing clip onto the template's skeleton as a new clip. |
| `modelexport <path>`, `modelimport <path>` | Exports the model as `.glb`, `.fbx`, `.obj`, `.smd` or `.dmx`, or imports vertex positions from one. |
| `modelragdoll <seconds>` | Shows the model as a ragdoll after that much simulated time. |
| `modelhull [selection]` | Rebuilds the picked physics part's hulls, or its first hull from the selected vertices. |
| `modelweights <op> [<bone>] [<amount or mesh>]` | Edits the selected vertices' weights: add, subtract, set, smooth, normalize, mirror, auto, transfer. |

The scripts in [captures](captures) produce the README screenshots: `open.txt`, `edit.txt`, `hitboxes.txt`, `effects.txt`, `animation.txt` and `gameclips.txt`.

## MCP

94 `model_` tools cover opening, the outline, fields, hitbox fitting, embedded and game clips, poses, effects, mesh and vertex edits, topology edits, UVs, bodies built from the skeleton, 3D texture painting, path-traced renders, selection, skin binding, weight painting, skeleton edits and attachments, IK, anim graphs, clip editing, keys, retargeting, physics, joints and ragdolls, mesh buffers, glTF, OBJ and SMD files, cameras and turntables, diff, checks, autosave, A/B compare, companions and viewmodels, presets, history and saving, plus subdivision, sculpting, voxel remesh, booleans, models from nothing, loop cuts, knife, hole and grid filling, rounded bevels, selection modes, the transform gizmo, proportional transforms, baking, multiresolution, quad remeshing and shrinkwrap. `Kiln.exe --mcp` serves them; [docs/mcp](../mcp/README.md) lists them.

## Gates

Every gate runs on Windows and on Linux. On Linux the debug binary from the `Makefile` runs from a copy in `/tmp` with the archive on the Windows drive, and its reports are compared with the Windows ones after timings are removed. 45 of the 54 reports are identical. In the other nine, the pass counts are the same on both systems. Only floating-point totals differ slightly (a few triangles out of millions after remeshing or decimating, a mean angle error of 0.297 against 0.298 degrees, a worst rotation gap of 0.12 against 0.18 millionths), because the two builds round some math differently.

| Command | Result on Counter-Strike 2 |
| --- | --- |
| `--model-roundtrip <pak01_dir.vpk> --model-out <report>` | All 14,001 models load, save and reload with identical blocks and the same meshes. |
| `--kv3-write-all <pak01_dir.vpk> --model-out <report>` | Every binary KV3 block in the game (105,163 version 5 blocks in all resource types, 7,465 of them with blobs) is written again by Kiln's writer. Each must come out as version 5, parse back to the same tree, carry the 0xFFEEDD00 end marker right after its types and blob sizes as every game block does, and hold header counters that match its own data: the object member total plus one, the object count, the arrays outside the side buffer and their elements with an empty array counted as one. The same layout and counters were checked against all game blocks first. |
| `--model-edit-all <pak01_dir.vpk> --model-out <report> --model-work <folder>` | Every model gets a surface property, physics shape and bone sphere edit, is saved to disk and reloads identically: 14,001 of 14,001. |
| `--model-mesh-all <pak01_dir.vpk> --model-out <report> --model-work <folder>` | The first mesh of every model is moved, saved, reloaded identically, checked vertex by vertex and undone exactly. Then every other vertex of one buffer is moved alone, and every vertex is checked to have moved only if it was selected. Then all faces of one buffer are deleted, the drawn triangle count is checked, and the delete is undone. 13,992 of 13,992 models with a mesh pass (22.4 million vertices moved, 22.6 million faces deleted). |
| `--model-meshopt-all <pak01_dir.vpk> --model-out <report>` | Every meshopt-compressed buffer of every model is decoded, encoded again with Kiln's encoders in its original version and decoded back: 13,992 of 13,992 models (15,102 vertex buffers, 2,139 of them version 1, and 15,486 index buffers; 24.7 million vertices, 82.2 million indices). All vertices come back byte for byte and all triangles in the same rotation. The encoded buffers total 411.75 MB against 411.58 MB in the game files. |
| `--model-skeleton-all <pak01_dir.vpk> --model-out <report>` | In every model with a skeleton the last bone is renamed, a bone is added under the first and checked to sit where it was put, the last bone with a non-root parent is moved under the first bone with its world pose checked for it and everything below it, the first bone's bind pose is moved (stored inverse binds must still match), an attachment is added and moved, the added bone is removed, and the model saves, reloads identically and undoes exactly: 768 of 768 (11,302 bones, 3,838 names replaced, 324 reparented, 258 attachments added). |
| `--anim-keys-all <pak01_dir.vpk> --model-out <report>` | Every clip with more than one frame gets keys: rotation and translation keys on one bone at its first and last frame, a rotation key on another at its middle frame, and two different keys on a still bone, which makes it animated. Clips without motion are keyed on still bones. The clip is baked, and every frame of every track must equal the clip's own rotation times the slerped key and its translation plus the interpolated key, within one quantization step. Then the clip is saved and reloaded identically: 2,759 of 2,759 (239,511 frames, 17.8 million rotations, 53.4 million translation values, worst rotation gap 0.18 millionths). |
| `--model-vpk-all <pak01_dir.vpk> --model-out <report>` | Every 10th model, 1,401 files and 55 MB, is packed into one VPK by Kiln's writer, opened again by its reader, and every file is found at its game path with identical bytes: 1,401 of 1,401. |
| `--model-vmdl-all <pak01_dir.vpk> --model-out <report>` | Every model is written as `.vmdl` text and parsed back by Kiln's KV3 text reader. It must carry every attachment, hitbox, body group and animation of the model: 14,001 of 14,001 (2,324 attachments, 7,062 hitboxes, 1,055 body groups, 1,176 animations). The report also lists the 16 parent bones that the game models name but their skeletons lack, such as `spine_0` in the hostage. |
| `--anim-retarget-all <pak01_dir.vpk> --model-out <report>` | Every clip is retargeted onto another clip of its own skeleton. Every frame must decode to the source's rotations within one quantization step and to its translations, and the clip must save and reload with the source's frame count: 2,841 of 2,841 (239,593 frames, worst rotation gap 0.12 millionths). Clips are also retargeted across skeletons that share at least 8 bones by name, with every matched bone carrying the source rotation. Only 2 skeleton pairs in the game qualify; most skeletons belong to weapons with their own bone names. For each of the 4 skeletons that clips use as their main skeleton, a new 30-frame clip is built from the reference pose: it must decode to the reference, take keys, and save and reload with 30 frames (4 of 4). |
| `--model-gltf-all <pak01_dir.vpk> --model-out <report>` | Every model with a mesh is exported as `.glb` and read back by Kiln's reader. Positions and UVs must be bit-identical, every LOD 0 triangle must keep its indices, joints must carry their bone names, and each vertex's strongest skin weight must survive. Then positions moved by 2 units are imported back, the model is saved, reloaded and checked vertex by vertex, and the import undoes exactly: 13,992 of 13,992 (25.3 million vertices, 26.9 million triangles, 5.1 million skinned vertices). |
| `--model-joints-all <pak01_dir.vpk> --model-out <report>` | In every model with joints, the first joint's limits are set and read back, a joint is added (both frames must agree on its anchor) and removed, and the model reloads identically and undoes exactly. Each model then runs 3 seconds as a ragdoll, which must stay finite, above the ground and within 5% of every joint length: 83 of 83 pass (1,134 joints, all bones found, 1,124 with both frames on one anchor, worst stretch under 0.01%). |
| `--model-hull-all <pak01_dir.vpk> --model-out <report>` | Every hull in the game is rebuilt from its vertices and compared: 1,236 of 1,236 models pass. Of 7,997 hulls, 527 are stored empty. All 7,470 others build, every stored vertex ends up on the rebuilt hull, bounds, centroid and maximum radius match everywhere, and the volume matches Valve's stored value in all 7,470. 7,421 are written back exactly as valid half-edge meshes with the same volume and reload identically. The other 49 need more than the format's 255 half-edges, so no single hull can hold them; each is split exactly into 119 pieces in all, every piece a valid half-edge mesh within the limit, and the pieces' volumes sum to the true hull's. The gate fails if any hull cannot be written. No hull has unpaired, same-direction or three-way edges. |
| `--model-weights-all <pak01_dir.vpk> --model-out <report>` | All vertices of the first mesh of every skinned model go through normalize, add, subtract, set, smooth, mirror, auto and transfer. After each edit the model is saved and reloaded, every vertex must carry exactly the computed weights summing to one, vertices without weight data and every unselected vertex must be unchanged, and transferring from the same mesh must change nothing. Then the model saves identically and all eight edits undo exactly: 759 of 759 (15.6 million vertex checks, 166,521 vertices changed by mirroring). |
| `--model-skin-all <pak01_dir.vpk> --model-out <report>` | In every skinned model, 16 vertices are bound to the last bone. After a reload exactly those vertices weigh fully on it, every other vertex keeps its bones and weights, positions are unchanged, and the bind undoes exactly: 377 of 377. |
| `--model-physics-all <pak01_dir.vpk> --model-out <report>` | In every model whose first physics part has hulls, spheres or capsules, the part is scaled 1.5x and moved. Every hull coordinate is checked, every hull must still lie inside its own planes, the model must reload identically, and undo must restore it: 5,904 of 5,904 (7,501 hulls, 274,932 coordinates). |
| `--anim-import-all <pak01_dir.vpk> --model-out <report>` | Every clip is exported as an SMD animation, read back by Kiln's reader, imported onto itself by bone name and encoded. Every sampled frame must match the source within one quantization step, and every 10th clip is also saved and reloaded: 2,841 of 2,841 (72,923 frames, worst rotation gap 0.12 millionths, 1.27 GB of SMD text). Every clip is also written as a `.glb` animation, read back, resampled at its frame rate and imported by node name to the same tolerance: 2,841 of 2,841 (worst rotation gap 0.18 millionths, 871 MB of glb). The same goes through `.dmx`, binary 5 for most clips and keyvalues2 for every 10th: 2,841 of 2,841 (284 as text, worst rotation gap 0.18 millionths, 663 MB binary and 243 MB text). Binary DMX stores times in ten-thousandths of a second, so a key within 60 µs of a sample time counts as on it. |
| `--model-uv-all <pak01_dir.vpk> --model-out <report>` | Every model's first draw call is unwrapped. Every UV must land in the unit square, the triangle count must stay and the vertex count must grow by exactly the seam vertices, and the model must reload identically and undo exactly: 13,943 of 13,943 (17.5 million triangles, 2.4 million charts, 3.6 million seam vertices, 47% of the square used on average). 48 calls with morph targets and 1 without texture coordinates are skipped. |
| `--graph-edit-all <pak01_dir.vpk> --model-out <report>` | In every graph, the first number field of every node that has one is raised by 0.5, and the first two clip resources are swapped. Each graph is saved, reloaded identically, decoded again with every change in place, and must still reach a clip: 232 of 232 (15,555 node fields, 187 clip swaps). |
| `--graph-all <pak01_dir.vpk> --model-out <report>` | All 232 graphs (42,936 nodes) load with every node link and data slot in range. All 232 reach a clip with default parameters; in 192 that clip is in the archive (the rest are templates whose clips come from variations). Driving each graph's ID parameters through every ID it or its referenced graphs compare, once with its bool parameters off and once on, reaches 694 distinct clip paths. 222 of the 225 referenced graph slots load and evaluate; the other 3 are in the base viewmodel templates, whose slots are only filled by a weapon's variation. |
| `--anim-roundtrip <pak01_dir.vpk> --model-out <report>` | All 2,841 `.vnmclip_c` decode; all 391,198 frames sample with 0 invalid rotations out of 10.4 million and no reads outside the data; track counts match all 70 skeletons; all clips, skeletons and 232 graphs save and reload identically. Every frame is also encoded again with Kiln's encoder. 2,452 clips come back byte-identical; in the rest the encoder sometimes picks a different but equivalent component (0.04% of 38.5 million values). Every re-encoded pose decodes to the original within one quantization step (0 mismatches). |
| `--model-interchange-all <pak01_dir.vpk> --model-out <report>` | Every model with a mesh is written as `.obj` and `.smd` and read back by Kiln's readers. The `.obj` must keep every vertex, UV and LOD 0 face. The `.smd` must keep every LOD 0 triangle, bone name and parent, and skin weight, and its bind skeleton must put every bone where the model has it, including bones at gimbal lock. Every 10th model is also lifted 3 units in the `.smd`, imported, saved, reloaded and checked: 13,992 of 13,992 both ways (25.3 million vertices, 26.9 million triangles, 1,399 imports). |
| `--model-decimate-all <pak01_dir.vpk> --model-out <report>` | Every model with a mesh is decimated to half its triangles. Each must lose triangles, keep exactly the same open edges, reload identically, draw the right number of triangles, shrink its index buffers by exactly the triangles taken out, carry recomputed normals that match the new surface (85.5 million checked), and undo exactly: 10,138 of 10,138 (26.0 million triangles to 16.1 million, mean error 0.41 units). 9.37 million of the 9.91 million removed triangles leave the index buffers; the rest are in meshlet or morph draw calls. The vertex count after reload must also drop by exactly the unused vertices taken out: 4.69 million across all models, with 221 buffers left whole because a morph, meshlet or multi-stream draw call reads them. The other 3,854 have nothing collapsible because every vertex sits on a seam or open edge. The worst error, 1,018 units, is on the dust skydome, which is a sky sphere thousands of units across. |
| `--model-geometry-all <pak01_dir.vpk> --model-out <report>` | In every model with an editable mesh, a triangle that is the only face on its three vertices is extruded 2 units, inset, beveled, split, welded, mirrored, bridged to a distant triangle, flipped and given recomputed normals. After each operation the model must reload with exactly the vertex and index counts the operation makes. Extruded vertices must sit 2 units along the face normal, and the extruded model must reload identically. Written normals must match the surface and tangents must be perpendicular to them. Every operation must undo to the original bytes: 13,977 of 13,977 (17.3 million vertices added, 17.9 million triangles changed, 55,904 written normals checked; 13,661 bridges, the rest have no suitable second triangle). 202 welds are refused because they would empty a two-triangle draw call. 24 models have no mesh the operations can take (one has morph targets). A second pass extrudes a face in the last vertex buffer of each of the 48 morph meshes: all 48 reload identically and undo exactly; 47 fit within their morph grid with the morph block unchanged, and one (a gendarmerie agent with a full 128 by 128 grid) grows its grid by a row, with every morph rectangle unchanged. |
| `--model-normals-all <pak01_dir.vpk> --model-out <report>` | Every stored normal in the game is decoded and compared with smooth normals built from the triangles: 14.65 million packed 32-bit normals (mean dot product 0.90), 10.21 million 8-bit compressed ones (0.89) and 0.45 million floats (0.88). Every one encodes back to the same normal and tangent, and every decoded tangent is perpendicular to its normal. 11,190 stored 8-bit values outside the format's range are counted apart. Of the game's 18,821 draw calls, none uses meshlets and 223 are on morphing meshes. |
| `--model-brush-all <pak01_dir.vpk> --model-out <report>` | In every model skinned to more than one bone, the weight brush paints the last bone onto a fifth of the model and then removes some of it again. Only vertices inside the brush change, the bone's weight moves the right way, weights sum to one, the model reloads with the painted weights, and the strokes undo to the original bytes: 200 of 200 (137,006 vertices painted). 382 skinned models use a single bone and 177 have no weight field. |
| `--model-import-all <pak01_dir.vpk> --model-out <report>` | A UV sphere written as `.obj` text is imported into the first plain draw call of every model. The call must draw exactly the sphere's triangles, and positions, UVs and normals must come back. The model must reload identically and undo to its original bytes: 13,991 of 13,991. Every skinned model also takes the sphere as `.smd`, weighted half to its root bone and half to a new bone, which must be added once. Every vertex must reload on those two bones with those weights: 758 of 758. Models whose buffers have no weight field keep each vertex on its strongest bone (1.35 million vertices imported). |
| `--model-physmesh-all <pak01_dir.vpk> --model-out <report>` | Every physics mesh in the game is read and its tree checked (4,918 of 4,918), rebuilt by Kiln's builder and checked again (4,918 of 4,918, 952,296 nodes against Valve's 962,130), and written back. The first mesh part of each model is then moved 1, −2, 3 and scaled 1.25: every vertex must land exactly and the tree must still check (4,605 parts). All 4,611 models reload identically. |
| `--model-dmx-all <pak01_dir.vpk> --model-out <report>` | Every model with a mesh is written as keyvalues2 DMX and as binary DMX version 5, read back and turned into an import. Every vertex position, UV, LOD 0 triangle, joint name, joint parent and skin weight must come back (exactly from binary, within text rounding from keyvalues2): 13,992 of 13,992 (25.3 million vertices, 26.9 million triangles, 4.55 GB of text, 1.72 GB of binary). |
| `--anim-curves-all <pak01_dir.vpk> --model-out <report>` | In every clip with three or more frames, a middle bone's X curve is raised 20 degrees at the middle frame through the curve editor's key. The clip is baked, and the bone must reach exactly those angles: 2,419 of 2,419, worst gap 0.18 millionths. |
| `--anim-blend-all <pak01_dir.vpk> --model-out <report>` | Every multi-frame clip is paired with the previous clip of its skeleton and blended four ways: override at weight 0, which must give the first clip; override at weight 1, which must give the second, resampled; additive at weight 0, which must give the first; and override through the subtree mask of a middle bone, which must give the second clip inside the subtree and the first outside it. Each blend is baked, saved and reloaded before it is checked: 2,755 of 2,755 pairs (229,432 frames, worst rotation gap 0.18 millionths). |
| `--anim-events-all <pak01_dir.vpk> --model-out <report>` | Every clip's root motion and events are read. For the 127 clips whose root moves, the computed total delta matches Valve's in 126 and the linear velocity in all 127. The root motion is doubled, saved and reloaded with doubled translations, doubled linear velocity and the same angular velocity: 127 of 127. In the 1,083 clips with events (4,605 events in 7 classes), the first event is moved, an ID event is added and the last removed, and the clip saves and reloads with exactly those changes: 1,083 of 1,083. |
| `--model-aim-all <pak01_dir.vpk> --model-out <report>` | In every model with a bone at least four deep, the deepest bone aims over a three-bone chain at a target off to the side, from a point 4 units along its axis. It must end within half a degree with every bone length kept: 140 of 140, worst 0.0000 degrees. |
| `--model-presets-all <pak01_dir.vpk> --model-out <report>` | Every model's hitboxes are saved as a preset, the preset is changed and applied, every hitbox is checked against it, and the model reloads identically and undoes exactly: 339 of 339 (7,061 hitboxes). |
| `--model-rig-presets-all <pak01_dir.vpk> --model-out <report>` | Every model's attachments and joint limits are saved as a rig preset, read back, changed and applied, checked, and the model reloads identically and undoes exactly: 630 of 630 (2,324 attachments, 1,134 joints). |
| `--model-companion-all <pak01_dir.vpk> --model-out <report>` | Every glove is merged onto the first-person arms by bone name: 11 of 11, all skin weight on shared bones, worst bind gap 0.0001 units. Every weapon model sits on the `wpn` bone: 81 of 81. Every agent variant shares its base agent's skeleton: 18 of 18. |
| `--model-checks-all <pak01_dir.vpk> --model-out <report>` | All 6 templates find and load their game model. Every model is checked. 13,783 of 14,001 have no problems. The game itself names 404 bones its skeletons lack, uses 149 materials that are not in `pak01`, and has 9 models with no readable mesh. A bone name planted in each of the 768 skinned models is reported every time. |
| `--self-test <report> --archive <pak01_dir.vpk>` | Undo exactness, typed and summed input, minus signs that type back, bone matrix inversion, capsule fitting, clip rotation decoding, clip track reads, IK, both meshopt encoders in both versions, bone transform and matrix round trips, MurmurHash2, A/B swaps with their own undo histories, autosave staying off in headless runs, and the edited model handed to other tools only at its own game path. The path tracer's tree is checked against a brute-force search on 600 rays, two renders with one seed must match byte for byte, a gray plane under a unit light must reflect albedo over pi, and the floor behind a box must lie in its shadow. A one-capsule body must mesh onto its surface within 0.02 units, face outward and weigh fully on its bone, and painted spheres, mirrored copies and bands must land in the right texels. |
| `--model-subdivide-all <pak01_dir.vpk> --model-out <report>` | Every model's first plain draw call of up to 40,000 triangles is subdivided once: 13,989 of 13,989 pass with four times the triangles (17.0 million to 68.2 million), every vertex inside the original bounds, no open edge beyond the split of each original one (2.3 million open edges), an identical reload and an exact undo. In 432 calls a split open edge lands on a vertex of another piece (a T-junction) and closes. |
| `--model-sculpt-all <pak01_dir.vpk> --model-out <report>` | Every 10th model's first draw call, 1,359 calls, gets one stroke of each of the 11 brushes centered on one of its vertices with a radius of 8% of its size: no vertex outside the brush moves, welded seams stay closed, draw, clay, inflate, blob and layer move the surface outward, crease cuts inward, smooth moves every vertex toward its neighbors' average, grab moves its center exactly by the delta, the model reloads identically, and all 14,399 strokes undo exactly (952,449 vertex moves). |
| `--model-remesh-all <pak01_dir.vpk> --model-out <report>` | Every 5th model's first plain draw call of up to 40,000 triangles is voxel-remeshed at 48 cells: all 2,800 pass. 2,485 become closed surfaces (3.2 million triangles to 18.9 million) with every vertex projected onto the original surface (worst gap 0.005 units) and inside its bounds, reload identically and undo exactly; 315 open sheets with no volume are refused cleanly. |
| `--model-boolean-all <pak01_dir.vpk> --model-out <report>` | Every 10th model's first plain draw call has a sphere of 30% of its size subtracted at one corner and a box added at the other: all 2,800 runs pass. Every result is closed, every vertex lies on the original surface or exactly on the shape (2.2 million on the shapes, worst gap 0.0003 units), none lies inside the subtracted sphere or outside the combined bounds, and each reloads identically and undoes exactly; 173 runs that leave no volume are refused cleanly. |
| `--model-build-all <pak01_dir.vpk or none> --model-out <report>` | Builds every primitive from nothing, static and bound to a root bone (one with two draw calls and two materials), and a three-bone chain on a cylinder with weights blended along it. Each must load with every vertex, index, part and material exact, decode its normals within 0.004, read back its skeleton with every name, parent and bind position, every vertex's bones and weights (quantized to sum 255), take a new bone, and save back byte for byte. With an archive, every 20th model's first draw call (700 calls, 946,028 vertices) is rebuilt into a new `.vmdl_c` with its own decoded normals and passes the same checks, 681 of them with a collision hull that reads back valid (the other 19 are flat), and the winding of the game's triangles is measured against their stored normals. |
| `--model-poly-all <pak01_dir.vpk or none> --model-out <report>` | On primitives: an 8 by 8 plane pairs into 64 quads, an interior edge loops across 9 vertices and rings across 8 quads, a double loop cut adds exactly 32 triangles and 18 vertices and only splits the four border edges it crosses, a loop cut around a box leaves it closed, a hole cut in a sphere fills closed, and a knife across a sphere splits one band of 64 triangles with every new vertex on the plane and the sphere still closed: 9 of 9. With an archive, every 20th model whose first draw call has quads gets a loop cut that must add the right triangles, leave its open edges as they were, apply, save and reload identically: 663 of 663 (2,944 quads cut). A knife across the middle of the same calls must put every new vertex on its plane and open nothing: 663 of 663 (47,985 triangles split). |
| `--model-transform-all <pak01_dir.vpk or none> --model-out <report>` | On primitives: a proportional lift of a plane's center follows the falloff exactly and undoes exactly, a box turned 90 degrees about z at twice the size lands every corner exactly, and a move of 5.3 snapped to 4 moves by 4: 6 of 6. With an archive, every 20th model has the top 40% of its first draw call moved, turned 30 degrees and lifted with a 10% falloff radius. Every selected vertex must land on its transform, every vertex beyond the radius must stay, and the model must reload identically and undo exactly: 687 of 687 (410,122 vertices moved, 208,857 of them by the falloff). |
| `--model-modeling-all <pak01_dir.vpk or none> --model-out <report>` | On primitives: six bevel steps add up to exactly the asked width and height, a four-segment bevel of a box top gives a closed box with four rings on the quarter-circle profile and the top exactly 4 units up, grid filling a square hole in a plane gives back the 4 by 4 grid with one vertex at the center, grid filling the hole in a sphere's top closes it, merging a box by distance leaves 8 shared corners, edge and face selection drop vertices on no picked edge or face, and gizmo drags turn into the right move, turn and scale with and without snapping: 9 of 9. With an archive, every 20th model's first draw call has its top faces beveled in three segments: 608 of 647 keep exactly their open edges (welded by source vertex), add exactly the wall triangles, apply, save and reload identically (259,458 wall triangles); the other 39 touch an edge of three or more faces and are refused with that reason. In all 647, face selection is exactly the corners of whole picked faces and lies inside edge selection. |
| `--model-bake-all <pak01_dir.vpk or none> --model-out <report>` | A plane baked onto itself gives a flat normal map and fully open occlusion on all 4,096 texels. A dome of radius 6 baked onto a plane decodes back, through each texel's tangent frame, to the dome's analytic normal within 8 degrees on 1,264 of 1,264 texels. The floor beside a box averages 0.667 occlusion against 1.000 for the open floor. One thread and every core give identical bytes: 4 of 4. With an archive, every 20th model whose first draw call has UVs in the unit square is baked onto itself at 256 in nearest mode: 447 of 447 find the surface on at least 97% of texels and stay flat on at least 95% (9.08 million texels in 3.1 s). |
| `--model-multires-all <report>` | A sphere built from nothing gets two levels (960, 3,840 and 15,360 triangles). Switching between level 0 and level 2 undoes and redoes to the exact documents, a draw stroke on level 2 moves vertices there while level 0 stays as built, and baking level 2 down tilts 3,328 of 6,912 texels under the bump while all 25,344 texels of the untouched half stay flat: 4 of 4. |
| `--model-fbx-all <pak01_dir.vpk or none> --model-out <report>` | Every primitive and every model with a mesh is written as binary FBX 7.4, read back by Kiln's reader with the same node tree and version, and imported: the triangle count must match and every corner must come back with the same position, a normal within a millionth and a UV within a millionth: 6 of 6 primitives and 13,992 of 13,992 models (24.9 million triangles, 3.3 GB of FBX). |
| `--model-retopo-all <pak01_dir.vpk or none> --model-out <report>` | A torus, a cylinder and a sphere are quad remeshed at 48 cells: each is closed with every vertex on the original surface, and on the torus and cylinder the edges follow the curvature field better than before relaxing (torus 0.949 to 0.989, cylinder 0.989 to 0.992). A sphere shrinkwrapped onto a box lands every vertex on the box, and a box shrinkwrapped onto a sphere one unit out lands on a shell around it: 5 of 5. With an archive, every 20th model's first draw call is quad remeshed at 40 cells: 602 of 688 come out closed, on the surface, following the field at least as well as before relaxing (mean 0.970 to 0.982) and reload identically (1.57 million quads in 22 s); the other 86 are open sheets with no volume and are refused cleanly. |
| `--model-sculpt-bench <report>` | Sculpting through a session (the path the viewport uses) gives exactly the positions of the whole-mesh stroke for draw, smooth, mirrored clay and mirrored inflate. On a sphere of 998,000 triangles and 501,501 vertices the session is ready in 0.39 s, and 300 mirrored draw dabs take 0.150 ms each on average and 0.183 ms at the 95th percentile, against 339 ms for one dab through the whole-mesh path; the gate asks for under 8 ms on average and 16 ms at the 95th percentile: 2 of 2. |
| `--model-uv-angle-all <pak01_dir.vpk or none> --model-out <report>` | A sphere, a cylinder and a torus unwrap angle-based inside the unit square with no flipped triangle and less angle error than box projection (sphere 0.40 against 4.23 degrees, torus 0.37 against 4.11). Four selected UVs of a box moved by (0.1, -0.05), scaled 2 and turned 90 degrees land exactly where the formula puts them, every other UV stays, and the move undoes exactly: 4 of 4. With an archive, every 20th model's first draw call: 697 of 697 unwrap inside the square with at most 1% flipped triangles and no more angle error than box projection (777,579 triangles, 4 flipped, mean angle error 0.30 against 1.74 degrees; 65 keep box projection where it is better). |
| `--native-clips-all <pak01_dir.vpk> --model-out <report>` | Every game skeleton is written again by Kiln's own skeleton writer from its bones and reference pose; it must reload with the same names, parents and poses bit for bit, and the model-space poses Kiln computes must match the game's: 70 of 70 (worst gap 0.00004). Every game clip is sampled frame by frame and written again by Kiln's own clip writer; it must reload with the same frame count, duration and skeleton, and every sampled rotation and translation must come back within one quantization step: 2,841 of 2,841 (17.8 million bone samples). |
| `--graph-nodes-all <pak01_dir.vpk> --model-out <report>` | Every graph takes a copy of its root node at the end, reloads with one more node and still plays the same clip, then gives the original bytes back when the copy is removed; removing a node in use is refused. Every graph's first state machine takes a transition from its first state to its second, which reloads with that target and condition, and gives the original bytes back when it is removed: 232 of 232 graphs, 232 state machines. |

## Not done yet

These are on the roadmap in [docs/roadmap.md](../roadmap.md) and are not in Kiln yet:

- matching the game's exact orthographic coverage for physics meshes.