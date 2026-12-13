#!/usr/bin/env bash
# The public archive of a game directory: the file to give to other people.
#
#   build/package.sh out/dfbhd-<variant>[-nodiscs] dfbhd-<legacy|modern>-<release|debug>
#
# (build/variant.sh runs it with DFSRC_NODISCS=1 or DFSRC_PACKAGE=1.)
# Writes out/<name>-public.tar.gz, which unpacks to <name>/. It holds:
#
#   * what we built and the open-source libraries, from the game directory:
#     the files that OURS (below) and build/shipped.txt name (the LAN
#     client, the mission editor, the DLLs, and the mod tools in
#     modtools/). Nothing else of the game directory
#     goes in: not the retail files, not the settings and saves of a game
#     played there. A file of the archive that has the SHA-256 of a file
#     of the retail game (build/retail-files.txt) stops the script.
#   * linux-install.sh, mac-install.command and windows-install.bat
#     (build/mkinstall.py): they copy the data of the game from the
#     player's own discs, disc images or installed game into the directory.
#   * INSTALL.md and LICENSE_NOTES.md (docs/).
#   * SHA256SUMS: the SHA-256 of each file of the archive and of each file
#     that the install scripts write. `sha256sum -c SHA256SUMS` checks an
#     install.
#
# A game directory built with the retail game gives the same archive as one
# built without it (NODISCS=1).
#
# When the build puts a new file of ours into the game directory
# (build/variant.sh), add it to OURS.
set -euo pipefail
REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
GAME="${1:?usage: build/package.sh <game directory> <name>}"
GAME="${GAME%/}"
NAME="${2:?usage: build/package.sh <game directory> <name>}"
case "$NAME" in
*legacy*) KIND=legacy ;;
*modern*) KIND=modern ;;
*) echo "package.sh: $NAME: the name must say legacy or modern" >&2; exit 1 ;;
esac
OUTDIR="$(dirname "$GAME")"
PUB="$OUTDIR/$NAME-public.tar.gz"

# The files of ours in a game directory (shell patterns, without regard to
# case): the game, its map and symbols, linux-run.sh; in a modern build the
# open-source Bink player (binkw32.dll, on FFmpeg: its DLLs, licence and
# README) and SDL2 (SDL2.dll and its README).
OURS=(dfbhd.exe dfbhd.map dfbhd.pdb linux-run.sh
      binkw32.dll 'avcodec-*.dll' 'avformat-*.dll' 'avutil-*.dll' 'swscale-*.dll'
      COPYING.LGPLv2.1 README-FFmpeg.txt SDL2.dll README-SDL.txt)

STAGE="$(cd "$OUTDIR" && pwd)/.pkg-$NAME"
case "$STAGE" in out/.pkg-dfbhd-*|*/out/.pkg-dfbhd-*) ;; *) echo "package.sh: bad stage $STAGE" >&2; exit 1 ;; esac
rm -rf "$STAGE"
trap 'rm -rf "$STAGE"' EXIT
mkdir -p "$STAGE/$NAME"
D="$STAGE/$NAME"

shopt -s nocaseglob nullglob
for pat in "${OURS[@]}"; do
    for f in "$GAME"/$pat; do
        [ -f "$f" ] && cp "$f" "$D/"
    done
done
shopt -u nocaseglob nullglob
# the other binaries of ours (build/shipped.txt), in their folders
grep -v '^#' "$REPO/build/shipped.txt" | while read -r src dest; do
    [ -n "$src" ] || continue
    [ -f "$GAME/$dest" ] || { echo "package.sh: no $dest in $GAME (build/shipped.txt)" >&2; exit 1; }
    mkdir -p "$D/$(dirname "$dest")"
    cp "$GAME/$dest" "$D/$dest"
done
[ -f "$D/dfbhd.exe" ] || { echo "package.sh: no dfbhd.exe in $GAME" >&2; exit 1; }
[ -f "$D/linux-run.sh" ] || { echo "package.sh: no linux-run.sh in $GAME" >&2; exit 1; }
if [ "$KIND" = modern ]; then
    for f in binkw32.dll 'avcodec-*.dll' 'avformat-*.dll' 'avutil-*.dll' 'swscale-*.dll' \
             SDL2.dll COPYING.LGPLv2.1 README-FFmpeg.txt README-SDL.txt; do
        compgen -G "$D/$f" >/dev/null || { echo "package.sh: a modern build without $f" >&2; exit 1; }
    done
fi
cp "$REPO/docs/INSTALL.md" "$REPO/docs/LICENSE_NOTES.md" "$D/"
chmod 755 "$D/linux-run.sh"

# what is left out of the game directory (for the log)
left=$( (cd "$GAME" && find . -type f -printf '%P\n') | while read -r f; do
            [ -e "$D/$f" ] || echo "$f"
        done | wc -l)

# the install scripts, for the files that are not in the archive
(cd "$D" && find . -type f -printf '%P\n') > "$STAGE/ours.txt"
python3 -I "$REPO/build/mkinstall.py" "$D" "$STAGE/ours.txt" "$KIND"
mv "$D/install-files.txt" "$D/install-sums.txt" "$STAGE/"

# No retail file in the archive: none of its files may have the SHA-256 of
# one, and none may be a file that the scripts write.
python3 -I - "$D" "$REPO/build/retail-files.txt" "$STAGE/install-files.txt" <<'PY'
import hashlib, os, sys
d, lst, inst = sys.argv[1:]
retail = {l.split("\t")[3].strip(): l.split("\t")[1] for l in open(lst, encoding="utf-8")
          if l.startswith("F\t")}
dests = {l.strip().lower() for l in open(inst) if l.strip()}
bad = []
for top, _dirs, names in os.walk(d):
    for n in names:
        p = os.path.join(top, n)
        rel = os.path.relpath(p, d).replace(os.sep, "/")
        h = hashlib.sha256(open(p, "rb").read()).hexdigest()
        if h in retail:
            bad.append(f"{rel}: it is the retail file {retail[h]}")
        if rel.lower() in dests:
            bad.append(f"{rel}: the install scripts write it")
if bad:
    sys.exit("package.sh: not a public archive:\n  " + "\n  ".join(bad))
PY

# SHA256SUMS: the archive's files and the files that the scripts write
( cd "$D" && find . -type f -printf '%P\n' | LC_ALL=C sort | xargs -d '\n' sha256sum
  cat "$STAGE/install-sums.txt" ) | LC_ALL=C sort -k2 -f > "$STAGE/SHA256SUMS"
mv "$STAGE/SHA256SUMS" "$D/"

# sorted names, no owners, one time (that of the game's link)
mtime="@$(stat -c %Y "$GAME/dfbhd.exe")"
tar -C "$STAGE" --sort=name --owner=0 --group=0 --numeric-owner --mtime="$mtime" \
    -cf - "$NAME" | gzip -n -6 > "$PUB.part"
mv "$PUB.part" "$PUB"
echo "== $PUB: $(du -h "$PUB" | cut -f1), $(tar -tzf "$PUB" | grep -vc '/$') files" \
     "(unpacks to $NAME/; $left files of the game directory left out)"
