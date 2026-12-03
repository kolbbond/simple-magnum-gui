# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

To release: move the Unreleased entries into a new `## [X.Y.Z] - YYYY-MM-DD` section, commit, then
push a `vX.Y.Z` tag. `release.yml` builds every package, smoke-tests them and attaches them with
their `.sha256` files; that section becomes the release notes.

## [Unreleased]

## [0.2.0] - 2026-12-03

### Added

- Windows SDK `smg-<version>-win64.zip` on releases: MSVC x64 Release smg + Corrade/Magnum/plugins
  with vcpkg's SDL2 and runtime DLLs (`scripts/package_sdk.ps1`), checked by building
  `test/consumer` against it on a fresh runner (`scripts/check_sdk.ps1`).
- smg as a subproject (`add_subdirectory` / `FetchContent`): tests, examples and install rules
  default off; `SMG_INSTALL=ON` installs smg and its deps with the parent's targets. Output dirs
  are set in smg's scope only, and every enabled Magnum plugin (opt-in ones too) builds as a
  dependency of `smg`. `scripts/check_subproject.sh` (`test/subproject`) checks this in the new
  `subproject` CI job.
- `SMG_CONSUMER_GUI=OFF` drops `test/consumer`'s window tests on headless machines.

### Changed

- `smgConfig.cmake` finds Corrade/Magnum/ImGui through the package's own `share/cmake` modules
  and `@PACKAGE_INIT@`, so a relocated install of the source-built deps resolves its own prefix.
- `scripts/check_sdk.sh` runs the `gui` tests on `DISPLAY`/`WAYLAND_DISPLAY` when set, else under
  `xvfb-run` with Mesa software GL; `SMG_SDK_SKIP_GUI=1` skips them (as the 0.1.0 notes said).

## [0.1.0] - 2026-11-30

First tagged release.

### Added

- Prebuilt binaries on GitHub Releases, built by a tag-triggered workflow (`.github/workflows/release.yml`):
  - `smg-tools-<version>-linux-x86_64.tar.gz`: relocatable `bin/smg-*` tools with private
    smg/Magnum libraries and plugins (`scripts/package_linux.sh`)
  - `smg-examples-<version>-win64.zip`: the examples plus every DLL and Magnum plugin they load
  - `smg-<version>-linux-x86_64.tar.gz`, beside the tools tarball: relocatable dev SDK (headers,
    shared libs, bundled Corrade/Magnum and plugins, CMake config for `find_package(smg)`), built
    in `manylinux_2_28`
    (`scripts/package_sdk.sh`, checked by `scripts/check_sdk.sh`, whose consumer screenshot test
    needs a display or `xvfb-run`; `SMG_SDK_SKIP_GUI=1` skips it)
  - a `.sha256` file for each, in `sha256sum` format
- Installable dev package: `cmake --install` writes headers, `libsmg`, bundled Corrade/Magnum and
  `smgConfig.cmake` (`smg::smg`) even with the default FetchContent-built Magnum deps.
  `make install-sdk PREFIX=<prefix>` (`sdk` preset, nice'd `-j2`); `test/consumer` is an
  out-of-tree `find_package(smg CONFIG)` consumer with `unit` and `gui` (hidden screenshot) ctest
  labels; `scripts/check_sdk.sh` accepts a tarball or an installed prefix dir.
- Arch package `smg-tools-bin` for the release tarball (`packaging/arch/PKGBUILD`), with every bundled
  license under `/usr/share/licenses/smg-tools-bin/`.
- `GuiBase`: window plus ImGui/ImPlot/ImPlot3D context and a per-frame callback loop; MSAA, HiDPI
  fonts, docking.
- `ScenePanel`: 3D viewport inside an ImGui window with orbit camera, meshes, bloom and iso sprites.
- `Plot`/`Plot3D` helpers over ImPlot, `Anim`/`Timeline` keyframes and easing, on-screen annotations.
- `FileDialog` open/save pickers (ImGuiFileDialog).
- Overlays: transparent, borderless, always-on-top windows with click-through (Windows, Wayland/Hyprland).
- Capture: screenshots, frame recording and hidden off-screen rendering, from code or via
  `--smg-frames`, `--smg-screenshot`, `--smg-record`, `--smg-hidden`.
- `smg::sys` data module (hwmon, NVML, command sources).
- Examples: `guibase`, `draw_triangle`, `draw_cube`, `implot_ex`, `scene_panel`, `sprite_panel`,
  `file_dialog`, `csvplot`, `diskusage`, `files`, `fview`, `sysinfo`, `visualizer`, `overlay`.
- Linux tool installs (`make install-tools`, one `tool-<name>` install component per example).
- Windows `cpack` zip and NSIS installer; WebAssembly build with live demos on GitHub Pages.
- MIT license; both packages ship the license texts of smg and every bundled component
  (`share/licenses/smg/` in the tarball, `licenses/` in the zip).

[Unreleased]: https://github.com/kolbbond/simple-magnum-gui/compare/v0.2.0...HEAD
[0.2.0]: https://github.com/kolbbond/simple-magnum-gui/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/kolbbond/simple-magnum-gui/releases/tag/v0.1.0
