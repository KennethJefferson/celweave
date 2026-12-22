# CelWeave 2.0 user guide

Extract the portable folder to a writable location. Keep the two executables, Examples, Extensions and Sounds together. Double-click **CelWeave.exe** or pass it a .celw file. CelWeave reads 1.0 through 1.5 projects. Use **Save as** to keep a copy for an older release. A 2.0 save requires 2.0.

**To see the new tools in a minute**, open **Library → Skyward.celw**. This opens a second editor window. Switch between **Wardrobe → Ranger**, **Royal** and **Skyward**. Return to Skyward, select **Wing tip**, pause with Space, then enable **Rig → Show bones and pivots**. Drag the gold point and press Ctrl+Z to restore the pose. **Game → Playground** lets you walk around as the character. Esc returns to editing.

## Dress a moving character

1. Launch CelWeave. Kite opens in an eight-frame run. Click the eye beside **Amber scarf**. The scarf disappears from the canvas and the thumbnails as the run continues.
2. Click the eye again. Pick **Walk**, **Idle** or **Jump** on the left. Use the compass or **Grid** to compare facings. Click a cell in **Sheet** to open that pose.
3. Select **Tidal hair** and compare **Base**, **+ Item** and **Outfit**. The middle preview isolates the selected item over the character. The base stays at the bottom of the stack. Move other layers up or down with the arrows.
4. Click a frame to pause. Select **Move** (V), choose a scope and drag the layer. **Frame** affects one cel, **Direction** affects a row, and **Motion** affects every row of this clip. **Reset** clears those offsets. Opacity and visibility apply to the layer across all motions.
5. To animate a position, choose **Frame**, set your offsets on the first and last frames, then open the timeline's three-dot menu and select **Tween first to last**. This replaces the intermediate offsets with evenly spaced steps. Choose **Motion** before tweening to use each direction's own endpoints.
6. Save with Ctrl+S. The project embeds artwork. Use **File → Save as** for another version. A dot beside the character name means there are unsaved edits. Use **File → Load Kite example** to return to the original sample.

## Use your own art

Select **File → New project**. Enter width, height and number of frames separated by spaces, such as `64 64 8`. Select a direction and frame. For your first body sheet, use **Ctrl+Shift+I** on the base layer. For separate clothes, press **Ctrl+I** or drop one PNG onto the editor. Use Ctrl+Shift+I again to populate another direction or clip on the same layer.

| Input | New layer (Ctrl+I) | Replace artwork (Ctrl+Shift+I) |
|---|---|---|
| One image within the frame size | Centered across this motion | Current frame and direction only |
| Horizontal strip of N equal frames | Current direction | Replaces the current row |
| Full sheet of N columns and eight rows | All directions | Replaces this motion on the selected layer |

A cel is one layer's picture at one frame and direction. Each strip must match the current frame count and frame dimensions. For eight 128 × 128 frames, use 1024 × 128 for a row or 1024 × 1024 for a full sheet. There is no padding. Single-frame images use the first rule. The project supports up to 512 × 512 pixels per frame, 64 frames per motion, 16 motions and 32 layers. Export images are limited to 64 megapixels. Saving supports up to 512 MiB of distinct uncompressed artwork.

## Edit and export

- Click a palette color to draw. Click the hex value for a custom color or the brush size for a different width. Paint and erasure affect one cel unless its artwork is linked. The eyedropper reads the preview.
- Use the timeline **+** to duplicate a frame across every direction and layer. The three-dot menu includes insertion, deletion, reordering and tweening. Click the fps value to set the rate from 1 to 60.
- Click **Export**. An animated PNG loops the selected direction at the motion's playback rate. A PNG strip follows the timeline from left to right. Full and selected-layer sheets use **S, SE, E, NE, N, NW, W, SW** from top to bottom. Regular exports use the visible outfit even during an isolated preview. A layer sheet isolates the selected layer. Canvas guides and onion skin stay out of exports.
- View animated PNGs in a viewer with APNG support. Some viewers display only the first pose.

## Shortcuts

