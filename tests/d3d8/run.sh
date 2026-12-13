#!/usr/bin/env bash
# tests/d3d8/run.sh -- the Direct3D 8 test (test_d3d8.cpp): our Win32
# layer and D3DX on DXVK Native, 32-bit as the game is, drawn by Mesa's
# lavapipe (Vulkan on the CPU) in Xvfb, so no GPU is needed.
#
# Needs what tests/win32/run.sh needs, DXVK built (build/linux/dxvk.sh 32),
# Xvfb, and the 32-bit Vulkan loader and Mesa's Vulkan drivers
# (Debian/Ubuntu: libvulkan1:i386 mesa-vulkan-drivers:i386).
# DFSRC_VK_ICD=<an ICD's .json> picks another driver (a GPU's).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
source "$ROOT/build/linux/deps.sh"
dfsrc_need_dxvk headers
[ -f out/linux/libdxvk_d3d8.so ] || bash build/linux/dxvk.sh 32
DXVK=ext/dxvk/include/native
OUT=out/tests/d3d8
mkdir -p "$OUT"
SDL_CFLAGS=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/usr/include/SDL2 -D_REENTRANT")
for d in /usr/include/x86_64-linux-gnu /usr/include/aarch64-linux-gnu; do
  [ -f "$d/SDL2/_real_SDL_config.h" ] && SDL_CFLAGS="$SDL_CFLAGS -idirafter $d"
done
SDL_LIB=""
for l in /usr/lib/i386-linux-gnu/libSDL2-2.0.so.0 /usr/lib32/libSDL2-2.0.so.0; do
  [ -f "$l" ] && { SDL_LIB=$l; break; }; done
[ -n "$SDL_LIB" ] || { echo "no 32-bit SDL2"; exit 1; }
FLAGS=(-m32 -O2 -D_GNU_SOURCE -fms-extensions -Wno-pragma-pack -include dfsrc_crt.h
  -I src/platform/linux/include -I src/platform/linux -I src/platform/d3dx8
  -I "$DXVK/windows" -I "$DXVK/directx" $SDL_CFLAGS)
WRAP=(-Wl,--wrap=fopen -Wl,--wrap=open -Wl,--wrap=remove -Wl,--wrap=rename
      -Wl,--wrap=unlink -Wl,--wrap=access -Wl,--wrap=mkdir)
objs=()
for s in src/platform/linux/{path,kernel32_file,kernel32_sys,crt,winsock,shlwapi,winmm,user32,keymap,gdi32,dlls,seh}.c \
         src/CMPRSSH1/cmprssh1.c src/platform/d3dx8/math.c; do
  o=$OUT/$(basename "${s%.c}").o
  clang "${FLAGS[@]}" -c "$s" -o "$o"
  objs+=("$o")
done
for s in src/platform/linux/dinput.cpp src/platform/d3dx8/{texture,shader}.cpp tests/d3d8/test_d3d8.cpp; do
  o=$OUT/$(basename "${s%.cpp}").o
  clang++ "${FLAGS[@]}" -fno-exceptions -c "$s" -o "$o"
  objs+=("$o")
done
# (beside DXVK, which the RPATH of $ORIGIN finds, as the game's)
clang++ -m32 -no-pie -Wl,--disable-new-dtags,-rpath,'$ORIGIN' "${objs[@]}" "${WRAP[@]}" \
  "$SDL_LIB" -lm -lpthread -ldl -o out/linux/test_d3d8
ICD=${DFSRC_VK_ICD:-/usr/share/vulkan/icd.d/lvp_icd.json}
cd out/linux
export VK_ICD_FILENAMES=$ICD DXVK_LOG_LEVEL=${DXVK_LOG_LEVEL:-warn} DFSRC_NO_MESSAGEBOX=1
if [ -n "${DISPLAY:-}" ]; then
  ./test_d3d8
else
  xvfb-run -a -s "-screen 0 640x480x24" ./test_d3d8
fi
