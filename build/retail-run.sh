#!/usr/bin/env bash
# Run the retail dfbhd.exe (or our legacy link) with a fake disc, to compare
# it with our builds (inside the build container).
#
#   build/retail-run.sh [retail|ours|<game dir>] [seconds]   (RUN_STEPS, RUN_DUMP, RUN_DIR,
#                    RUN_PREFIX, RUN_AUDIO as build/run.sh)
#
# Retail's CheckCD wants the drive of assets.cd to be a CDFS volume named
# DFBHD with a dfbhd\dfbhdi.BIK of 300000000 bytes or more (docs/MODERN.md),
# and it reads dfbhd\CC.BIN from that drive. out/cmp/cd is that disc: hard
# links of the movies and of CC.BIN, and a sparse copy of the intro movie
# made 310000000 bytes long. Wine shows it as drive e: of type cdrom, with
# the label of out/cmp/cd/.windows-label.
set -u
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
which=${1:-retail}; shift || true
inst=$(ls -d out/retail/*/game | head -1)
cd_src=$(ls -d "${inst%/game}"/cd/* | head -1)
disc=out/cmp/cd
if [ ! -f "$disc/dfbhd/dfbhdi.BIK" ]; then
    mkdir -p "$disc/dfbhd"
    echo DFBHD > "$disc/.windows-label"
    for f in "$cd_src"/*; do
        case "$(basename "$f")" in [Dd][Ff][Bb][Hh][Dd][Ii].[Bb][Ii][Kk]) ;; *) ln -f "$f" "$disc/dfbhd/";; esac
    done
    cp "$cd_src"/[Dd][Ff][Bb][Hh][Dd][Ii].[Bb][Ii][Kk] "$disc/dfbhd/dfbhdi.BIK"
    truncate -s 310000000 "$disc/dfbhd/dfbhdi.BIK"
    ln -f "$inst/CC.BIN" "$disc/dfbhd/CC.BIN"
fi
export WINEPREFIX="${RUN_PREFIX:-$REPO/out/wineprefix-run}" WINEDEBUG=-all
[ -d "$WINEPREFIX" ] || wineboot -i >/dev/null 2>&1
wine reg add 'HKLM\Software\Wine\Drives' /v e: /d cdrom /f >/dev/null 2>&1
wineserver -w
ln -sfn "$REPO/$disc" "$WINEPREFIX/dosdevices/e:"
run=${RUN_DIR:-out/run}
mkdir -p "$run"
game=$run/game
if [ -d "$which" ]; then
    game=$which     # a game directory (build/run-mp.sh)
else
    [ -d "$game" ] || cp -al "$inst" "$game"
fi
rm -f "$game/assets.cd"   # (a hard link of the install: do not write through it)
printf 'e:' > "$game/assets.cd"
exec bash build/run.sh "$which" "$@"
