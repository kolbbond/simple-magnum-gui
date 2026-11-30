#!/usr/bin/env bash
# Build test/subproject (smg via add_subdirectory) and check the subproject contract: output dirs
# stable across reconfigures, opt-in plugins built, and nothing of smg/Corrade/Magnum installed.
# No display needed. env: SMG_JOBS (default 2), SMG_CHECK_FREETYPE=0|1 (default: if freetype2 found)
set -euo pipefail

src=$(cd "$(dirname "${BASH_SOURCE[0]}")/../test/subproject" && pwd)
jobs=${SMG_JOBS:-2}

if [ ! -f "$src/../../external/magnum/CMakeLists.txt" ]; then
    echo "check_subproject: external/ submodules missing (git submodule update --init --recursive)" >&2
    exit 1
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
build=$tmp/build

generator=()
command -v ninja >/dev/null 2>&1 && generator=(-G Ninja)

fail() {
    echo "check_subproject: FAIL: $*" >&2
    exit 1
}

configure() { nice -n 19 cmake -S "$src" -B "$build" "${generator[@]}" -DCMAKE_BUILD_TYPE=Release "$@" >"$tmp/configure.log" 2>&1 || {
    cat "$tmp/configure.log" >&2
    fail "configure $*"
}; }
build() { nice -n 19 cmake --build "$build" -j"$jobs"; }
cache_dirs() { cmake -N -LA "$build" | grep -E '_OUTPUT_DIRECTORY|^MAGNUM_PLUGINS_(DEBUG|RELEASE)_DIR' || true; }

echo "== configure"
configure -DMAGNUM_WITH_FREETYPEFONT=OFF
cache_dirs >"$tmp/cache1"
cp "$build/smg-output-dirs.txt" "$tmp/targets1"

echo "== reconfigure: output dirs must not move"
configure
cache_dirs >"$tmp/cache2"
diff -u "$tmp/cache1" "$tmp/cache2" || fail "CMakeCache output dirs changed on reconfigure"
diff -u "$tmp/targets1" "$build/smg-output-dirs.txt" || fail "target output dirs changed on reconfigure"
sed 's/^/  /' "$tmp/targets1"

echo "== build + test"
build
ctest --test-dir "$build" --output-on-failure

if [ -z "${SMG_CHECK_FREETYPE:-}" ]; then
    if pkg-config --exists freetype2 2>/dev/null; then SMG_CHECK_FREETYPE=1; else SMG_CHECK_FREETYPE=0; fi
fi
if [ "$SMG_CHECK_FREETYPE" = 1 ]; then
    echo "== MAGNUM_WITH_FREETYPEFONT=ON: opt-in plugin must build and load"
    configure -DMAGNUM_WITH_FREETYPEFONT=ON
    cache_dirs >"$tmp/cache3"
    diff -u "$tmp/cache1" "$tmp/cache3" || fail "CMakeCache output dirs changed with FreeTypeFont on"
    build
    plugin=$(awk '$1 == "FreeTypeFont" { print $2 }' "$build/smg-output-dirs.txt")
    [ -n "$plugin" ] && [ -f "$plugin" ] || fail "FreeTypeFont plugin not built (${plugin:-no target})"
    echo "  $plugin"
    ctest --test-dir "$build" --output-on-failure
else
    echo "== skip FreeTypeFont check (no freetype2; set SMG_CHECK_FREETYPE=1 to force)"
fi

echo "== install: a subproject must install nothing of smg/Corrade/Magnum"
cmake --install "$build" --prefix "$tmp/prefix" >/dev/null
leaked=$(find "$tmp/prefix" -mindepth 1 -printf '%P\n' 2>/dev/null | grep -Ei 'smg|corrade|magnum' || true)
[ -z "$leaked" ] || fail "subproject install leaked:
$leaked"

echo "check_subproject: ok"