| Keys | Action |
|---|---|
| Space, comma, period | Play or pause, previous frame, next frame |
| 1 through 8 | Select facing in sheet order |
| V, B, E, F, I, H | Move, pencil, eraser, fill, eyedropper, pan |
| Arrows, Shift+arrows | Nudge one or five pixels |
| Wheel, middle drag, 0 | Zoom, pan, fit |
| G, O, M | Pixel grid at 300% or above, onion skin, flip cel horizontally |
| Ctrl+C, Ctrl+V, Delete | Copy, paste or clear one cel |
| Ctrl+D, Ctrl+Z, Ctrl+Y | Duplicate frame, undo, redo |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S | New, open, save, save as |
| Ctrl+I, Ctrl+Shift+I, Ctrl+E | Add a PNG layer, replace artwork, export |
| F1, Tab, Enter | Shortcuts, focus next control, activate |

## Composite, organize and recover

- Drag a timeline thumbnail onto another to move it across every facing and layer of the current motion. The diamond marks a key, the dot a frame event and the chain shared artwork.
- Right-click a layer or frame and use **Link art across direction** to share one cel's artwork with every frame of that facing. This replaces the row's artwork and retains separate offsets. To stop sharing a cel, choose **Unlink this cel**. Undo reverses a link.
- Use **FX** to choose Normal, Multiply, Screen, Overlay or Add. Clip to the composite beneath a layer, apply outlines, shadows, glow and brightness, or reset those effects. The original raster remains editable.
- In **Studio**, lock artwork to protect it from direct edits. Assign layers the same group name to toggle them together. A group is a visibility control. Slots still select one item at a time.
- Drag a divider to resize the side panels or timeline. Drag the **Motions** or **Layers** heading across the window to change sides. **Studio → Workspace and extensions** also swaps sides and resets the layout.
- **Library** previews .celw and .png files in the optional Library folder next to the executable, the Examples folder and the current project's folder. Use the wheel or arrows to page. Projects open in separate windows. PNGs import as layers. **Browse** reaches other directories.
- By default an edited document gets a recovery copy every 30 seconds when changes are pending. After a crash use **File → Restore recovery copy** and save the restored document. Normal saves and closing the project clear its session backup. Recovery needs a writable folder next to the executable.

## Build a wardrobe

**Wardrobe → Add mix-and-match kit** adds two headwear options and two accessories to a canvas at least 32 pixels on each side. On Kite these follow the head. Choose **Ranger** or **Royal** to recall a combination.

1. Import different outfits or body parts on separate layers. Pick **Equipment slot** and give mutually exclusive options the same name. Showing one hides its alternatives. A dash removes the slot.
2. Pick an ink swatch and choose **Create variant in ink color** for a separate recolorable item. **Tint with ink** recolors the selected layer while preserving shading. **Original colors** removes the tint.
3. Use **Attachment point** on the parent and child layers, then **Attach to** on the child. A child pivot follows the parent's bone tip, or its pivot when bone length is zero. Use **Move across** to set one frame, one direction or the motion.
4. **Frame draw order** adds a depth from −99 to 99. Greater values draw later. **Behind when facing away** pushes a layer behind the body for NE, N and NW.
5. Save up to 64 named outfits with their tints and visibility. Saving with an existing name updates that preset. **Randomize equipment** picks an option for each slot and varies tint for single-item slots. Undo or recall a saved outfit to return.

## Animate a rig

- Under **Rig**, choose **Add example wing rig** on Kite. **Show bones and pivots** displays the joints. Give each layer a pivot, a bone length and optionally a parent. A child inherits rotation and scale. Drag the selected child tip or use **Reach target with two bones** to place the tip at canvas X and Y. The shoulder and elbow must both have length. **Reverse elbow** changes the bend direction.
- **Set transform key** takes seven integers. Enter `15 110 90 3 -2 4 60` for a 15° turn, 110% size, 90% opacity, a 3-pixel right and 2-pixel upward offset, horizontal bend 4 and ease 60. Scale ranges from 1 to 800%. Keys affect the selected layer and facing. Frames beyond the keyed interval hold the closest key.
- Set a second key on another frame. In **Curve editor** drag vertically on the first key's graph to change the outgoing quadratic ease. Zero is linear. Positive values start faster, negative values start slower.
- Toggle **Edit mesh on canvas** and drag any of the nine handles. A 3 × 3 triangle mesh deforms the posed layer in canvas space. The offsets interpolate with the other key properties. Use **Reset mesh at frame** for a neutral mesh key. Large folds can overlap or clip at the canvas edges.
- **Damped secondary motion** adds repeatable spring rotation around a pivot. Try 12° on a scarf or wing. This gives a periodic swing without simulating fabric collisions. **Crossfade on motion switch** dissolves between clips during editor playback. Single-motion exports omit that transition.

