# Roadmap

Kiln is a general-purpose modeler: for renders and video, for any game engine, and for Source 2, which is one output format among others. What works today is in the [README](../README.md), [docs/models](models/README.md) and the [coverage table](coverage.md). This page lists what is still open inside features that are otherwise in.

## Open items by area

| Area | Still open |
| --- | --- |
| Rendering | Sampling bright suns in .hdr skies directly on the graphics card tracer (the processor tracer does; the card finds the sun only through surface bounces) |
| Simulation | Exact collision shapes for rigid bodies (they collide as boxes on the ground and as spheres with each other and with passive objects; cloth, particles, hair and fluid already rest on the true faces of passive objects) |
| Video | Compressed audio (AAC): rendered .mp4 files carry 16-bit PCM sound, and video strips whose sound track is AAC play silent |
| Camera tracking | H.264 footage with CABAC or B-frames (baseline H.264, Motion-JPEG, uncompressed AVI and picture sequences are read) |
| Physics meshes | Matching the game's exact orthographic coverage (it is estimated on a 9x9 grid) |
| Platforms | macOS is not built or tested (no Apple hardware here). ARM64 Linux builds and passes the self-tests under QEMU emulation but has not run on ARM hardware; ARM64 Windows is not built: it needs the MSVC ARM64 build tools component, which is not installed on the build machine. The graphics card tracer on Linux was run on Mesa's software driver only |

## Checked only by round trip

Alembic, binary USD and Source 1 files are written and read back by Kiln's own readers. They have not been opened in another application or loaded in the games, because none of those are installed on the machine Kiln is developed on.