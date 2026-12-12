#!/usr/bin/env bash
# The open-source binkw32.dll of the modern build (docs/MODERN.md):
# src/modern/binkw32/ on the Bink decoders of FFmpeg (LGPL 2.1 or later).
#
#   build/bink.sh [<game directory>]
#
# Runs in the build container (it needs the mingw-w64 cross compiler of
# docker/Dockerfile). build/variant.sh runs it for a modern variant.
#
# 1. Gets the FFmpeg source release (FFMPEG_URL), one time, into out/bink/,
#    and checks its SHA-256 (FFMPEG_SHA). Nothing is committed but the
#    URL and the checksum.
# 2. Builds FFmpeg as DLLs (avformat, avcodec, swscale, avutil), with only
#    what Bink needs: the bink demuxer, the bink and binkaudio decoders,
#    the file protocol. No --enable-gpl, no --enable-nonfree: the result is
#    LGPL 2.1 or later.
# 3. Builds binkw32.dll, which links those DLLs dynamically, and
#    binktest.exe (build/binktest.c), which compares two binkw32.dll.
# 4. With a game directory: puts binkw32.dll in the place of RAD's, the
#    FFmpeg DLLs beside it, the licence of FFmpeg (COPYING.LGPLv2.1) and
#    README-FFmpeg.txt (the version and where its source is).
#
# Each step is done again only when its inputs change (stamps in out/bink/).
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
GAME="${1:-}"

FFMPEG_VER=8.1.3
FFMPEG_URL=https://ffmpeg.org/releases/ffmpeg-$FFMPEG_VER.tar.xz
FFMPEG_SHA=7138d28c96d9d3e3af4ee3d8cad72741f8ffb40da90c1112235dea3ecd3178a3
CROSS=i686-w64-mingw32-
OUT="$REPO/out/bink"
SRC=src/modern/binkw32
# no time stamps in the PE headers: the same inputs give the same DLLs
LDREPRO="-static-libgcc -Wl,--no-insert-timestamp"

command -v ${CROSS}gcc >/dev/null || {
    echo "bink.sh: no ${CROSS}gcc: run in the build container (docker/Dockerfile)" >&2; exit 1; }
mkdir -p "$OUT"
stampof() { { echo "$FFMPEG_SHA"; ${CROSS}gcc --version | head -1; sha256sum "$@"; } | sha256sum; }

# --- 1. the source ------------------------------------------------------------
TAR="$OUT/ffmpeg-$FFMPEG_VER.tar.xz"
if [ ! -f "$TAR" ]; then
    echo "== FFmpeg: $FFMPEG_URL"
    python3 -I -c 'import sys, urllib.request
urllib.request.urlretrieve(sys.argv[1], sys.argv[2])' "$FFMPEG_URL" "$TAR.tmp" ||
        { rm -f "$TAR.tmp"; echo "bink.sh: cannot get $FFMPEG_URL" >&2; exit 1; }
    mv "$TAR.tmp" "$TAR"
fi
if [ "$(sha256sum "$TAR" | cut -d' ' -f1)" != "$FFMPEG_SHA" ]; then
    echo "bink.sh: $TAR: wrong sha256; remove it" >&2; exit 1
fi

# --- 2. FFmpeg ----------------------------------------------------------------
FFCONF="--enable-cross-compile --target-os=mingw32 --arch=x86 --cross-prefix=$CROSS
 --host-cc=${CROSS}gcc
 --disable-everything --disable-autodetect --disable-programs
 --disable-doc --disable-network --disable-x86asm --disable-debug
 --disable-avdevice --disable-avfilter --disable-swresample
 --enable-shared --disable-static --enable-w32threads
 --enable-decoder=bink,binkaudio_rdft,binkaudio_dct
 --enable-demuxer=bink --enable-protocol=file"
FF="$OUT/ffmpeg"                            # the install: bin/, include/, lib/
# (the stamp: the source, the compiler and the options; not this file)
FFSTAMP="$( { echo "$FFCONF $LDREPRO"; stampof /dev/null; } | sha256sum)"
if [ -f "$OUT/.ffmpeg.stamp" ] && [ "$(cat "$OUT/.ffmpeg.stamp")" = "$FFSTAMP" ]; then
    echo "== FFmpeg $FFMPEG_VER: up to date"
