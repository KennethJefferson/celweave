# CelWeave 2.0

CelWeave is a native Windows x64 editor for layered, eight-direction pixel animation. Draw a sprite, swap outfits during playback, animate individual parts and export a whole wardrobe for a game. Kite, the built-in courier, has four motions and editable artwork.

## Start here

From a source checkout, follow [Build on Windows](#build-on-windows) below. Launch CelWeave, then choose **Studio → Workspace and extensions → Run extension → Skyward** to add an animated wing rig, lighting and outfit presets to Kite.

If you already have the portable ZIP, extract it to a writable directory and open **CelWeave.exe**. Choose **Library → Skyward.celw** to open the prepared example. The program is unsigned. Local builds and packages are excluded from Git.

- **Wardrobe** controls equipment slots, parent attachments, tint, depth and presets.
- **Rig** has transform keys, a curve editor, bone chains, inverse kinematics, spring motion and an editable nine-point mesh.
- **Studio** manages layers, effects, lighting, camera movement, recovery, workspace and extensions.
- **Game** previews movement and frame events. Export a packed atlas or engine-specific assets.
- **Assist** aligns clothing, converts images, samples video and can use a local ComfyUI installation.

See [the user guide](Useage.md) for editing and export workflows, command-line examples, MCP setup and limits. [Changelog.md](Changelog.md) lists changes from 1.0. The [verification log](__workflows/RELEASES.md) records what was exercised locally.

## Build on Windows

Use MSVC with C++20, the Windows SDK and CMake. From the repository root run

```powershell
cmake -S __solutions -B __solutions/build -A x64
cmake --build __solutions/build --config Release --parallel 4
ctest --test-dir __solutions/build -C Release --output-on-failure
.\__solutions\build\Release\CelWeave.exe
```

The editor and CelWeaveCmd use the static MSVC runtime and Windows APIs. The core needs no external service. Python 3 enables the CLI, MCP and local HTTP integration tests. FFmpeg on PATH enables the video tests and video import. Optional image generation needs a running local ComfyUI instance and a compatible checkpoint, neither bundled. This project uses original source, sample artwork and its own document format. The [public animation demo](https://x.com/rm2kdev/status/2135236085836132414) informed the original workflow.
