# Color Grade

Color Grade adjusts the brightness and color of a source, separately for its dark, middle and bright parts. Use it to match two cameras, fix a color cast or give your stream its own look.

With the default settings the picture is unchanged.

<!-- SCREENSHOT: a webcam before and after grading -->
> 📷 *Screenshot: overview, before and after.*

## Lift, Gamma, Gain and Offset

These are the four groups at the top of the filter:

| Group | Changes mostly | Range (default) | Higher values |
|-------|----------------|-----------------|---------------|
| **Lift** | the shadows; white stays the same | -100 to 100 % (*0 %*) | brighter, more washed-out shadows |
| **Gamma** | the midtones; black and white stay the same | 0.1–4 (*1*) | brighter midtones |
| **Gain** | the highlights; black stays the same | 0–400 % (*100 %*) | brighter highlights |
| **Offset** | everything by the same amount | -100 to 100 % (*0 %*) | a brighter picture overall |

<!-- SCREENSHOT: the same picture with only Lift, Gamma, Gain and Offset raised -->
> 📷 *Screenshot: the four controls compared.*

Each group has the same four sliders:

- **Master** changes red, green and blue together, so it changes brightness.
- **Red**, **Green** and **Blue** change one color channel, so they change the color.

Master and the channels work together: in Lift and Offset they are added, in Gamma and Gain they are multiplied. For example, a Gain of 150 % on Master and 200 % on Red gives red a gain of 300 %.

Lowering one channel gives the opposite color:

| Lower this channel | The picture turns |
|--------------------|-------------------|
| **Red** | cyan |
| **Green** | magenta |
| **Blue** | yellow |

## Color

| Control | Range (default) | What it does |
|---------|-----------------|--------------|
| **Contrast** | 0–400 % (*100 %*) | Difference between dark and bright. 0 % is an even grey. |
| **Saturation** | 0–400 % (*100 %*) | Strength of the colors. 0 % is black and white. |
| **Tint** | color (*white*) | Multiplies the picture by this color, like looking through colored glass. White changes nothing, and any other color also makes the picture darker. |

## Looks to start from

These are starting points; adjust them to your picture.

| Look | Settings |
|------|----------|
| **Warmer** | Gain: Red 108 %, Blue 92 % |
| **Cooler** | Gain: Red 92 %, Blue 108 % |
| **Orange highlights, teal shadows** | Lift: Red -4 %, Blue 4 %. Gain: Red 106 %, Blue 94 % |
| **Faded film** | Lift: Master 8 %. Contrast 90 %, Saturation 85 % |
| **Black and white** | Saturation 0 % |
| **Sepia** | Saturation 0 %, Tint `#FFE0B0` |

## Matching two cameras

1. Point both cameras at the same white sheet of paper in the same light.
2. **Gain:** adjust Red and Blue on one camera until its white matches the other.
3. **Lift:** do the same with something black.
4. **Gamma:** match the overall brightness with Master, then skin tones with the channels.
5. Match **Saturation** last.

## Good to know

- **Order of the steps:** Lift, Gain and Offset, then Gamma, Contrast, Saturation and Tint. That's why a tint still colors a picture whose saturation is 0 %.
- **Lost detail can't come back.** Parts pushed to pure white or pure black are cut off, and a second filter can't restore them.
- **Transparency** stays as it is.
- **The filter is light:** it draws the source once and takes no extra textures of its own.
