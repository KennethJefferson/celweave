# CelWeave release verification

Local Windows x64 builds on 2026-12-22. The original 1.0 application and ZIP remain in __solutions/dist. Each later version has a numbered directory. These builds were verified before GitHub publication.

| Release | Check |
|---|---|
| 1.1 | Layer math, linked artwork, lock enforcement, recovery creation and cleanup, timeline drag and loading the 1.0 sample |
| 1.2 | Named looks, slot exclusion, head attachments, stable IDs, randomization, save and reload |
| 1.3 | Bone target reach, keyed poses, curve adjustment, undo, mixed frames, damped motion and rendered wing sample |
| 1.4 | Motion-state input, jump, event duplication, game metadata, trimmed atlases, all engine output formats and a batch |
| 1.5 | Bounds alignment, pixel conversion, FFmpeg decoding, request graphs, polling and image retrieval with a loopback server fixture |
| 2.0 | Editable meshes, marker handles, IK drag, scene effects, re-docking, project browser paging, recipe undo, command-line rendering and MCP stdio |

## Clean Release build

CMake with Visual Studio 18 Build Tools and Windows SDK 10.0.28000.0. After a clean x64 build all five CTest suites passed twice consecutively. The editor suite creates a native window, exercises input, saves and reloads documents, and captures its rendered client area. A separate atlas check reconstructed all 64 Run poses. Each of the 1,048,576 pixels matched the 1024 × 1024 reference sheet.

Opened isolated copies of the original 1.1 through 1.5 executables, nudged a layer and waited for each to autosave. The 2.0 console read all five recovery projects and rendered a frame from each. All test windows were isolated from user sessions.

The CLI suite covered new, inspect, example, apply and all ten export forms. It checked Unicode paths, refused overwrites, failed recipes, invalid indices, JSON-RPC negotiation, notifications, malformed input and tools/list. Each of the four MCP tools was called through pipes. The MCP and CLI renders matched byte for byte.

## Portable distribution

- Checked x64 PE headers for both executables and editor file version 2.0.0.
- Verified SHA-256 of all 13 ZIP entries against the release folder. Extracted the ZIP into a separate build directory, checked default and Skyward project window titles and clean exits, then reran the CLI and MCP suite from the extracted copy.
- FFprobe decoded eight 128 × 128 frames from Skyward.apng and identified the two mono 22050 Hz PCM event sounds. Sound output was not auditioned.
- The generated CelWeave-2.0-Windows-x64.zip has SHA-256 `816674DE47D28BB34E1F39ED7D270E63AB558A69ADC9B60FDFA129F5D86CFF33`.

## Remaining validation

The local ComfyUI protocol test returns a known PNG. No live diffusion model or checkpoint was available. Directional identity, in-between quality and garment fidelity depend on the user's model. The four engine presets were checked as files. Unity, Godot, GameMaker and RPG Maker were not launched. The Windows package is portable and unsigned.
