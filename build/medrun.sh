#!/usr/bin/env bash
# Run the mission editor under Wine on a virtual display (in the build
# container), and do the steps of a file.
#
#   docker run ... dfsrc-build bash build/medrun.sh ours|retail <steps>
#
# out/medrun/game-<which> holds hard links of the installed game and our
# link of dfbhdmed.exe (or retail's). The steps are one a line:
#   wait <s>   click <x> <y>   key <xdotool key>   type <text>   shot <name>
# The screenshots are out/medrun/<which>/shot-<name>.png; Wine's output is
# out/medrun/<which>/wine.log.
set -uo pipefail
cd /repo
which=${1:-ours}
inst=$(ls -d out/retail/*/game | head -1)
run=out/medrun/$which; mkdir -p "$run"; rm -f "$run"/shot-*.png "$run"/wine.log
game=out/medrun/game-$which
[ -d "$game" ] || cp -al "$inst" "$game"
rm -f "$game/dfbhdmed.exe"
if [ "$which" = retail ]; then cp "$inst/dfbhdmed.exe" "$game/"; else cp src/built/Release/dfbhdmed-link/dfbhdmed.exe "$game/"; fi
export WINEPREFIX=/repo/out/wineprefix-run WINEDEBUG=+seh WINEDLLOVERRIDES="mscoree,mshtml="
[ -d "$WINEPREFIX" ] || wineboot -i >/dev/null 2>&1
Xvfb :99 -screen 0 1280x1024x24 >/dev/null 2>&1 & xpid=$!
export DISPLAY=:99; sleep 2
( cd "$game" && exec wine dfbhdmed.exe ) > "$run/wine.log" 2>&1 & gpid=$!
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
grep -E "EXCEPTION|Unhandled|err:" "$run/wine.log" | head -20
