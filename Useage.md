# CelWeave quick start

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

- Click a palette color to draw. Click the hex value for a custom color or the brush size for a different width. Paint and erasure affect only the current cel. The eyedropper reads the preview.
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
