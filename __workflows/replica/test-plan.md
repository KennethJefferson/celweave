# Acceptance record • 2026-12-22

The reproducible checks live in __solutions/tests. CMake built the x64 Release target with MSVC 19.51. Both CTest targets passed three consecutive runs after a clean build. Tests use an application-owned window, a memory device context and Win32 input messages. They leave example output in the build directory.

| Flow | Verification | Outcome |
|---|---|---|
| F01 | Run at 14 fps, switch a layer while playing, check all four toggles across 64 poses, restore and compare pixels | Passed |
| F02 | Select a motion, time and direction, inspect frame, grid, sheet and compact captures | Passed |
| F03 | Draw ink, nudge one direction, reset, duplicate frame, import a PNG layer and replace a base track, interpolate positions | Passed |
| F03 | Decode the exported APNG via FFmpeg, compare RGBA frame hashes with the southeast row of the PNG sheet | Passed, eight distinct 128 × 128 frames at 14 fps, all match |
| F04 | Save and reopen an edited document, compare full sheets, check undo, redo, Unicode names and truncated project rejection | Passed |
| Packaging | Inspect PE headers and imports, verify all ZIP entries, open the packaged executable with default data and with Examples/Kite.celw | Passed, x64 Windows GUI and system DLLs only |

The desktop layout was inspected at 1380 × 880, 1150 × 730, 1100 × 694 and a compact width of 970 pixels. The sample capture is in __solutions/dist/studio.png. No claim of pixel matching, untouched real-world assets, multi-monitor coverage or compatibility with the source product's private formats. No live accounts or automated service calls were used.
