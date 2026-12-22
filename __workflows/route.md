# CelWeave routing

Build the public demo's animation workflow with original code and artwork. Use the local Replica sequence and PStack checks. Keep the deliverable in __solutions and the design and verification records here. Publish the CelWeave repository independently of its parent workspace.

## Decisions

- 2026-12-22 — User requested native x64 C/C++ and authorized direct local implementation, testing and commits only. CelWeave is the working name. No remote or crew work.
- 2026-12-22 — Model each clip as editable raster layers with one cel per facing and time. Export from the preview compositor. No chargeable services.
- 2026-12-22 — Continue the native source project directly through 1.1, 1.2, 1.3, 1.4, 1.5 and 2.0 in order. Build, verify and commit locally at each stage. Leave 1.0 available. No GitHub operations, paid models or cloud upload.
- 2026-12-22 — Version 2.0 uses schema 20, separate project windows, editable three-by-three meshes and bounded JSON extension recipes. The portable package includes the CLI and stdio MCP server. The optional ComfyUI adapter only connects to loopback.
- 2026-12-22 — The user authorized syncing the committed CelWeave history to GitHub and making the repository public after the push. This supersedes the earlier local-only delivery decision for this repository. Generated binaries and ZIPs stay outside Git.