## Add lighting and movement

**Studio → Camera, lighting and particles** takes pan X and Y in pixels, light percentage, spark count and bloom percentage. Try `4 0 38 27 34` on Run. The camera travels from zero to the full offset over the clip, so a nonzero pan resets when playback loops. **Layer parallax** scales that movement from 0% (fixed) to 300%. Moving light, rising sparks and bloom appear in Outfit and full exports. Zeroes disable those effects. Editor handles stay out of renders.

## Test and export for a game

**Game → Motion states** takes the one-based motion numbers for idle, walk, run and jump. Kite uses `3 2 1 4`. In **Playground**, use WASD or arrows, hold Shift to run, and press Space to jump. Esc exits. The preview uses those four states and eight directions.

Use **Show hitbox and weapon point** to edit a pose. Drag the upper-left teal point to move the rectangle and the bottom-right point to resize it. The gold point is the weapon anchor. You can also type values under **Game**. Coordinates are in untrimmed canvas pixels measured from the top left. Apply the current Move scope. Set a **Frame event** or use a dash to clear it. To hear events, turn on **Play event WAV files** before entering Playground. The Sounds folder includes Footstep.wav and Land.wav. Use letters A–Z, digits, spaces, underscores or hyphens in sound names.

Choose **Export → Game engines and batch**. A dialog gives the new folder under Exports beside the application.

| Option | Files and use |
|---|---|
| Packed atlas | atlas.png with transparent margins trimmed. In atlas.json each rect gives atlas X, Y, width and height. Place that region at offset X, Y on a blank frame. The metadata includes facing, timing, state indices, events, hitbox and weapon point. |
| Unity | Individual PNG files for each facing and frame, a sheet and JSON. Import the PNGs as sprites, choose a common pixels-per-unit setting and build clips from the ordered names. |
| Godot | Copy the export folder into a Godot 4 project, wait for texture import and run sprite_frames.gd as an EditorScript. It writes animation.tres alongside the sheet for AnimatedSprite2D. |
| GameMaker | Load the eight direction strips by filename. The strip suffix gives the image count. A full sheet and metadata are included. |
| RPG Maker | $Character.png contains three poses sampled in each of four rows, down, left, right and up. |
| Batch | outfits.json names the current outfit followed by saved presets. Each numbered outfit and motion gets its own atlas folder. |

Engine files were checked locally. Import and playback inside those external editors remain unverified.

## Local tools and optional generation

- **Assist → Pixelize image** fits a still to the canvas and reduces colors to five bits per channel. **Fit clothing by body bounds** uses one flat garment over a visible base. It scales and aligns that garment across the motion's body silhouettes. This replaces other garment cels and may need manual corrections on turns. Duplicate the layer first to keep the originals.
- **Import video frames** needs ffmpeg.exe on PATH. CelWeave samples the clip from the beginning at the motion's rate, up to its frame count, into a new layer for the selected facing. Frames resize to the canvas. A short video can leave trailing cells empty.
- For generation, run your own ComfyUI on 127.0.0.1 with a compatible Stable Diffusion checkpoint and standard loader, CLIP, KSampler, VAE and image nodes. **Assist** defaults to port 8188 and the first listed checkpoint. Set a port or exact checkpoint name if needed. A dash resets checkpoint selection. Settings apply to this editor session.
- **Generate character** uses text. **Restyle current frame**, **Redraw outfit** and **Generate eight directions** use the visible pose as a reference. Direction generation fills one time column across the eight facings. Reuse a seed and prompt for consistency. Results depend on the checkpoint. White background removal can also remove bright highlights.
- **Inpaint transparent area** fills a layer's transparent pixels while keeping nontransparent pixels. Erase an unwanted overlap first. **Generate in-between** starts from a mix of two adjacent pictures and inserts a frame. **Animate from video** restyles sampled video frames individually. This workflow does not infer a skeleton from video.
- ComfyUI jobs send the prompt and any needed reference frames to the local server, which may keep its own copies. They run asynchronously. Cancel stops local processing and a queued server task may finish. If the project changes before completion, CelWeave saves the result separately beside the executable. Live output quality remains unverified. No checkpoint or server is bundled.

