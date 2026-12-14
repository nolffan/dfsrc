#!/usr/bin/env bash
# build/linux/bink.sh -- the movie player for Linux: out/linux/libbinkw32.so,
# src/modern/binkw32/binkw32.c on FFmpeg's Bink decoders (LGPL, linked
# dynamically) and SDL2's audio. The game loads it when it lies beside the
# program (src/platform/linux/dlls.c); without it the movies are skipped.
#
# Needs FFmpeg's headers (libavformat-dev libavcodec-dev libswscale-dev
# libavutil-dev) and its 32-bit libraries (Debian/Ubuntu: libavformat60:i386
# libavcodec60:i386 libswscale7:i386 libavutil58:i386, or the versions of
# your release), and SDL2's 32-bit library.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
ARCH=${DFSRC_ARCH:-x86}
if [ "$ARCH" = x86 ]; then OUT=out/linux; M=-m32; DIRS="/usr/lib/i386-linux-gnu /usr/lib32"
else OUT=out/linux-$ARCH; M=; DIRS="/usr/lib/$ARCH-linux-gnu /usr/lib64"; fi
mkdir -p "$OUT"
LIBDIR=""
for d in $DIRS; do
  ls "$d"/libavformat.so.* >/dev/null 2>&1 && { LIBDIR=$d; break; }
done
[ -n "$LIBDIR" ] || { echo "bink.sh: no FFmpeg libraries for $ARCH: the movies will be skipped" >&2; exit 1; }
lib() { ls "$LIBDIR"/lib$1.so.* | grep -E "\.so\.[0-9]+$" | head -1; }
CFLAGS=$(pkg-config --cflags libavformat libavcodec libswscale libavutil sdl2 2>/dev/null || echo "-I/usr/include/SDL2")
for d in /usr/include/x86_64-linux-gnu /usr/include/aarch64-linux-gnu; do
  [ -d "$d" ] && CFLAGS="$CFLAGS -idirafter $d"
done
clang $M -O2 -fPIC -shared -fvisibility=hidden -Wall -Wno-unused-parameter $CFLAGS \
  src/modern/binkw32/binkw32.c -o "$OUT/libbinkw32.so" \
  "$(lib avformat)" "$(lib avcodec)" "$(lib swscale)" "$(lib avutil)" "$(lib SDL2-2.0)" \
  -Wl,--no-undefined
echo "bink.sh: $OUT/libbinkw32.so"