else
    echo "== FFmpeg $FFMPEG_VER: build (the Bink decoders only, LGPL, DLLs)"
    rm -rf "$OUT/ffmpeg-src" "$OUT/ffmpeg-build" "$FF" "$OUT/.ffmpeg.stamp"
    mkdir -p "$OUT/ffmpeg-src" "$OUT/ffmpeg-build"
    python3 -I -c 'import sys, tarfile
tarfile.open(sys.argv[1]).extractall(sys.argv[2], filter="data")' "$TAR" "$OUT/ffmpeg-src"
    ( cd "$OUT/ffmpeg-build" &&
      "$OUT/ffmpeg-src/ffmpeg-$FFMPEG_VER/configure" --prefix="$FF" $FFCONF \
          --extra-ldflags="$LDREPRO" \
          > configure.log 2>&1 || { tail -30 configure.log; exit 1; }
      grep -q "^License: LGPL version 2.1 or later" configure.log ||
          { echo "bink.sh: FFmpeg is not configured as LGPL 2.1" >&2; exit 1; }
      make -j"$(nproc)" > make.log 2>&1 || { tail -40 make.log; exit 1; }
      make install > install.log 2>&1 || { tail -20 install.log; exit 1; } )
    rm -rf "$OUT/ffmpeg-build"
    echo "$FFSTAMP" > "$OUT/.ffmpeg.stamp"
fi

# --- 3. binkw32.dll -----------------------------------------------------------
DLLSTAMP="$(stampof build/bink.sh $SRC/binkw32.c $SRC/binkw32.def build/binktest.c)"
if [ -f "$OUT/.binkw32.stamp" ] && [ "$(cat "$OUT/.binkw32.stamp")" = "$DLLSTAMP" ] &&
   [ -f "$OUT/binkw32.dll" ]; then
    echo "== binkw32.dll: up to date"
else
    echo "== binkw32.dll: $SRC/ + FFmpeg"
    ${CROSS}gcc -std=gnu99 -O2 -Wall -s -shared -o "$OUT/binkw32.dll" \
        -I"$FF/include" $SRC/binkw32.c $SRC/binkw32.def \
        -L"$FF/lib" -lavformat -lavcodec -lswscale -lavutil -lwinmm $LDREPRO
    # the test (build/binktest.c): plays a movie through any binkw32.dll
    ${CROSS}gcc -std=gnu99 -O2 -Wall -s -o "$OUT/binktest.exe" build/binktest.c $LDREPRO
    echo "$DLLSTAMP" > "$OUT/.binkw32.stamp"
fi

# --- 4. the game directory ----------------------------------------------------
[ -n "$GAME" ] || exit 0
echo "== binkw32.dll (FFmpeg $FFMPEG_VER) -> $GAME/"
# rm first: the file in the game directory can be a hard link of the retail
# install, which must not change
for f in "$OUT/binkw32.dll" "$FF"/bin/*.dll; do
    rm -f "$GAME/$(basename "$f")"
    cp "$f" "$GAME/"
done
rm -f "$GAME/COPYING.LGPLv2.1" "$GAME/README-FFmpeg.txt"
cp "$OUT/ffmpeg-src/ffmpeg-$FFMPEG_VER/COPYING.LGPLv2.1" "$GAME/"
cat > "$GAME/README-FFmpeg.txt" <<EOF
binkw32.dll plays the Bink movies of the game with FFmpeg $FFMPEG_VER, in the
place of the proprietary Bink library. It is not the Bink library of RAD Game
Tools.

The FFmpeg DLLs in this directory ($(cd "$FF/bin" && echo *.dll))
are FFmpeg $FFMPEG_VER, licensed under the GNU Lesser General Public License,
version 2.1 or later (COPYING.LGPLv2.1). binkw32.dll links them dynamically:
you can replace them with your own build of FFmpeg $FFMPEG_VER.

The source of FFmpeg: $FFMPEG_URL
(SHA-256 $FFMPEG_SHA), https://ffmpeg.org/
It was configured with:
$(echo $FFCONF --extra-ldflags=\"$LDREPRO\")
EOF
