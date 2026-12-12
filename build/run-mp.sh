#!/usr/bin/env bash
# Run two instances of the game at the same time, each in its own
# container, on one docker network: a multiplayer test (LAN or direct IP).
#
#   build/run-mp.sh <game dir> <host steps> <join steps> [seconds]
#                    (on the host, not in the build container)
#
# <game dir> is a game directory (build/variant.sh: out/dfbhd-modern).
# Each instance gets its own copy of it in out/mp/a/game (the host) and
# out/mp/b/game (the client): the large files are hard links, the small
# files are copies (the game writes its settings and saves there).
# Each instance has its own Wine prefix (out/mp/prefix-a, -b) and its own
# Xvfb display. The steps files are those of build/run.sh (RUN_STEPS);
# the client starts JOIN_DELAY seconds (default 20) after the host.
# The outputs (screenshots, wine.log) are in out/mp/a and out/mp/b.
# MP_DFV=<file>: a dfv.cfg to give to both instances (the options);
# MP_DFV_A, MP_DFV_B: one for each. MP_NETCFG=<file>: a network.cfg to give
# to both (docs/MULTIPLAYER.md).
# Mixed games (retail with our builds): MP_GAME_A, MP_GAME_B give another
# game directory for one instance (for example out/retail/*/game), MP_EXE_A,
# MP_EXE_B another dfbhd.exe (the retail exe, or our legacy link
# src/built/Release/dfbhd-link/dfbhd.exe), and MP_CD_A=1, MP_CD_B=1 run the
# instance through build/retail-run.sh (the fake disc of the CD check of
# retail and of the legacy build). MP_PLR_A, MP_PLR_B: a dfvplr.sav (the
# pilots) for one instance.
# MP_MASTER=1 also runs the master server (tools/dfmaster.py) in a third
# container on the same network, with the name "master".
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
src=${1:?usage: build/run-mp.sh <game dir> <host steps> <join steps> [seconds]}
hsteps=${2:?host steps}
jsteps=${3:?join steps}
secs=${4:-300}
IMAGE=${IMAGE:-dfsrc-build}
tag=dfsrc-mp-$$
net=$tag

for x in a b; do
  d=out/mp/$x
  rm -rf "$d/game" "$d"/shot-*.png "$d/wine.log" "$d/result.txt" "$d/steps.log"
  mkdir -p "$d/game"
  g=$src
  [ $x = a ] && g=${MP_GAME_A:-$g}
  [ $x = b ] && g=${MP_GAME_B:-$g}
  (cd "$g" && find . -type f) | while read -r f; do
    mkdir -p "$d/game/$(dirname "$f")"
    if [ "$(stat -c %s "$g/$f")" -gt 1000000 ]; then
      ln "$g/$f" "$d/game/$f"
    else
      cp "$g/$f" "$d/game/$f"
    fi
  done
  exe=
  [ $x = a ] && exe=${MP_EXE_A:-}
  [ $x = b ] && exe=${MP_EXE_B:-}
  [ -n "$exe" ] && { rm -f "$d/game/dfbhd.exe"; cp "$exe" "$d/game/dfbhd.exe"; }
  dfv=${MP_DFV:-}
  [ $x = a ] && dfv=${MP_DFV_A:-$dfv}
  [ $x = b ] && dfv=${MP_DFV_B:-$dfv}
  [ -n "$dfv" ] && { rm -f "$d/game/dfv.cfg"; cp "$dfv" "$d/game/dfv.cfg"; }
  plr=
  [ $x = a ] && plr=${MP_PLR_A:-}
  [ $x = b ] && plr=${MP_PLR_B:-}
  [ -n "$plr" ] && { rm -f "$d/game/dfvplr.sav"; cp "$plr" "$d/game/dfvplr.sav"; }
  [ -n "${MP_NETCFG:-}" ] && cp "$MP_NETCFG" "$d/game/network.cfg"
done

cleanup() {
  docker rm -f $tag-a $tag-b $tag-m >/dev/null 2>&1 || true
  docker network rm $net >/dev/null 2>&1 || true
}
trap cleanup EXIT
docker network create $net >/dev/null

run() {   # <name> <steps>
  local cmd="bash build/run.sh out/mp/$1/game $secs"
  [ $1 = a ] && [ "${MP_CD_A:-0}" = 1 ] && cmd="bash build/retail-run.sh out/mp/$1/game $secs"
  [ $1 = b ] && [ "${MP_CD_B:-0}" = 1 ] && cmd="bash build/retail-run.sh out/mp/$1/game $secs"
  docker run -d --init --name $tag-$1 --network $net --network-alias inst-$1 \
    -u "$(id -u):$(id -g)" -e HOME=/tmp/home \
    -e RUN_STEPS="$2" -e RUN_DIR=out/mp/$1 -e RUN_PREFIX=/repo/out/mp/prefix-$1 \
    -v "$REPO:/repo" -w /repo "$IMAGE" $cmd >/dev/null
}
if [ "${MP_MASTER:-0}" = 1 ]; then
  docker run -d --init --name $tag-m --network $net --network-alias master \
    -u "$(id -u):$(id -g)" -v "$REPO:/repo" -w /repo "$IMAGE" \
    python3 -u tools/dfmaster.py --log /repo/out/mp/master.log >/dev/null
fi
run a "$hsteps"
sleep "${JOIN_DELAY:-20}"
run b "$jsteps"
for x in a b; do
  echo "$x: address $(docker inspect -f '{{range .NetworkSettings.Networks}}{{.IPAddress}}{{end}}' $tag-$x)"
done
docker wait $tag-a $tag-b >/dev/null
for x in a b; do echo "$x: $(cat out/mp/$x/result.txt 2>/dev/null)"; done
