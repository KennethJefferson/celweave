# Editing workflow

[Public walkthrough](https://x.com/rm2kdev/status/2135236085836132414), about 22 seconds. No accessible interactive target or version number. Only the editing screen is demonstrated. No source assets are included.

## S01 • Outfit editor

At a 1480 × 1009 reference view the left browser spans about 255 px and the right inspector 340 px. A central checkerboard has a view selector above, a direction compass and an eight-cell strip below. Dark theme, thin dividers, compact sans labels, selected controls accented. Project, character, motions and wardrobe form a hierarchy. Selection and visibility are independent.

- F01. At 1s the 128 × 128 southeast run plays at 14 fps. Toggling an eye changes a wearable in the canvas and strip in one action. Four item states vary during playback, restored near the end. Verify no timing reset and no stale thumbnails.
- F02. Modes for base, item and outfit, directions, grid and sheet are visible. Their behavior is inferred. Provide separate previews and direct frame selection.
- F03. Motion, layer editing and export controls are visible. File layout, editing gestures, undo and failure states are unspecified. Use explicit local tools and transparent PNG.
- F04. Original project persistence is unknown. Require a self-contained reopenable local document and a dirty-close check.

Treat image generation, fitted overlap inference, inpainting services and unshown product screens as unknown. No account access, model calls or captured artwork.
