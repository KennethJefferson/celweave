# Local editor architecture

A procedural rig alone would simplify changing the example character but constrain imported artwork. Use a raster document instead. A procedural example writes ordinary editable cels once. Layers belong to the character and contain a track for each motion. A motion has an independent frame count and rate. Each direction has its own frames.

The core owns straight-alpha composition, ordering, per-cel offsets and clip edits. The I/O boundary validates dimensions, lengths and counts and writes projects via a sibling temporary file. The Win32 shell supplies input and dialogs. Rendering uses GDI+ on a double buffer with nearest-neighbor resampling. Undo snapshots share unchanged image data. Preview and exports call the same compositing function.
