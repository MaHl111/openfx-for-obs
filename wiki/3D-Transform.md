# 3D Transform

3D Transform places a source on a flat plane in 3D space, so you can tilt, turn, move, stretch and skew it. Use it for a webcam leaning into the scene, a tilted game capture, slanted text or a screen shown at an angle.

With the default settings the source looks unchanged.

<!-- SCREENSHOT: a source before and after, turned to the side -->
> 📷 *Screenshot: overview, before and after.*

## Quick start: turn a source to the side

1. Set **Field of View** to about **40°**. The default of 90° gives a very strong perspective.
2. Set **Rotation Y (Yaw)** to about **30°**.
3. If the edges are cut off, raise **Canvas Size** until the whole source fits.

## Camera

<!-- SCREENSHOT: the filter settings -->
> 📷 *Screenshot: the settings.*

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Camera** | Perspective, Orthographic (*Perspective*) | *Perspective*: closer parts look bigger, like in real life. *Orthographic*: no depth, so a turned source only gets narrower. |
| **Field of View** | 1–179° (*90°*) | How strong the perspective is. Low values (20–50°) look natural, high values exaggerate the depth. It doesn't change the size of an untransformed source. No effect with the Orthographic camera. |
| **Canvas Size (room around the source)** | 100–400 % (*100 %*) | Enlarges the filter's output so that turned or moved parts aren't cut off. 200 % is twice the width and height of the source. See [Room around the source](#room-around-the-source). |

<!-- SCREENSHOT: the same rotation at a field of view of 20, 60 and 90 degrees, and orthographic -->
> 📷 *Screenshot: the same rotation with different fields of view.*

## Position

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Position X** | -500 to 500 % (*0 %*) | Moves the source right (positive) or left (negative). 100 % is half the source's width. |
| **Position Y** | -500 to 500 % (*0 %*) | Moves the source down (positive) or up (negative). 100 % is half the source's height. |
| **Position Z** | -500 to 500 % (*0 %*) | Moves the source closer (positive) or further away (negative). No effect with the Orthographic camera. |

If the source disappears while you raise **Position Z**, it has moved behind the camera. At a field of view of 90° that happens at 100 %; lower fields of view leave more room.

To simply place a source somewhere in your scene, move it in the OBS preview instead. The positions here are for 3D effects.

## Rotation

| Control | Range (default) | Positive values | Negative values |
|---------|-----------------|-----------------|-----------------|
| **Rotation X (Pitch)** | -180° to 180° (*0°*) | The top tilts away from you, like the opening text of a space film. | The bottom tilts away. |
| **Rotation Y (Yaw)** | -180° to 180° (*0°*) | The right side turns away from you. | The left side turns away. |
| **Rotation Z (Roll)** | -180° to 180° (*0°*) | Turns clockwise. | Turns counterclockwise. |

The source always turns around its own center. The back side is visible too: at a yaw of 180° you see the source mirrored.

<!-- SCREENSHOT: pitch, yaw and roll side by side -->
> 📷 *Screenshot: pitch, yaw and roll compared.*

## Scale and skew

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Scale X** | -500 to 500 % (*100 %*) | Width of the source. Negative values mirror it left to right; 0 % hides it. |
| **Scale Y** | -500 to 500 % (*100 %*) | Height of the source. Negative values flip it upside down; 0 % hides it. |
| **Skew X** | -200 to 200 % (*0 %*) | Slants the source sideways: positive values push the top edge left and the bottom edge right. |
| **Skew Y** | -200 to 200 % (*0 %*) | Slants the source up and down: positive values push the left edge up and the right edge down. |

For slanted text or panels that lean right like *italics*, use a **negative** Skew X.

The steps always happen in this order: skew, scale, rotation X, Y and Z, then position.

## Room around the source

The filter can only draw inside its own output, which starts out as large as your source. Anything that is turned or moved past that edge is cut off. **Canvas Size** adds room on all sides without changing the size or perspective of the source.

- **The source shifts in the scene when you change it.** OBS keeps the top-left corner in place while the output grows. To keep the source centered, right-click it → **Transform** → **Edit Transform** and set **Alignment** (*Positional Alignment* in older OBS versions) to **Center**.
- **It needs video memory.** 200 % needs four times as much as 100 %, and 400 % sixteen times:

  | Source | 100 % | 200 % | 400 % |
  |--------|-------|-------|-------|
  | 1080p  | ≈ 8 MB | ≈ 33 MB | ≈ 130 MB |
  | 4K     | ≈ 33 MB | ≈ 130 MB | ≈ 530 MB |

Use the lowest value at which nothing is cut off.

## Troubleshooting

- **Part of the source is cut off in a straight line at the edge of the frame:** raise **Canvas Size**.
- **One side becomes huge or disappears when I turn the source:** that side is very close to the camera, or behind it. Lower **Field of View**. With the default 90°, a widescreen source already reaches the camera at a yaw of about 34°.
- **The source is gone:** check that neither scale is 0 %, and that **Position Z** isn't too high. A pitch or yaw of exactly 90° shows the source edge-on, so there is nothing to see.
