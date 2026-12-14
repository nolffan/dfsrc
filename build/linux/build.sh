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
# DFSRC_ARCH=x86_64: the 64-bit build (in progress, docs/PORTING.md), into
# out/linux-x86_64; the default is the 32-bit one, out/linux.
ARCH=${DFSRC_ARCH:-x86}
case "$ARCH" in
  x86) SUFFIX=""; BITS=32 ;;
  x86_64) SUFFIX="-x86_64"; BITS=64 ;;
  *) echo "build.sh: DFSRC_ARCH: x86 or x86_64" >&2; exit 1 ;;
esac
export DFSRC_ARCH=$ARCH
bash build/linux/check.sh ${1:-} || exit 1
PROBE=out/linux-probe$SUFFIX
OUTDIR=out/linux$SUFFIX
bash build/linux/probe.sh --link 50 | sed -n '/^files that compile/p;/^link:/,$p'
n=$(wc -l < $PROBE/undefined.txt)
if [ "$n" != 0 ] || [ ! -x $PROBE/dfbhd ]; then
  echo "build.sh: the link failed: $n symbols that nothing defines ($PROBE/link.log)" >&2
  exit 1
fi
mkdir -p $OUTDIR
cp $PROBE/dfbhd $OUTDIR/dfbhd
echo "build.sh: $OUTDIR/dfbhd"
bash build/linux/bink.sh || echo "build.sh: no movie player (see build/linux/bink.sh); the movies will be skipped"
if [ "${1:-}" = --dxvk ]; then
  bash build/linux/dxvk.sh $BITS
fi
