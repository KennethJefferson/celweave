# CelWeave

CelWeave is an offline sprite animator and wardrobe compositor for Windows x64. Launch **CelWeave.exe** and switch the eyes beside Kite's clothing as the run plays. The sample is built in, and every layer can be edited.

- Draw or erase individual cels. Reorder clothes, change opacity, and adjust offsets for one frame, a facing, or a full motion.
- Preview eight directions, inspect the frame strip and tween positions between the first and last frames.
- Save a self-contained `.celw` file. Export a transparent PNG frame, strip, complete motion, single layer, or animated PNG.

See [Useage.md](Useage.md) for a short walkthrough and the sheet layout. The portable build runs without an installer or external asset downloads. Its program and samples are unsigned.

## Build on Windows

Use the MSVC x64 tools with a Windows SDK and CMake. From this directory run

```powershell
cmake -S __solutions -B __solutions/build -A x64
cmake --build __solutions/build --config Release --parallel 4
ctest --test-dir __solutions/build -C Release --output-on-failure
.\__solutions\build\Release\CelWeave.exe
```

The local release folder is `__solutions/dist`. The C++20 engine uses GDI+ for PNG encoding and drawing, Win32 for windows and input, and the static MSVC runtime. FFmpeg is only used as an independent release check.

## Scope

This implements the layered sprite editing workflow seen in the [public demo](https://x.com/rm2kdev/status/2135236085836132414). It uses original art and a local document format. Generated characters, AI fitting, inpainting, account-based libraries and the original product's project format are outside this release. No external services are contacted.
