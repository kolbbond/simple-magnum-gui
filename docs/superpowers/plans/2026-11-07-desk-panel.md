# desk: Desktop Data Layer Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Show live system data on the desktop, built from smg. `desk` is a compact panel of sparklines, gauges and text that runs as a floating click-through overlay and, in a later phase, on the Wayland *background* layer, between the wallpaper and the windows. It replaces an older standalone desktop HUD. smg becomes the single source for this kind of app: `smg-sysinfo` and `desk` read the same data module.

**Architecture:** There are three layers, and each one is useful on its own.

```
  desk (examples/desk.cpp)            config file -> panels; --layer, --output
     |
  smg::sys  (include/Sys.hh)          samplers + history; shared with smg-sysinfo
     |
  GuiBase + WindowPlatform            transparent/click-through window, low-power redraw,
                                      optional layer-shell presenter (background mode)
```

**Background mode without leaving SDL2.** SDL2 cannot give a window a layer-shell role, because SDL has already made it an `xdg_toplevel`. Background mode therefore renders through the existing hidden or off-screen path (`GuiConfig::hidden`, `grab()`), then copies each frame into a `wl_shm` buffer attached to a `zwlr_layer_surface_v1` that smg owns. That surface is on a private event queue on SDL's `wl_display`, which is the same pattern as `compositor()` in `WindowPlatform.cpp`. At 1–2 fps the CPU copy costs nothing. The background layer receives no input, so click-through comes for free. A zero-copy `wl_egl_window` presenter is possible later if the panel ever needs animation.

**Prior art to reuse:**
- `examples/sysinfo.cpp`: the samplers (`Monitor`, `Snapshot`, `ProcessSampler`, history).
- `examples/overlay.cpp`: the transparent, click-through, SIGUSR1-toggle pattern.
- The older HUD's layer-shell client (`wlr-layer-shell-unstable-v1.xml` plus a `wayland-scanner` CMake recipe). It uses `ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY`; the background layer is a one-enum change.
- Its ini dashboard (`[grid]` / `[cell]`, `cmd` sources) as the model for the desk config.

## Global Constraints

The constraints are the same as in `2026-06-28-plotting-api.md`:
- Use the `build/` dir and build single-core (`-j1`).
- No `auto` and no `using`.
- Laconic comments.
- No `Co-Authored-By` trailers.
- Commit subjects are topic-prefixed.
- Pure logic gets headless `unit` tests. Anything needing a display gets self-terminating `gui` tests.

Two Linux-specific constraints:
- Every Hyprland IPC call goes through `WindowPlatform.cpp`. Since **Hyprland 0.57**, `dispatch` takes Lua (`hl.dsp.*`), and the old hyprlang syntax is an error. Probe for Lua once, fall back to legacy, and check every reply in a `[[BATCH]]`.
- Sampler readers take a filesystem root (`/` by default), so tests can point them at fixture trees under `test/fixtures/sys/`.

---

## Phase 1: Unblock the overlay on Hyprland 0.57

- [x] Port `compositor_float` / `compositor_move` to Lua dispatch (`hl.dsp.window.float/resize/pin/set_prop/move` with `window = 'pid:N'`). Probe with `dispatch hl.dsp.no_op()`, keep the legacy branch, and replace the `strncmp(reply, "ok")` check with per-line batch reply checking.
- [x] Verify with `overlay`: it floats, pins, goes borderless, and `set_window_position` lands where asked.
- [x] Merge `dkb/overlay-linux` (Wayland transparency, click-through, placement, the visualizer) into `master` through a PR.

## Phase 2: `smg::sys` data module

