#!/usr/bin/env bash
# Run one build with a steps file, in a container of its own (on the host).
#
#   build/cmp/tour-run.sh <retail|legacy|modern> <steps file> <name> [seconds]
#
# The outputs go to out/tour2/<name>/ (the pictures, wine.log, steps.log,
# audio.raw with RUN_AUDIO=1). Before the run, the pilot file and the
# settings of the game directory are those of out/tour2/init/ (dfvplr.sav,
# dfv.cfg; for example a pilot of build/cmp/unlock.py). RUN_AUDIO=pulse
# uses the image dfsrc-audio (docker/audio). TOUR_INIT=<dir>
# takes them from another directory. Each build has its own run directory
# and Wine prefix, thus two runs of different builds can be at the same time.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$REPO"
which=${1:?usage: tour-run.sh <retail|legacy|modern> <steps> <name> [seconds]}
steps=${2:?steps file}
name=${3:?name}
secs=${4:-600}
init=${TOUR_INIT:-out/tour2/init}
run=out/tour2/run-$which
out=out/tour2/$name
mkdir -p "$run" "$out"
case $which in
retail|legacy)
  [ -d "$run/game" ] || cp -al "$(ls -d out/retail/*/game | head -1)" "$run/game"
  game=$run/game
  cmd="bash build/retail-run.sh $([ $which = retail ] && echo retail || echo ours) $secs" ;;
modern)
  game=out/dfbhd-modern
  cmd="bash build/run.sh out/dfbhd-modern $secs" ;;
*) echo "tour-run.sh: retail, legacy or modern" >&2; exit 1 ;;
esac
for f in dfvplr.sav dfv.cfg; do
  [ -f "$init/$f" ] && { rm -f "$game/$f"; cp "$init/$f" "$game/$f"; }
done
rm -f "$game/network.cfg"
[ -n "${TOUR_NETCFG:-}" ] && cp "$TOUR_NETCFG" "$game/network.cfg"
docker run --rm --init --name dfsrc-tour2-$which-$$ -u "$(id -u):$(id -g)" -e HOME=/tmp/home \
  -e RUN_STEPS="$steps" -e RUN_DIR="$run" -e RUN_PREFIX="/repo/out/tour2/prefix-$which" \
  -e RUN_AUDIO="${RUN_AUDIO:-0}" -e RUN_EXE="${RUN_EXE:-}" -e RUN_SCREEN="${RUN_SCREEN:-}" -e RUN_DUMP="${RUN_DUMP:-0}" -v "$REPO:/repo" -w /repo "$([ "${RUN_AUDIO:-0}" = pulse ] && echo dfsrc-audio || echo dfsrc-build)" $cmd
rm -rf "$out"; mkdir -p "$out"
for f in "$run"/shot-*.png "$run"/wine.log "$run"/result.txt "$run"/steps.log "$run"/timing.log "$run"/state.log "$run"/audio.raw "$run"/mem.bin "$run"/heap.bin "$run"/*.sav; do
  [ -f "$f" ] && mv "$f" "$out/"
done
cp "$game/dfvplr.sav" "$out/dfvplr-after.sav" 2>/dev/null || true
echo "tour-run.sh: $out"
