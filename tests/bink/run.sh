#!/usr/bin/env bash
# tests/bink/run.sh -- the movie player on Linux (test_bink.c): dlls.c's
# stand-ins and libbinkw32.so (build/linux/bink.sh), 32-bit. The sound goes
# to SDL's dummy audio driver. Needs ffmpeg (the program) to make the clip.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
source "$ROOT/build/linux/deps.sh"
dfsrc_need_dxvk headers
bash build/linux/bink.sh
DXVK=ext/dxvk/include/native
OUT=out/tests/bink
mkdir -p "$OUT/game/Movies"
ffmpeg -loglevel error -y -f lavfi -i "color=c=red:s=64x48:r=15:d=1" \
  -f lavfi -i "color=c=blue:s=64x48:r=15:d=1" \
  -f lavfi -i "sine=frequency=440:sample_rate=22050:duration=2" \
  -filter_complex "[0:v][1:v]concat=n=2:v=1:a=0[v]" -map "[v]" -map 2:a \
  -c:v ffv1 -c:a pcm_s16le "$OUT/game/Movies/Test.avi"
SDL_CFLAGS=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/usr/include/SDL2 -D_REENTRANT")
for d in /usr/include/x86_64-linux-gnu; do
  [ -f "$d/SDL2/_real_SDL_config.h" ] && SDL_CFLAGS="$SDL_CFLAGS -idirafter $d"
done
SDL_LIB=""
for l in /usr/lib/i386-linux-gnu/libSDL2-2.0.so.0 /usr/lib32/libSDL2-2.0.so.0; do
  [ -f "$l" ] && { SDL_LIB=$l; break; }; done
FLAGS=(-m32 -O2 -D_GNU_SOURCE -fms-extensions -Wno-pragma-pack -include dfsrc_crt.h
  -I src/platform/linux/include -I src/platform/linux
  -I "$DXVK/windows" -I "$DXVK/directx" $SDL_CFLAGS)
WRAP=(-Wl,--wrap=fopen -Wl,--wrap=open -Wl,--wrap=remove -Wl,--wrap=rename
      -Wl,--wrap=unlink -Wl,--wrap=access -Wl,--wrap=mkdir)
objs=()
for s in src/platform/linux/{path,kernel32_file,kernel32_sys,crt,winsock,shlwapi,winmm,user32,keymap,gdi32,dlls,seh}.c \
         src/CMPRSSH1/cmprssh1.c tests/bink/test_bink.c; do
  o=$OUT/$(basename "${s%.c}").o
  clang "${FLAGS[@]}" -c "$s" -o "$o"
  objs+=("$o")
done
clang++ "${FLAGS[@]}" -c src/platform/linux/dinput.cpp -o "$OUT/dinput.o"
clang++ -m32 -no-pie -Wl,--disable-new-dtags,-rpath,'$ORIGIN' "${objs[@]}" "$OUT/dinput.o" \
  "${WRAP[@]}" "$SDL_LIB" -lm -lpthread -ldl -o out/linux/test_bink
# (run in the "game's directory", as the game is)
cd "$OUT/game"
SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=dummy DFSRC_BINK_LOG=$PWD/bink.log "$ROOT/out/linux/test_bink"
cat bink.log
