#!/usr/bin/env bash
# Unpack an smg SDK tarball somewhere it was never built and build test/consumer against it.
# usage: scripts/check_sdk.sh <smg-*.tar.gz>
# The gui-labelled tests open a window: they use DISPLAY/WAYLAND_DISPLAY if set, else xvfb-run.
# SMG_SDK_SKIP_GUI=1 skips them where neither exists.
set -euo pipefail

tarball=$(realpath "${1:?usage: $0 <smg-*.tar.gz>}")
src=$(cd "$(dirname "${BASH_SOURCE[0]}")/../test/consumer" && pwd)

gui_run=()
gui=1
if [ "${SMG_SDK_SKIP_GUI:-0}" = 1 ]; then
    gui=0
elif [ -n "${DISPLAY:-}" ] || [ -n "${WAYLAND_DISPLAY:-}" ]; then
    :
elif command -v xvfb-run >/dev/null 2>&1; then
    gui_run=(xvfb-run -a -s "-screen 0 1920x1080x24")
else
    echo "check_sdk: the gui tests need a display: set DISPLAY/WAYLAND_DISPLAY, install xvfb-run, or SMG_SDK_SKIP_GUI=1" >&2
    exit 1
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

tar -C "$tmp" -xzf "$tarball"
tops=("$tmp"/*/)
if [ "${#tops[@]}" -ne 1 ]; then
    echo "check_sdk: expected one top-level dir in $tarball, got ${#tops[@]}" >&2
    exit 1
fi
prefix=${tops[0]%/}

generator=()
command -v ninja >/dev/null 2>&1 && generator=(-G Ninja)
gui_opt=()
[ "$gui" = 1 ] || gui_opt=(-DSMG_CONSUMER_GUI=OFF)

cmake -S "$src" -B "$tmp/build" "${generator[@]}" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$prefix" "${gui_opt[@]}"
cmake --build "$tmp/build"
ctest --test-dir "$tmp/build" -LE gui --output-on-failure

if [ "$gui" = 1 ]; then
    "${gui_run[@]}" ctest --test-dir "$tmp/build" -L gui --output-on-failure
else
    echo "check_sdk: SMG_SDK_SKIP_GUI=1: gui test skipped"
fi
