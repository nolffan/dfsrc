#!/usr/bin/env bash
# build/linux/build.sh -- the game for Linux: out/linux/dfbhd (32-bit x86),
# the modern build of upstream's source on the platform of
# src/platform/linux and src/platform/d3dx8 (docs/PORTING.md).
#
#   build/linux/build.sh           the game
#   build/linux/build.sh --dxvk    the game, then DXVK Native's Direct3D 8
#                                  (build/linux/dxvk.sh) beside it
#
# To play: copy out/linux/dfbhd, libdxvk_d3d8.so and libdxvk_d3d9.so.0 into
# the directory of your installed game (docs/LINUX.md).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
bash build/linux/probe.sh --link 50 | sed -n '/^files that compile/p;/^link:/,$p'
n=$(wc -l < out/linux-probe/undefined.txt)
if [ "$n" != 0 ] || [ ! -x out/linux-probe/dfbhd ]; then
  echo "build.sh: the link failed: $n symbols that nothing defines (out/linux-probe/link.log)" >&2
  exit 1
fi
mkdir -p out/linux
cp out/linux-probe/dfbhd out/linux/dfbhd
echo "build.sh: out/linux/dfbhd"
if [ "${1:-}" = --dxvk ]; then
  bash build/linux/dxvk.sh 32
fi
