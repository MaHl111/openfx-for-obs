# Lens

Lens makes a source look as if it was filmed through a particular lens or shown on an old screen. Pick one of four types from the **Type** list; only the settings that type uses are shown.

| Type | Looks like |
|------|------------|
| [**Fish-eye (circular)**](#fish-eye-circular) | A round, strongly bulging picture, like through a door peephole |
| [**Barrel / Pincushion**](#barrel--pincushion) | A picture gently bent outwards or inwards |
| [**Retro Screen (CRT)**](#retro-screen-crt) | An old tube TV or arcade monitor |
| [**Pinhole**](#pinhole) | A soft picture with dark corners, like a camera without a lens |

<!-- SCREENSHOT: the four types side by side on the same source -->
> 📷 *Screenshot: the four types compared.*

## Settings for every type

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Zoom** | 25–400 % (*100 %*) | Enlarges or shrinks the picture inside the lens. |
| **Chromatic Aberration** | 0–20 px (*1 px*) | Red and blue fringes that grow towards the edges, like in a cheap lens. |
| **Vignette** | 0–100 % (*30 %*) | Darkens the edges and corners. |

These three keep their values when you switch the type. For a neutral picture, set Chromatic Aberration and Vignette to 0.

## Fish-eye (circular)

Shows the picture in a circle that fills the shorter side of the source. Everything outside the circle is transparent, so you see what is behind it in the scene.

<!-- SCREENSHOT: the fish-eye on a widescreen source -->
> 📷 *Screenshot: fish-eye.*

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Field of View** | 1–170° (*150°*) | Strength of the bulge. High values enlarge the middle and squeeze the rim; very low values show an almost flat picture in a circle. |

At a Zoom of 100 %, the left and right parts of a widescreen source lie outside the circle. Lower **Zoom** to fit more of them in. The top and bottom of the circle then become transparent, because the source ends there.

## Barrel / Pincushion

<!-- SCREENSHOT: barrel, no distortion and pincushion on a grid or a game capture -->
> 📷 *Screenshot: barrel and pincushion compared.*

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Amount (+ barrel, - pincushion)** | -100 to 100 % (*30 %*) | Positive values bend the picture outwards (*barrel*), negative values inwards (*pincushion*). 0 is flat. |

- **Barrel** leaves curved transparent gaps at the edges. Raise **Zoom** until they are gone.
- **Pincushion** leaves no gaps, but cuts off the outer parts of the picture. Lower **Zoom** to bring some of them back.
- You can also use it to straighten a wide-angle webcam: if straight lines bulge outwards, try a small negative amount.

**What's the difference to the fish-eye?** Barrel bends the whole frame a little and stays rectangular. The fish-eye turns the picture into a circle and is much stronger.

## Retro Screen (CRT)

Curved glass, scanlines and glowing phosphors. **Scanlines**, **Phosphor Mask**, **Phosphor Glow** and **Animation** can each be switched off with the checkbox in their title.

<!-- SCREENSHOT: a retro game through the Retro Screen, plus a close-up -->
> 📷 *Screenshot: Retro Screen, whole picture and close-up.*

> [!WARNING]
> **Animation** can make the picture flicker quickly. Flickering can be uncomfortable or harmful for people with photosensitive epilepsy, so keep **Flicker** low on a public stream, or at 0. Animation is off by default.

### Screen

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Curvature** | 0–100 % (*20 %*) | How strongly the glass bulges. |
| **Corner Rounding** | 0–100 % (*8 %*) | Radius of the rounded corners. The area outside is transparent. |
| **Brightness** | 50–300 % (*130 %*) | Makes up for the light that scanlines and mask take away. Lower it if you switch those off. |

### Scanlines

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Strength** | 0–100 % (*50 %*) | How dark the gaps between the lines are. |
| **Size** | 1–16 px (*3 px*) | Height of one line including its gap. |

### Phosphor Mask

The fine pattern of red, green and blue dots or stripes on the glass.

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Type** | see below (*Aperture grille*) | The pattern. |
| **Strength** | 0–100 % (*30 %*) | How visible the pattern is. |
| **Size** | 1–8 px (*1 px*) | Width of one stripe or dot. Red, green and blue together are three times as wide. |

- **Aperture grille (stripes):** unbroken vertical stripes.
- **Slot mask:** stripes broken up by short dark gaps.
- **Shadow mask (dots):** every second row is shifted, which gives a dot pattern.

### Phosphor Glow

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Strength** | 0–200 % (*30 %*) | How much light bleeds from bright areas into their surroundings. |
| **Radius** | 1–64 px (*8 px*) | How far the glow reaches. |

### Animation

Off by default.

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Flicker** | 0–100 % (*20 %*) | Random changes in brightness, up to 30 times per second. |
| **Noise** | 0–100 % (*15 %*) | Moving grain, like weak reception. |
| **Rolling Bar** | 0–100 % (*30 %*) | A dark band that moves down the screen every 10 seconds. |

### Strange wavy patterns?

Scanlines and the mask are only a few pixels wide. If the source is shown smaller or larger than its real size, in the scene or in a small preview, these fine lines can turn into wavy patterns (*moiré*).

- Judge the look in the recording or a full-size preview, not in a small preview window.
- Show the source at its original size if you can.
- Otherwise raise the **Size** of the scanlines and the mask, or lower their **Strength**.

## Pinhole

An evenly soft picture that gets darker towards the corners. Straight lines stay straight.

<!-- SCREENSHOT: Pinhole before and after -->
> 📷 *Screenshot: Pinhole.*

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Softness** | 0–32 px (*2 px*) | How soft the whole picture is. |
| **Angle of View (light falloff)** | 1–170° (*110°*) | How dark the corners get. Higher angles are darker; it doesn't change what you see. |

**Vignette** darkens the edges as well. Set it to 0 if the corners get too dark.

## Good to know

- **The source keeps its size and place** in the scene. Transparent areas show whatever is behind it.
- **Phosphor Glow and Softness cost the most.** They blur the picture first, which takes about 25 MB of extra video memory for a 1080p source and about 100 MB for 4K. Switch Phosphor Glow off, or set Softness to 0, to free it. Larger values are also slower.
