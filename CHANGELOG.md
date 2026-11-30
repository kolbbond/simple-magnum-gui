# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

To release: move the Unreleased entries into a new `## [X.Y.Z] - YYYY-MM-DD` section, commit, then
push a `vX.Y.Z` tag. `release.yml` builds every package, smoke-tests them and attaches them with
their `.sha256` files; that section becomes the release notes.

## [Unreleased]

Planned as 0.1.0, the first tagged release.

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
- Installable CMake package: `cmake --install` writes `smgConfig.cmake`, headers and `libsmg` with the
  source-built Corrade/Magnum deps, so a consumer does `find_package(smg CONFIG)` and links `smg::smg`.
- `test/consumer`: a `find_package(smg)` consumer whose `gui`-labelled test renders a few frames with
  `--smg-hidden --smg-screenshot`; it needs a display or `xvfb-run` plus Mesa software GL
  (`-DSMG_CONSUMER_GUI=OFF` or `ctest -LE gui` skips it).
- `scripts/check_subproject.sh`: builds smg via `add_subdirectory` and checks the subproject contract
  (stable output dirs, opt-in plugins built, no install rules); run by the `subproject` CI job.
  A parent sets `SMG_INSTALL=ON` to install smg with its own targets.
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

[Unreleased]: https://github.com/kolbbond/simple-magnum-gui/commits/master
