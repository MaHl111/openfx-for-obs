# OpenFX for OBS Studio

**OpenFX** is a free, open source collection of visual effect filters for [OBS Studio](https://obsproject.com) 31 and newer, on Windows, macOS and Linux.

<!-- SCREENSHOT: one scene that uses several OpenFX filters -->
> 📷 *Screenshot: OpenFX in action.*

## Get started

1. [Install OpenFX](Installing).
2. In OBS, right-click a source or scene and choose **Filters**.
3. Under **Effect Filters**, click **+** and pick a filter that ends in **(OpenFX)**.

## Filters

| Filter | Use it to |
|--------|-----------|
| [3D Transform](3D-Transform) | Tilt, turn, stretch and skew a source in 3D space |
| [Blur](Blur) | Blur a source, or turn it into a pixel or triangle mosaic |
| [Color Grade](Color-Grade) | Adjust brightness and color, match cameras, create a look |
| [Layer Effects](Layer-Effects) | Add an outline, a drop shadow or glow, an inner shadow or a gradient |
| [Lens](Lens) | Fish-eye, barrel and pincushion distortion, retro CRT screen, pinhole camera |

You can put several filters on one source. OBS applies them from top to bottom, so the order changes the result: a Blur below Layer Effects also blurs the outline, a Blur above it doesn't.

## Help

- **The filters don't show up:** see [Installing](Installing#the-filters-dont-show-up).
- **Dropped frames or lag:** [Layer Effects](Layer-Effects#keeping-it-light) is the most demanding filter. Switch filters off with the eye icon next to their name to find out which one is responsible.
- **Found a bug or have an idea?** [Open an issue](https://github.com/MaHl111/openfx-for-obs/issues).

## Contribute

- [Translate OpenFX](Contributing-Translations) into your language. All you need is a web browser.
- The source code and build instructions are [on GitHub](https://github.com/MaHl111/openfx-for-obs).

## Free, always

OpenFX is never sold. If someone charged you for it, you paid for something you can download for free from the [releases page](https://github.com/MaHl111/openfx-for-obs/releases). It is licensed under [GPL-2.0-or-later](https://github.com/MaHl111/openfx-for-obs/blob/main/LICENSE).
