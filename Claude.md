# CelWeave engineering

This repository is published independently of its parent workspace. Source, tests, generated builds and distribution belong under __solutions. Keep local builds and distribution packages out of Git. Scope and verification records belong in __workflows. Place temporary build files in the ignored __files.ccg/__temp folder.

## Data and rendering

Project owns directions in S SE E NE N NW W SW order. Each layer stores a track per motion, with cel index frame * 8 + direction. Reuse stable layer IDs across reorders and outfit snapshots. Use Cel::edit to detach shared artwork before a write. The UI thread owns mutations and history. Keep async generation on a project snapshot and verify the version before applying it.

Project::compose feeds the viewport, exports and tests. Maintain parity across rig transforms, the triangle mesh, compositing and scene post-processing. Studio overlays are UI-only. Keep older project readers intact in io.cpp. 1.0 uses the original signature, 1.1 through 1.4 use schema versions 11 through 14, 1.5 shares 14, and 2.0 uses 20. Older applications cannot read 2.0 saves. Add a schema version for future layout changes.

## Verification

Use README.md to build and run CTest. With Python available the suites are core, studio, editor, automation and local_protocol. The window checks create a real hidden HWND, simulate interaction and render to build/*.png. Inspect production.png, mesh.png, bounds.png, rig.png, compact.png, play.png and library.png. The HTTP fixture returns a known PNG. It tests the adapter only. Video cases run when FFmpeg is on PATH. Keep ComfyUI opt-in and bound to the loopback endpoint.

## Packaging

Ship Release/CelWeave.exe and Release/CelWeaveCmd.exe with Extensions, Useage.md and editable examples. Place the generated builds in an ignored version folder under __solutions/dist. Package only clean release files, excluding user settings, recovery copies and exports. Validate the ZIP against the release files and launch the binaries from the extracted tree. Keep prior local builds available.
