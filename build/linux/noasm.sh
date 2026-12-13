#!/usr/bin/env bash
# build/linux/noasm.sh -- the C versions of the game's inline assembly
# (DFSRC_NOASM, docs/PORTING.md): which blocks have none yet.
#
# Preprocesses each file of the game with -DDFSRC_NOASM and lists the lines
# of the game's own files where MSVC's inline assembly is left
# (build/linux/asmleft.py). With --compile, also compiles each file so, for
# 32-bit x86, into out/linux-noasm/obj (the C versions must compile).
set -uo pipefail
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
DXVK=ext/dxvk/include/native
PROBE_FLAGS="-DDFSRC_NOASM ${PROBE_FLAGS:-}"
source build/linux/flags.sh
SDL_CFLAGS=$(pkg-config --cflags sdl2 2>/dev/null || echo "-I/usr/include/SDL2 -D_REENTRANT")
OUT=out/linux-noasm
rm -rf "$OUT"; mkdir -p "$OUT/pp" "$OUT/obj" "$OUT/log"
grep -v '^#' build/linux/replaced.txt | awk 'NF == 2' > "$OUT/replaced.txt"
tr -d '\r' < src/dfbhd/dfbhd.dsp | sed -n 's/^SOURCE=\.\\//p' | grep -iE '\.(c|cpp)$' \
  | while read -r f; do
      r=$(awk -v f="$f" '$1 == f { print $2 }' "$OUT/replaced.txt")
      if [ -n "$r" ]; then echo "$r"; else echo "src/dfbhd/$f"; fi
    done > "$OUT/sources.txt"
MODE=-E; [ "${1:-}" = --compile ] && MODE=-c
xargs -P"$(nproc)" -I{} bash -c '
  f={}; b=$(basename "$f"); case "$f" in *.c) lang=c ;; *) lang=c++ ;; esac
  if [ '"$MODE"' = -c ]; then
    clang++ -x $lang "$@" -I src/dfbhd -c "$f" -o "'"$OUT"'/obj/$b.o" > "'"$OUT"'/log/$b.log" 2>&1 \
      || echo "does not compile: $f"
  fi
  clang++ -x $lang "$@" -I src/dfbhd -E "$f" -o "'"$OUT"'/pp/$b.i" 2>/dev/null
' _ "${FLAGS[@]}" $SDL_CFLAGS < "$OUT/sources.txt"
python3 build/linux/asmleft.py "$OUT"/pp/*.i
