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
# dfbhd.exe (with its .map, and its .pdb in a debug variant), our other
# binaries of build/shipped.txt (the LAN client of the variant, the
# mission editor, the DLLs, the mod tools in modtools/), the files of
# the disc in dfbhd/ (the movies; the modern build reads them there),
# SDL2.dll and README-SDL.txt in a modern variant (the sound output), and
# linux-run.sh (build/game-scripts/), which runs it with Wine. The game
# writes its settings and saves in that directory.
#
# DFSRC_NODISCS=1 (make NODISCS=1 ...): a build without the retail game, as
# CI makes it. The compile and the link are the same. The game directory is
# out/dfbhd-<variant>-nodiscs/. It has only what we built and the
# open-source DLLs: no data of the game, thus the game does not start from
# it. It has NOT-PLAYABLE.txt, which tells this to build/package.sh.
#
# DFSRC_PACKAGE=1 (make PACKAGE=1 ...; always with DFSRC_NODISCS=1): then
# build/package.sh writes the public archive of the game directory,
# out/dfbhd-<legacy|modern>-<release|debug>-public.tar.gz.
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

# The other binaries of the release (build/shipped.txt): the LAN client
# with the flags of the variant; the mission editor, the object editor,
# the DLLs and the mod tools as the scored build makes them (they have no modern code).
TOOLS="CMPRSSH1 IBGL IBrowse pack TrnGen TextTool nlascexp dfbhdmed df4oed"
if [ "$VARIANT" = release ]; then
    bash build/compile.sh dfbhdlc $TOOLS
    bash build/link.sh dfbhdlc
    bash build/medlink.sh
    bash build/oedlink.sh
else
    DFSRC_CFLAGS="$CFLAGS" DFSRC_LDFLAGS="$LDFLAGS" bash "$TREE/build/compile.sh" dfbhdlc
    DFSRC_CFLAGS="$CFLAGS" DFSRC_LDFLAGS="$LDFLAGS" bash "$TREE/build/link.sh" dfbhdlc
    DFSRC_CFLAGS= DFSRC_LDFLAGS= bash "$TREE/build/compile.sh" $TOOLS
    DFSRC_CFLAGS= DFSRC_LDFLAGS= bash "$TREE/build/medlink.sh"
    DFSRC_CFLAGS= DFSRC_LDFLAGS= bash "$TREE/build/oedlink.sh"
fi
BUILT="$TREE/src/built/Release"

# the game directory
NODISCS="${DFSRC_NODISCS:-}"
[ "$NODISCS" = 0 ] && NODISCS=
if [ -n "$NODISCS" ]; then
    GAME="out/dfbhd-$VARIANT-nodiscs"
    echo "== the game directory: $GAME/ (without the retail game: not playable)"
    mkdir -p "$GAME"
    cat > "$GAME/NOT-PLAYABLE.txt" <<'EOF'
