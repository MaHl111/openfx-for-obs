# OpenFX for OBS Studio

**OpenFX** (OFX) is a free, open source collection of visual effect filters for OBS Studio 31+ (developed against OBS 33).
The name stands for both "Open Effects" (free and open source) and "OBS Effects".

## Filters

| Filter | What it does |
|--------|--------------|
| **3D Transform** | Puts a source on a 3D plane: position, rotation (pitch/yaw/roll), scale and skew, seen through a perspective or orthographic camera with adjustable field of view. |
| **Blur** | Gaussian, Box, Directional (motion, with angle), Zoom (radial, with center and strength), Pixelate (square or rectangular cells) or Triangle mosaic, for censoring or stylised distortion. Pick the type from a dropdown; only the matching sliders show. Alpha-correct (no dark fringes on transparent edges). |
| **Color Grade** | Per-channel lift, gamma, gain and offset (Red, Green, Blue + Master, each in its own group), plus contrast, saturation and tint. |
| **Layer Effects** | Outline (outside, centered or inside, optional gradient), inner shadow, gradient overlay (linear, reflected, radial, angle or diamond, colors with alpha) and drop shadow / outer glow, each switchable with its own color, opacity and softness, all from the source's shape so layers never shadow each other. Optionally hide the source to show only the effects. Grows the output so nothing is cut off. |
| **Lens** | Circular fish-eye, Barrel / Pincushion, Pinhole (soft picture, natural light falloff at the edges), or Retro Screen (CRT): curved glass with rounded corners, scanlines, phosphor mask (aperture grille, slot or dot), phosphor glow, and optional flicker, noise and rolling bar. Every type has zoom, chromatic aberration and vignette; parts of the CRT look can be switched off. |

Add them via right-click on a source or scene → **Filters** → **+**.

## Sources

| Source | What it does |
|--------|--------------|
| **Audio Visualizer** | Up to four layers stacked in one source, each following its own audio source or output track. Bars, curve or waveform, straight or around a circle, with frequency range, smoothness, fill and gradients per layer. |

Add it with **+** in the **Sources** dock.

## Building

Uses the official [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate) build system; dependencies (OBS sources, obs-deps) are downloaded on first configure.

| Platform | Requirements |
|----------|--------------|
| Windows | Visual Studio 2022 (Desktop development with C++), CMake 3.30+ |
| macOS | Xcode 16, CMake 3.30+ |
| Ubuntu 24.04 | CMake 3.28+, ninja-build, pkg-config, build-essential |

```sh
# Windows
cmake --preset windows-x64
cmake --build --preset windows-x64 --config RelWithDebInfo

# macOS
cmake --preset macos && cmake --build --preset macos --config RelWithDebInfo

# Ubuntu
cmake --preset ubuntu-x86_64 && cmake --build --preset ubuntu-x86_64
```

## Installing

Step-by-step guide with updating, uninstalling and troubleshooting: [Installing OpenFX](https://github.com/MaHl111/openfx-for-obs/wiki/Installing).

- **Windows:** close OBS and run `openfx-for-obs-*-windows-x64-installer.exe`. It isn't code-signed, so SmartScreen may warn: More info → Run anyway. Uninstall it from Windows Settings → Apps.
  Without the installer: extract the release zip into `C:\ProgramData\obs-studio\plugins\` so you get `...\plugins\openfx-for-obs\bin\64bit\openfx-for-obs.dll` and `...\plugins\openfx-for-obs\data\`.
  For a local build, run `cmake --install build_x64 --config RelWithDebInfo --prefix C:\ProgramData\obs-studio\plugins` (elevated shell).
- **macOS:** run the `.pkg` (unsigned builds: System Settings → Privacy & Security → Open Anyway).
- **Ubuntu:** `sudo apt install ./openfx-for-obs-*.deb`.

## CI / releases

GitHub Actions checks formatting (clang-format 19, gersemi) on every push to `main` and every pull request. Windows, macOS and Linux are built for pull requests and tags, or by hand: Actions → Dispatch → Run workflow.
Version tags look like `vX.X.X` (e.g. `v0.1.1`) and match `version` in `buildspec.json`. Pushing one builds all packages and creates a draft GitHub release with them. If you create the release and its tag on GitHub instead, the packages are added to that release.
macOS signing/notarization is optional and only runs when the `MACOS_*` repository secrets are set.

## Translations

OpenFX is translated by its users. To add or improve a language, see [Contributing translations](https://github.com/MaHl111/openfx-for-obs/wiki/Contributing-Translations): it only takes a web browser.

## License

**OpenFX is free and always will be.** The project will never provide these files in exchange for money or any other monetary incentive: no paid versions, no paywalled features, no paid early access. If someone charged you for OpenFX, you paid for something you can download here for free.

Donations and other direct support for the project are welcome, but never necessary. They are not rewarded with anything extra: supporters get the same files, features and access as everyone else.

You may use, share and modify OpenFX under GPL-2.0-or-later, see [LICENSE](LICENSE). If you distribute it, modified or not, you must pass on the same freedoms and make the source code available. Please keep it free of charge too. That is a request, not an extra license condition: the GPL doesn't allow adding one.

## Credits

Software, authors and licenses are listed in [CREDITS.md](CREDITS.md).

## AI-assisted development

OpenFX is programmed with the help of [Claude](https://claude.com/claude-code), Anthropic's AI assistant. The maintainer decides what gets built and tests the filters in OBS. See [CREDITS.md](CREDITS.md#ai-assistance).
