#!/usr/bin/env bash
# Build a variant of the game and make a game directory that plays it.
#
#   build/variant.sh release|modern|debug|modern-debug
#   (make modern, make modern-debug, make debug, make game-dir)
#
# release       the scored build (src/built/), as `make link` makes it
# modern        /D DFSRC_MODERN: the fixes and the features of the modern
#               build (docs/MODERN.md); no CD check
# debug         /D DFSRC_DEBUG, with symbols (/Z7, /DEBUG): the release code
#               with the diagnostics of src/dfsrc/dfsrc_debug.h
# modern-debug  both
#
# A variant other than release is compiled in a copy of the sources,
# out/build-<variant>/ (src/ and build/; ext/ is a link), so its objects
# never mix with the scored ones in src/built/. Its objects stay there, and
# the next build of the variant compiles only what changed.
#
# Then out/dfbhd-<variant>/ is the game directory: hard links of the
# installed retail game (out/retail/<install>/game, `make retail`), our
# dfbhd.exe (with its .map, and its .pdb in a debug variant), the files of
# the disc in dfbhd/ (the movies; the modern build reads them there), and
# linux-run.sh (build/game-scripts/), which runs it with Wine. The game
# writes its settings and saves in that directory.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
VARIANT="${1:-}"
CFLAGS="" LDFLAGS=""
case "$VARIANT" in
release)      ;;
modern)       CFLAGS="/D DFSRC_MODERN" ;;
debug)        CFLAGS="/D DFSRC_DEBUG /Z7"; LDFLAGS="/DEBUG" ;;
modern-debug) CFLAGS="/D DFSRC_MODERN /D DFSRC_DEBUG /Z7"; LDFLAGS="/DEBUG" ;;
*) echo "usage: build/variant.sh release|modern|debug|modern-debug" >&2; exit 1 ;;
esac

if [ "$VARIANT" = release ]; then
    TREE="$REPO"
    bash build/compile.sh dfbhd
    bash build/link.sh
else
    TREE="$REPO/out/build-$VARIANT"
    echo "== $VARIANT: src/ build/ -> out/build-$VARIANT/ (/D flags: $CFLAGS)"
    mkdir -p "$TREE/src"
    # the sources: a copy that keeps the variant's objects (src/built/) and
    # the times of unchanged files, so make compiles only what changed
    for d in "$REPO"/src/*; do
        [ "$(basename "$d")" = built ] || cp -au "$d" "$TREE/src/"
    done
    rm -rf "$TREE/build"
    tar -C "$REPO" --exclude=__pycache__ -cf - build | tar -C "$TREE" -xf -
    [ -L "$TREE/ext" ] || ln -s ../../ext "$TREE/ext"
    DFSRC_CFLAGS="$CFLAGS" DFSRC_LDFLAGS="$LDFLAGS" bash "$TREE/build/compile.sh" dfbhd
    DFSRC_CFLAGS="$CFLAGS" DFSRC_LDFLAGS="$LDFLAGS" bash "$TREE/build/link.sh"
fi
LINK="$TREE/src/built/Release/dfbhd-link"
# the modern build: the table of the blocks of globals (build/blocks.py)
case "$VARIANT" in modern*) python3 build/blocks.py "$LINK/dfbhd.exe" ;; esac

# the game directory
inst=$(ls -d out/retail/*/game 2>/dev/null | head -1)
[ -n "$inst" ] || { echo "variant.sh: no installed game in out/retail (make retail)" >&2; exit 1; }
cd_dir=$(ls -d "${inst%/game}"/cd/* 2>/dev/null | head -1)
GAME="out/dfbhd-$VARIANT"
echo "== the game directory: $GAME/"
mkdir -p "$GAME"
# the retail files: hard links, made again each time (a link the game
# replaced, by writing its settings, stays as the game wrote it)
(cd "$inst" && find . -type f) | while read -r f; do
    [ -e "$GAME/$f" ] || { mkdir -p "$GAME/$(dirname "$f")"; ln "$inst/$f" "$GAME/$f"; }
done
if [ -n "$cd_dir" ]; then
    mkdir -p "$GAME/dfbhd"
    for f in "$cd_dir"/*; do
        [ -e "$GAME/dfbhd/$(basename "$f")" ] || ln "$f" "$GAME/dfbhd/"
    done
fi
# the modern build: the open-source binkw32.dll and the FFmpeg DLLs in the
# place of RAD's binkw32.dll (build/bink.sh, docs/MODERN.md)
case "$VARIANT" in modern*) bash build/bink.sh "$GAME" ;; esac
rm -f "$GAME/dfbhd.exe"
cp "$LINK/dfbhd.exe" "$LINK/dfbhd.map" "$GAME/"
[ -f "$LINK/dfbhd.pdb" ] && cp "$LINK/dfbhd.pdb" "$GAME/"
modern=""
case "$VARIANT" in modern*) modern=1 ;; esac
sed "s/^MODERN=\$/MODERN=$modern/" build/game-scripts/linux-run.sh > "$GAME/linux-run.sh"
chmod +x "$GAME/linux-run.sh"
echo "== done: $GAME/linux-run.sh"