This directory was built without the retail game (make NODISCS=1). It has
none of the data of the game, thus the game does not start from it. Its
public archive (build/package.sh) has install scripts that copy the data
from your own copy of the game (docs/INSTALL.md).
EOF
else
    inst=$(ls -d out/retail/*/game 2>/dev/null | head -1)
    [ -n "$inst" ] || { echo "variant.sh: no installed game in out/retail (make retail, or make NODISCS=1 ...)" >&2; exit 1; }
    cd_dir=$(ls -d "${inst%/game}"/cd/* 2>/dev/null | head -1)
    GAME="out/dfbhd-$VARIANT"
    echo "== the game directory: $GAME/"
    mkdir -p "$GAME"
    # the retail files: hard links, made again each time (a link the game
    # replaced, by writing its settings, stays as the game wrote it)
    # (the modern build: not the updater; build/mkinstall.py MODERN_SKIP)
    (cd "$inst" && find . -type f) | while read -r f; do
        case "$VARIANT/$(basename "$f" | tr A-Z a-z)" in
          modern*/update.exe|modern*/revupdat.exe|modern*/update.wiz)
            rm -f "$GAME/$f"; continue ;;
        esac
        [ -e "$GAME/$f" ] || { mkdir -p "$GAME/$(dirname "$f")"; ln "$inst/$f" "$GAME/$f"; }
    done
    if [ -n "$cd_dir" ]; then
        mkdir -p "$GAME/dfbhd"
        for f in "$cd_dir"/*; do
            [ -e "$GAME/dfbhd/$(basename "$f")" ] || ln "$f" "$GAME/dfbhd/"
        done
    fi
fi
# the modern build: the open-source binkw32.dll and the FFmpeg DLLs in the
# place of RAD's binkw32.dll (build/bink.sh, docs/MODERN.md)
case "$VARIANT" in modern*) bash build/bink.sh "$GAME" ;; esac
rm -f "$GAME/dfbhd.exe"
cp "$LINK/dfbhd.exe" "$LINK/dfbhd.map" "$GAME/"
[ -f "$LINK/dfbhd.pdb" ] && cp "$LINK/dfbhd.pdb" "$GAME/"
# the other binaries of ours (build/shipped.txt), in the place of the
# retail files of the same names. A link with a function stub (an int3:
# build/mkstubs.py) stops the build: that binary is not finished.
python3 -I - "$BUILT" <<'PY'
import os, re, sys
built = sys.argv[1]
for d in ("dfbhdlc-link", "dfbhdmed-link", "df4oed-link"):
    for s in open(os.path.join(built, d, "stubs.txt")):
        s = s.split()[0] if s.split() else ""
        if s and not (s.startswith("_g_") or (s.startswith("?") and re.search(r"@@[0-9]", s))):
            sys.exit(f"variant.sh: {d}: a function stub ({s}): not a binary to ship")
PY
grep -v '^#' build/shipped.txt | while read -r src dest; do
    [ -n "$src" ] || continue
    mkdir -p "$GAME/$(dirname "$dest")"
    rm -f "$GAME/$dest"
    cp "$BUILT/$src" "$GAME/$dest"
done
modern=""
case "$VARIANT" in modern*) modern=1 ;; esac
# the modern build: SDL2.dll (the sound output, docs/MODERN.md) and its
# licence, from the official release, cached in out/
if [ -n "$modern" ]; then
    SDL_ZIP=out/SDL2-2.32.10-win32-x86.zip
    SDL_URL=https://github.com/libsdl-org/SDL/releases/download/release-2.32.10/SDL2-2.32.10-win32-x86.zip
    SDL_SHA=d72b0728a315ab25ad43123b89baa2ab6fd7c335a43f737213685d29fd2aa4fe
    if [ ! -f "$SDL_ZIP" ]; then
        echo "== SDL2: $SDL_URL"
        if python3 -I -c 'import sys, urllib.request
urllib.request.urlretrieve(sys.argv[1], sys.argv[2])' "$SDL_URL" "$SDL_ZIP.tmp"; then
            mv "$SDL_ZIP.tmp" "$SDL_ZIP"
        else
            rm -f "$SDL_ZIP.tmp"; echo "variant.sh: cannot fetch SDL2: the game has no sound" >&2
        fi
    fi
    if [ -f "$SDL_ZIP" ]; then
        if [ "$(sha256sum "$SDL_ZIP" | cut -d' ' -f1)" != "$SDL_SHA" ]; then
            echo "variant.sh: $SDL_ZIP: wrong sha256; remove it" >&2; exit 1
        fi
        python3 -I -c 'import sys, zipfile
z = zipfile.ZipFile(sys.argv[1])
for n in ("SDL2.dll", "README-SDL.txt"):
    open(sys.argv[2] + "/" + n, "wb").write(z.read(n))' "$SDL_ZIP" "$GAME"
    fi
fi
sed "s/^MODERN=\$/MODERN=$modern/" build/game-scripts/linux-run.sh > "$GAME/linux-run.sh"
chmod +x "$GAME/linux-run.sh"
echo "== done: $GAME/"
# the public archive (build/package.sh), named legacy-release,
# legacy-debug, modern-release or modern-debug
if [ -n "$NODISCS" ] || [ "${DFSRC_PACKAGE:-0}" = 1 ]; then
    case "$VARIANT" in
    release) name="legacy-release" ;;
    debug)   name="legacy-debug" ;;
    modern)  name="modern-release" ;;
    *)       name=$VARIANT ;;
    esac
    bash build/package.sh "$GAME" "dfbhd-$name"
fi
