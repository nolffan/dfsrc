#!/usr/bin/env bash
# tests/win32/run.sh -- build and run the checks of the Linux Win32 layer
# (src/platform/linux/), 32-bit (the game's build) and 64-bit.
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
DXVK=ext/dxvk/include/native
[ -f "$DXVK/directx/d3d8.h" ] || git -C ext/dxvk submodule update --init --depth 1 include/native/directx
OUT=out/tests/win32
mkdir -p "$OUT"
FLAGS=(-O2 -D_GNU_SOURCE -Wall -Wno-pragma-pack -Wno-unused-parameter -include dfsrc_crt.h
  -I src/platform/linux/include -I src/platform/linux -I "$DXVK/windows" -I "$DXVK/directx")
WRAP=(-Wl,--wrap=fopen -Wl,--wrap=open -Wl,--wrap=remove -Wl,--wrap=rename
      -Wl,--wrap=unlink -Wl,--wrap=access -Wl,--wrap=mkdir)
SRCS=(path.c kernel32_file.c kernel32_sys.c crt.c winsock.c shlwapi.c winmm.c)
rc=0
for m in -m32 -m64; do
  echo 'int main(){}' | clang $m -x c - -o /dev/null 2>/dev/null || continue
  objs=()
  for s in "${SRCS[@]}"; do
    clang $m "${FLAGS[@]}" -c "src/platform/linux/$s" -o "$OUT/${s%.c}$m.o"
    objs+=("$OUT/${s%.c}$m.o")
  done
  clang $m "${FLAGS[@]}" tests/win32/test_win32.c "${objs[@]}" "${WRAP[@]}" -lpthread -ldl -o "$OUT/test_win32$m"
  echo "== test_win32 $m"
  "$OUT/test_win32$m" || rc=1
done
exit $rc
