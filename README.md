# Simple-Magnum-Gui (SMG)

A small C++ GUI toolkit on [Magnum](https://github.com/mosra/magnum) + [Dear ImGui](https://github.com/ocornut/imgui):
open a window, hand it a lambda, and draw ImGui widgets, [ImPlot](https://github.com/epezent/implot)
plots and OpenGL scenes. Good for quick tools, debugging views and data visualization.

**[Try it in the browser](https://kolbbond.github.io/simple-magnum-gui/)** — WebAssembly demos, WebGL 2 required.

![smg example](assets/smg_example.png)

| | |
|---|---|
| ![csvplot](docs/images/csvplot.png) | ![diskusage](docs/images/diskusage.png) |
| ![visualizer](docs/images/visualizer.png) | ![scene panel](docs/images/scene_panel.png) |

## Features

- **`GuiBase`** — window + ImGui/ImPlot/ImPlot3D context and a per-frame callback loop; MSAA,
  HiDPI fonts, docking
- **`ScenePanel`** — a 3D viewport inside an ImGui window (orbit camera, meshes, bloom), iso sprites
- **Plots** — `Plot`/`Plot3D` helpers over ImPlot; `Anim`/`Timeline` keyframes and easing;
  on-screen annotations
- **`FileDialog`** — open/save pickers
- **Overlays** — transparent, borderless, always-on-top windows with click-through (Windows)
- **Capture** — screenshots, frame recording and hidden off-screen rendering, from code or the
  command line (below), which also makes every app testable in CI without a display

## Download

Prebuilt tools and examples are on [GitHub Releases](https://github.com/kolbbond/simple-magnum-gui/releases)
(changes in [CHANGELOG.md](CHANGELOG.md)). Each asset has a `.sha256` beside it.

**Linux** (x86_64; built on Ubuntu 22.04, so glibc 2.35 or newer — Ubuntu 22.04+, Debian 12+, current
Arch/Fedora; needs `libgl1 libopengl0 libsdl2-2.0-0 libwayland-client0` or your distro's equivalents):
```bash
sha256sum -c smg-tools-0.2.0-linux-x86_64.tar.gz.sha256
tar xf smg-tools-0.2.0-linux-x86_64.tar.gz
./smg-tools-0.2.0-linux-x86_64/bin/smg-fview         # runs in place
cp -a smg-tools-0.2.0-linux-x86_64/. ~/.local/        # or install: smg-fview, smg-csvplot, ... on PATH
```

**Windows** (x64; needs an OpenGL 3.3 driver):
```powershell
(Get-FileHash smg-examples-0.2.0-win64.zip -Algorithm SHA256).Hash   # compare with the .sha256
Expand-Archive smg-examples-0.2.0-win64.zip .
.\smg-examples-0.2.0-win64\bin\scene_panel.exe
```

**Arch**: `cd packaging/arch && makepkg -si` installs `smg-tools-bin` from the release tarball, pulling in
`sdl2 libglvnd wayland` (notices in `/usr/share/licenses/smg-tools-bin/`). Until the first release is
published its `sha256sums` is a placeholder; after it, `updpkgsums` fills it from the tarball (must match
the release's `.sha256` asset).

Both packages carry the license texts of smg and everything bundled (Corrade, Magnum, ImGui, ImPlot,
ImGuiFileDialog, fonts): `share/licenses/smg/` in the tarball, `licenses\` in the zip.

Releasing: add a `## [X.Y.Z]` section to [CHANGELOG.md](CHANGELOG.md), then push a `vX.Y.Z` tag;
[`release.yml`](.github/workflows/release.yml) builds, smoke-tests and attaches both packages with
their checksums. Only a pushed `v*` tag publishes a release; `workflow_dispatch` runs and pull requests
build and smoke-test the packages as workflow artifacts without publishing.

## Getting Started

Clone with submodules:
```bash
git clone --recurse-submodules https://github.com/kolbbond/simple-magnum-gui.git
```

Or if already cloned:
```bash
git submodule update --init --recursive
```

## Dependencies

Built on [Magnum](https://github.com/mosra/magnum) for OpenGL support, with:
- [Corrade](https://github.com/mosra/corrade)
- [magnum-integration](https://github.com/mosra/magnum-integration)
- [Dear ImGui](https://github.com/ocornut/imgui)
- [ImPlot](https://github.com/epezent/implot)
- [ImPlot3D](https://github.com/brenocq/implot3d)

### Linux

Build dependencies and project:
```bash
make deps
make
```

Add library path:
```bash
export LD_LIBRARY_PATH=/path/to/simple-magnum-gui/.deps/usr/lib:${LD_LIBRARY_PATH}
```

### Prebuilt SDK (Linux)

Each `v*` release attaches a relocatable dev SDK tarball (smg + Corrade/Magnum/plugins, CMake
config) beside the tools tarball, built in `manylinux_2_28` (runs on glibc ≥ 2.28):
```bash
ver=0.2.0
curl -LO https://github.com/kolbbond/simple-magnum-gui/releases/download/v$ver/smg-$ver-linux-x86_64.tar.gz
tar -xzf smg-$ver-linux-x86_64.tar.gz
cmake -B build -DCMAKE_PREFIX_PATH=$PWD/smg-$ver-linux-x86_64   # then find_package(smg)
```

Unpack anywhere; RUNPATHs and plugin lookup are `$ORIGIN`-relative, so no `LD_LIBRARY_PATH`.
Not bundled, install from the distro: SDL2 (`libSDL2-2.0.so.0`), FreeType (`libfreetype.so.6`),
libGL/GLX and libOpenGL (libglvnd; `libopengl0` on Debian/Ubuntu), plus SDL2 and GL headers to
build against it. Don't mix it with another Magnum/Corrade in the same build, and load only one
`libsmg.so` per process.

`scripts/package_sdk.sh <build-dir> <out-dir>` builds the tarball from any build tree;
`scripts/check_sdk.sh <tarball | prefix-dir>` builds and runs `test/consumer` against an
unpacked tarball or an installed prefix. Its `gui` tests open a window: they use `DISPLAY`/`WAYLAND_DISPLAY`
when set, else `xvfb-run` (plus Mesa's software GL), and fail if neither exists unless
`SMG_SDK_SKIP_GUI=1`.

### Install as a CMake package

Build from source and install headers, `libsmg`, the bundled Corrade/Magnum and
`lib/cmake/smg/smgConfig.cmake` into a prefix. Works with the default from-source (FetchContent)
Magnum deps; no system Magnum needed:
```bash
make install-sdk PREFIX=~/.local/opt/smg
# equivalently
cmake --preset sdk                     # Release, shared libs, lib/ (not lib64/), no tests/examples
nice -n 19 cmake --build build-sdk -j2
cmake --install build-sdk --prefix ~/.local/opt/smg
```

Magnum builds are heavy: `install-sdk` builds at `nice -n 19` with `-j2`; raise it with
`SDK_JOBS=8` (build dir: `SDK_BUILD_DIR`, default `build-sdk`).

Consume it with `find_package`:
```cmake
cmake_minimum_required(VERSION 3.17)
project(app LANGUAGES CXX)
find_package(smg CONFIG REQUIRED)
add_executable(app main.cpp)
target_link_libraries(app PRIVATE smg::smg)
```
```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=$HOME/.local/opt/smg
cmake --build build
./build/app --smg-hidden --smg-frames 5 --smg-screenshot shot.png   # smoke run; hidden window, still needs a display
```

`test/consumer` is the reference consumer: ctest label `unit` runs without a display, `gui` does
the hidden screenshot run (`xvfb-run -a ctest -L gui` on a headless box).
`scripts/check_sdk.sh ~/.local/opt/smg` builds and runs both against an installed prefix.

### Using smg as a subproject

Via `add_subdirectory` or `FetchContent` the same `smg::smg` target exists;
tests, examples and smg's install rules default off there (`ENABLE_TESTING`,
`ENABLE_EXAMPLES`, `SMG_INSTALL`). A parent that wants smg and its deps in its own install sets
`-DSMG_INSTALL=ON`. The vendored deps stay out of `ALL`, but every Magnum plugin that's enabled,
opt-in ones included (`-DMAGNUM_WITH_FREETYPEFONT=ON`), builds as a dependency of `smg`.
Output dirs the parent leaves unset are set in smg's scope only, never in the parent's cache, so
every configure gives the same layout. On Windows the runtime dir defaults to
`${CMAKE_BINARY_DIR}/bin` and module libraries (plugins) go there too, beside the Magnum DLLs; set
`CMAKE_RUNTIME_OUTPUT_DIRECTORY` to that dir in the parent so its exes find the DLLs.
`scripts/check_subproject.sh` builds `test/subproject` that way (no display needed) and checks that
output dirs survive a reconfigure, opt-in plugins (FreeTypeFont) build, and nothing installs.

### Prebuilt SDK (Windows)

`smg-<ver>-win64.zip`: MSVC x64 Release build of smg + Corrade/Magnum/plugins, plus vcpkg's SDL2
(headers, import lib, DLL) and every runtime DLL, so only MSVC and CMake are needed:
```powershell
cmake -B build -DCMAKE_PREFIX_PATH=C:/path/to/smg-<ver>-win64   # then find_package(smg)
```

Release only: build consumers in Release or RelWithDebInfo, since the debug CRT (`/MDd`) doesn't mix
with it. Put the SDK's `bin` on `PATH`, or copy its DLLs and `bin/magnum` next to your exe;
plugins load from `magnum/` beside the Magnum DLLs. `scripts/package_sdk.ps1` and
`scripts/check_sdk.ps1` are the Windows counterparts of the scripts above.

### Windows

Use vcpkg (classic mode) for SDL2/Freetype/libjpeg-turbo:
```powershell
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
$env:VCPKG_ROOT = "$pwd"
[Environment]::SetEnvironmentVariable("VCPKG_ROOT", $env:VCPKG_ROOT, "User")
& "$env:VCPKG_ROOT\vcpkg.exe" install sdl2 freetype libjpeg-turbo
```

Open an x64 MSVC environment (Developer PowerShell or DevShell) with `ninja` on PATH, then build:
```powershell
cmake --preset windows-vcpkg
cmake --build build --config Debug
```

If running from the build tree, set plugin and SDL2 paths:
```powershell
$env:MAGNUM_PLUGINS_DEBUG_DIR="$pwd\build\bin\magnum-d"
$env:PATH="$env:VCPKG_ROOT\installed\x64-windows\debug\bin;$env:PATH"
```

### WebAssembly (Emscripten)

The WASM build cross-compiles with Emscripten via the wrapper script
`scripts/build_wasm.sh`. Use the script rather than a bare `cmake` invocation:
cross-compiling Magnum needs a **native** `corrade-rc` for resource compilation,
which the script builds first (into `build-native/`) and passes through as
`CORRADE_RC_EXECUTABLE`.

Prerequisite: an activated [emsdk](https://emscripten.org/docs/getting_started/downloads.html).
The script finds it in this order — `emcc` already on `PATH`, then `$EMSDK_PATH`,
then `$EMSDK` (exported by `emsdk_env.sh`):

```bash
# either activate emsdk in your shell first...
source /path/to/emsdk/emsdk_env.sh
./scripts/build_wasm.sh

# ...or point the script at your emsdk install
EMSDK_PATH=/path/to/emsdk ./scripts/build_wasm.sh
```

Output (the WASM build dir) lands in `build-wasm/`. The build forces a static
library (`BUILD_SHARED_LIBS=OFF`) and uses `EmscriptenApplication` instead of
SDL2 (see `GuiBase.hh`). The `wasm` workflow builds the demos on every PR and publishes them to
[GitHub Pages](https://kolbbond.github.io/simple-magnum-gui/) on master; to try them locally, serve
`build-wasm/bin` (e.g. `python3 -m http.server -d build-wasm/bin`) and open `index.html`.

## Usage

```cpp
#include "GuiBase.hh"
#include "imgui.h"

int main(int argc, char** argv) {
    smg::GuiConfig config;            // title, size, MSAA samples, overlay/hidden options
    config.title = "hello";
    smg::GuiBase gui({ argc, argv }, config);

    float value = 0.5f;
    gui.add_callback([&]() {          // runs every frame, between ImGui's new-frame and draw
        ImGui::Begin("controls");
        ImGui::SliderFloat("value", &value, 0.0f, 1.0f);
        ImGui::End();
        return 0;
    });

    while(gui.mainLoopIteration()) {}
}
```

Callbacks run in registration order; `add_callback` returns a handle for `remove_callback`.
`gui.dt()` is the frame time. If you render into your own framebuffers, bind
`smg::GuiBase::main_framebuffer()` afterwards rather than `GL::defaultFramebuffer`, so hidden
(off-screen) mode keeps working.

### Command line

Every smg app understands:

| option | |
|---|---|
| `--smg-frames N` | exit after N frames |
| `--smg-screenshot out.png` | save the last frame (after 60 frames unless `--smg-frames` says otherwise) and exit |
| `--smg-record DIR` | save every frame as `DIR/frame_00000.png` |
| `--smg-hidden` | render off-screen, no window |

From code: `gui.screenshot(path)`, `gui.start_recording(dir)`, `gui.grab()`. PNGs are compressed
when Magnum's image converter plugins are installed and written uncompressed by a built-in encoder
otherwise.

## Examples

| example | |
|---|---|
| `guibase`, `draw_triangle`, `draw_cube` | the basics: a window, a mesh in a callback, a lit 3D cube |
| `implot_ex` | ImPlot / ImPlot3D demos |
| `scene_panel`, `sprite_panel` | 3D viewport with orbit camera and bloom; iso sprites |
| `file_dialog` | open / save pickers |
| `csvplot` | drop CSV files and plot columns: auto-detected delimiter/header, overlaid or stacked plots, value cursor, follows files that are still being written |
| `diskusage` | where the space went: background scan, size-sorted tree and nested treemap, biggest file types |
| `files` | fast file browser: instant filter, recursive search, text/image preview |
| `fview` | results viewer: images and CSV data as a thumbnail grid, lightbox with zoom/pan and pixel readout, live refresh while a run writes output |
| `sysinfo` | system monitor: per-core CPU, threads, memory, processes, disks, network, GPUs |
| `visualizer` | audio spectrum, radial view and waveform from the default input, a WAV, or `--tone` |
| `overlay` | transparent always-on-top HUD; drag to move, Ctrl+Alt+O toggles click-through |

All of them use only smg's own dependencies (plus OS system libraries). `ctest -L example` renders
each one hidden and saves `build/examples/shots/<name>.png`. On WebAssembly only `guibase`,
`scene_panel` and `sprite_panel` are built ([live demos](https://kolbbond.github.io/simple-magnum-gui/));
the others rely on threads, the filesystem or OS APIs that a browser doesn't offer.

### Windows package

`cpack` in the build directory produces `package/smg-examples-<version>-win64.zip` and an NSIS
installer: the examples plus every DLL and Magnum plugin they load, runnable on a machine without
any of the dependencies installed. Build it in Release, so the zip carries `bin/magnum/` rather than
the debug `magnum-d/` plugins (CI runs the same steps from an x64 MSVC dev shell):

```powershell
& "$env:VCPKG_ROOT\vcpkg.exe" install sdl2 freetype libjpeg-turbo --triplet x64-windows
cmake --preset windows-vcpkg-release -DSMG_PACKAGE_VERSION=0.2.0   # optional, defaults to the project version
cmake --build build
cd build; cpack -G ZIP                                              # -> package/smg-examples-0.2.0-win64.zip
Expand-Archive package\smg-examples-0.2.0-win64.zip $env:TEMP\smg
& "$env:TEMP\smg\smg-examples-0.2.0-win64\bin\scene_panel.exe" --smg-frames 5 --smg-hidden
```

### Installing examples as tools (Linux)

```bash
make install-tools                                  # fview csvplot files diskusage sysinfo -> ~/.local
make install-tools TOOLS="fview csvplot" PREFIX=/opt/smg
make uninstall-tools                                # same PREFIX
```

Each tool installs as `bin/smg-<name>` (a link into `lib/smg-tools/`, which holds private copies of
the smg/Magnum libraries and plugins), so it keeps working after the build tree is gone and never
shadows another `bin/<name>`. Under the hood it's one install component per example:
`cmake --install build --component tool-fview --prefix ~/.local`. `-DSMG_TOOL_PREFIX=` changes the
name prefix.

## Acknowledgements

- **Bloom effect** — the `ScenePanel` glow uses
  [magnum-bloom](https://gitlab.com/jeroen.van.nugteren/magnum-bloom) by
  **Jeroen van Nugteren** (Unlicense / public domain), a mip-chain physically
  based bloom renderer for Magnum. The sources are vendored under
  `external/bloom/`; see `external/bloom/PROVENANCE.md` for details.
- **File dialog** — `smg::FileDialog` wraps
  [ImGuiFileDialog](https://github.com/aiekick/ImGuiFileDialog) by
  **Stephane Cuillerdier (Aiekick)** (MIT). Vendored under
  `external/imguifiledialog/` from the Project-Rat fork (adds a re-init fix by
  Jeroen van Nugteren); see `external/imguifiledialog/PROVENANCE.md`.

## License

MIT, see [LICENSE](LICENSE). Vendored code keeps its own license (see Acknowledgements
above), and the bundled fonts are listed with their licenses in
[assets/LICENSES](assets/LICENSES/README.md).

## Legacy

Legacy Linux scripts in `scripts/` install to `~/.local`.

