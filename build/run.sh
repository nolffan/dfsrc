#!/usr/bin/env bash
# Run the game under Wine on a virtual display, and record what happens.
#
#   build/run.sh [ours|retail|<game dir>] [seconds]
#                    (inside the build container; `make run`, `make run
#                    EXE=retail`, `make run EXE=out/dfbhd-modern`)
#
# The game's files are those of the installed retail game (out/retail/<install>/
# game): out/run/game holds hard links of them (no copies), and our link of
# dfbhd.exe (src/built/Release/dfbhd-link/dfbhd.exe) in place of retail's,
# unless `retail` is given (to check that the environment runs the game).
# A game directory (build/variant.sh: out/dfbhd-<variant>/) runs in place.
# The game runs for <seconds> (default 60) on an Xvfb display; then:
#   out/run/wine.log      Wine's output (WINEDEBUG=+seh: the exceptions)
#   out/run/shot-N.png    a picture of the screen every 10 seconds (after each,
#                         Enter is pressed to accept a dialog; KEYS=0: not)
#   out/run/mem.bin       RUN_DUMP=1: the loaded image at the end of the run
#   out/run/result.txt    how the run ended (exit code, or still running)
# The game writes its settings and saves in out/run/game (they stay there).
# RUN_SCREEN=<w>x<h> sets the size of the virtual display (default 1024x768).
# RUN_LAUNCH=linux-run starts it with the directory's linux-run.sh.
# RUN_DIR=<dir> puts the outputs in <dir> in place of out/run, and
# RUN_PREFIX=<dir> sets the Wine prefix (default out/wineprefix-run): two
# runs at the same time (build/run-mp.sh) need one of each.
set -uo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO"
which=${1:-ours}
secs=${2:-60}