## Customize the editor

**Studio → Workspace and extensions → Custom shortcuts** accepts a letter and an action number. For example, `X 11` binds X to transform keys. Use `X 0` to restore its default. These plain-letter bindings persist in Shortcuts.ini. Ctrl combinations and Playground controls retain their own meanings.

| Number | Action | Number | Action |
|---|---|---|---|
| 1 | Play or pause | 7 | Undo |
| 2 | Previous frame | 8 | Redo |
| 3 | Next frame | 9 | Library |
| 4 | Grid | 10 | Playground |
| 5 | Onion skin | 11 | Set transform key |
| 6 | Fit | 12 | Lock layer |

**Run extension** reads UTF-8 .cwplugin recipes from Extensions beside the editor. Lantern adjusts the first motion's light and camera. Skyward adds the outfit kit and wing rig to a project the size of Kite. Each recipe applies as a single undoable change. Only the document operations below are supported. The editor does not load arbitrary DLLs or execute shell commands from an extension.

```json
{
  "steps": [
    {"op":"preset","name":"Before"},
    {"op":"fps","motion":0,"value":12},
    {"op":"scene","motion":0,"light":40,"particles":12},
    {"op":"key","layer":1,"direction":1,"frame":0,"angle":0},
    {"op":"key","layer":1,"direction":1,"frame":4,"angle":12,"vertex":4,"warpX":2,"warpY":1}
  ]
}
```

Use up to 512 steps in a file smaller than 1 MiB. The layer, motion, frame, direction and preset indices start at zero. Omitted indices select zero. Direction 0 is S, 1 is SE and 7 is SW. Use whole numbers for numeric parameters.

| op | Additional parameters |
|---|---|
| layer, motion | name for a new item. A motion can include frames and fps. |
| kit, wing | Add the example accessory set or wing rig. |
| preset, outfit, random | Save by name, recall by numeric value or randomize by seed. |
| visible, lock | Boolean value on the specified layer. |
| fps, event | Playback rate in value or event text in name. |
| pixel, move | x and y. Pixel takes rgb as an integer from 0 to 16777215. Move sets a cel offset. |
| key | angle, scale, opacity, x, y, bend, ease and optionally vertex 0–8 in row order with warpX and warpY. |
| scene | x, y, light, particles and bloom. |
| effects | outline, shadow, glow, brightness, alpha 0–255, parallax, tint as an RGB integer, blend 0–4 in FX menu order. |

## Command line and MCP

From PowerShell in the extracted release directory, use new output paths for each invocation. The console writes JSON results to stdout and returns a nonzero exit code for CLI errors.

```powershell
.\CelWeaveCmd.exe new blank.celw 64 64 8
.\CelWeaveCmd.exe example courier.celw
.\CelWeaveCmd.exe inspect courier.celw
.\CelWeaveCmd.exe apply courier.celw night.celw .\Extensions\Lantern.cwplugin
.\CelWeaveCmd.exe export night.celw pose.png frame 0 1 3
.\CelWeaveCmd.exe export night.celw run.apng animation 0 1
.\CelWeaveCmd.exe export night.celw sprites atlas 0
```

After the format, export takes optional motion, direction and frame indices. Use **frame**, **strip** or **sheet** with a .png destination, **animation** with .apng, and **atlas**, **unity**, **godot**, **gamemaker**, **rpg** or **batch** with a new directory.

For an MCP client, set the command to the absolute path of CelWeaveCmd.exe, args to `["mcp"]` and transport to stdio. The server uses newline-delimited JSON-RPC with protocol version 2025-06-18. It opens no listening port. Use a trusted local client with absolute paths. The process inherits your file permissions, can read projects and can write new output files or directories.

| Tool | Arguments |
|---|---|
| celweave_example | output |
| celweave_inspect | input |
| celweave_apply | input, output, steps as the recipe array |
| celweave_export | input, output, format and optional motion, direction, frame |

The editor, CLI and MCP server operate on separate copies. Save the editor document before using the other tools. Open the new output project to see the changes.
