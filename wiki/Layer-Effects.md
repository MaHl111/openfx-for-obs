# Layer Effects

> [!WARNING]
> **Layer Effects is the most demanding filter in OpenFX.** Every frame it measures, for every pixel, the distance to the edge of your source (about 8–10 full-frame GPU passes), and it keeps extra textures in video memory (VRAM) for that. On weaker GPUs, large sources or many copies of the filter this can cause dropped frames, encoding lag or a full VRAM.
>
> Rough video memory per Layer Effects filter (the source plus the room the effects need around it):
>
> | Source | Typical settings | Worst case (offset 500 px, softness 128 px) |
> |--------|------------------|---------------------------------------------|
> | 1080p  | ≈ 50 MB          | ≈ 110 MB                                    |
> | 1440p  | ≈ 90 MB          | ≈ 160 MB                                    |
> | 4K     | ≈ 200 MB         | ≈ 300 MB                                    |
>
> Every copy of the filter needs its own memory, so three Layer Effects filters on 4K sources take about 0.6–0.9 GB. See [Keeping it light](#keeping-it-light).

Layer Effects adds an **outline**, an **inner shadow**, a **gradient overlay** and a **drop shadow / outer glow** to a source. Each layer can be switched on and off on its own, and all of them follow the shape of the source, so they work best on sources with transparency: text, logos, PNG overlays, alerts, or a webcam with its background removed (chroma key or background removal).

On a source without transparency (a camera, game or screen capture) the shape is simply the rectangle of the source, so the effects follow its frame.

<!-- SCREENSHOT: the filter on a text or logo source with several layers on, before / after -->
> 📷 *Screenshot: overview, before and after.*

## How the layers stack

From bottom to top:

1. **Drop Shadow / Outer Glow**
2. **Outline** (when its position is *Outside*)
3. **Your source**
4. **Gradient Overlay**
5. **Inner Shadow**
6. **Outline** (when its position is *Centered on the edge* or *Inside*)

Every layer is built from your original source, not from the layers below it. So a black drop shadow and a yellow glow in one filter stay two separate shapes, unlike two stacked shadow filters, where the second one would also shadow the first.

**The shape** is every pixel that is at least 50 % opaque. Fainter pixels (soft edges, wisps of hair from a keyed webcam) count as outside.

## Hide source (show effects only)

Hides your source and keeps only the effects. Use it for an outline without its fill, a silhouette filled by the Gradient Overlay, or a glow on its own.

Off by default.

<!-- SCREENSHOT: Hide source on, with an outline and a gradient overlay -->
> 📷 *Screenshot: Hide source, outline only / gradient-filled silhouette.*

## Outline

A line of fixed width along the edge of the shape. Off by default; tick the group's title to switch it on.

<!-- SCREENSHOT: the Outline group in the filter settings -->
> 📷 *Screenshot: Outline settings.*

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Position** | Outside, Centered on the edge, Inside (*Outside*) | Where the line sits: around the shape, half in and half out, or inside the shape over your source. |
| **Width** | 0–128 px (*4 px*) | Thickness of the line. |
| **Softness** | 0–32 px (*0 px*) | Blurs both edges of the line. 0 is a crisp line; 1 px smooths stair-steps on small text. |
| **Color** | color with alpha (*white*) | Color of the line. The alpha channel of the color sets its opacity. |
| **Gradient** | on / off (*off*) | Blends from **Color** to **Second Color** instead of one solid color. Shows the three controls below. |
| **Second Color** | color with alpha (*black*) | The color the gradient blends to. Set its alpha to 0 to fade the line out. |
| **Gradient Type** | see [Gradient types](#gradient-types) (*Across the stroke*) | The direction of the blend. *Across the stroke* goes from the inner edge of the line (**Color**) to its outer edge (**Second Color**). |
| **Angle** | -180° to 180° (*90°*) | Direction of Linear, Reflected and Angle gradients. Hidden for the other types. |
| **Opacity** | 0–100 % (*100 %*) | Opacity of the whole outline. |

<!-- SCREENSHOT: Outside / Centered / Inside side by side -->
> 📷 *Screenshot: the three positions compared.*

<!-- SCREENSHOT: outline with a gradient -->
> 📷 *Screenshot: outline with a gradient.*

## Inner Shadow

A shadow inside the shape, as if the source were cut out and lying slightly lower than its surroundings. Off by default.

<!-- SCREENSHOT: the Inner Shadow group and its result -->
> 📷 *Screenshot: Inner Shadow settings and result.*

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Color** | color with alpha (*75 % black*) | Color of the shadow. Use a light color for an inner glow. |
| **Opacity** | 0–100 % (*100 %*) | Opacity of the whole layer. |
| **Softness** | 0–128 px (*10 px*) | How far the shadow fades into the shape. 0 is a hard edge. |
| **Offset X** | -500 to 500 px (*4 px*) | Moves the shadow right (positive) or left (negative). |
| **Offset Y** | -500 to 500 px (*4 px*) | Moves the shadow down (positive) or up (negative). |
| **Spread** | 0–100 % (*0 %*) | How much of the softness is solid. 0 % fades over the whole softness; 100 % gives a hard edge further in. |

## Gradient Overlay

Paints a gradient over your source, only where the source is (transparent areas stay transparent). Off by default.

With **Hide source** on, the gradient fills the shape on its own, which works well for gradient text.

<!-- SCREENSHOT: the Gradient Overlay group and its result -->
> 📷 *Screenshot: Gradient Overlay settings and result.*

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Gradient Type** | see [Gradient types](#gradient-types) (*Linear*) | The shape of the gradient. |
| **Angle** | -180° to 180° (*90°*) | Direction of Linear, Reflected and Angle gradients. Hidden for the other types. |
| **Start Color** | color with alpha (*white*) | Color at the start of the gradient. |
| **End Color** | color with alpha (*white, fully transparent*) | Color at the end. The default fades white to nothing: a glossy highlight from the bottom up. |
| **Opacity** | 0–100 % (*100 %*) | Opacity of the whole layer. |

Fading to a transparent color fades only the opacity: the transparent color's own RGB never mixes in, so a fade to "transparent black" stays clean instead of turning grey.

## Drop Shadow / Outer Glow

A shadow or glow around the shape. **On by default**, so adding the filter shows a drop shadow straight away.

For a **glow**, set both offsets to 0 and pick a bright color.

<!-- SCREENSHOT: the Drop Shadow / Outer Glow group, a drop shadow and a glow -->
> 📷 *Screenshot: Drop Shadow / Outer Glow settings, drop shadow and glow examples.*

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Color** | color with alpha (*75 % black*) | Color of the shadow or glow. |
| **Opacity** | 0–100 % (*100 %*) | Opacity of the whole layer. |
| **Softness** | 0–128 px (*10 px*) | How far the shadow fades out from the edge. 0 is a hard edge. |
| **Offset X** | -500 to 500 px (*8 px*) | Moves the shadow right (positive) or left (negative). |
| **Offset Y** | -500 to 500 px (*8 px*) | Moves the shadow down (positive) or up (negative). |
| **Spread** | 0–100 % (*0 %*) | How much of the softness is solid. 0 % fades over the whole softness; 100 % gives a hard-edged shadow that is grown by the softness. |

## Gradient types

Used by the Outline (with **Gradient** on) and the Gradient Overlay. Every type spans the rectangle of your source, so gradients line up the same on both layers.

| Type | Looks like | Uses Angle |
|------|------------|------------|
| **Across the stroke** | From the inner edge of the outline to its outer edge. *Outline only.* | — |
| **Linear** | From the first color to the second, straight across the source. 90° runs from the bottom up, 0° from left to right. | ✓ |
| **Reflected** | Like Linear, mirrored: the first color in the middle, the second at both sides. | ✓ |
| **Radial** | The first color in the center, the second at the corners. | — |
| **Angle** | A sweep around the center, like a clock hand. The angle sets where it starts. | ✓ |
| **Diamond** | Like Radial, in a diamond shape. | — |

<!-- SCREENSHOT: the six gradient types side by side -->
> 📷 *Screenshot: the gradient types compared.*

## The source moves when the effects grow

Effects outside the shape (drop shadow, glow, outside outline) need room, so the filter makes its output larger than your source, on each side by as much as the effects reach. OBS keeps a source's top-left corner in place, so your source shifts right and down by that amount, and shifts a little while you drag Softness, Offset or Width.

To keep it in place, right-click the source in the scene → **Transform** → **Edit Transform** and set **Alignment** (*Positional Alignment* in older OBS versions) to **Center**.

## Keeping it light

- **Switch off what you don't use.** Layers that are off cost nothing; with every layer off (and Hide source off) the filter does no work at all.
- **Use one filter with several layers** instead of several Layer Effects filters on the same source.
- **Keep Softness and Width moderate.** The largest of them sets how many passes run each frame.
- **Keep offsets small.** Large offsets don't cost passes, but they make the textures much larger.
- **Put it on the smallest source that needs it** (a text or logo source) rather than on a whole scene or a 4K capture.
- If you see dropped frames or encoding lag, check **View → Stats** in OBS for render lag and GPU usage after adding the filter.