- [x] Move the samplers out of `examples/sysinfo.cpp` into `include/Sys.hh` + `src/Sys.cpp` (`smg::sys::Monitor`, `Snapshot`, `History`). `sysinfo` becomes a pure consumer. Its behaviour stays the same, which the `--print` snapshot output checks.
- [x] **hwmon:** read temperatures and fans from `/sys/class/hwmon/*/{name,temp*_input,temp*_label,fan*_input}`. No root is needed. Fix the comment at `sysinfo.cpp:3`, which says Linux needs root.
- [x] **NVML (optional):** `dlopen("libnvidia-ml.so.1")` for per-GPU utilization, temperature, VRAM and power. Build without it, and leave the fields empty when it's absent. Linux only for now; Windows (`nvml.dll`) is a follow-up.
- [x] **Command sources:** `sys::Command{cmd, period}` runs through `popen` on a worker thread and keeps the last stdout, plus a numeric value parsed from it when possible.
- [x] Unit tests: parse `/proc/stat`, `/proc/meminfo`, `/proc/net/dev` and hwmon from fixtures, plus the history ring.

## Phase 3: `desk` as an overlay

- [ ] **Low-power loop:** add `GuiConfig::redraw_interval` (0 = continuous, the current behaviour). When it's non-zero, `drawEvent` stops calling `redraw()` every frame. A timer and input events wake it instead (`SDL_WaitEventTimeout`).
- [ ] **Desktop style:** a helper that sets the ImGui style for transparent panels (no window background, outlined text), plus `smg::desk` widgets: sparkline (ImPlot, no axes), gauge, labelled number, text block.
- [ ] **`examples/desk.cpp` → `desk` tool component**
  - Flags: `--config`, `--output <monitor>`, `--layer overlay|window`.
  - SIGUSR1 toggles click-through, the same way `overlay` does.
  - Ini config in the older HUD's style: `[panel]` sections with a `widget` and a `source` (`cpu`, `gpu0`, `mem`, `net:enp3s0`, `hwmon:coretemp/Package id 0`, `cmd:...`), plus `period`.
- [ ] Compositor keybind → `desk` toggle script, replacing the older HUD.
- [ ] gui test: `--smg-hidden --smg-screenshot` renders a fixture config without errors.

## Phase 4: Background layer

- [ ] Vendor `wlr-layer-shell-unstable-v1.xml` (and `xdg-shell.xml`, which it references) and generate client code with `wayland-scanner` behind `SMG_HAVE_WAYLAND`.
- [ ] `detail::LayerPresenter`: bind `zwlr_layer_shell_v1`, `wl_shm` and `wl_output` (v4, for `name`) on a private queue. Create the layer surface with the layer, output, anchor, margin and size. Keep `keyboard_interactivity = none` and an exclusive zone of -1, so the panel doesn't push windows.
- [ ] Add `GuiConfig::layer` (`none|background|bottom|top|overlay`), plus `output`, `anchor` and `margin`. A non-`none` layer implies hidden rendering. `drawEnd` hands `grab()` to the presenter. Present only when the frame's content changed, and keep two buffers so a buffer the compositor still holds is never written.
- [ ] Verify early that SDL's hidden window keeps a usable GL context on Wayland. This is the main risk. The fallback is a small surfaceless or pbuffer EGL context.
- [ ] `desk --layer background --output <monitor>` becomes the default setup.

## Phase 5: Polish

- [ ] One instance per output, or `--output all`.
- [ ] X11 click-through via an XFixes empty input shape (`set_click_through` returns false on X11 today).
- [ ] Optional zero-copy `wl_egl_window` presenter.

## Phase 6: Dependency bump (once desk is stable)

> **Deferred (decided 2026-11-07):** first stabilize the current pinned versions with Phases 3–5 and the roadmap's first five. Then decide whether to bump at all. The steps below are scoped so the work is ready if we do; nothing here is scheduled.

Measured 2026-11-07 against upstream HEAD:

