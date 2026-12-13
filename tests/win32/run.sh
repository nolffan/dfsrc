#!/usr/bin/env bash
# tests/win32/run.sh -- build and run the checks of the Linux Win32 layer
# (src/platform/linux/), 32-bit (the game's build) and 64-bit:
#   test_win32   kernel32, winmm, Winsock, shlwapi, the C library
#   test_user32  the window and its messages (SDL's dummy video driver),
#                GDI's text
#   test_dinput  DirectInput 8 on SDL2 (a virtual game pad), called from C
#   test_seh     __try/__except and the crash filter on signals
# Needs clang, SDL2 (its headers, and its library of each width) and
# fontconfig with a sans-serif font (Liberation Sans or DejaVu Sans).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
DXVK=ext/dxvk/include/native
[ -f "$DXVK/directx/d3d8.h" ] || git -C ext/dxvk submodule update --init --depth 1 include/native/directx
OUT=out/tests/win32
mkdir -p "$OUT"
SDL_CFLAGS=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/usr/include/SDL2 -D_REENTRANT")
for d in /usr/include/x86_64-linux-gnu /usr/include/aarch64-linux-gnu; do
  [ -f "$d/SDL2/_real_SDL_config.h" ] && SDL_CFLAGS="$SDL_CFLAGS -idirafter $d"
done
FLAGS=(-O2 -D_GNU_SOURCE -Wall -Wno-pragma-pack -Wno-unused-parameter -Wno-unused-function
  -include dfsrc_crt.h -I src/platform/linux/include -I src/platform/linux
  -I "$DXVK/windows" -I "$DXVK/directx" $SDL_CFLAGS)
WRAP=(-Wl,--wrap=fopen -Wl,--wrap=open -Wl,--wrap=remove -Wl,--wrap=rename
      -Wl,--wrap=unlink -Wl,--wrap=access -Wl,--wrap=mkdir)
SRCS=(path.c kernel32_file.c kernel32_sys.c crt.c winsock.c shlwapi.c winmm.c
      user32.c keymap.c gdi32.c seh.c)
rc=0
for m in -m32 -m64; do
  echo 'int main(){}' | clang $m -x c - -o /dev/null 2>/dev/null || continue
  # SDL2's library of this width
  SDL_LIB=""
  if [ $m = -m32 ]; then
    for l in /usr/lib/i386-linux-gnu/libSDL2-2.0.so.0 /usr/lib32/libSDL2-2.0.so.0; do
      [ -f "$l" ] && { SDL_LIB=$l; break; }; done
  else
    SDL_LIB=$(pkg-config --libs sdl2 2>/dev/null || echo -lSDL2)
  fi
  [ -n "$SDL_LIB" ] || { echo "== $m: no SDL2 library of this width, skipped"; continue; }
  objs=()
  for s in "${SRCS[@]}"; do
    clang $m "${FLAGS[@]}" -c "src/platform/linux/$s" -o "$OUT/${s%.c}$m.o"
    objs+=("$OUT/${s%.c}$m.o")
  done
  clang++ $m "${FLAGS[@]}" -c src/platform/linux/dinput.cpp -o "$OUT/dinput$m.o"
  clang $m "${FLAGS[@]}" -c src/platform/linux/dlls.c -o "$OUT/dlls$m.o"
  clang $m "${FLAGS[@]}" -c src/CMPRSSH1/cmprssh1.c -o "$OUT/cmprssh1$m.o"
  clang++ $m "${FLAGS[@]}" -c tests/win32/test_seh_cxx.cpp -o "$OUT/test_seh_cxx$m.o"
  objs+=("$OUT/dinput$m.o" "$OUT/dlls$m.o" "$OUT/cmprssh1$m.o" "$OUT/test_seh_cxx$m.o")
  for t in test_win32 test_user32 test_dinput test_seh; do
    clang $m "${FLAGS[@]}" -c tests/win32/$t.c -o "$OUT/$t$m.o"
    clang++ $m "$OUT/$t$m.o" "${objs[@]}" "${WRAP[@]}" $SDL_LIB -lm -lpthread -ldl -o "$OUT/$t$m"
    echo "== $t $m"
    "$OUT/$t$m" || rc=1
  done
done
exit $rc
