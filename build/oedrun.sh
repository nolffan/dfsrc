#!/usr/bin/env bash
# Run the object editor under Wine on a virtual display (in the build
# container), and do the steps of a file. As build/medrun.sh for the
# mission editor.
#
#   docker run --rm --init -u $(id -u):$(id -g) -e HOME=/tmp/home \
#     -v $PWD:/repo -w /repo dfsrc-build bash build/oedrun.sh ours|retail <steps>
#   ... bash build/oedrun.sh compare
#
# out/oedrun/<which>/game holds hard links of the installed game, copies
# of the sample models of the mod tools (Shed.3di, ShedH.3da, ShedH.ASE),
# and our link of df4oed.exe (or retail's). Each run starts with a new
# Wine prefix (out/oedrun/prefix-<which>): the editor keeps settings in
# the registry and in the application data of the user, and these must
# not change the next run. The run removes the game directory and the
# prefix at its end. The steps are one a line:
#   wait <s>   click <x> <y>   key <xdotool key>   type <text>   shot <name>
# The screenshots are out/oedrun/<which>/shot-<name>.png; Wine's output is
# out/oedrun/<which>/wine.log. The files that the editor writes into the
# game directory or into Z:\tmp are copied to out/oedrun/<which>/files/.
# "compare" gives the pixels that differ for each screenshot and compares
# the files of the two runs. build/oedrun/open.txt is the standard test.
set -uo pipefail
cd /repo
which=${1:-ours}
if [ "$which" = compare ]; then
  # the screenshots (pixels that differ) and the files of the two runs
  for f in out/oedrun/retail/shot-*.png; do
    s=$(basename "$f")
    echo "$s $(compare -metric AE "$f" "out/oedrun/ours/$s" null: 2>&1)"
  done
  for f in out/oedrun/retail/files/*; do
    s=$(basename "$f")
    if cmp -s "$f" "out/oedrun/ours/files/$s"; then echo "$s same"
    else echo "$s differs"; fi
  done
  exit 0
fi
inst=$(ls -d out/retail/*/game | head -1)
samples=$(ls -d out/retail/*/modtools/"Sample Files" | head -1)
run=out/oedrun/$which; rm -rf "$run"; mkdir -p "$run/files"
game=$run/game
cp -al "$inst" "$game"
for f in Shed.3di ShedH.3da ShedH.ASE; do cp "$samples/$f" "$game/"; done
if [ "$which" = retail ]; then
  cp "$(dirname "$samples")/df4oed.exe" "$game/"
else
  cp src/built/Release/df4oed-link/df4oed.exe "$game/"
fi
touch "$run/start"
export WINEPREFIX=/repo/out/oedrun/prefix-$which WINEDEBUG=+seh WINEDLLOVERRIDES="mscoree,mshtml="
rm -rf "$WINEPREFIX"; wineboot -i >/dev/null 2>&1
Xvfb :99 -screen 0 1280x1024x24 >/dev/null 2>&1 & xpid=$!
export DISPLAY=:99; sleep 2
( cd "$game" && exec wine df4oed.exe ) > "$run/wine.log" 2>&1 & gpid=$!
while read -r cmd a b; do
  kill -0 $gpid 2>/dev/null || { echo "exited early" ; break; }
  case "$cmd" in
  wait) sleep "$a";;
  click) xdotool mousemove "$a" "$b" click 1;;
  key) xdotool key "$a";;
  type) xdotool type "$a";;
  shot) import -window root "$run/shot-$a.png";;
  esac
done < "${2:-/dev/stdin}"
if kill -0 $gpid 2>/dev/null; then echo "still running"; else wait $gpid; echo "exit $?"; fi
wineserver -k 2>/dev/null; kill $gpid $xpid 2>/dev/null
# the files that the run wrote (new files, not the hard links of the game)
find "$game" -type f -newer "$run/start" ! -name df4oed.exe -links 1 -exec cp {} "$run/files/" \;
# the steps save exports to Z:\tmp (the same path for ours and retail)
find /tmp -maxdepth 1 -type f -newer "$run/start" -iname '*.3d?' -exec cp {} "$run/files/" \;
rm -rf "$game" "$WINEPREFIX"
ls "$run/files"
grep -E "EXCEPTION|Unhandled|err:" "$run/wine.log" | head -20
