#!/usr/bin/env bash
# tests/d3dx8/run.sh -- build and run the checks of src/platform/d3dx8/ on
# this machine (any Linux; 64-bit and 32-bit x86).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
DXVK=ext/dxvk/include/native
[ -f "$DXVK/directx/d3d8.h" ] || git -C ext/dxvk submodule update --init --depth 1 include/native/directx
OUT=out/tests/d3dx8
mkdir -p "$OUT"
INC=(-I src/platform/linux/include -I src/platform/d3dx8 -I "$DXVK/windows" -I "$DXVK/directx")
for m in "" -m32; do
  [ -n "$m" ] && ! echo 'int main(){}' | clang++ -m32 -x c++ - -o /dev/null 2>/dev/null && continue
  clang -std=gnu99 $m -O2 -Wall -Wextra -Wno-pragma-pack "${INC[@]}" -c src/platform/d3dx8/math.c -o "$OUT/math$m.o"
  clang++ $m -O2 -Wall -Wno-pragma-pack "${INC[@]}" tests/d3dx8/test_math.cpp "$OUT/math$m.o" -lm -o "$OUT/test_math$m"
  echo "== test_math ${m:--m64}"
  "$OUT/test_math$m"
done
