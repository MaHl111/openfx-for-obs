# OpenFX for OBS Studio

**OpenFX** (OFX) is a free, open source collection of visual effect filters for OBS Studio 31+ (developed against OBS 33).
The name stands for both "Open Effects" (free and open source) and "OBS Effects".

## Filters

| Filter | What it does |
|--------|--------------|
| **3D Transform** | Puts a source on a 3D plane: position, rotation (pitch/yaw/roll), scale and skew, seen through a perspective or orthographic camera with adjustable field of view. |
| **Blur** | Gaussian, Box, Directional (motion, with angle), Zoom (radial, with center and strength), Pixelate (square or rectangular cells) or Triangle mosaic, for censoring or stylised distortion. Pick the type from a dropdown; only the matching sliders show. Alpha-correct (no dark fringes on transparent edges). |
| **Color Grade** | Per-channel lift, gamma, gain and offset (Red, Green, Blue + Master, each in its own group), plus contrast, saturation and tint. |
| **Shadow / Glow** | Outer (drop shadow / glow) or inner shadow from the source's alpha, with color, softness, offset and spread. For a glow, set the offset to 0 and pick a bright color. |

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

## License

GPL-2.0-or-later, see [LICENSE](LICENSE). Inspired by the (now unmaintained) StreamFX project.
