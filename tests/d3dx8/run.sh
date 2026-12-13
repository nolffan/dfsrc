#!/usr/bin/env bash
# tests/d3dx8/run.sh -- build and run the checks of src/platform/d3dx8/ on
# this machine (32-bit and 64-bit x86): the math (test_math), the shader
# assembler and the textures (test_d3dx).
set -euo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
DXVK=ext/dxvk/include/native
[ -f "$DXVK/directx/d3d8.h" ] || git -C ext/dxvk submodule update --init --depth 1 include/native/directx
OUT=out/tests/d3dx8
mkdir -p "$OUT"
INC=(-D_GNU_SOURCE -include dfsrc_crt.h -I src/platform/linux/include -I src/platform/d3dx8
     -I "$DXVK/windows" -I "$DXVK/directx")
WARN=(-Wall -Wno-pragma-pack -Wno-unused-function -Wno-unused-parameter)

# the instruction lines of the game's shaders: the text of the strings of
# the files that assemble shaders, a line each
grep -ohE '"[^"]*"' src/dfbhd/vshaders.cpp src/dfbhd/shaders.cpp src/dfbhd/lights.cpp src/dfbhd/ocean.cpp \
  | sed 's/^"//; s/"$//; s/\\t/ /g; s/\\r\\n/\n/g' | sed 's/;.*//; s/^\s*//; s/\s*$//' \
  | grep -E '^\+?[a-z][a-z0-9_]* +[a-z0-9\[\-]' | grep -vE '^(vs|ps)\.|[|]' | sort -u > "$OUT/game_shader_lines.txt"

rc=0
for m in -m32 -m64; do
  echo 'int main(){}' | clang++ $m -x c++ - -o /dev/null 2>/dev/null || continue
  clang -std=gnu99 $m -O2 "${WARN[@]}" "${INC[@]}" -c src/platform/d3dx8/math.c -o "$OUT/math$m.o"
  clang++ $m -O2 "${WARN[@]}" "${INC[@]}" tests/d3dx8/test_math.cpp "$OUT/math$m.o" -lm -o "$OUT/test_math$m"
  echo "== test_math $m"
  "$OUT/test_math$m" || rc=1
  for s in shader texture; do
    clang++ $m -O2 "${WARN[@]}" -Wno-missing-field-initializers "${INC[@]}" -c src/platform/d3dx8/$s.cpp -o "$OUT/$s$m.o"
  done
  # w32_path, which texture.cpp uses for D3DXCreateTextureFromFileExA
  clang $m -O2 "${INC[@]}" -I src/platform/linux -c src/platform/linux/path.c -o "$OUT/path$m.o"
  clang++ $m -O2 "${WARN[@]}" "${INC[@]}" tests/d3dx8/test_d3dx.cpp "$OUT/shader$m.o" "$OUT/texture$m.o" \
    "$OUT/math$m.o" "$OUT/path$m.o" -Wl,--wrap=fopen -Wl,--wrap=open -Wl,--wrap=remove \
    -Wl,--wrap=rename -Wl,--wrap=unlink -Wl,--wrap=access -Wl,--wrap=mkdir -lm -o "$OUT/test_d3dx$m"
  echo "== test_d3dx $m"
  "$OUT/test_d3dx$m" "$OUT/game_shader_lines.txt" || rc=1
done
exit $rc
