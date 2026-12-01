#!/usr/bin/env bash
# Build test/consumer against an smg SDK: a tarball (unpacked somewhere it was never built)
# or an already-installed prefix directory.
# usage: scripts/check_sdk.sh <smg-*.tar.gz | prefix-dir>
# The gui-labelled tests open a window: they use DISPLAY/WAYLAND_DISPLAY if set, else xvfb-run;
# SMG_SDK_SKIP_GUI=1 skips them where neither exists.
set -euo pipefail

sdk=$(realpath "${1:?usage: $0 <smg-*.tar.gz | prefix-dir>}")
src=$(cd "$(dirname "${BASH_SOURCE[0]}")/../test/consumer" && pwd)

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

if [ -d "$sdk" ]; then
    prefix=$sdk
else
    mkdir "$tmp/sdk"
    tar -C "$tmp/sdk" -xzf "$sdk"
    tops=("$tmp"/sdk/*/)
    if [ "${#tops[@]}" -ne 1 ]; then
        echo "check_sdk: expected one top-level dir in $sdk, got ${#tops[@]}" >&2
        exit 1
    fi
    prefix=${tops[0]%/}
fi
if [ ! -f "$prefix/lib/cmake/smg/smgConfig.cmake" ]; then
    echo "check_sdk: no lib/cmake/smg/smgConfig.cmake in $prefix" >&2
    exit 1
fi

generator=()
command -v ninja >/dev/null 2>&1 && generator=(-G Ninja)

cmake -S "$src" -B "$tmp/build" "${generator[@]}" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$prefix"
cmake --build "$tmp/build"
ctest --test-dir "$tmp/build" -LE gui --output-on-failure
if [ "${SMG_SDK_SKIP_GUI:-0}" = 1 ]; then
    echo "check_sdk: SMG_SDK_SKIP_GUI=1, gui tests skipped"
elif [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ]; then
    ctest --test-dir "$tmp/build" -L gui --output-on-failure
elif command -v xvfb-run >/dev/null 2>&1; then
    LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s "-screen 0 1920x1080x24" ctest --test-dir "$tmp/build" -L gui --output-on-failure
else
    echo "check_sdk: no display and no xvfb-run for the gui tests; set SMG_SDK_SKIP_GUI=1 to skip them" >&2
    exit 1
fi