| Submodule | Pinned | Behind |
|---|---|---|
| corrade | `a959501` (2025-06-02) | 168 commits |
| magnum | `c877983` (2025-06-05) | 425 commits |
| magnum-plugins | `cdc7b46` (2025-06-03) | 168 commits |
| magnum-integration | `12e204d`: our fork, upstream + ImGui docking-branch submodule (1.92.6 WIP) | rebase onto mosra `e3d2b01` |
| implot | `3da8bd3` (2025-03-19) | 156 commits |
| implot3d | `743cf42` (2025-05-27) | 222 commits |

**Scoped 2026-11-07 (read-only; nothing compiled yet).** The main finding is that the magnum-integration fork pairs ImGui 1.92.5-docking with the *pre-1.92* ImGuiIntegration code: static font atlas, manual HiDPI font scaling. Upstream (e3d2b01) has since adopted 1.92's dynamic textures and font system and is tested up to 1.92.9. **There is no Sdl3Application upstream**, so Phase 4's wl_shm presenter remains the plan.

- [ ] **Step 1, Corrade + Magnum + magnum-plugins together (S–M):**
  - `Configuration::setWindowFlags` → `Sdl2Application::WindowFlag` (magnum fe55ec273/74370dbe5). Hits `src/GuiBase.cpp:76-88` and `test/test_magnum_implot.cpp:51`. The raw SDL3 transparency bit still passes through.
  - Drop the deprecated MagnumFont (2ce053b93, unused).
  - Replace `Array<int>{5}` with `Array<int>{ValueInit, 5}` (`test/test_smg_libraries.cpp:137`).
  - Build once with `MAGNUM_BUILD_DEPRECATED=OFF` to catch implicit Array-to-pointer conversions.
  - New `add/clearWindowFlags()` (721ce3b09) could replace some of the Hyprland IPC.
- [ ] **Step 2, magnum-integration (M):** rebase the fork's two ImGui-submodule commits onto upstream e3d2b01 (needs step 1's Platform API). Optionally move the ImGui submodule to 1.92.9-docking. **Remove smg's manual font scaling** (`src/GuiBase.cpp:176-178`); upstream sets `DisplayFramebufferScale` (986807b), so keeping it double-scales text. Replace `SetWindowFontScale` in overlay.
- [ ] **Step 3, ImPlot 1.1 + ImPlot3D 0.5 (M):** `SetNext{Line,Fill,Marker}Style` is gone (ImPlot 524f9fc) and flags/offset/stride move into `ImPlotSpec` (a88a19a). About 12 style calls in overlay, visualizer, csvplot and sysinfo, plus positional flags at `fview.cpp:1666,1669,1788,1790` and `csvplot.cpp:411`. `Plot.hh` and `Plot3D.hh` use defaults only and are unaffected.
- [ ] **Step 4, vendored CMake (S):** refresh `cmake/FindImGui.cmake` (missing upstream's vcpkg static `IMGUI_API=` fix) and `FindMagnumIntegration.cmake`.
- [ ] **Verify:**
  - Unit, gui and example screenshot tests.
  - HiDPI and Wayland text size, which magnum b0e89d9fa changed.
  - Overlay transparency on sdl2-compat.
  - WASM on emsdk 3.1.16 (upstream now targets Emscripten 5/6, so a bump may be needed).
  - The Windows vcpkg package.

Risks:
- Font double-scaling.
- Moving from the static atlas to dynamic textures, combined with the docking branch.
- An old emsdk.
- ImGui 1.93 is unverified upstream (its highest version guard is 1.92.8).

## Risks

| Risk | Mitigation |
|---|---|
| A hidden SDL window loses its GL context or swaps on Wayland | Phase 4 spike first. Fallback: an EGL pbuffer context that shares nothing with SDL |
| A Hyprland IPC reply of "ok" doesn't prove the dispatch took effect | Verify by querying the client state (`j/clients`), as the probes for Phase 1 did |
| NVML is missing on non-NVIDIA hosts or Windows | `dlopen` and degrade to empty fields. Never a link dependency |
| `-j1` builds are slow from a clean tree | Build only the touched targets (`--target overlay`, `--target desk`) |
