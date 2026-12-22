# Credits

OpenFX is made by the OpenFX contributors and licensed under [GPL-2.0-or-later](LICENSE). It builds on the work listed here.

## Used by the plugin

| Software                                                        | Authors                                      | License          | Use                                                                                                                  |
| --------------------------------------------------------------- | -------------------------------------------- | ---------------- | -------------------------------------------------------------------------------------------------------------------- |
| [OBS Studio](https://github.com/obsproject/obs-studio) (libobs) | Lain Bailey and the OBS Project contributors | GPL-2.0-or-later | Plugin API and graphics subsystem; the plugin links against `libobs` at runtime.                                     |
| [Hash without Sine](https://www.shadertoy.com/view/4djSRW)      | David Hoskins                                | MIT              | Noise and flicker in the Lens filter. Included in [`lens.effect`](data/effects/lens.effect) with its license notice. |

## Build system and tooling

Not shipped with the plugin, except where noted.

| Software                                                                       | Authors                        | License                                                       | Use                                                                                 |
| ------------------------------------------------------------------------------ | ------------------------------ | ------------------------------------------------------------- | ----------------------------------------------------------------------------------- |
| [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate)         | OBS Project contributors       | GPL-2.0                                                       | CMake build system, CI workflows and packaging scripts this repo is based on.       |
| [obs-deps](https://github.com/obsproject/obs-deps)                             | OBS Project contributors       | GPL-2.0 (scripts); bundled libraries under their own licenses | Pre-built dependencies downloaded at configure time to build libobs.                |
| [CMake](https://cmake.org)                                                     | Kitware, Inc. and contributors | BSD-3-Clause                                                  | Build configuration.                                                                |
| [clang-format](https://clang.llvm.org/docs/ClangFormat.html) (LLVM)            | LLVM Project contributors      | Apache-2.0 WITH LLVM-exception                                | C code formatting (CI check).                                                       |
| [gersemi](https://github.com/BlankSpruce/gersemi)                              | Blank Spruce                   | MPL-2.0                                                       | CMake code formatting (CI check).                                                   |
| [Inno Setup](https://jrsoftware.org/isinfo.php)                                | Jordan Russell, Martijn Laan   | Inno Setup License                                            | Builds the Windows installer; its setup and uninstall programs ship in it.          |
| [action-gh-release](https://github.com/softprops/action-gh-release)            | softprops and contributors     | MIT                                                           | Creates the draft GitHub releases.                                                  |
| [actions/\*](https://github.com/actions) (checkout, cache, labeler, artifacts) | GitHub, Inc. and contributors  | MIT                                                           | CI steps.                                                                           |
| [GitHub Actions](https://github.com/features/actions)                          | GitHub, Inc.                   | Proprietary service                                           | Continuous integration and release builds.                                          |
| Microsoft Visual Studio / MSVC, Windows SDK (`fxc`)                            | Microsoft                      | Proprietary (Microsoft Software License Terms)                | Windows compiler and offline HLSL shader validation (`build-aux/check-effects.py`). |

## AI assistance

OpenFX is developed with [Claude](https://claude.com/claude-code) (Anthropic) through Claude Code, which writes much of the code, shaders and documentation. The maintainer decides what gets built and tests the filters in OBS. Commits made with Claude carry a `Co-Authored-By: Claude` line.

## Inspiration

| Project                                                                                | Authors                                        | License | Use                                                                                             |
| -------------------------------------------------------------------------------------- | ---------------------------------------------- | ------- | ----------------------------------------------------------------------------------------------- |
| [StreamFX](https://github.com/Vhonowslend/StreamFX-Public) (now publicly unmaintained) | Michael Fabian 'Xaymar' Dirks and contributors | GPL-2.0 | Reference for the set of filters and the 3D transform parameters. No StreamFX code is included. |
