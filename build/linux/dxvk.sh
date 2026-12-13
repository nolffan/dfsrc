#!/usr/bin/env bash
# build/linux/dxvk.sh -- DXVK Native's Direct3D 8 (and the Direct3D 9 it
# runs on) for the Linux build of the game: out/linux/libdxvk_d3d8.so and
# libdxvk_d3d9.so, 32-bit, from the submodule ext/dxvk, as DXVK's own
# package-native.sh builds them. The game loads libdxvk_d3d8.so from its
# directory (src/platform/linux/dlls.c).
#
#   build/linux/dxvk.sh [32|64]      (default 32, the game's build)
#
# Needs meson, ninja, glslangValidator (glslang-tools), and a C++20
# compiler that can build for 32-bit x86 (g++-multilib), with SDL2's
# headers. A distribution's libdxvk-d3d8-0 package (Debian sid and later,
# 32-bit: libdxvk-d3d8-0:i386) works as well.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
BITS=${1:-32}
SRC=$ROOT/ext/dxvk
OUT=$ROOT/out/linux
BUILD=$ROOT/out/dxvk-build.$BITS
mkdir -p "$OUT"

git -C "$SRC" submodule update --init --depth 1 include/native/directx include/vulkan include/spirv \
    subprojects/libdisplay-info subprojects/dxbc-spirv
git -C "$SRC/subprojects/dxbc-spirv" submodule update --init --depth 1

# SDL2's headers for DXVK's SDL2 window system; the 32-bit build takes the
# machine's own when no 32-bit ones are installed (as build/linux/probe.sh)
EXTRA=""
for d in /usr/include/x86_64-linux-gnu /usr/include/aarch64-linux-gnu; do
  [ -f "$d/SDL2/_real_SDL_config.h" ] && EXTRA="$EXTRA -idirafter $d"
done

if [ ! -f "$BUILD/build.ninja" ]; then
  (cd "$SRC" && CC="${CC:-gcc} -m$BITS" CXX="${CXX:-g++} -m$BITS" \
     CFLAGS="$EXTRA" CXXFLAGS="$EXTRA" \
     meson setup --buildtype release --strip --force-fallback-for=libdisplay-info \
       -Denable_d3d10=false -Denable_d3d11=false -Denable_dxgi=false \
       "$BUILD")
fi
ninja -C "$BUILD"
# (the libraries' file names carry DXVK's version; d3d8 loads d3d9 by its
# soname, libdxvk_d3d9.so.0)
# (installed to a stage first: the install drops the build tree's RUNPATH,
# which would hide the game's own RPATH of $ORIGIN, where d3d9 lies)
rm -rf "$BUILD/stage"
meson install -C "$BUILD" --destdir "$BUILD/stage" >/dev/null
LIB=$(dirname "$(find "$BUILD/stage" -name libdxvk_d3d8.so.0 | head -1)")
mkdir -p "$OUT"
cp -L "$LIB/libdxvk_d3d8.so.0" "$OUT/libdxvk_d3d8.so"
cp -L "$LIB/libdxvk_d3d9.so.0" "$OUT/libdxvk_d3d9.so.0"
echo "dxvk.sh: $OUT/libdxvk_d3d8.so ($BITS-bit)"
