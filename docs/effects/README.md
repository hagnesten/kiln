# Effects

The Effects workspace (Ctrl+9) is Kiln's particle editor. It builds and edits Source 2 particle effects (`.vpcf` and `.vpcf_c`), checked against all 2,622 particle systems in Counter-Strike 2. It previews effects with its own simulation and saves files the game and Valve's Workshop Tools load.

![The Effects workspace with an explosion template and its three child systems](../media/kiln-effects.png)

## Setup

The editor works without game files: new effects from templates and `.vpcf` files on disk open and save. A game archive adds game systems, textures, models and child systems.

1. Open the archive with File > Open a game archive (Ctrl+Shift+O). With Counter-Strike 2 installed through Steam it is `C:\Program Files (x86)\Steam\steamapps\common\Counter-Strike Global Offensive\game\csgo\pak01_dir.vpk`. Its numbered parts (`pak01_000.vpk` and on) sit beside it. Kiln memory-maps the archive and never writes to it. Parts that are missing are reported, and textures in them draw as soft round sprites.
2. Switch to the Effects tab, or start Kiln with `--archive <pak01_dir.vpk>`.

## Opening an effect

| From | How |
| --- | --- |
| The game particle browser | Toolbar import icon (Ctrl+I). Every particle system in the open archive shows as an animated thumbnail. Search by name, or turn on Contents to search classes, textures and child paths inside every system. Open makes a new effect with every child forked, so all of it is editable. |
| A template | New (Ctrl+N) opens the start page: sprite, smoke, sparks, tracer, trail, rope, explosion, dust burst, embers, muzzle flash, water splash, magic ring and rain. |
| A file | The editor's open button, File > Open (Ctrl+O), or dropping a `.vpcf` or `.vpcf_c` on the window; Kiln switches to this workspace. Child systems are found next to it or in the open archive. |
| An autosave | After a crash or a close with unsaved edits, the start page offers to recover the last autosave. |

## The window

- **Tree** (left): the root system and its children, then for the selected system its settings, pre-emission operators, emitters, initializers, operators, renderers and children. Rows show live particle counts and warnings. Buttons on each row hide a system from the preview, solo it, mute a module in the preview only, or disable it in the file.
- **Inspector** (right): the selected module's fields with readable names (hover for the raw key), dropdowns for enums, color swatches with a picker, curve and gradient editors, and a texture picker that searches the archive. Fields left at the game's default are under "Not set"; clicking one adds it. A dot marks a changed field; clicking it resets it.
- **Preview** (middle): the effect simulated live. Drag to orbit, Shift-drag to pan, wheel to zoom, W A S D Q E to fly. The chips at the top right set control point motion, stats, grid, debug overlay (velocity, bounds, age, particle ids) and a stand-in weapon model for scale. The moon button cycles the background.
- **Timeline** (bottom): play, pause, frame steps, speed from 0.05x to 4x, a scrub ruler, and a lane per system graphing its particle count. Shift-drag the ruler to set a loop. Drag a child's start handle to change its delay.
- **Checks** (warning icon): every warning in every system. Clicking one jumps to the field it is about.
- **Library** (book icon): every module class grouped by purpose, with search, one-click presets and your own saved presets.
- **Effect menu**: every particle command, the same ones the MCP server offers. Ctrl+K finds them too.

Panes dock: drag a header to an edge or onto another pane. The layout is remembered.

## Editing

- Number fields drag (Shift fine, Ctrl coarse). Double-click to type a value or a sum such as `2*60`. Tab and Shift+Tab move between fields.
- Add modules by dragging them from the library into the tree, or with Enter or double-click. Move them with Alt+Up and Alt+Down or by dragging. Ctrl+D duplicates, Ctrl+C and Ctrl+V copy between systems, Del deletes.
- Children: the plus on Children adds a new child system. From the game particle browser, link a game system as a child (it stays a read-only game path) or fork it (it and its children are copied into your effect's folder). A linked child has a Fork to edit button.
- Control points: each one the effect uses is drawn as a gizmo you can drag. The picked one can stand still, orbit, sway or move in a line, and the motion is part of the simulation, so scrubbing replays it exactly. A square handle edits the selected module's offset vector in the view.
- A/B (swap icon) stores the effect as A and flips the preview between A and your current edits.
- Every edit is one undo step (Ctrl+Z, Ctrl+Y). The history list jumps to any step. The effect has its own history, separate from the model's.

## Saving

The save pane (toolbar arrow) writes every editable system as `.vpcf` (KeyValues3 text, which opens in the Workshop Tools) and `.vpcf_c` (compiled), keeping the game paths under the folder you choose, or packs them into one `.vpk`. Linked game systems stay as references and are not written; Self-contained forks them first so the folder holds everything. The pane lists the changes against the file each system came from.

To use an effect in Counter-Strike 2, copy the saved folder's `particles` tree into an addon's content or game folder, or ship the `.vpk`.

The save pane also exports the timeline (or the loop range) at 640x360 and 30 frames per second as numbered PNGs or an MP4.

## Keys

| Key | Action | Key | Action |
| --- | --- | --- | --- |
| Space | Play or pause | R or Home | Restart the preview |
| , and . | Step a frame back or forward | F | Frame the effect |
| W A S D Q E | Fly the camera over the preview | Ctrl+N | New effect |
| Ctrl+I | Game particle browser | Ctrl+L | Module library |
| Ctrl+S | Save | Ctrl+F | Library search |
| Ctrl+Z, Ctrl+Y | Undo, redo | Ctrl+D | Duplicate module |
| Alt+Up, Alt+Down | Move module | Del | Delete module |
| Up, Down | Step the number under the pointer | Tab | Next number field |

## From an AI assistant

`Kiln.exe --mcp` exposes 24 `particle_` tools next to the `model_` tools: `particle_archive`, `particle_list_systems`, `particle_new`, `particle_open`, `particle_effect`, `particle_module`, `particle_text`, `particle_classes`, `particle_class`, `particle_set`, `particle_add_module`, `particle_remove_module`, `particle_move_module`, `particle_preset`, `particle_add_child`, `particle_fork`, `particle_control_point`, `particle_simulate`, `particle_checks`, `particle_undo`, `particle_redo`, `particle_history`, `particle_save` and `particle_verify`. They need no model open. `model_workspace name=Effects` switches to this workspace.

## Headless runs

These are in Debug builds. They run without a window and never write Kiln's settings.

| Command | What it does |
| --- | --- |
| `--self-test <report>` | Kiln's suites, then the particle editor's (38) and its MP4 writer's (32). |
| `--particle-edit-all <pak01_dir.vpk> --particle-out <report> --particle-work <folder>` | Opens every system with its children, edits it, adds a child, plays it with a moving control point, saves `.vpcf` and `.vpcf_c`, and reloads both. All 2,622 reload identically. |
| `--particle-models-all <pak01_dir.vpk> --particle-out <report>` | Loads every model through the stage that draws Render Models particles, then raises the first mesh of every 10th model, saves it and draws it from its game path through the archive service, the way the model workspaces hand edited models to this editor. |
| `--particle-schema <pak01_dir.vpk> --particle-out <file>` | Regenerates the module schema (`src/effects/data/schema.txt`) from the game files. |
| `--particle-edit <script> --particle-out <report> --particle-archive <pak01_dir.vpk> --particle-work <folder>` | Runs an edit script with checks. |
| `--capture <prefix> --script-file <script>` | Saves screenshots. In a script, `workspace Effects` switches here and the editor's own words (`editor new`, `edittemplate 6`, `editbackdrop`, ...) drive it; [captures/effects.txt](captures/effects.txt) makes the picture above. |