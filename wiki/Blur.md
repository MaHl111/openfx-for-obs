# Blur

Blur softens a source or turns it into a mosaic. Pick one of six types from the **Type** list; only the settings that type uses are shown. Soft edges and transparent areas blur cleanly, without dark fringes.

<!-- SCREENSHOT: the six blur types side by side on the same source -->
> 📷 *Screenshot: the six types compared.*

## Which type should I use?

| Type | Looks like | Good for |
|------|------------|----------|
| **Gaussian** | Smooth, natural blur | Backgrounds behind text or a webcam |
| **Box** | Stronger, slightly blocky blur at the same radius | A heavier background blur |
| **Directional (motion)** | A streak in one direction | A sense of speed |
| **Zoom** | Streaks towards a point | Impact effects, drawing the eye to a spot |
| **Pixelate (mosaic)** | Square or rectangular blocks | The classic censor look, retro style |
| **Triangles (mosaic)** | A pattern of triangles | Stylized backgrounds |

> [!WARNING]
> **Don't rely on blur to hide secrets.** Blurred or pixelated text such as passwords, stream keys, addresses or card numbers can sometimes be reconstructed, especially from video. Cover those with a solid color, or don't show them at all.

## Gaussian and Box

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Radius** | 0–128 px (*8 px*) | How far the blur reaches. 0 switches the filter off. |

## Directional (motion)

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Length** | 0–128 px (*8 px*) | How far the streak reaches to each side of every pixel. 0 switches the filter off. |
| **Angle** | -180° to 180° (*0°*) | Direction of the streak. 0° is horizontal, 90° vertical; positive angles turn clockwise. |

**Length** and the **Radius** of Gaussian and Box are the same setting, so the value stays when you switch between these types.

## Zoom

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Strength** | 0–100 % (*25 %*) | Length of the streaks. At 100 % they reach all the way to the center. 0 switches the filter off. |
| **Center X** | 0–100 % (*50 %*) | The point that stays sharp, from the left (0 %) to the right (100 %). |
| **Center Y** | 0–100 % (*50 %*) | The same from the top (0 %) to the bottom (100 %). |

At high strengths on large sources, the streaks can show single steps far away from the center.

## Pixelate and Triangles (mosaic)

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Lock aspect (square cells)** | on / off (*on*) | Keeps width and height the same. Switch it off to set them separately. |
| **Cell Size** | 1–256 px (*16 px*) | Size of a cell. Shown while the lock is on. |
| **Cell Width**, **Cell Height** | 1–256 px (*16 px*) | Size of a cell in each direction. Shown while the lock is off. |

Every cell gets the average color of its area. In Triangles, each cell is split into two triangles. A size of 1 px in both directions switches the filter off.

<!-- SCREENSHOT: Pixelate and Triangles with the lock on and off -->
> 📷 *Screenshot: mosaic settings and results.*

## Blurring only part of a source

The filter always covers the whole source. To blur just one area, for example a part of your screen capture:

1. Right-click the source and choose **Copy**, then right-click again and choose **Paste (Duplicate)**. *Paste (Reference)* won't work: it shares its filters with the original.
2. Add the Blur filter to the copy only.
3. Keep the copy above the original in the source list, exactly on top of it.
4. Hold <kbd>Alt</kbd> and drag the edges of the copy in the preview until it covers only the area you want.

The area doesn't follow things that move.

## Good to know

- **The blur stays inside the source.** The size of the source doesn't change, so a blur can't spread past its edges.
- **Large radii cost more.** Gaussian and Box get heavier as the radius grows, and Directional as the length grows. Zoom and the mosaics cost the same at every setting.