inst=$(ls -d out/retail/*/game 2>/dev/null | head -1)
[ -n "$inst" ] || { echo "run.sh: no installed game in out/retail (make retail)" >&2; exit 1; }
ours=src/built/Release/dfbhd-link/dfbhd.exe
[ "$which" = retail ] || [ -d "$which" ] || [ -f "$ours" ] || { echo "run.sh: build and link first (make link)" >&2; exit 1; }

run=${RUN_DIR:-out/run}
mkdir -p "$run"
rm -f "$run"/shot-*.png "$run"/wine.log "$run"/result.txt "$run"/steps.log
game="$run/game"
if [ -d "$which" ]; then
  game="$which"
else
  # the game's files: hard links, made once (the game may write in its folder)
  if [ ! -d "$game" ]; then
    cp -al "$inst" "$game"
  fi
  rm -f "$game/dfbhd.exe"
  if [ "$which" = retail ]; then
    cp "$inst/dfbhd.exe" "$game/dfbhd.exe"
  else
    cp "$ours" "$game/dfbhd.exe"
  fi
fi

# RUN_AUDIO=1: the sound output of Wine (ALSA) goes into $run/audio.raw
# (16-bit little-endian, stereo, 44100 Hz). The ALSA "null" device has no
# clock: Wine plays the sound faster than real time. RUN_AUDIO=pulse (in the
# image dfsrc-audio, docker/audio): a PulseAudio server with a null sink,
# which has a clock; parec records its monitor into $run/audio.raw in real
# time, in the same format.
rm -f "$run/audio.raw"
apid=
if [ "${RUN_AUDIO:-0}" = 1 ]; then
  mkdir -p "$HOME"
  cat > "$HOME/.asoundrc" <<EOF
pcm.!default { type plug; slave { pcm "capture"; format S16_LE; rate 44100; channels 2 } }
pcm.capture { type file; slave.pcm "null"; file "$REPO/$run/audio.raw"; format "raw" }
EOF
elif [ "${RUN_AUDIO:-0}" = pulse ]; then
  export XDG_RUNTIME_DIR=/tmp/pulse-$$
  mkdir -p "$XDG_RUNTIME_DIR" "$HOME"
  pulseaudio -n --daemonize=no --exit-idle-time=-1 --disallow-exit \
    --load="module-native-protocol-unix" \
    --load="module-null-sink sink_name=cap rate=44100" >/dev/null 2>&1 &
  sleep 2
  pactl set-default-sink cap
  parec -d cap.monitor --format=s16le --rate=44100 --channels=2 --raw > "$run/audio.raw" &
  apid=$!
fi
export WINEPREFIX="${RUN_PREFIX:-$REPO/out/wineprefix-run}"
export WINEDEBUG=${RUN_WINEDEBUG:-+seh}      # (the image sets WINEDEBUG=-all)
export WINEDLLOVERRIDES="mscoree,mshtml="
# the modern build: its statistics of the frames (timing.c) in
# $run/timing.log, the state of the world each 10 s (gameloop.cpp) in
# $run/state.log, and the test pad (xinput.c) when the steps have "pad"
export DFSRC_TIMING_LOG="$REPO/$run/timing.log"
export DFSRC_STATE_LOG="$REPO/$run/state.log"
rm -f "$run/timing.log" "$run/state.log" "$game/padtest.txt"
if [ -n "${RUN_STEPS:-}" ] && grep -q '^pad ' "$RUN_STEPS"; then
  echo "0 0 0 0 0 0 0" > "$game/padtest.txt"
  export DFSRC_PADTEST=padtest.txt
fi
[ -d "$WINEPREFIX" ] || wineboot -i >/dev/null 2>&1

# RUN_SCREEN=<w>x<h>: the size of the virtual display (default 1024x768;
# the modern build uses it as the desktop: build/run-steps/widescreen.txt)
Xvfb :99 -screen 0 "${RUN_SCREEN:-1024x768}x24" >/dev/null 2>&1 &
xpid=$!
export DISPLAY=:99
sleep 2
# RUN_LAUNCH=linux-run: start the game with the game directory's
# linux-run.sh (as a player does), in place of wine dfbhd.exe
if [ "${RUN_LAUNCH:-}" = linux-run ]; then
  ( cd "$game" && exec sh ./linux-run.sh ) > "$run/wine.log" 2>&1 &
else
  # RUN_EXE=<name>: another exe of the game directory (dfbhdlc.exe)
  ( cd "$game" && exec wine "${RUN_EXE:-dfbhd.exe}" ) > "$run/wine.log" 2>&1 &
fi
gpid=$!
t=0; n=0
if [ -n "${RUN_STEPS:-}" ]; then
  # RUN_STEPS=<file>: the steps of the run, one a line, in place of the
  # screenshots every 10 seconds (# starts a comment):
  #   wait <seconds>     click <x> <y>     key <xdotool key name>
  #   kdown <key> / kup <key>  (a key held / released: move)
  #   down / up          (the left mouse button held / released: fire)
  #   move <dx> <dy>     (the mouse moved by dx, dy: turn and aim)
  #   shot <name>        (out/run/shot-<name>.png)
  #   pad <buttons> <lx> <ly> <rx> <ry> <lt> <rt>  (the test pad of the modern
  #                      build, xinput.c: buttons as XInput wButtons)
  #   patch <pat> <rep>  (change bytes of the running game: build/cmp/memhack.py)
  #   getpos <file>, setpos <file> <metres>  (the place of the player: memhack.py)
  #   chan <hex address> (steps.log: the sounds of the mixer channels: memhack.py)
  #   copy <file> <name> (a copy of <file> of the game directory: out/run/<name>)
  #   mark <name>        (steps.log: the name, the size of audio.raw and the time)
  # The run ends after the last step, or after <seconds> when the game
  # stops first.
  while read -r cmd a b; do
    kill -0 $gpid 2>/dev/null || break
    case "$cmd" in
    wait)  sleep "$a"; t=$((t + ${a%.*})) ;;
    click) xdotool mousemove "$a" "$b"; sleep 0.5
           # the game reads the button: press and release apart
           xdotool mousedown 1; sleep 0.3; xdotool mouseup 1 ;;
    key)   xdotool key "$a" ;;
    kdown) xdotool keydown "$a" ;;
    kup)   xdotool keyup "$a" ;;
    down)  xdotool mousedown 1 ;;
    up)    xdotool mouseup 1 ;;
    move)  xdotool mousemove_relative -- "$a" "$b" ;;
    shot)  import -window root "$run/shot-$a.png" 2>/dev/null ;;
    pad)   echo "$a $b" > "$game/padtest.tmp" && mv "$game/padtest.tmp" "$game/padtest.txt" ;;
    patch|getpos|setpos|chan)
           pid=$(pgrep -f "${RUN_EXE:-dfbhd.exe}" | while read -r p; do
                   grep -q "${RUN_EXE:-dfbhd.exe}" /proc/$p/maps 2>/dev/null && echo $p; done | head -1)
           exec 3<> "/proc/$pid/mem" &&
           if [ $cmd = patch ]; then
             python3 build/cmp/memhack.py "$game/dfbhd.exe" "$a" "$b" >> "$run/steps.log" 2>&1
           else
             python3 build/cmp/memhack.py "$game/dfbhd.exe" --$cmd $a $b >> "$run/steps.log" 2>&1
           fi
           exec 3<&- ;;
    copy)  cp "$game/$a" "$run/$b" 2>/dev/null ;;
    mark)  echo "mark $a $(stat -c %s "$run/audio.raw" 2>/dev/null || echo 0) $(date +%s.%N)" >> "$run/steps.log" ;;
    ''|\#*) ;;
    *)     echo "run.sh: unknown step: $cmd" >&2 ;;
    esac
  done < "$RUN_STEPS"
else
  while [ $t -lt "$secs" ] && kill -0 $gpid 2>/dev/null; do
    sleep 10; t=$((t + 10))
    import -window root "$run/shot-$n.png" 2>/dev/null; n=$((n + 1))
    # accept a dialog (the video card, the resolution test): KEYS=0 to not
    [ "${KEYS:-1}" = 1 ] && xdotool key Return 2>/dev/null
  done
fi
if kill -0 $gpid 2>/dev/null; then
  echo "still running after ${t}s" > "$run/result.txt"
  # RUN_DUMP=1: the loaded image (headers, code, data and bss) of the
  # running game in out/run/mem.bin, to compare the state of our build with
  # retail's (build/memdiff.py)
  if [ "${RUN_DUMP:-0}" = 1 ]; then
    pid=$(pgrep -f 'dfbhd.exe' | while read -r p; do
            grep -q 'dfbhd.exe' /proc/$p/maps 2>/dev/null && echo $p; done | head -1)
    # Only an ancestor of the game may open its memory (Yama ptrace_scope
    # 1): this shell opens it, and python reads the inherited descriptor.
    exec 3< "/proc/$pid/mem" &&
    python3 - "$game/dfbhd.exe" "$run/mem.bin" <<'EOF' || echo "run.sh: no memory dump" >&2
import os, struct, sys
exe, out = sys.argv[1:3]
d = open(exe, 'rb').read(0x400)
pe = struct.unpack_from('<I', d, 0x3c)[0]
base, size = struct.unpack_from('<I', d, pe + 0x34)[0], struct.unpack_from('<I', d, pe + 0x50)[0]
with open(out, 'wb') as o:
    o.write(os.pread(3, size, base))
print('memory dump: 0x%x bytes at 0x%x' % (size, base))
EOF
    # RUN_DUMP=1 also writes out/run/heap.bin: each writable mapping under
    # 2 GB (the heap of the game) as <start, size> and the bytes
    # (build/heapread.py reads it)
    python3 - "$pid" "$run/heap.bin" <<'EOF' || echo "run.sh: no heap dump" >&2
import os, struct, sys
pid, out = sys.argv[1:3]
n = 0
with open(out, 'wb') as o:
    for l in open('/proc/%s/maps' % pid):
        f = l.split()
        lo, hi = (int(x, 16) for x in f[0].split('-'))
        if 'w' not in f[1] or hi > 0x80000000:
            continue
        try:
            d = os.pread(3, hi - lo, lo)
        except OSError:
            continue
        o.write(struct.pack('<II', lo, len(d)) + d)
        n += len(d)
print('heap dump: 0x%x bytes' % n)
EOF
    exec 3<&-
  fi
  wineserver -k 2>/dev/null; kill $gpid 2>/dev/null
else
  wait $gpid; echo "exited with code $? after about ${t}s" > "$run/result.txt"
fi
kill $xpid 2>/dev/null
if [ -n "$apid" ]; then kill $apid 2>/dev/null; pulseaudio -k 2>/dev/null; fi
cat "$run/result.txt"
grep -E "EXCEPTION|exception code|Unhandled|err:" "$run/wine.log" | head -20 || true
