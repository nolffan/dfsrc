#!/usr/bin/env bash
# build/linux/build.sh -- the game for Linux: out/linux/dfbhd (32-bit x86),
# the modern build of upstream's source on the platform of
# src/platform/linux and src/platform/d3dx8 (docs/PORTING.md).
#
#   build/linux/build.sh           the game
#   build/linux/build.sh --dxvk    the game, then DXVK Native's Direct3D 8
#                                  (build/linux/dxvk.sh) beside it
#
# The movie player (build/linux/bink.sh, libbinkw32.so) is built too when
# 32-bit FFmpeg is installed; without it the game skips its movies.
#
# To play: copy out/linux/dfbhd and the libraries beside it (libdxvk_d3d8.so,
# libdxvk_d3d9.so.0, libbinkw32.so) into
# the directory of your installed game (docs/LINUX.md).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
bash build/linux/check.sh ${1:-} || exit 1
bash build/linux/probe.sh --link 50 | sed -n '/^files that compile/p;/^link:/,$p'
n=$(wc -l < out/linux-probe/undefined.txt)
if [ "$n" != 0 ] || [ ! -x out/linux-probe/dfbhd ]; then
  echo "build.sh: the link failed: $n symbols that nothing defines (out/linux-probe/link.log)" >&2
  exit 1
fi
mkdir -p out/linux
cp out/linux-probe/dfbhd out/linux/dfbhd
echo "build.sh: out/linux/dfbhd"
bash build/linux/bink.sh || echo "build.sh: no movie player (see build/linux/bink.sh); the movies will be skipped"
if [ "${1:-}" = --dxvk ]; then
  bash build/linux/dxvk.sh 32
fi
