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

- **Windows:** extract the release zip into `C:\ProgramData\obs-studio\plugins\` so you get `...\plugins\openfx-for-obs\bin\64bit\openfx-for-obs.dll` and `...\plugins\openfx-for-obs\data\`.
  For a local build, run `cmake --install build_x64 --config RelWithDebInfo --prefix C:\ProgramData\obs-studio\plugins` (elevated shell).
- **macOS:** run the `.pkg` (unsigned builds: right-click → Open).
- **Ubuntu:** `sudo apt install ./openfx-for-obs-*.deb`.

## CI / releases

GitHub Actions builds Windows, macOS and Linux on every push and pull request, and checks formatting (clang-format 19, gersemi).
Pushing a semver tag (e.g. `0.1.0`) builds and creates a draft GitHub release with the packages.
macOS signing/notarization is optional and only runs when the `MACOS_*` repository secrets are set.

## Translations

OpenFX is translated by its users. To add or improve a language, see [Contributing translations](wiki/Contributing-Translations.md): it only takes a web browser.

## License

GPL-2.0-or-later, see [LICENSE](LICENSE).

## Credits

### Used by the plugin

| Software | Authors | License | Use |
|----------|---------|---------|-----|
| [OBS Studio](https://github.com/obsproject/obs-studio) (libobs) | Lain Bailey and the OBS Project contributors | GPL-2.0-or-later | Plugin API and graphics subsystem; the plugin links against `libobs` at runtime. |

### Build system and tooling (not shipped with the plugin)

| Software | Authors | License | Use |
|----------|---------|---------|-----|
| [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate) | OBS Project contributors | GPL-2.0 | CMake build system, CI workflows and packaging scripts this repo is based on. |
| [obs-deps](https://github.com/obsproject/obs-deps) | OBS Project contributors | GPL-2.0 (scripts); bundled libraries under their own licenses | Pre-built dependencies downloaded at configure time to build libobs. |
| [CMake](https://cmake.org) | Kitware, Inc. and contributors | BSD-3-Clause | Build configuration. |
| [clang-format](https://clang.llvm.org/docs/ClangFormat.html) (LLVM) | LLVM Project contributors | Apache-2.0 WITH LLVM-exception | C code formatting (CI check). |
| [gersemi](https://github.com/BlankSpruce/gersemi) | Blank Spruce | MPL-2.0 | CMake code formatting (CI check). |
| Microsoft Visual Studio / MSVC, Windows SDK (`fxc`) | Microsoft | Proprietary (Microsoft Software License Terms) | Windows compiler and offline HLSL shader validation (`build-aux/check-effects.py`). |
| [GitHub Actions](https://github.com/features/actions) | GitHub, Inc. | Proprietary service | Continuous integration and release builds. |

### Inspiration

| Project | Authors | License | Use |
|---------|---------|---------|-----|
| [StreamFX](https://github.com/Vhonowslend/StreamFX-Public) (now unmaintained) | Michael Fabian 'Xaymar' Dirks and contributors | GPL-2.0 | Reference for the set of filters and the 3D transform parameters. No StreamFX code is included. |
